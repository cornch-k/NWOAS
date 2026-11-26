// NWOAS P49: D3D11 copy / map / update / compute / query mix, hundreds of frames, results checked against a CPU
// model, frame times printed. Written for the P49 driver change (D3D10/11 UMD: no memory barrier after Dispatch,
// buffer copies on the GPU without a CPU wait); see PATCHES.md P49 and P49-HW-REQUEST.md.
//
// Every frame f (seed s = 13 f + 1, updated with UpdateSubresource into a constant buffer):
//   chain    4 Dispatches in a row, each reading the previous one's UAV output:
//            A[i] = 7 s + 3 i; B[i] = 2 A[i] + 1; C[i] = B[i] + A[i] + 5; S = {C0, C1, C2, f}; G[4..7] = {3, f%3+1, 0, 0}
//   copy     CopySubresourceRegion C -> D at unaligned offsets (dst 12 <- src 20, 2000 bytes; dst 3001 <- src 1001,
//            7 bytes; dst 4000 <- src 4, 12 bytes), CopyResource C -> E, CopyResource S -> constant buffer K,
//            CopySubresourceRegion G[16..32) -> indirect-args buffer at 16
//   discard  dynamic buffer: Map DISCARD [0,128) + Map NO_OVERWRITE [128,256) -> CopyResource -> P1, then Map
//            DISCARD again -> P2 (P1 must keep the first contents); UpdateSubresource whole -> P3, then a partial
//            UpdateSubresource [64,128) -> P4 (P3 must keep the first contents)
//   draw     R32_UINT 64x64: left half reads E (= C) and K; then CopySubresourceRegion B -> E (a buffer the previous
//            draw read), and the right half draws with an index buffer that was itself just copied (even frames
//            {0,1,2} = full-screen triangle, odd frames {3,4,5} = nothing) and must read the new E (= B)
//   indirect DrawInstancedIndirect from the copied arguments into an R32_FLOAT 8x8 with additive blending: f%3+1
//   query    occlusion query around the left draw (2048 samples), an event query per frame polled once with
//            DONOTFLUSH, the frame waits for the event of frame f-3 (frame latency 3)
// Every --check-every frames and on the last frame the results are read back through staging copies (Map READ) and
// compared; C is also read through a staging copy polled with Map(READ, DO_NOT_WAIT) and no Flush (chain-C-nowait).
// "--only copy,draw" runs only those groups (chain always runs; draw also runs copy).
// Output lines start with "NWD3D11"; the last is "NWD3D11 summary ... result=PASS|FAIL".
// Build: build.ps1 (ARM64 and x64 with the VM's MSVC). Run: nwd3d11_copy.exe [--warp] [--frames 300]
//   [--check-every 10] [--only list] [--timeout 240]
#include <windows.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <algorithm>
#include <vector>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "d3dcompiler.lib")

static const UINT N = 1024;            // uints in A, B, C, D, E
static const UINT BYTES = N * 4;
static const UINT RT = 64;             // render target size
static const UINT SMALL = 256;         // discard/update buffers
static int g_failed, g_checks;
static volatile LONG g_stage;
static unsigned g_groups = ~0u;
enum { G_COPY = 1, G_DISCARD = 2, G_DRAW = 4, G_INDIRECT = 8, G_QUERY = 16 };

static void Out(const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  vprintf(fmt, ap);
  va_end(ap);
  fflush(stdout);
}

static DWORD WINAPI Watchdog(void *arg) {
  Sleep((DWORD)(uintptr_t)arg * 1000u);
  Out("NWD3D11 hung=1 stage=%ld result=FAIL\n", g_stage);
  ExitProcess(3); /* no return: ExitProcess is DECLSPEC_NORETURN */
}

static const char *kCompute =
    "cbuffer P : register(b0) { uint seed; uint frame; uint p0; uint p1; };\n"
    "RWByteAddressBuffer A : register(u0);\n"
    "RWByteAddressBuffer B : register(u1);\n"
    "RWByteAddressBuffer C : register(u2);\n"
    "RWByteAddressBuffer S : register(u3);\n"
    "RWByteAddressBuffer G : register(u4);\n"
    "[numthreads(64,1,1)] void cs_a(uint3 id : SV_DispatchThreadID) { A.Store(id.x*4, seed*7u + id.x*3u); }\n"
    "[numthreads(64,1,1)] void cs_b(uint3 id : SV_DispatchThreadID) { B.Store(id.x*4, A.Load(id.x*4)*2u + 1u); }\n"
    "[numthreads(64,1,1)] void cs_c(uint3 id : SV_DispatchThreadID) {\n"
    "  C.Store(id.x*4, B.Load(id.x*4) + A.Load(id.x*4) + 5u); }\n"
    "[numthreads(1,1,1)] void cs_s(uint3 id : SV_DispatchThreadID) {\n"
    "  S.Store4(0, uint4(C.Load(0), C.Load(4), C.Load(8), frame));\n"
    "  G.Store4(0, uint4(111u, 222u, 333u, 444u));\n"
    "  G.Store4(16, uint4(3u, frame % 3u + 1u, 0u, 0u));\n"
    "  G.Store4(32, uint4(555u, 666u, 777u, 888u)); }\n";

static const char *kGraphics =
    "cbuffer K : register(b0) { uint4 k; };\n"
    "ByteAddressBuffer E : register(t0);\n"
    "float4 vs_main(uint vid : SV_VertexID) : SV_Position {\n"
    "  if (vid >= 3u) return float4(0.5, 0.5, 0.5, 1.0);\n"
    "  float2 uv = float2((vid << 1) & 2, vid & 2);\n"
    "  return float4(uv * float2(2, -2) + float2(-1, 1), 0.5, 1.0); }\n"
    "uint ps_main(float4 p : SV_Position) : SV_Target {\n"
    "  uint x = (uint)p.x, y = (uint)p.y;\n"
    "  return E.Load(((y * 64u + x) & 1023u) * 4u) + k.x * 3u + k.w; }\n"
    "float ps_one(float4 p : SV_Position) : SV_Target { return 1.0; }\n";

static ID3DBlob *Compile(const char *src, const char *entry, const char *target) {
  ID3DBlob *code = nullptr, *errors = nullptr;
  HRESULT hr = D3DCompile(src, strlen(src), "nwd3d11", nullptr, nullptr, entry, target,
                          D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &code, &errors);
  if (FAILED(hr)) {
    Out("NWD3D11 compile entry=%s hr=0x%08lx %s\n", entry, (unsigned long)hr,
        errors ? (const char *)errors->GetBufferPointer() : "");
    if (errors) errors->Release();
    return nullptr;
  }
  if (errors) errors->Release();
  return code;
}

static ID3D11Buffer *Buffer(ID3D11Device *dev, UINT bytes, D3D11_USAGE usage, UINT bind, UINT cpu, UINT misc,
                            const void *init) {
  D3D11_BUFFER_DESC d = {};
  d.ByteWidth = bytes;
  d.Usage = usage;
  d.BindFlags = bind;
  d.CPUAccessFlags = cpu;
  d.MiscFlags = misc;
  D3D11_SUBRESOURCE_DATA s = {init, 0, 0};
  ID3D11Buffer *b = nullptr;
  HRESULT hr = dev->CreateBuffer(&d, init ? &s : nullptr, &b);
  if (FAILED(hr)) Out("NWD3D11 create-buffer bytes=%u usage=%u bind=0x%x hr=0x%08lx\n", bytes, (unsigned)usage, bind,
                      (unsigned long)hr);
  return b;
}

static ID3D11UnorderedAccessView *RawUav(ID3D11Device *dev, ID3D11Buffer *b, UINT bytes) {
  D3D11_UNORDERED_ACCESS_VIEW_DESC d = {};
  d.Format = DXGI_FORMAT_R32_TYPELESS;
  d.ViewDimension = D3D11_UAV_DIMENSION_BUFFER;
  d.Buffer.NumElements = bytes / 4;
  d.Buffer.Flags = D3D11_BUFFER_UAV_FLAG_RAW;
  ID3D11UnorderedAccessView *v = nullptr;
  if (FAILED(dev->CreateUnorderedAccessView(b, &d, &v))) Out("NWD3D11 create-uav failed\n");
  return v;
}

static ID3D11ShaderResourceView *RawSrv(ID3D11Device *dev, ID3D11Buffer *b, UINT bytes) {
  D3D11_SHADER_RESOURCE_VIEW_DESC d = {};
  d.Format = DXGI_FORMAT_R32_TYPELESS;
  d.ViewDimension = D3D11_SRV_DIMENSION_BUFFEREX;
  d.BufferEx.NumElements = bytes / 4;
  d.BufferEx.Flags = D3D11_BUFFEREX_SRV_FLAG_RAW;
  ID3D11ShaderResourceView *v = nullptr;
  if (FAILED(dev->CreateShaderResourceView(b, &d, &v))) Out("NWD3D11 create-srv failed\n");
  return v;
}

struct Ctx {
  ID3D11Device *dev = nullptr;
  ID3D11DeviceContext *ctx = nullptr;
};

// Copies a resource to a new staging resource of the same shape and returns its bytes (rows packed).
static bool ReadBuffer(Ctx &c, ID3D11Buffer *src, UINT bytes, std::vector<uint8_t> &out) {
  ID3D11Buffer *st = Buffer(c.dev, bytes, D3D11_USAGE_STAGING, 0, D3D11_CPU_ACCESS_READ, 0, nullptr);
  if (!st) return false;
  c.ctx->CopyResource(st, src);
  D3D11_MAPPED_SUBRESOURCE m = {};
  HRESULT hr = c.ctx->Map(st, 0, D3D11_MAP_READ, 0, &m);
  if (FAILED(hr)) {
    Out("NWD3D11 map-read hr=0x%08lx\n", (unsigned long)hr);
    st->Release();
    return false;
  }
  out.assign((const uint8_t *)m.pData, (const uint8_t *)m.pData + bytes);
  c.ctx->Unmap(st, 0);
  st->Release();
  return true;
}

// The same readback, but the staging copy is followed by Map(READ, DO_NOT_WAIT) retried without any Flush until it
// succeeds (an application polling a readback). A staging copy left in an unsubmitted batch never becomes ready:
// the watchdog then ends the run with hung=1. polls_out gets the number of WAS_STILL_DRAWING answers.
static bool ReadBufferNoWait(Ctx &c, ID3D11Buffer *src, UINT bytes, std::vector<uint8_t> &out, LONGLONG *polls_out) {
  ID3D11Buffer *st = Buffer(c.dev, bytes, D3D11_USAGE_STAGING, 0, D3D11_CPU_ACCESS_READ, 0, nullptr);
  if (!st) return false;
  c.ctx->CopyResource(st, src);
  D3D11_MAPPED_SUBRESOURCE m = {};
  HRESULT hr;
  LONGLONG polls = 0;
  while ((hr = c.ctx->Map(st, 0, D3D11_MAP_READ, D3D11_MAP_FLAG_DO_NOT_WAIT, &m)) == DXGI_ERROR_WAS_STILL_DRAWING) {
    ++polls;
    Sleep(0);
  }
  *polls_out = polls;
  if (FAILED(hr)) {
    Out("NWD3D11 map-read-nowait hr=0x%08lx polls=%lld\n", (unsigned long)hr, polls);
    st->Release();
    return false;
  }
  out.assign((const uint8_t *)m.pData, (const uint8_t *)m.pData + bytes);
  c.ctx->Unmap(st, 0);
  st->Release();
  return true;
}

static bool ReadTexture(Ctx &c, ID3D11Texture2D *tex, UINT w, UINT h, std::vector<uint32_t> &out) {
  D3D11_TEXTURE2D_DESC d = {};
  tex->GetDesc(&d);
  d.Usage = D3D11_USAGE_STAGING;
  d.BindFlags = 0;
  d.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
  d.MiscFlags = 0;
  ID3D11Texture2D *st = nullptr;
  if (FAILED(c.dev->CreateTexture2D(&d, nullptr, &st))) return false;
  c.ctx->CopyResource(st, tex);
  D3D11_MAPPED_SUBRESOURCE m = {};
  HRESULT hr = c.ctx->Map(st, 0, D3D11_MAP_READ, 0, &m);
  if (FAILED(hr)) {
    Out("NWD3D11 map-read-texture hr=0x%08lx\n", (unsigned long)hr);
    st->Release();
    return false;
  }
  out.resize(w * h);
  for (UINT y = 0; y < h; ++y) memcpy(&out[y * w], (const uint8_t *)m.pData + y * m.RowPitch, w * 4);
  c.ctx->Unmap(st, 0);
  st->Release();
  return true;
}

static void Check(int frame, const char *test, const void *got, const void *want, size_t bytes, size_t unit) {
  ++g_checks;
  const uint8_t *g = (const uint8_t *)got, *w = (const uint8_t *)want;
  size_t bad = (size_t)-1, count = 0;
  for (size_t i = 0; i < bytes; i += unit)
    if (memcmp(g + i, w + i, unit)) {
      if (bad == (size_t)-1) bad = i;
      ++count;
    }
  if (bad == (size_t)-1) {
    Out("NWD3D11 check frame=%d test=%s ok=1\n", frame, test);
    return;
  }
  ++g_failed;
  uint32_t gv = 0, wv = 0;
  memcpy(&gv, g + bad, unit < 4 ? unit : 4);
  memcpy(&wv, w + bad, unit < 4 ? unit : 4);
  Out("NWD3D11 check frame=%d test=%s ok=0 bad_units=%zu first_bad=%zu got=0x%08x want=0x%08x\n", frame, test, count,
      bad / unit, gv, wv);
}

static unsigned ParseGroups(const char *list) {
  unsigned g = 0;
  if (strstr(list, "copy")) g |= G_COPY;
  if (strstr(list, "discard")) g |= G_DISCARD;
  if (strstr(list, "draw")) g |= G_DRAW | G_COPY;
  if (strstr(list, "indirect")) g |= G_INDIRECT | G_COPY;
  if (strstr(list, "query")) g |= G_QUERY;
  return g;
}

int main(int argc, char **argv) {
  bool warp = false;
  int frames = 300, every = 10, timeout = 240;
  for (int i = 1; i < argc; ++i) {
    if (!strcmp(argv[i], "--warp")) warp = true;
    else if (!strcmp(argv[i], "--frames") && i + 1 < argc) frames = atoi(argv[++i]);
    else if (!strcmp(argv[i], "--check-every") && i + 1 < argc) every = atoi(argv[++i]);
    else if (!strcmp(argv[i], "--timeout") && i + 1 < argc) timeout = atoi(argv[++i]);
    else if (!strcmp(argv[i], "--only") && i + 1 < argc) g_groups = ParseGroups(argv[++i]);
  }
  if (frames < 1) frames = 1;
  if (every < 1) every = 1;
  if (timeout > 0) CreateThread(nullptr, 0, Watchdog, (void *)(uintptr_t)timeout, 0, nullptr);
  Out("NWD3D11 start frames=%d check_every=%d warp=%d groups=0x%x arch=%s\n", frames, every, warp ? 1 : 0, g_groups,
#if defined(_M_ARM64)
      "arm64"
#elif defined(_M_X64)
      "x64"
#else
      "other"
#endif
  );

  Ctx c;
  D3D_FEATURE_LEVEL want = D3D_FEATURE_LEVEL_11_0, got = (D3D_FEATURE_LEVEL)0;
  HRESULT hr = D3D11CreateDevice(nullptr, warp ? D3D_DRIVER_TYPE_WARP : D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, &want, 1,
                                 D3D11_SDK_VERSION, &c.dev, &got, &c.ctx);
  if (FAILED(hr)) {
    Out("NWD3D11 device hr=0x%08lx result=FAIL\n", (unsigned long)hr);
    return 2;
  }
  {
    IDXGIDevice *xd = nullptr;
    IDXGIAdapter *ad = nullptr;
    DXGI_ADAPTER_DESC desc = {};
    if (SUCCEEDED(c.dev->QueryInterface(__uuidof(IDXGIDevice), (void **)&xd)) && SUCCEEDED(xd->GetAdapter(&ad)))
      ad->GetDesc(&desc);
    char name[128] = {};
    WideCharToMultiByte(CP_UTF8, 0, desc.Description, -1, name, sizeof(name) - 1, nullptr, nullptr);
    Out("NWD3D11 device adapter=\"%s\" vendor=0x%04x fl=0x%x\n", name, desc.VendorId, (unsigned)got);
    if (ad) ad->Release();
    if (xd) xd->Release();
  }

  // shaders
  const char *cs_names[4] = {"cs_a", "cs_b", "cs_c", "cs_s"};
  ID3D11ComputeShader *cs[4] = {};
  for (int i = 0; i < 4; ++i) {
    ID3DBlob *b = Compile(kCompute, cs_names[i], "cs_5_0");
    if (!b || FAILED(c.dev->CreateComputeShader(b->GetBufferPointer(), b->GetBufferSize(), nullptr, &cs[i]))) {
      Out("NWD3D11 shader %s result=FAIL\n", cs_names[i]);
      return 2;
    }
    b->Release();
  }
  ID3D11VertexShader *vs = nullptr;
  ID3D11PixelShader *ps = nullptr, *ps1 = nullptr;
  {
    ID3DBlob *b = Compile(kGraphics, "vs_main", "vs_5_0");
    if (!b || FAILED(c.dev->CreateVertexShader(b->GetBufferPointer(), b->GetBufferSize(), nullptr, &vs))) return 2;
    b->Release();
    b = Compile(kGraphics, "ps_main", "ps_5_0");
    if (!b || FAILED(c.dev->CreatePixelShader(b->GetBufferPointer(), b->GetBufferSize(), nullptr, &ps))) return 2;
    b->Release();
    b = Compile(kGraphics, "ps_one", "ps_5_0");
    if (!b || FAILED(c.dev->CreatePixelShader(b->GetBufferPointer(), b->GetBufferSize(), nullptr, &ps1))) return 2;
    b->Release();
  }

  // buffers
  const UINT rawBind = D3D11_BIND_UNORDERED_ACCESS | D3D11_BIND_SHADER_RESOURCE;
  const UINT raw = D3D11_RESOURCE_MISC_BUFFER_ALLOW_RAW_VIEWS;
  std::vector<uint8_t> dInit(BYTES, 0xa5);
  ID3D11Buffer *params = Buffer(c.dev, 16, D3D11_USAGE_DEFAULT, D3D11_BIND_CONSTANT_BUFFER, 0, 0, nullptr);
  ID3D11Buffer *bA = Buffer(c.dev, BYTES, D3D11_USAGE_DEFAULT, rawBind, 0, raw, nullptr);
  ID3D11Buffer *bB = Buffer(c.dev, BYTES, D3D11_USAGE_DEFAULT, rawBind, 0, raw, nullptr);
  ID3D11Buffer *bC = Buffer(c.dev, BYTES, D3D11_USAGE_DEFAULT, rawBind, 0, raw, nullptr);
  ID3D11Buffer *bS = Buffer(c.dev, 16, D3D11_USAGE_DEFAULT, rawBind, 0, raw, nullptr);
  ID3D11Buffer *bG = Buffer(c.dev, 48, D3D11_USAGE_DEFAULT, rawBind, 0, raw, nullptr);
  ID3D11Buffer *bD = Buffer(c.dev, BYTES, D3D11_USAGE_DEFAULT, D3D11_BIND_SHADER_RESOURCE, 0, raw, dInit.data());
  ID3D11Buffer *bE = Buffer(c.dev, BYTES, D3D11_USAGE_DEFAULT, D3D11_BIND_SHADER_RESOURCE, 0, raw, nullptr);
  ID3D11Buffer *bK = Buffer(c.dev, 16, D3D11_USAGE_DEFAULT, D3D11_BIND_CONSTANT_BUFFER, 0, 0, nullptr);
  const uint32_t argsInit[12] = {9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9};
  ID3D11Buffer *bArgs = Buffer(c.dev, 48, D3D11_USAGE_DEFAULT, D3D11_BIND_SHADER_RESOURCE, 0,
                               D3D11_RESOURCE_MISC_DRAWINDIRECT_ARGS | raw, argsInit);
  const uint32_t indices[6] = {0, 1, 2, 3, 4, 5};
  ID3D11Buffer *bIdxAll = Buffer(c.dev, 24, D3D11_USAGE_IMMUTABLE, D3D11_BIND_INDEX_BUFFER, 0, 0, indices);
  ID3D11Buffer *bIdx = Buffer(c.dev, 12, D3D11_USAGE_DEFAULT, D3D11_BIND_INDEX_BUFFER, 0, 0, indices);
  ID3D11Buffer *bDyn = Buffer(c.dev, SMALL, D3D11_USAGE_DYNAMIC, D3D11_BIND_VERTEX_BUFFER, D3D11_CPU_ACCESS_WRITE, 0,
                              nullptr);
  ID3D11Buffer *bU = Buffer(c.dev, SMALL, D3D11_USAGE_DEFAULT, D3D11_BIND_SHADER_RESOURCE, 0, raw, nullptr);
  ID3D11Buffer *bP[4] = {};
  for (int i = 0; i < 4; ++i) bP[i] = Buffer(c.dev, SMALL, D3D11_USAGE_DEFAULT, D3D11_BIND_SHADER_RESOURCE, 0, raw,
                                             nullptr);
  if (!params || !bA || !bB || !bC || !bS || !bG || !bD || !bE || !bK || !bArgs || !bIdxAll || !bIdx || !bDyn || !bU ||
      !bP[0] || !bP[1] || !bP[2] || !bP[3]) {
    Out("NWD3D11 buffers result=FAIL\n");
    return 2;
  }
  ID3D11UnorderedAccessView *uav[5] = {RawUav(c.dev, bA, BYTES), RawUav(c.dev, bB, BYTES), RawUav(c.dev, bC, BYTES),
                                       RawUav(c.dev, bS, 16), RawUav(c.dev, bG, 48)};
  ID3D11ShaderResourceView *srvE = RawSrv(c.dev, bE, BYTES);

  // render targets
  ID3D11Texture2D *rt = nullptr, *rt2 = nullptr;
  ID3D11RenderTargetView *rtv = nullptr, *rtv2 = nullptr;
  {
    D3D11_TEXTURE2D_DESC d = {};
    d.Width = d.Height = RT;
    d.MipLevels = d.ArraySize = 1;
    d.Format = DXGI_FORMAT_R32_UINT;
    d.SampleDesc.Count = 1;
    d.Usage = D3D11_USAGE_DEFAULT;
    d.BindFlags = D3D11_BIND_RENDER_TARGET;
    if (FAILED(c.dev->CreateTexture2D(&d, nullptr, &rt)) || FAILED(c.dev->CreateRenderTargetView(rt, nullptr, &rtv)))
      return 2;
    d.Width = d.Height = 8;
    d.Format = DXGI_FORMAT_R32_FLOAT;
    if (FAILED(c.dev->CreateTexture2D(&d, nullptr, &rt2)) || FAILED(c.dev->CreateRenderTargetView(rt2, nullptr, &rtv2)))
      return 2;
  }
  ID3D11BlendState *add = nullptr;
  {
    D3D11_BLEND_DESC b = {};
    b.RenderTarget[0].BlendEnable = TRUE;
    b.RenderTarget[0].SrcBlend = b.RenderTarget[0].DestBlend = D3D11_BLEND_ONE;
    b.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
    b.RenderTarget[0].SrcBlendAlpha = b.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ONE;
    b.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    b.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    if (FAILED(c.dev->CreateBlendState(&b, &add))) return 2;
  }
  ID3D11RasterizerState *noCull = nullptr;
  {
    D3D11_RASTERIZER_DESC r = {};
    r.FillMode = D3D11_FILL_SOLID;
    r.CullMode = D3D11_CULL_NONE;
    r.DepthClipEnable = TRUE;
    if (FAILED(c.dev->CreateRasterizerState(&r, &noCull))) return 2;
  }
  ID3D11Query *occl = nullptr, *ev[3] = {};
  {
    D3D11_QUERY_DESC q = {D3D11_QUERY_OCCLUSION, 0};
    if (FAILED(c.dev->CreateQuery(&q, &occl))) return 2;
    q.Query = D3D11_QUERY_EVENT;
    for (int i = 0; i < 3; ++i)
      if (FAILED(c.dev->CreateQuery(&q, &ev[i]))) return 2;
  }

  // CPU model
  std::vector<uint8_t> dModel = dInit;
  std::vector<double> times;
  times.reserve(frames);
  LARGE_INTEGER freq, t0, t1;
  QueryPerformanceFrequency(&freq);
  LONGLONG eventPolls = 0, eventNotReady = 0, latencyPolls = 0, noWaitPolls = 0;
  UINT64 lastOcclusion = 0;
  ID3D11UnorderedAccessView *noUav[5] = {};
  ID3D11ShaderResourceView *noSrv[1] = {};
  LARGE_INTEGER runStart;
  QueryPerformanceCounter(&runStart);

  for (int f = 0; f < frames; ++f) {
    const bool check = (f % every) == every - 1 || f == frames - 1;
    QueryPerformanceCounter(&t0);
    g_stage = f * 16 + 1;
    // frame latency: wait for the event of frame f-3
    if (f >= 3) {
      BOOL done = FALSE;
      while (c.ctx->GetData(ev[f % 3], &done, sizeof(done), 0) != S_OK) {
        ++latencyPolls;
        Sleep(0);
      }
    }
    const uint32_t seed = (uint32_t)f * 13u + 1u;
    const uint32_t p[4] = {seed, (uint32_t)f, 0, 0};
    c.ctx->UpdateSubresource(params, 0, nullptr, p, 0, 0);

    // chain: four dispatches, each reading the previous one's output
    g_stage = f * 16 + 2;
    c.ctx->CSSetConstantBuffers(0, 1, &params);
    c.ctx->CSSetUnorderedAccessViews(0, 5, uav, nullptr);
    c.ctx->CSSetShader(cs[0], nullptr, 0);
    c.ctx->Dispatch(N / 64, 1, 1);
    c.ctx->CSSetShader(cs[1], nullptr, 0);
    c.ctx->Dispatch(N / 64, 1, 1);
    c.ctx->CSSetShader(cs[2], nullptr, 0);
    c.ctx->Dispatch(N / 64, 1, 1);
    c.ctx->CSSetShader(cs[3], nullptr, 0);
    c.ctx->Dispatch(1, 1, 1);
    c.ctx->CSSetUnorderedAccessViews(0, 5, noUav, nullptr);

    std::vector<uint32_t> A(N), B(N), C(N);
    for (UINT i = 0; i < N; ++i) {
      A[i] = seed * 7u + i * 3u;
      B[i] = A[i] * 2u + 1u;
      C[i] = B[i] + A[i] + 5u;
    }
    const uint8_t *cb = (const uint8_t *)C.data();

    // copy group
    g_stage = f * 16 + 3;
    if (g_groups & G_COPY) {
      D3D11_BOX box = {20, 0, 0, 2020, 1, 1};
      c.ctx->CopySubresourceRegion(bD, 0, 12, 0, 0, bC, 0, &box);
      memcpy(&dModel[12], cb + 20, 2000);
      box.left = 1001; box.right = 1008;
      c.ctx->CopySubresourceRegion(bD, 0, 3001, 0, 0, bC, 0, &box);
      memcpy(&dModel[3001], cb + 1001, 7);
      box.left = 4; box.right = 16;
      c.ctx->CopySubresourceRegion(bD, 0, 4000, 0, 0, bC, 0, &box);
      memcpy(&dModel[4000], cb + 4, 12);
      c.ctx->CopyResource(bE, bC);
      c.ctx->CopyResource(bK, bS);
      box.left = 16; box.right = 32;
      c.ctx->CopySubresourceRegion(bArgs, 0, 16, 0, 0, bG, 0, &box);
    }

    // discard / no-overwrite / update group
    g_stage = f * 16 + 4;
    uint8_t p1[SMALL], p2[SMALL], p3[SMALL], p4[SMALL];
    for (UINT j = 0; j < SMALL; ++j) {
      p1[j] = (uint8_t)(j < 128 ? f * 31 + j : f * 17 + j * 3);
      p2[j] = (uint8_t)(f * 5 + j * 7 + 1);
      p3[j] = (uint8_t)(f * 11 + j);
      p4[j] = (uint8_t)(j >= 64 && j < 128 ? f * 13 + j * 5 + 3 : p3[j]);
    }
    if (g_groups & G_DISCARD) {
      D3D11_MAPPED_SUBRESOURCE m = {};
      if (SUCCEEDED(c.ctx->Map(bDyn, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) {
        memcpy(m.pData, p1, 128);
        c.ctx->Unmap(bDyn, 0);
      }
      if (SUCCEEDED(c.ctx->Map(bDyn, 0, D3D11_MAP_WRITE_NO_OVERWRITE, 0, &m))) {
        memcpy((uint8_t *)m.pData + 128, p1 + 128, SMALL - 128);
        c.ctx->Unmap(bDyn, 0);
      }
      c.ctx->CopyResource(bP[0], bDyn);
      if (SUCCEEDED(c.ctx->Map(bDyn, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) {
        memcpy(m.pData, p2, SMALL);
        c.ctx->Unmap(bDyn, 0);
      }
      c.ctx->CopyResource(bP[1], bDyn);
      c.ctx->UpdateSubresource(bU, 0, nullptr, p3, 0, 0);
      c.ctx->CopyResource(bP[2], bU);
      D3D11_BOX ub = {64, 0, 0, 128, 1, 1};
      c.ctx->UpdateSubresource(bU, 0, &ub, p4 + 64, 0, 0);
      c.ctx->CopyResource(bP[3], bU);
    }

    // draw group
    g_stage = f * 16 + 5;
    const float clear7[4] = {7, 7, 7, 7};
    if (g_groups & G_DRAW) {
      c.ctx->ClearRenderTargetView(rtv, clear7);
      c.ctx->OMSetRenderTargets(1, &rtv, nullptr);
      c.ctx->OMSetBlendState(nullptr, nullptr, 0xffffffff);
      c.ctx->RSSetState(noCull);
      c.ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
      c.ctx->IASetInputLayout(nullptr);
      c.ctx->VSSetShader(vs, nullptr, 0);
      c.ctx->PSSetShader(ps, nullptr, 0);
      c.ctx->PSSetConstantBuffers(0, 1, &bK);
      c.ctx->PSSetShaderResources(0, 1, &srvE);
      D3D11_VIEWPORT vp = {0, 0, RT / 2.0f, (float)RT, 0, 1};
      c.ctx->RSSetViewports(1, &vp);
      if (g_groups & G_QUERY) c.ctx->Begin(occl);
      c.ctx->Draw(3, 0);
      if (g_groups & G_QUERY) c.ctx->End(occl);
      // E was read by the draw above: copy B into it, then draw the right half with a just-copied index buffer
      c.ctx->PSSetShaderResources(0, 1, noSrv);
      c.ctx->CopySubresourceRegion(bE, 0, 0, 0, 0, bB, 0, nullptr);
      D3D11_BOX ib = {(f & 1) ? 12u : 0u, 0, 0, (f & 1) ? 24u : 12u, 1, 1};
      c.ctx->CopySubresourceRegion(bIdx, 0, 0, 0, 0, bIdxAll, 0, &ib);
      c.ctx->IASetIndexBuffer(bIdx, DXGI_FORMAT_R32_UINT, 0);
      c.ctx->PSSetShaderResources(0, 1, &srvE);
      vp.TopLeftX = RT / 2.0f;
      c.ctx->RSSetViewports(1, &vp);
      c.ctx->DrawIndexed(3, 0, 0);
      c.ctx->PSSetShaderResources(0, 1, noSrv);
    }

    // indirect group
    g_stage = f * 16 + 6;
    if (g_groups & G_INDIRECT) {
      const float zero[4] = {0, 0, 0, 0};
      c.ctx->ClearRenderTargetView(rtv2, zero);
      c.ctx->OMSetRenderTargets(1, &rtv2, nullptr);
      c.ctx->OMSetBlendState(add, nullptr, 0xffffffff);
      c.ctx->RSSetState(noCull);
      c.ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
      c.ctx->IASetInputLayout(nullptr);
      c.ctx->VSSetShader(vs, nullptr, 0);
      c.ctx->PSSetShader(ps1, nullptr, 0);
      D3D11_VIEWPORT vp = {0, 0, 8, 8, 0, 1};
      c.ctx->RSSetViewports(1, &vp);
      c.ctx->DrawInstancedIndirect(bArgs, 16);
      c.ctx->OMSetBlendState(nullptr, nullptr, 0xffffffff);
    }
    c.ctx->OMSetRenderTargets(0, nullptr, nullptr);

    // queries: an event per frame, polled once without a flush
    g_stage = f * 16 + 7;
    c.ctx->End(ev[f % 3]);
    if (g_groups & G_QUERY) {
      BOOL done = FALSE;
      ++eventPolls;
      if (c.ctx->GetData(ev[f % 3], &done, sizeof(done), D3D11_ASYNC_GETDATA_DONOTFLUSH) != S_OK) ++eventNotReady;
    }
    c.ctx->Flush();
    QueryPerformanceCounter(&t1);
    if (!check) times.push_back((double)(t1.QuadPart - t0.QuadPart) * 1000.0 / (double)freq.QuadPart);

    if (!check) continue;
    // read back and compare
    g_stage = f * 16 + 8;
    std::vector<uint8_t> bytes;
    if (ReadBuffer(c, bC, BYTES, bytes)) Check(f, "chain-C", bytes.data(), C.data(), BYTES, 4);
    else { ++g_failed; ++g_checks; }
    {
      LONGLONG polls = 0;
      g_stage = f * 16 + 9;
      if (ReadBufferNoWait(c, bC, BYTES, bytes, &polls)) {
        Check(f, "chain-C-nowait", bytes.data(), C.data(), BYTES, 4);
        noWaitPolls += polls;
      } else { ++g_failed; ++g_checks; }
      g_stage = f * 16 + 8;
    }
    if (g_groups & G_COPY) {
      if (ReadBuffer(c, bD, BYTES, bytes)) Check(f, "copy-D-unaligned", bytes.data(), dModel.data(), BYTES, 1);
      else { ++g_failed; ++g_checks; }
      const uint32_t k[4] = {C[0], C[1], C[2], (uint32_t)f};
      if (ReadBuffer(c, bK, 16, bytes)) Check(f, "copy-K-constant", bytes.data(), k, 16, 4);
      else { ++g_failed; ++g_checks; }
      const uint32_t args[12] = {9, 9, 9, 9, 3, (uint32_t)(f % 3 + 1), 0, 0, 9, 9, 9, 9};
      if (ReadBuffer(c, bArgs, 48, bytes)) Check(f, "copy-args", bytes.data(), args, 48, 4);
      else { ++g_failed; ++g_checks; }
      const uint32_t *wantE = (g_groups & G_DRAW) ? B.data() : C.data();
      if (ReadBuffer(c, bE, BYTES, bytes)) Check(f, "copy-E", bytes.data(), wantE, BYTES, 4);
      else { ++g_failed; ++g_checks; }
    }
    if (g_groups & G_DISCARD) {
      const uint8_t *wantP[4] = {p1, p2, p3, p4};
      const char *names[4] = {"discard-P1-first", "discard-P2-second", "update-P3-whole", "update-P4-partial"};
      for (int i = 0; i < 4; ++i) {
        if (ReadBuffer(c, bP[i], SMALL, bytes)) Check(f, names[i], bytes.data(), wantP[i], SMALL, 1);
        else { ++g_failed; ++g_checks; }
      }
    }
    if (g_groups & G_DRAW) {
      std::vector<uint32_t> px, model(RT * RT);
      for (UINT y = 0; y < RT; ++y)
        for (UINT x = 0; x < RT; ++x) {
          const UINT idx = (y * 64u + x) & 1023u;
          const uint32_t bias = C[0] * 3u + (uint32_t)f;
          model[y * RT + x] = x < RT / 2 ? C[idx] + bias : (f & 1) ? 7u : B[idx] + bias;
        }
      if (ReadTexture(c, rt, RT, RT, px)) Check(f, "draw-rt", px.data(), model.data(), RT * RT * 4, 4);
      else { ++g_failed; ++g_checks; }
    }
    if (g_groups & G_INDIRECT) {
      std::vector<uint32_t> px;
      std::vector<float> model(64, (float)(f % 3 + 1));
      if (ReadTexture(c, rt2, 8, 8, px)) Check(f, "indirect-instances", px.data(), model.data(), 64 * 4, 4);
      else { ++g_failed; ++g_checks; }
    }
    if ((g_groups & G_QUERY) && (g_groups & G_DRAW)) {
      UINT64 samples = 0;
      HRESULT q;
      LONGLONG spins = 0;
      while ((q = c.ctx->GetData(occl, &samples, sizeof(samples), 0)) == S_FALSE) {
        ++spins;
        Sleep(0);
      }
      lastOcclusion = samples;
      const UINT64 wantSamples = (UINT64)(RT / 2) * RT;
      ++g_checks;
      if (q != S_OK || samples != wantSamples) {
        ++g_failed;
        Out("NWD3D11 check frame=%d test=occlusion ok=0 hr=0x%08lx got=%llu want=%llu\n", f, (unsigned long)q,
            (unsigned long long)samples, (unsigned long long)wantSamples);
      } else {
        Out("NWD3D11 check frame=%d test=occlusion ok=1 samples=%llu spins=%lld\n", f, (unsigned long long)samples,
            spins);
      }
    }
  }
  LARGE_INTEGER runEnd;
  QueryPerformanceCounter(&runEnd);

  std::vector<double> sorted = times;
  std::sort(sorted.begin(), sorted.end());
  double sum = 0;
  for (double t : times) sum += t;
  const size_t n = sorted.size();
  Out("NWD3D11 frames total=%d timed=%zu mean_ms=%.3f p50_ms=%.3f p95_ms=%.3f max_ms=%.3f run_s=%.3f\n", frames, n,
      n ? sum / n : 0.0, n ? sorted[n / 2] : 0.0, n ? sorted[(n * 95) / 100 < n ? (n * 95) / 100 : n - 1] : 0.0,
      n ? sorted[n - 1] : 0.0, (double)(runEnd.QuadPart - runStart.QuadPart) / (double)freq.QuadPart);
  Out("NWD3D11 queries event_polls=%lld event_not_ready=%lld latency_polls=%lld last_occlusion=%llu\n", eventPolls,
      eventNotReady, latencyPolls, (unsigned long long)lastOcclusion);
  Out("NWD3D11 readback nowait_polls=%lld\n", noWaitPolls);
  Out("NWD3D11 summary checks=%d failed=%d result=%s\n", g_checks, g_failed, g_failed || !g_checks ? "FAIL" : "PASS");
  return g_failed || !g_checks ? 1 : 0;
}
