// NWOAS P54: Godot 4.7's D3D12 start-up resources, made the way Godot's driver (drivers/d3d12/
// rendering_device_driver_d3d12.cpp texture_create) and its D3D12MA allocator make them: every texture in its
// typeless family format with typed views, placed in a DEFAULT heap of its category (ALLOW_ONLY_NON_RT_DS_TEXTURES or
// ALLOW_ONLY_RT_DS_TEXTURES), initial state COPY_DEST, the small-placement alignment (4 KiB) tried first as D3D12MA
// does. The 2786 hardware run lost the device on the first placed Texture3D (4x4x4 R8G8B8A8_TYPELESS) with no refusal
// line; see PATCHES.md P54.
//
// Steps (each prints "NWGI step=<name> ... removed=0x... result=PASS|FAIL", GetDeviceRemovedReason after it):
//   caps         feature level, shader model, OPTIONS (typed UAV loads, binding/tiled/heap tiers), OPTIONS1 wave ops,
//                OPTIONS12 enhanced barriers / relaxed casting, root signature 1.1 (printed; PASS = FL >= 11_0 and
//                TypedUAVLoadAdditionalFormats, which Godot requires)
//   heaps        DEFAULT heaps: textures 16 MiB, RT/DS 32 MiB, buffers 4 MiB, MSAA RT/DS 8 MiB (4 MiB aligned)
//   placed-*     Godot's default textures (2D white/black..., D16 depth, cube, cube array, 3D 4x4x4, 2D arrays) and
//                what its renderer makes next (mipmapped 2D, BC1/BC3/BC7, R11G11B10 and RGBA16F render targets, D32 and
//                D24S8 depth, 1D, a UAV 3D texture), each placed after GetResourceAllocationInfo
//   committed-3d a committed Texture3D (control), reserved-2d a reserved Texture2D (when tiled resources are reported)
//   views        a 65536-entry shader-visible CBV/SRV/UAV heap (Godot's default) and a 1024 sampler heap; typed SRVs
//                (UNORM and SRGB of the typeless 2D, cube, cube array, 3D, 2D array, R16_UNORM of the D16, BC), RTVs,
//                DSVs, a 3D UAV
//   copy-3d      upload 4x4x4 texels into the placed 3D texture (CopyTextureRegion from GetCopyableFootprints), copy it
//                back to a readback buffer, compare every texel; copy-2d the same for the placed 2D and cube face 3
//   draw         root signature 1.1 (descriptor table SRV t0 + static point sampler + 4 root constants), a full-screen
//                triangle sampling the 3D texture at slice z into a placed RGBA8 render target, read back and compared
//   compute      cs_5_1 writes RWTexture3D<float> (R32_FLOAT view of an R32_TYPELESS placed 8x8x8) = x + 10 y + 100 z,
//                read back and compared
//   big-rt       a committed 16384x16384 RGBA8 render target: S_OK or E_OUTOFMEMORY are PASS, the device must stay
//   list1        ID3D12Device4::CreateCommandList1 (a closed list; absent interface = PASS, printed)
//   g-*          P54 turn 2: draws with Godot's state, each read back (godot_stages.inc lists them)
//   placed-msaa4-rgba8, msaa4-clear  last: a 4x RGBA8 render target in a 4 MiB-aligned RT/DS heap, cleared (skipped
//                when 4x is not reported; the VM's Parallels driver removes the device here, so it runs after the rest)
// The last line is "NWGI summary passed=N failed=M removed=0x... result=PASS|FAIL".
//   oom-rt       only with --oom-rt (hardware, its own run, after everything else): committed 16384x16384 RGBA8 render
//                targets (1 GiB each, at most 12) held until the first refusal, which must be E_OUTOFMEMORY with the device
//                kept; all released, then a small texture is made and cleared. It fills the GPU pool for a moment.
// The draw step's PSO is made as Godot makes it, through a pipeline state stream (ID3D12Device2::CreatePipelineState,
// rendering_device_driver_d3d12.cpp 5347-5355); "pso=stream" (or "pso=desc" when ID3D12Device2 is absent).
// Build: build.ps1 (ARM64 and x64 with the VM's MSVC). Run: nwd3d12_godotinit.exe [--warp] [--skip-big] [--oom-rt]
//   [--timeout 120]
#include <windows.h>
#include <d3d12.h>
#include <dxgi1_4.h>
#include <d3dcompiler.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#include <vector>

// the pipeline state stream's alignas(void *) subobjects pad (as d3dx12.h, which disables the same warning)
#pragma warning(disable : 4324)
#pragma comment(lib, "d3d12.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "d3dcompiler.lib")
#pragma comment(lib, "user32.lib")

static int g_passed, g_failed;
static volatile LONG g_stage;
static ID3D12Device *g_dev;
static int g_tiled;
// P54 turn 5: NWGI_DIAG_SWAP=<APPLE_AGX_D3D12_DIAG value> (or --diag-swap <value>) runs only x-sm6-diag-swap with
// the UMD's shader-swap switch set for this process (godot_stages_dxil.inc); g_diagSwapExpected is 0 on WARP
static UINT g_diagSwap, g_diagSwapExpected;

static void Out(const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  vprintf(fmt, ap);
  va_end(ap);
  fflush(stdout);
}

static DWORD WINAPI Watchdog(void *arg) {
  Sleep((DWORD)(uintptr_t)arg * 1000u);
  Out("NWGI hung=1 stage=%ld result=FAIL\n", g_stage);
  ExitProcess(3);
}

static HRESULT Removed() { return g_dev ? g_dev->GetDeviceRemovedReason() : E_POINTER; }

static bool Step(const char *name, bool ok, HRESULT hr, const char *fmt = "", ...) {
  char detail[512] = {};
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(detail, sizeof(detail), fmt, ap);
  va_end(ap);
  const HRESULT removed = Removed();
  if (FAILED(removed)) ok = false;
  Out("NWGI step=%s hr=0x%08lx %s removed=0x%08lx result=%s\n", name, (unsigned long)hr, detail,
      (unsigned long)removed, ok ? "PASS" : "FAIL");
  (ok ? g_passed : g_failed)++;
  InterlockedIncrement(&g_stage);
  return ok;
}

template <class T> static void Release(T *&p) {
  if (p) p->Release();
  p = nullptr;
}

struct Heap {
  ID3D12Heap *heap = nullptr;
  UINT64 size = 0, used = 0;
};

static HRESULT MakeHeap(Heap &h, UINT64 bytes, D3D12_HEAP_FLAGS flags, UINT64 alignment) {
  D3D12_HEAP_DESC d = {};
  d.SizeInBytes = bytes;
  d.Properties.Type = D3D12_HEAP_TYPE_DEFAULT;
  d.Alignment = alignment;
  d.Flags = flags;
  h.size = bytes;
  return g_dev->CreateHeap(&d, IID_PPV_ARGS(&h.heap));
}

static D3D12_RESOURCE_DESC TexDesc(D3D12_RESOURCE_DIMENSION dim, DXGI_FORMAT f, UINT64 w, UINT h, UINT16 d, UINT16 mips,
                                   D3D12_RESOURCE_FLAGS flags = D3D12_RESOURCE_FLAG_NONE, UINT samples = 1) {
  D3D12_RESOURCE_DESC r = {};
  r.Dimension = dim;
  r.Width = w;
  r.Height = h;
  r.DepthOrArraySize = d;
  r.MipLevels = mips;
  r.Format = f;
  r.SampleDesc.Count = samples;
  r.SampleDesc.Quality = samples > 1 ? DXGI_STANDARD_MULTISAMPLE_QUALITY_PATTERN : 0;
  r.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
  r.Flags = flags;
  return r;
}

// D3D12MA: a non-RT/DS, non-MSAA texture first asks for the 4 KiB small placement alignment and keeps it only if
// the device agrees; otherwise the default alignment.
static D3D12_RESOURCE_ALLOCATION_INFO AllocInfo(D3D12_RESOURCE_DESC &desc) {
  if (!(desc.Flags & (D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET | D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL)) &&
      desc.SampleDesc.Count == 1 && desc.Dimension != D3D12_RESOURCE_DIMENSION_BUFFER) {
    desc.Alignment = D3D12_SMALL_RESOURCE_PLACEMENT_ALIGNMENT;
    D3D12_RESOURCE_ALLOCATION_INFO tight = g_dev->GetResourceAllocationInfo(0, 1, &desc);
    if (tight.Alignment == D3D12_SMALL_RESOURCE_PLACEMENT_ALIGNMENT) return tight;
  }
  desc.Alignment = 0;
  return g_dev->GetResourceAllocationInfo(0, 1, &desc);
}

static const HRESULT NWGI_E_SIZE = (HRESULT)0xA0540001L; // the probe's own code: allocation info size not sane
static HRESULT Place(Heap &h, D3D12_RESOURCE_DESC desc, D3D12_RESOURCE_STATES state, const D3D12_CLEAR_VALUE *clear,
                     ID3D12Resource **out, UINT64 *size, UINT64 *align) {
  D3D12_RESOURCE_ALLOCATION_INFO info = AllocInfo(desc);
  *size = info.SizeInBytes;
  *align = info.Alignment;
  // P54 turn 2: a sane size for these resources is 1 byte .. 1 GiB (2788 hardware placed-1d: 0xffffffffffff0000, the
  // runtime's form of a refused allocation info); NWGI_E_SIZE names it apart from a failed placement
  if (!info.SizeInBytes || info.SizeInBytes > (1ull << 30) || !info.Alignment) return NWGI_E_SIZE;
  const UINT64 offset = (h.used + info.Alignment - 1) & ~(info.Alignment - 1);
  if (offset + info.SizeInBytes > h.size) return E_OUTOFMEMORY;
  HRESULT hr = g_dev->CreatePlacedResource(h.heap, offset, &desc, state, clear, IID_PPV_ARGS(out));
  if (SUCCEEDED(hr)) h.used = offset + info.SizeInBytes;
  return hr;
}

static ID3D12Resource *Buffer(D3D12_HEAP_TYPE type, UINT64 bytes, D3D12_RESOURCE_STATES state, HRESULT *phr) {
  D3D12_HEAP_PROPERTIES hp = {};
  hp.Type = type;
  D3D12_RESOURCE_DESC d = {};
  d.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
  d.Width = bytes;
  d.Height = 1;
  d.DepthOrArraySize = 1;
  d.MipLevels = 1;
  d.SampleDesc.Count = 1;
  d.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
  ID3D12Resource *r = nullptr;
  *phr = g_dev->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &d, state, nullptr, IID_PPV_ARGS(&r));
  return r;
}

struct Gpu {
  ID3D12CommandQueue *queue = nullptr;
  ID3D12CommandAllocator *alloc = nullptr;
  ID3D12GraphicsCommandList *list = nullptr;
  ID3D12Fence *fence = nullptr;
  UINT64 value = 0;
  HANDLE event = nullptr;
};

static HRESULT Submit(Gpu &g) {
  HRESULT hr = g.list->Close();
  if (FAILED(hr)) return hr;
  ID3D12CommandList *lists[] = {g.list};
  g.queue->ExecuteCommandLists(1, lists);
  hr = g.queue->Signal(g.fence, ++g.value);
  if (FAILED(hr)) return hr;
  if (g.fence->GetCompletedValue() < g.value) {
    hr = g.fence->SetEventOnCompletion(g.value, g.event);
    if (FAILED(hr)) return hr;
    if (WaitForSingleObject(g.event, 10000) != WAIT_OBJECT_0) return HRESULT_FROM_WIN32(WAIT_TIMEOUT);
  }
  hr = g.alloc->Reset();
  if (SUCCEEDED(hr)) hr = g.list->Reset(g.alloc, nullptr);
  return hr;
}

static void Barrier(ID3D12GraphicsCommandList *l, ID3D12Resource *r, D3D12_RESOURCE_STATES a, D3D12_RESOURCE_STATES b) {
  D3D12_RESOURCE_BARRIER br = {};
  br.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
  br.Transition.pResource = r;
  br.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
  br.Transition.StateBefore = a;
  br.Transition.StateAfter = b;
  l->ResourceBarrier(1, &br);
}

// Copies subresource `sub` of `tex` into `rb` (a readback buffer at offset 0) through its footprint; the caller submits.
static void CopyOut(ID3D12GraphicsCommandList *l, ID3D12Resource *tex, UINT sub, ID3D12Resource *rb,
                    D3D12_PLACED_SUBRESOURCE_FOOTPRINT *fp) {
  D3D12_RESOURCE_DESC d = tex->GetDesc();
  UINT rows = 0;
  UINT64 rowBytes = 0, total = 0;
  g_dev->GetCopyableFootprints(&d, sub, 1, 0, fp, &rows, &rowBytes, &total);
  D3D12_TEXTURE_COPY_LOCATION dst = {}, src = {};
  dst.pResource = rb;
  dst.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
  dst.PlacedFootprint = *fp;
  src.pResource = tex;
  src.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
  src.SubresourceIndex = sub;
  l->CopyTextureRegion(&dst, 0, 0, 0, &src, nullptr);
}

static ID3DBlob *Compile(const char *src, const char *entry, const char *target, HRESULT *phr) {
  ID3DBlob *code = nullptr, *err = nullptr;
  *phr = D3DCompile(src, strlen(src), "nwgi", nullptr, nullptr, entry, target, D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &code,
                    &err);
  if (err) {
    Out("NWGI compile %s: %.300s\n", entry, (const char *)err->GetBufferPointer());
    err->Release();
  }
  return code;
}

static const char kDrawHlsl[] =
    "Texture3D<float4> vol : register(t0);\n"
    "SamplerState pt : register(s0);\n"
    "cbuffer C : register(b0) { float slice; float pad0; float pad1; float pad2; };\n"
    "float4 vs(uint id : SV_VertexID) : SV_Position {\n"
    "  float2 p = float2((id << 1) & 2, id & 2);\n"
    "  return float4(p * float2(2, -2) + float2(-1, 1), 0, 1);\n"
    "}\n"
    "float4 ps(float4 pos : SV_Position) : SV_Target {\n"
    "  float2 uv = pos.xy / 64.0;\n"
    "  return vol.SampleLevel(pt, float3(uv, (slice + 0.5) / 4.0), 0);\n"
    "}\n";

static const char kComputeHlsl[] =
    "RWTexture3D<float> o : register(u0);\n"
    "[numthreads(4, 4, 4)] void cs(uint3 t : SV_DispatchThreadID) { o[t] = t.x + 10.0 * t.y + 100.0 * t.z; }\n";

#include "godot_stages.inc"

static UINT Texel3D(UINT x, UINT y, UINT z) { return 0xff000000u | (z * 60u + 10u) << 16 | (y * 60u + 10u) << 8 | (x * 60u + 10u); }

int main(int argc, char **argv) {
  bool warp = false, skipBig = false, oomRt = false;
  UINT timeout = 120;
  for (int i = 1; i < argc; ++i) {
    if (!strcmp(argv[i], "--warp")) warp = true;
    else if (!strcmp(argv[i], "--skip-big")) skipBig = true;
    else if (!strcmp(argv[i], "--oom-rt")) oomRt = true;
    else if (!strcmp(argv[i], "--timeout") && i + 1 < argc) timeout = (UINT)atoi(argv[++i]);
    else if (!strcmp(argv[i], "--diag-swap") && i + 1 < argc) g_diagSwap = (UINT)strtoul(argv[++i], nullptr, 0);
  }
  {
    char v[32] = {};
    const DWORD n = GetEnvironmentVariableA("NWGI_DIAG_SWAP", v, sizeof(v));
    if (!g_diagSwap && n && n < sizeof(v)) g_diagSwap = (UINT)strtoul(v, nullptr, 0);
  }
  if (g_diagSwap) {
    // the UMD reads these once, at its first PSO compile (D3d12DiagMask / D3d12DiagTag): set before the device
    char v[32];
    sprintf_s(v, "0x%x", g_diagSwap);
    SetEnvironmentVariableA("APPLE_AGX_D3D12_DIAG", v);
    SetEnvironmentVariableA("APPLE_AGX_D3D12_DIAG_TAG", nullptr);
    Out("NWGI diag_swap APPLE_AGX_D3D12_DIAG=%s (only x-sm6-diag-swap runs)\n", v);
  }
  CreateThread(nullptr, 0, Watchdog, (void *)(uintptr_t)timeout, 0, nullptr);
  Out("NWGI start warp=%d skip_big=%d oom_rt=%d arch=%s\n", warp ? 1 : 0, skipBig ? 1 : 0, oomRt ? 1 : 0,
#if defined(_M_ARM64)
      "arm64"
#elif defined(_M_X64)
      "x64"
#else
      "other"
#endif
  );

  IDXGIFactory4 *factory = nullptr;
  HRESULT hr = CreateDXGIFactory2(0, IID_PPV_ARGS(&factory));
  IDXGIAdapter1 *adapter = nullptr;
  if (SUCCEEDED(hr)) hr = warp ? factory->EnumWarpAdapter(IID_PPV_ARGS(&adapter)) : factory->EnumAdapters1(0, &adapter);
  DXGI_ADAPTER_DESC1 ad = {};
  if (adapter) adapter->GetDesc1(&ad);
  if (SUCCEEDED(hr)) hr = D3D12CreateDevice(adapter, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&g_dev));
  char name[128] = {};
  WideCharToMultiByte(CP_UTF8, 0, ad.Description, -1, name, sizeof(name) - 1, nullptr, nullptr);
  Out("NWGI adapter \"%s\" vendor=0x%04x device=0x%04x create=0x%08lx\n", name, ad.VendorId, ad.DeviceId,
      (unsigned long)hr);
  if (FAILED(hr) || !g_dev) {
    Out("NWGI summary passed=0 failed=1 removed=0x%08lx result=FAIL\n", (unsigned long)hr);
    return 1;
  }

  // caps
  {
    static const D3D_FEATURE_LEVEL levels[] = {D3D_FEATURE_LEVEL_12_2, D3D_FEATURE_LEVEL_12_1, D3D_FEATURE_LEVEL_12_0,
                                               D3D_FEATURE_LEVEL_11_1, D3D_FEATURE_LEVEL_11_0};
    D3D12_FEATURE_DATA_FEATURE_LEVELS fl = {};
    fl.NumFeatureLevels = ARRAYSIZE(levels);
    fl.pFeatureLevelsRequested = levels;
    HRESULT h1 = g_dev->CheckFeatureSupport(D3D12_FEATURE_FEATURE_LEVELS, &fl, sizeof(fl));
    UINT sm = 0;
    static const D3D_SHADER_MODEL sms[] = {D3D_SHADER_MODEL_6_6, D3D_SHADER_MODEL_6_5, D3D_SHADER_MODEL_6_4,
                                           D3D_SHADER_MODEL_6_3, D3D_SHADER_MODEL_6_2, D3D_SHADER_MODEL_6_1,
                                           D3D_SHADER_MODEL_6_0, D3D_SHADER_MODEL_5_1};
    for (D3D_SHADER_MODEL m : sms) {
      D3D12_FEATURE_DATA_SHADER_MODEL d = {m};
      if (SUCCEEDED(g_dev->CheckFeatureSupport(D3D12_FEATURE_SHADER_MODEL, &d, sizeof(d)))) {
        sm = d.HighestShaderModel;
        break;
      }
    }
    D3D12_FEATURE_DATA_D3D12_OPTIONS o = {};
    HRESULT h2 = g_dev->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS, &o, sizeof(o));
    D3D12_FEATURE_DATA_D3D12_OPTIONS1 o1 = {};
    HRESULT h3 = g_dev->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS1, &o1, sizeof(o1));
    D3D12_FEATURE_DATA_D3D12_OPTIONS12 o12 = {};
    HRESULT h4 = g_dev->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS12, &o12, sizeof(o12));
    D3D12_FEATURE_DATA_D3D12_OPTIONS4 o4 = {}; // P54 turn 3: Godot reads Native16BitShaderOpsSupported (6196-6199)
    HRESULT h6 = g_dev->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS4, &o4, sizeof(o4));
    D3D12_FEATURE_DATA_ROOT_SIGNATURE rs = {D3D_ROOT_SIGNATURE_VERSION_1_1};
    HRESULT h5 = g_dev->CheckFeatureSupport(D3D12_FEATURE_ROOT_SIGNATURE, &rs, sizeof(rs));
    Step("caps", SUCCEEDED(h1) && SUCCEEDED(h2) && fl.MaxSupportedFeatureLevel >= D3D_FEATURE_LEVEL_11_0 &&
                     o.TypedUAVLoadAdditionalFormats,
         h1,
         "fl=0x%x sm=0x%x typed_uav_loads=%d binding_tier=%d tiled_tier=%d heap_tier=%d opt1=0x%08lx wave_ops=%d "
         "lanes=%u opt12=0x%08lx enhanced_barriers=%d relaxed_casting=%d rs=0x%x rs_hr=0x%08lx native16=%d",
         fl.MaxSupportedFeatureLevel, sm, o.TypedUAVLoadAdditionalFormats, o.ResourceBindingTier, o.TiledResourcesTier,
         o.ResourceHeapTier, (unsigned long)h3, o1.WaveOps, o1.WaveLaneCountMin, (unsigned long)h4,
         SUCCEEDED(h4) ? o12.EnhancedBarriersSupported : -1, SUCCEEDED(h4) ? o12.RelaxedFormatCastingSupported : -1,
         rs.HighestVersion, (unsigned long)h5, SUCCEEDED(h6) ? o4.Native16BitShaderOpsSupported : -1);
    g_tiled = o.TiledResourcesTier;
  }

  Gpu g;
  {
    D3D12_COMMAND_QUEUE_DESC qd = {};
    qd.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
    hr = g_dev->CreateCommandQueue(&qd, IID_PPV_ARGS(&g.queue));
    if (SUCCEEDED(hr)) hr = g_dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&g.alloc));
    if (SUCCEEDED(hr))
      hr = g_dev->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, g.alloc, nullptr, IID_PPV_ARGS(&g.list));
    if (SUCCEEDED(hr)) hr = g_dev->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&g.fence));
    g.event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (!Step("queue", SUCCEEDED(hr) && g.event, hr)) {
      Out("NWGI summary passed=%d failed=%d removed=0x%08lx result=FAIL\n", g_passed, g_failed,
          (unsigned long)Removed());
      return 1;
    }
  }
  if (g_diagSwap) { // P54 turn 5: the swap stage alone (GodotStages -> DxilStages)
    g_diagSwapExpected = ad.VendorId == 0x1414 ? 0u : g_diagSwap; // WARP is not our UMD: nothing is swapped
    GodotStages(g, false);
    const HRESULT removed = Removed();
    Out("NWGI summary passed=%d failed=%d removed=0x%08lx result=%s\n", g_passed, g_failed, (unsigned long)removed,
        !g_failed && SUCCEEDED(removed) ? "PASS" : "FAIL");
    return g_failed ? 1 : 0;
  }

  // heaps (Godot/D3D12MA on resource heap tier 1: one category per heap)
  Heap tex, rtds, uav, msaa;
  {
    HRESULT h1 = MakeHeap(tex, 16ull << 20, D3D12_HEAP_FLAG_ALLOW_ONLY_NON_RT_DS_TEXTURES, 0);
    HRESULT h2 = MakeHeap(rtds, 32ull << 20, D3D12_HEAP_FLAG_ALLOW_ONLY_RT_DS_TEXTURES, 0);
    HRESULT h3 = MakeHeap(uav, 4ull << 20,
                          D3D12_HEAP_FLAG_ALLOW_ONLY_NON_RT_DS_TEXTURES | D3D12_HEAP_FLAG_ALLOW_SHADER_ATOMICS, 0);
    HRESULT h4 = MakeHeap(msaa, 8ull << 20, D3D12_HEAP_FLAG_ALLOW_ONLY_RT_DS_TEXTURES,
                          D3D12_DEFAULT_MSAA_RESOURCE_PLACEMENT_ALIGNMENT);
    Step("heaps", SUCCEEDED(h1) && SUCCEEDED(h2) && SUCCEEDED(h3), h1,
         "textures=0x%08lx rtds=0x%08lx uav_atomics=0x%08lx msaa=0x%08lx", (unsigned long)h1, (unsigned long)h2,
         (unsigned long)h3, (unsigned long)h4);
  }

  // placed textures
  const D3D12_RESOURCE_DIMENSION T1 = D3D12_RESOURCE_DIMENSION_TEXTURE1D, T2 = D3D12_RESOURCE_DIMENSION_TEXTURE2D,
                                 T3 = D3D12_RESOURCE_DIMENSION_TEXTURE3D;
  const D3D12_RESOURCE_FLAGS RTF = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET, DSF = D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL,
                             UAF = D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
  bool msaaOk = false;
  {
    D3D12_FEATURE_DATA_MULTISAMPLE_QUALITY_LEVELS q = {DXGI_FORMAT_R8G8B8A8_UNORM, 4};
    msaaOk = SUCCEEDED(g_dev->CheckFeatureSupport(D3D12_FEATURE_MULTISAMPLE_QUALITY_LEVELS, &q, sizeof(q))) &&
             q.NumQualityLevels > 0 && msaa.heap;
  }
  struct Item {
    const char *name;
    Heap *heap;
    D3D12_RESOURCE_DESC desc;
    DXGI_FORMAT clear; // UNKNOWN = no clear value
    bool depth, optional;
    ID3D12Resource *res;
  };
  enum { I2D, IDEPTH16, I2DUINT, ICUBEARRAY, ICUBE, I3D, I2DARRAY, I2DARRAYDEPTH, IMIPS, IBC1, IBC3, IBC7, IR11, IRGBA16F,
         ID32, ID24S8, I1D, I3DUAV, IRT, IMSAA, ICOUNT };
  Item items[ICOUNT] = {
      {"2d-rgba8", &tex, TexDesc(T2, DXGI_FORMAT_R8G8B8A8_TYPELESS, 4, 4, 1, 1), DXGI_FORMAT_UNKNOWN, false, false},
      {"2d-depth-d16", &rtds, TexDesc(T2, DXGI_FORMAT_R16_TYPELESS, 4, 4, 1, 1, DSF), DXGI_FORMAT_D16_UNORM, true, false},
      {"2d-rgba8-uint", &tex, TexDesc(T2, DXGI_FORMAT_R8G8B8A8_TYPELESS, 4, 4, 1, 1), DXGI_FORMAT_UNKNOWN, false, false},
      {"cube-array", &tex, TexDesc(T2, DXGI_FORMAT_R8G8B8A8_TYPELESS, 4, 4, 6, 1), DXGI_FORMAT_UNKNOWN, false, false},
      {"cube", &tex, TexDesc(T2, DXGI_FORMAT_R8G8B8A8_TYPELESS, 4, 4, 6, 1), DXGI_FORMAT_UNKNOWN, false, false},
      {"3d", &tex, TexDesc(T3, DXGI_FORMAT_R8G8B8A8_TYPELESS, 4, 4, 4, 1), DXGI_FORMAT_UNKNOWN, false, false},
      {"2d-array", &tex, TexDesc(T2, DXGI_FORMAT_R8G8B8A8_TYPELESS, 4, 4, 1, 1), DXGI_FORMAT_UNKNOWN, false, false},
      {"2d-array-depth", &rtds, TexDesc(T2, DXGI_FORMAT_R16_TYPELESS, 4, 4, 1, 1, DSF), DXGI_FORMAT_D16_UNORM, true, false},
      {"2d-mips", &tex, TexDesc(T2, DXGI_FORMAT_R8G8B8A8_TYPELESS, 64, 64, 1, 7), DXGI_FORMAT_UNKNOWN, false, false},
      {"bc1", &tex, TexDesc(T2, DXGI_FORMAT_BC1_TYPELESS, 16, 16, 1, 3), DXGI_FORMAT_UNKNOWN, false, false},
      {"bc3", &tex, TexDesc(T2, DXGI_FORMAT_BC3_TYPELESS, 16, 16, 1, 3), DXGI_FORMAT_UNKNOWN, false, false},
      {"bc7", &tex, TexDesc(T2, DXGI_FORMAT_BC7_TYPELESS, 16, 16, 1, 3), DXGI_FORMAT_UNKNOWN, false, false},
      {"rt-r11g11b10", &rtds, TexDesc(T2, DXGI_FORMAT_R11G11B10_FLOAT, 256, 256, 1, 1, RTF), DXGI_FORMAT_R11G11B10_FLOAT,
       false, false},
      {"rt-rgba16f", &rtds, TexDesc(T2, DXGI_FORMAT_R16G16B16A16_TYPELESS, 256, 256, 1, 1, RTF),
       DXGI_FORMAT_R16G16B16A16_FLOAT, false, false},
      {"depth-d32", &rtds, TexDesc(T2, DXGI_FORMAT_R32_TYPELESS, 256, 256, 1, 1, DSF), DXGI_FORMAT_D32_FLOAT, true, false},
      {"depth-d24s8", &rtds, TexDesc(T2, DXGI_FORMAT_R24G8_TYPELESS, 256, 256, 1, 1, DSF), DXGI_FORMAT_D24_UNORM_S8_UINT,
       true, false},
      {"1d", &tex, TexDesc(T1, DXGI_FORMAT_R8G8B8A8_TYPELESS, 64, 1, 1, 1), DXGI_FORMAT_UNKNOWN, false, false},
      {"3d-uav", &uav, TexDesc(T3, DXGI_FORMAT_R32_TYPELESS, 8, 8, 8, 1, UAF), DXGI_FORMAT_UNKNOWN, false, false},
      {"rt-rgba8", &rtds, TexDesc(T2, DXGI_FORMAT_R8G8B8A8_TYPELESS, 64, 64, 1, 1, RTF), DXGI_FORMAT_R8G8B8A8_UNORM, false,
       false},
      {"msaa4-rgba8", &msaa, TexDesc(T2, DXGI_FORMAT_R8G8B8A8_TYPELESS, 256, 256, 1, 1, RTF, 4),
       DXGI_FORMAT_R8G8B8A8_UNORM, false, true},
  };
  // MSAA is placed last (end of main): the VM's Parallels D3D12 driver removed the device on that placement, and a
  // removal there must not hide the steps Godot needs at start-up
  auto placeItem = [&](Item &it) {
    char stepName[64];
    snprintf(stepName, sizeof(stepName), "placed-%s", it.name);
    if (it.optional && !msaaOk) {
      Step(stepName, true, S_OK, "skipped=1 (4x RGBA8 not reported)");
      return;
    }
    if (!it.heap->heap) {
      Step(stepName, false, E_POINTER, "no_heap=1");
      return;
    }
    D3D12_CLEAR_VALUE cv = {};
    cv.Format = it.clear;
    if (it.depth) cv.DepthStencil.Depth = 1.0f;
    UINT64 size = 0, align = 0;
    HRESULT h = Place(*it.heap, it.desc, D3D12_RESOURCE_STATE_COPY_DEST, it.clear ? &cv : nullptr, &it.res, &size, &align);
    Step(stepName, SUCCEEDED(h) && it.res, h, "dim=%d fmt=%d %llux%ux%u mips=%u flags=0x%x size_sane=%d size=%llu align=%llu",
         (int)it.desc.Dimension, (int)it.desc.Format, (unsigned long long)it.desc.Width, it.desc.Height,
         it.desc.DepthOrArraySize, it.desc.MipLevels, (unsigned)it.desc.Flags,
         h == NWGI_E_SIZE ? 0 : 1, (unsigned long long)size,
         (unsigned long long)align);
  };
  for (int i = 0; i < ICOUNT; ++i)
    if (i != IMSAA) placeItem(items[i]);

  // committed 3D (control) and reserved 2D
  ID3D12Resource *committed3d = nullptr, *reserved2d = nullptr;
  {
    D3D12_HEAP_PROPERTIES hp = {};
    hp.Type = D3D12_HEAP_TYPE_DEFAULT;
    D3D12_RESOURCE_DESC d = TexDesc(T3, DXGI_FORMAT_R8G8B8A8_TYPELESS, 4, 4, 4, 1);
    HRESULT h = g_dev->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &d, D3D12_RESOURCE_STATE_COPY_DEST, nullptr,
                                               IID_PPV_ARGS(&committed3d));
    Step("committed-3d", SUCCEEDED(h), h);
    if (g_tiled) {
      D3D12_RESOURCE_DESC r = TexDesc(T2, DXGI_FORMAT_R8G8B8A8_UNORM, 256, 256, 1, 1);
      r.Layout = D3D12_TEXTURE_LAYOUT_64KB_UNDEFINED_SWIZZLE;
      h = g_dev->CreateReservedResource(&r, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&reserved2d));
      Step("reserved-2d", SUCCEEDED(h), h);
    } else {
      Step("reserved-2d", true, S_OK, "skipped=1 (no tiled resources)");
    }
  }

  // descriptor heaps and views
  ID3D12DescriptorHeap *srvHeap = nullptr, *samplerHeap = nullptr, *rtvHeap = nullptr, *dsvHeap = nullptr;
  UINT srvInc = 0, rtvInc = 0, dsvInc = 0;
  {
    D3D12_DESCRIPTOR_HEAP_DESC d = {};
    d.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
    d.NumDescriptors = 65536;
    d.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
    HRESULT h1 = g_dev->CreateDescriptorHeap(&d, IID_PPV_ARGS(&srvHeap));
    d.Type = D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER;
    d.NumDescriptors = 1024;
    HRESULT h2 = g_dev->CreateDescriptorHeap(&d, IID_PPV_ARGS(&samplerHeap));
    d.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
    d.NumDescriptors = 16;
    d.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
    HRESULT h3 = g_dev->CreateDescriptorHeap(&d, IID_PPV_ARGS(&rtvHeap));
    d.Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
    HRESULT h4 = g_dev->CreateDescriptorHeap(&d, IID_PPV_ARGS(&dsvHeap));
    bool ok = SUCCEEDED(h1) && SUCCEEDED(h2) && SUCCEEDED(h3) && SUCCEEDED(h4);
    if (ok) {
      srvInc = g_dev->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
      rtvInc = g_dev->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
      dsvInc = g_dev->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_DSV);
      D3D12_CPU_DESCRIPTOR_HANDLE base = srvHeap->GetCPUDescriptorHandleForHeapStart();
      auto at = [&](UINT i) { D3D12_CPU_DESCRIPTOR_HANDLE h = base; h.ptr += (SIZE_T)i * srvInc; return h; };
      auto srv = [&](UINT slot, ID3D12Resource *r, DXGI_FORMAT f, D3D12_SRV_DIMENSION dim, UINT mips) {
        if (!r) return;
        D3D12_SHADER_RESOURCE_VIEW_DESC v = {};
        v.Format = f;
        v.ViewDimension = dim;
        v.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
        switch (dim) {
        case D3D12_SRV_DIMENSION_TEXTURE1D: v.Texture1D.MipLevels = mips; break;
        case D3D12_SRV_DIMENSION_TEXTURE2D: v.Texture2D.MipLevels = mips; break;
        case D3D12_SRV_DIMENSION_TEXTURE2DARRAY: v.Texture2DArray.MipLevels = mips; v.Texture2DArray.ArraySize = 1; break;
        case D3D12_SRV_DIMENSION_TEXTURECUBE: v.TextureCube.MipLevels = mips; break;
        case D3D12_SRV_DIMENSION_TEXTURECUBEARRAY: v.TextureCubeArray.MipLevels = mips; v.TextureCubeArray.NumCubes = 1; break;
        case D3D12_SRV_DIMENSION_TEXTURE3D: v.Texture3D.MipLevels = mips; break;
        default: break;
        }
        g_dev->CreateShaderResourceView(r, &v, at(slot));
      };
      srv(0, items[I2D].res, DXGI_FORMAT_R8G8B8A8_UNORM, D3D12_SRV_DIMENSION_TEXTURE2D, 1);
      srv(1, items[I2D].res, DXGI_FORMAT_R8G8B8A8_UNORM_SRGB, D3D12_SRV_DIMENSION_TEXTURE2D, 1);
      srv(2, items[ICUBE].res, DXGI_FORMAT_R8G8B8A8_UNORM, D3D12_SRV_DIMENSION_TEXTURECUBE, 1);
      srv(3, items[ICUBEARRAY].res, DXGI_FORMAT_R8G8B8A8_UNORM, D3D12_SRV_DIMENSION_TEXTURECUBEARRAY, 1);
      srv(4, items[I3D].res, DXGI_FORMAT_R8G8B8A8_UNORM, D3D12_SRV_DIMENSION_TEXTURE3D, 1);
      srv(5, items[I2DARRAY].res, DXGI_FORMAT_R8G8B8A8_UNORM, D3D12_SRV_DIMENSION_TEXTURE2DARRAY, 1);
      srv(6, items[IDEPTH16].res, DXGI_FORMAT_R16_UNORM, D3D12_SRV_DIMENSION_TEXTURE2D, 1);
      srv(7, items[IBC1].res, DXGI_FORMAT_BC1_UNORM, D3D12_SRV_DIMENSION_TEXTURE2D, 3);
      srv(8, items[I1D].res, DXGI_FORMAT_R8G8B8A8_UNORM, D3D12_SRV_DIMENSION_TEXTURE1D, 1);
      srv(9, items[IRGBA16F].res, DXGI_FORMAT_R16G16B16A16_FLOAT, D3D12_SRV_DIMENSION_TEXTURE2D, 1);
      srv(10, items[ID32].res, DXGI_FORMAT_R32_FLOAT, D3D12_SRV_DIMENSION_TEXTURE2D, 1);
      srv(11, items[ID24S8].res, DXGI_FORMAT_R24_UNORM_X8_TYPELESS, D3D12_SRV_DIMENSION_TEXTURE2D, 1);
      srv(12, items[IMIPS].res, DXGI_FORMAT_R8G8B8A8_UNORM_SRGB, D3D12_SRV_DIMENSION_TEXTURE2D, 7);
      srv(13, items[IBC7].res, DXGI_FORMAT_BC7_UNORM_SRGB, D3D12_SRV_DIMENSION_TEXTURE2D, 3);
      if (items[I3DUAV].res) {
        D3D12_UNORDERED_ACCESS_VIEW_DESC u = {};
        u.Format = DXGI_FORMAT_R32_FLOAT;
        u.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE3D;
        u.Texture3D.WSize = UINT_MAX;
        g_dev->CreateUnorderedAccessView(items[I3DUAV].res, nullptr, &u, at(20));
      }
      D3D12_CPU_DESCRIPTOR_HANDLE rtv = rtvHeap->GetCPUDescriptorHandleForHeapStart();
      auto rtvAt = [&](UINT i) { D3D12_CPU_DESCRIPTOR_HANDLE h = rtv; h.ptr += (SIZE_T)i * rtvInc; return h; };
      auto makeRtv = [&](UINT slot, ID3D12Resource *r, DXGI_FORMAT f) {
        D3D12_RENDER_TARGET_VIEW_DESC v = {};
        v.Format = f;
        v.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;
        g_dev->CreateRenderTargetView(r, &v, rtvAt(slot));
      };
      makeRtv(0, nullptr, DXGI_FORMAT_R8_UINT); // Godot's null RTV
      if (items[IRT].res) makeRtv(1, items[IRT].res, DXGI_FORMAT_R8G8B8A8_UNORM);
      if (items[IR11].res) makeRtv(2, items[IR11].res, DXGI_FORMAT_R11G11B10_FLOAT);
      if (items[IRGBA16F].res) makeRtv(3, items[IRGBA16F].res, DXGI_FORMAT_R16G16B16A16_FLOAT);
      D3D12_CPU_DESCRIPTOR_HANDLE dsv = dsvHeap->GetCPUDescriptorHandleForHeapStart();
      auto makeDsv = [&](UINT slot, ID3D12Resource *r, DXGI_FORMAT f) {
        if (!r) return;
        D3D12_DEPTH_STENCIL_VIEW_DESC v = {};
        v.Format = f;
        v.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2D;
        D3D12_CPU_DESCRIPTOR_HANDLE h = dsv;
        h.ptr += (SIZE_T)slot * dsvInc;
        g_dev->CreateDepthStencilView(r, &v, h);
      };
      makeDsv(0, items[IDEPTH16].res, DXGI_FORMAT_D16_UNORM);
      makeDsv(1, items[ID32].res, DXGI_FORMAT_D32_FLOAT);
      makeDsv(2, items[ID24S8].res, DXGI_FORMAT_D24_UNORM_S8_UINT);
    }
    Step("views", ok, ok ? S_OK : (FAILED(h1) ? h1 : FAILED(h2) ? h2 : FAILED(h3) ? h3 : h4),
         "srv_heap=0x%08lx sampler_heap=0x%08lx rtv=0x%08lx dsv=0x%08lx srv_bytes=%u", (unsigned long)h1,
         (unsigned long)h2, (unsigned long)h3, (unsigned long)h4, srvInc);
  }

  HRESULT bh = S_OK;
  ID3D12Resource *upload = Buffer(D3D12_HEAP_TYPE_UPLOAD, 1 << 20, D3D12_RESOURCE_STATE_GENERIC_READ, &bh);
  ID3D12Resource *readback = Buffer(D3D12_HEAP_TYPE_READBACK, 1 << 20, D3D12_RESOURCE_STATE_COPY_DEST, &bh);

  // copy-3d: upload, copy back, compare
  bool volumeReady = false;
  if (items[I3D].res && upload && readback) {
    D3D12_RESOURCE_DESC d = items[I3D].res->GetDesc();
    D3D12_PLACED_SUBRESOURCE_FOOTPRINT fp = {};
    UINT rows = 0;
    UINT64 rowBytes = 0, total = 0;
    g_dev->GetCopyableFootprints(&d, 0, 1, 0, &fp, &rows, &rowBytes, &total);
    unsigned char *p = nullptr;
    D3D12_RANGE none = {0, 0};
    hr = upload->Map(0, &none, (void **)&p);
    if (SUCCEEDED(hr)) {
      for (UINT z = 0; z < 4; ++z)
        for (UINT y = 0; y < 4; ++y)
          for (UINT x = 0; x < 4; ++x)
            ((UINT *)(p + z * (size_t)fp.Footprint.RowPitch * rows + y * (size_t)fp.Footprint.RowPitch))[x] = Texel3D(x, y, z);
      upload->Unmap(0, nullptr);
      D3D12_TEXTURE_COPY_LOCATION dst = {}, src = {};
      dst.pResource = items[I3D].res;
      dst.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
      src.pResource = upload;
      src.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
      src.PlacedFootprint = fp;
      g.list->CopyTextureRegion(&dst, 0, 0, 0, &src, nullptr);
      Barrier(g.list, items[I3D].res, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_COPY_SOURCE);
      D3D12_PLACED_SUBRESOURCE_FOOTPRINT out = {};
      CopyOut(g.list, items[I3D].res, 0, readback, &out);
      Barrier(g.list, items[I3D].res, D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
      hr = Submit(g);
    }
    UINT bad = 0, first = UINT_MAX, got = 0;
    if (SUCCEEDED(hr)) {
      D3D12_RANGE all = {0, (SIZE_T)total};
      hr = readback->Map(0, &all, (void **)&p);
      if (SUCCEEDED(hr)) {
        for (UINT z = 0; z < 4; ++z)
          for (UINT y = 0; y < 4; ++y)
            for (UINT x = 0; x < 4; ++x) {
              UINT v = ((UINT *)(p + z * (size_t)fp.Footprint.RowPitch * rows + y * (size_t)fp.Footprint.RowPitch))[x];
              if (v != Texel3D(x, y, z)) {
                if (!bad) first = x + 4 * y + 16 * z, got = v;
                ++bad;
              }
            }
        readback->Unmap(0, &none);
      }
    }
    volumeReady = SUCCEEDED(hr) && !bad;
    Step("copy-3d", volumeReady, hr, "row_pitch=%u rows=%u bad=%u first=%u got=0x%08x", fp.Footprint.RowPitch, rows, bad,
         first, got);
  } else {
    Step("copy-3d", false, E_POINTER, "no_texture_or_buffer=1");
  }

  // copy-2d: the placed 2D and cube face 3
  {
    ID3D12Resource *targets[2] = {items[I2D].res, items[ICUBE].res};
    const UINT subs[2] = {0, 3};
    UINT bad = 0;
    HRESULT h = targets[0] && targets[1] && upload && readback ? S_OK : E_POINTER;
    for (int t = 0; t < 2 && SUCCEEDED(h); ++t) {
      D3D12_RESOURCE_DESC d = targets[t]->GetDesc();
      D3D12_PLACED_SUBRESOURCE_FOOTPRINT fp = {};
      UINT rows = 0;
      UINT64 rowBytes = 0, total = 0;
      g_dev->GetCopyableFootprints(&d, subs[t], 1, 0, &fp, &rows, &rowBytes, &total);
      unsigned char *p = nullptr;
      D3D12_RANGE none = {0, 0};
      h = upload->Map(0, &none, (void **)&p);
      if (FAILED(h)) break;
      for (UINT y = 0; y < 4; ++y)
        for (UINT x = 0; x < 4; ++x) ((UINT *)(p + y * (size_t)fp.Footprint.RowPitch))[x] = 0x80000000u + t * 0x100u + y * 4 + x;
      upload->Unmap(0, nullptr);
      D3D12_TEXTURE_COPY_LOCATION dst = {}, src = {};
      dst.pResource = targets[t];
      dst.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
      dst.SubresourceIndex = subs[t];
      src.pResource = upload;
      src.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
      src.PlacedFootprint = fp;
      g.list->CopyTextureRegion(&dst, 0, 0, 0, &src, nullptr);
      Barrier(g.list, targets[t], D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_COPY_SOURCE);
      D3D12_PLACED_SUBRESOURCE_FOOTPRINT out = {};
      CopyOut(g.list, targets[t], subs[t], readback, &out);
      Barrier(g.list, targets[t], D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
      h = Submit(g);
      if (FAILED(h)) break;
      D3D12_RANGE all = {0, (SIZE_T)total};
      h = readback->Map(0, &all, (void **)&p);
      if (FAILED(h)) break;
      for (UINT y = 0; y < 4; ++y)
        for (UINT x = 0; x < 4; ++x)
          if (((UINT *)(p + y * (size_t)fp.Footprint.RowPitch))[x] != 0x80000000u + t * 0x100u + y * 4 + x) ++bad;
      readback->Unmap(0, &none);
    }
    Step("copy-2d", SUCCEEDED(h) && !bad, h, "bad=%u", bad);
  }

  // draw: sample the 3D texture into the placed RGBA8 render target, one slice per pass
  {
    HRESULT h = volumeReady && items[IRT].res && srvHeap && samplerHeap ? S_OK : E_POINTER;
    ID3DBlob *vs = nullptr, *ps = nullptr, *sig = nullptr, *err = nullptr;
    ID3D12RootSignature *root = nullptr;
    ID3D12PipelineState *pso = nullptr;
    bool psoStream = false;
    if (SUCCEEDED(h)) vs = Compile(kDrawHlsl, "vs", "vs_5_1", &h);
    if (SUCCEEDED(h)) ps = Compile(kDrawHlsl, "ps", "ps_5_1", &h);
    if (SUCCEEDED(h)) {
      D3D12_DESCRIPTOR_RANGE1 range = {};
      range.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
      range.NumDescriptors = 1;
      range.Flags = D3D12_DESCRIPTOR_RANGE_FLAG_DATA_STATIC_WHILE_SET_AT_EXECUTE;
      D3D12_ROOT_PARAMETER1 params[2] = {};
      params[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
      params[0].DescriptorTable.NumDescriptorRanges = 1;
      params[0].DescriptorTable.pDescriptorRanges = &range;
      params[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
      params[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
      params[1].Constants.Num32BitValues = 4;
      params[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
      D3D12_STATIC_SAMPLER_DESC ss = {};
      ss.Filter = D3D12_FILTER_MIN_MAG_MIP_POINT;
      ss.AddressU = ss.AddressV = ss.AddressW = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
      ss.MaxLOD = D3D12_FLOAT32_MAX;
      ss.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
      D3D12_VERSIONED_ROOT_SIGNATURE_DESC rd = {};
      rd.Version = D3D_ROOT_SIGNATURE_VERSION_1_1;
      rd.Desc_1_1.NumParameters = 2;
      rd.Desc_1_1.pParameters = params;
      rd.Desc_1_1.NumStaticSamplers = 1;
      rd.Desc_1_1.pStaticSamplers = &ss;
      h = D3D12SerializeVersionedRootSignature(&rd, &sig, &err);
      if (err) {
        Out("NWGI root signature: %.300s\n", (const char *)err->GetBufferPointer());
        Release(err);
      }
    }
    if (SUCCEEDED(h)) h = g_dev->CreateRootSignature(0, sig->GetBufferPointer(), sig->GetBufferSize(), IID_PPV_ARGS(&root));
    if (SUCCEEDED(h)) {
      D3D12_GRAPHICS_PIPELINE_STATE_DESC pd = {};
      pd.pRootSignature = root;
      pd.VS = {vs->GetBufferPointer(), vs->GetBufferSize()};
      pd.PS = {ps->GetBufferPointer(), ps->GetBufferSize()};
      pd.BlendState.RenderTarget[0].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
      pd.SampleMask = UINT_MAX;
      pd.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID;
      pd.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
      pd.RasterizerState.DepthClipEnable = TRUE;
      pd.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
      pd.NumRenderTargets = 1;
      pd.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM;
      pd.SampleDesc.Count = 1;
      ID3D12Device2 *d2 = nullptr;
      if (SUCCEEDED(g_dev->QueryInterface(IID_PPV_ARGS(&d2)))) {
        // Godot: a pipeline state stream (one alignas(void *) subobject per state)
        struct alignas(void *) SubRoot { D3D12_PIPELINE_STATE_SUBOBJECT_TYPE t; ID3D12RootSignature *v; };
        struct alignas(void *) SubCode { D3D12_PIPELINE_STATE_SUBOBJECT_TYPE t; D3D12_SHADER_BYTECODE v; };
        struct alignas(void *) SubBlend { D3D12_PIPELINE_STATE_SUBOBJECT_TYPE t; D3D12_BLEND_DESC v; };
        struct alignas(void *) SubUint { D3D12_PIPELINE_STATE_SUBOBJECT_TYPE t; UINT v; };
        struct alignas(void *) SubRaster { D3D12_PIPELINE_STATE_SUBOBJECT_TYPE t; D3D12_RASTERIZER_DESC v; };
        struct alignas(void *) SubDepth { D3D12_PIPELINE_STATE_SUBOBJECT_TYPE t; D3D12_DEPTH_STENCIL_DESC v; };
        struct alignas(void *) SubTopo { D3D12_PIPELINE_STATE_SUBOBJECT_TYPE t; D3D12_PRIMITIVE_TOPOLOGY_TYPE v; };
        struct alignas(void *) SubRtv { D3D12_PIPELINE_STATE_SUBOBJECT_TYPE t; D3D12_RT_FORMAT_ARRAY v; };
        struct alignas(void *) SubSample { D3D12_PIPELINE_STATE_SUBOBJECT_TYPE t; DXGI_SAMPLE_DESC v; };
        struct Stream {
          SubRoot root; SubCode vs, ps; SubBlend blend; SubUint mask; SubRaster raster; SubDepth depth; SubTopo topo;
          SubRtv rtv; SubSample sample;
        } st = {};
        st.root = {D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_ROOT_SIGNATURE, root};
        st.vs = {D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_VS, pd.VS};
        st.ps = {D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_PS, pd.PS};
        st.blend = {D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_BLEND, pd.BlendState};
        st.mask = {D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_SAMPLE_MASK, pd.SampleMask};
        st.raster = {D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_RASTERIZER, pd.RasterizerState};
        st.depth = {D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_DEPTH_STENCIL, pd.DepthStencilState};
        st.topo = {D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_PRIMITIVE_TOPOLOGY, pd.PrimitiveTopologyType};
        st.rtv.t = D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_RENDER_TARGET_FORMATS;
        st.rtv.v.NumRenderTargets = 1;
        st.rtv.v.RTFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM;
        st.sample = {D3D12_PIPELINE_STATE_SUBOBJECT_TYPE_SAMPLE_DESC, pd.SampleDesc};
        D3D12_PIPELINE_STATE_STREAM_DESC sd = {sizeof(st), &st};
        h = d2->CreatePipelineState(&sd, IID_PPV_ARGS(&pso));
        psoStream = true;
        Release(d2);
      } else {
        h = g_dev->CreateGraphicsPipelineState(&pd, IID_PPV_ARGS(&pso));
      }
    }
    UINT bad = 0, firstGot = 0, firstWant = 0;
    D3D12_RESOURCE_STATES rtState = D3D12_RESOURCE_STATE_COPY_DEST;
    for (UINT z = 0; z < 4 && SUCCEEDED(h); ++z) {
      ID3D12GraphicsCommandList *l = g.list;
      Barrier(l, items[IRT].res, rtState, D3D12_RESOURCE_STATE_RENDER_TARGET);
      D3D12_CPU_DESCRIPTOR_HANDLE rtv = rtvHeap->GetCPUDescriptorHandleForHeapStart();
      rtv.ptr += rtvInc;
      const float black[4] = {0, 0, 0, 0};
      l->ClearRenderTargetView(rtv, black, 0, nullptr);
      l->OMSetRenderTargets(1, &rtv, FALSE, nullptr);
      D3D12_VIEWPORT vp = {0, 0, 64, 64, 0, 1};
      D3D12_RECT sc = {0, 0, 64, 64};
      l->RSSetViewports(1, &vp);
      l->RSSetScissorRects(1, &sc);
      ID3D12DescriptorHeap *heaps[] = {srvHeap, samplerHeap};
      l->SetDescriptorHeaps(2, heaps);
      l->SetGraphicsRootSignature(root);
      l->SetPipelineState(pso);
      D3D12_GPU_DESCRIPTOR_HANDLE t0 = srvHeap->GetGPUDescriptorHandleForHeapStart();
      t0.ptr += (UINT64)4 * srvInc;
      l->SetGraphicsRootDescriptorTable(0, t0);
      const float slice[4] = {(float)z, 0, 0, 0};
      l->SetGraphicsRoot32BitConstants(1, 4, slice, 0);
      l->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
      l->DrawInstanced(3, 1, 0, 0);
      Barrier(l, items[IRT].res, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_COPY_SOURCE);
      rtState = D3D12_RESOURCE_STATE_COPY_SOURCE;
      D3D12_PLACED_SUBRESOURCE_FOOTPRINT fp = {};
      CopyOut(l, items[IRT].res, 0, readback, &fp);
      h = Submit(g);
      if (FAILED(h)) break;
      unsigned char *p = nullptr;
      D3D12_RANGE all = {0, (SIZE_T)fp.Footprint.RowPitch * 64}, none = {0, 0};
      h = readback->Map(0, &all, (void **)&p);
      if (FAILED(h)) break;
      for (UINT y = 0; y < 4; ++y)
        for (UINT x = 0; x < 4; ++x) {
          UINT v = ((UINT *)(p + (size_t)(y * 16 + 8) * fp.Footprint.RowPitch))[x * 16 + 8];
          if (v != Texel3D(x, y, z)) {
            if (!bad) firstGot = v, firstWant = Texel3D(x, y, z);
            ++bad;
          }
        }
      readback->Unmap(0, &none);
    }
    Step("draw", SUCCEEDED(h) && !bad, h, "pso=%s bad=%u first_got=0x%08x first_want=0x%08x", psoStream ? "stream" : "desc",
         bad, firstGot, firstWant);
    Release(pso);
    Release(root);
    Release(sig);
    Release(vs);
    Release(ps);
  }

  // compute: RWTexture3D<float> on the placed R32_TYPELESS volume
  {
    HRESULT h = items[I3DUAV].res && srvHeap && readback ? S_OK : E_POINTER;
    ID3DBlob *cs = nullptr, *sig = nullptr, *err = nullptr;
    ID3D12RootSignature *root = nullptr;
    ID3D12PipelineState *pso = nullptr;
    if (SUCCEEDED(h)) cs = Compile(kComputeHlsl, "cs", "cs_5_1", &h);
    if (SUCCEEDED(h)) {
      D3D12_DESCRIPTOR_RANGE1 range = {};
      range.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_UAV;
      range.NumDescriptors = 1;
      range.Flags = D3D12_DESCRIPTOR_RANGE_FLAG_DATA_VOLATILE;
      D3D12_ROOT_PARAMETER1 param = {};
      param.ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
      param.DescriptorTable.NumDescriptorRanges = 1;
      param.DescriptorTable.pDescriptorRanges = &range;
      D3D12_VERSIONED_ROOT_SIGNATURE_DESC rd = {};
      rd.Version = D3D_ROOT_SIGNATURE_VERSION_1_1;
      rd.Desc_1_1.NumParameters = 1;
      rd.Desc_1_1.pParameters = &param;
      h = D3D12SerializeVersionedRootSignature(&rd, &sig, &err);
      Release(err);
    }
    if (SUCCEEDED(h)) h = g_dev->CreateRootSignature(0, sig->GetBufferPointer(), sig->GetBufferSize(), IID_PPV_ARGS(&root));
    if (SUCCEEDED(h)) {
      D3D12_COMPUTE_PIPELINE_STATE_DESC pd = {};
      pd.pRootSignature = root;
      pd.CS = {cs->GetBufferPointer(), cs->GetBufferSize()};
      h = g_dev->CreateComputePipelineState(&pd, IID_PPV_ARGS(&pso));
    }
    UINT bad = 0, first = UINT_MAX;
    float got = 0;
    if (SUCCEEDED(h)) {
      ID3D12GraphicsCommandList *l = g.list;
      Barrier(l, items[I3DUAV].res, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
      ID3D12DescriptorHeap *heaps[] = {srvHeap};
      l->SetDescriptorHeaps(1, heaps);
      l->SetComputeRootSignature(root);
      l->SetPipelineState(pso);
      D3D12_GPU_DESCRIPTOR_HANDLE u0 = srvHeap->GetGPUDescriptorHandleForHeapStart();
      u0.ptr += (UINT64)20 * srvInc;
      l->SetComputeRootDescriptorTable(0, u0);
      l->Dispatch(2, 2, 2);
      Barrier(l, items[I3DUAV].res, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_COPY_SOURCE);
      D3D12_PLACED_SUBRESOURCE_FOOTPRINT fp = {};
      CopyOut(l, items[I3DUAV].res, 0, readback, &fp);
      h = Submit(g);
      unsigned char *p = nullptr;
      const size_t slice = (size_t)fp.Footprint.RowPitch * 8;
      D3D12_RANGE all = {0, slice * 8}, none = {0, 0};
      if (SUCCEEDED(h)) h = readback->Map(0, &all, (void **)&p);
      if (SUCCEEDED(h)) {
        for (UINT z = 0; z < 8; ++z)
          for (UINT y = 0; y < 8; ++y)
            for (UINT x = 0; x < 8; ++x) {
              float v = ((float *)(p + z * slice + y * (size_t)fp.Footprint.RowPitch))[x];
              if (v != (float)(x + 10 * y + 100 * z)) {
                if (!bad) first = x + 8 * y + 64 * z, got = v;
                ++bad;
              }
            }
        readback->Unmap(0, &none);
      }
    }
    Step("compute", SUCCEEDED(h) && !bad, h, "bad=%u first=%u got=%g", bad, first, (double)got);
    Release(pso);
    Release(root);
    Release(sig);
    Release(cs);
  }

  // big-rt: a 16384x16384 RGBA8 render target is admitted or refused with E_OUTOFMEMORY, never a device removal
  if (!skipBig) {
    D3D12_HEAP_PROPERTIES hp = {};
    hp.Type = D3D12_HEAP_TYPE_DEFAULT;
    D3D12_RESOURCE_DESC d = TexDesc(T2, DXGI_FORMAT_R8G8B8A8_UNORM, 16384, 16384, 1, 1, RTF);
    D3D12_CLEAR_VALUE cv = {};
    cv.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    ID3D12Resource *big = nullptr;
    HRESULT h = g_dev->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &d, D3D12_RESOURCE_STATE_RENDER_TARGET, &cv,
                                               IID_PPV_ARGS(&big));
    Step("big-rt", SUCCEEDED(h) || h == E_OUTOFMEMORY, h, "created=%d", big ? 1 : 0);
    Release(big);
  } else {
    Step("big-rt", true, S_OK, "skipped=1");
  }

  // list1: CreateCommandList1 (closed list)
  {
    ID3D12Device4 *d4 = nullptr;
    HRESULT h = g_dev->QueryInterface(IID_PPV_ARGS(&d4));
    if (SUCCEEDED(h)) {
      ID3D12GraphicsCommandList *l = nullptr;
      h = d4->CreateCommandList1(0, D3D12_COMMAND_LIST_TYPE_DIRECT, D3D12_COMMAND_LIST_FLAG_NONE, IID_PPV_ARGS(&l));
      Step("list1", SUCCEEDED(h), h, "device4=1");
      Release(l);
      Release(d4);
    } else {
      Step("list1", true, h, "device4=0");
    }
  }

  // P54 turn 2: Godot's draw state, read back (godot_stages.inc)
  GodotStages(g, msaaOk);

  // placed-msaa4-rgba8 (last): place, clear through an RTV, submit
  placeItem(items[IMSAA]);
  if (items[IMSAA].res && rtvHeap) {
    D3D12_RENDER_TARGET_VIEW_DESC v = {};
    v.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    v.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2DMS;
    D3D12_CPU_DESCRIPTOR_HANDLE h = rtvHeap->GetCPUDescriptorHandleForHeapStart();
    h.ptr += (SIZE_T)4 * rtvInc;
    g_dev->CreateRenderTargetView(items[IMSAA].res, &v, h);
    Barrier(g.list, items[IMSAA].res, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_RENDER_TARGET);
    const float grey[4] = {0.5f, 0.5f, 0.5f, 1.0f};
    g.list->ClearRenderTargetView(h, grey, 0, nullptr);
    HRESULT hm = Submit(g);
    Step("msaa4-clear", SUCCEEDED(hm), hm);
  } else {
    Step("msaa4-clear", !msaaOk, S_OK, "skipped=1");
  }

  // oom-rt (opt-in): hold 1 GiB render targets until the first refusal; it must be E_OUTOFMEMORY with the device kept
  if (oomRt) {
    D3D12_HEAP_PROPERTIES hp = {};
    hp.Type = D3D12_HEAP_TYPE_DEFAULT;
    D3D12_RESOURCE_DESC d = TexDesc(T2, DXGI_FORMAT_R8G8B8A8_UNORM, 16384, 16384, 1, 1, RTF);
    D3D12_CLEAR_VALUE cv = {};
    cv.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    ID3D12Resource *held[12] = {};
    UINT made = 0;
    HRESULT refused = S_OK;
    for (UINT i = 0; i < 12; ++i) {
      HRESULT h = g_dev->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &d, D3D12_RESOURCE_STATE_RENDER_TARGET, &cv,
                                                 IID_PPV_ARGS(&held[i]));
      if (FAILED(h)) {
        refused = h;
        break;
      }
      ++made;
    }
    const HRESULT removedAtRefusal = Removed();
    for (ID3D12Resource *&r : held) Release(r);
    ID3D12Resource *after = nullptr;
    D3D12_RESOURCE_DESC tiny = TexDesc(T2, DXGI_FORMAT_R8G8B8A8_UNORM, 64, 64, 1, 1, RTF);
    HRESULT ha = g_dev->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &tiny, D3D12_RESOURCE_STATE_RENDER_TARGET,
                                                &cv, IID_PPV_ARGS(&after));
    if (SUCCEEDED(ha) && rtvHeap) {
      D3D12_CPU_DESCRIPTOR_HANDLE h = rtvHeap->GetCPUDescriptorHandleForHeapStart();
      h.ptr += (SIZE_T)5 * rtvInc;
      g_dev->CreateRenderTargetView(after, nullptr, h);
      const float one[4] = {1, 1, 1, 1};
      g.list->ClearRenderTargetView(h, one, 0, nullptr);
      ha = Submit(g);
    }
    Release(after);
    Step("oom-rt", (refused == E_OUTOFMEMORY || SUCCEEDED(refused)) && SUCCEEDED(removedAtRefusal) && SUCCEEDED(ha),
         refused, "made_gib=%u refused=%d removed_at_refusal=0x%08lx after=0x%08lx", made, FAILED(refused) ? 1 : 0,
         (unsigned long)removedAtRefusal, (unsigned long)ha);
  }

  for (Item &it : items) Release(it.res);
  Release(committed3d);
  Release(reserved2d);
  Release(upload);
  Release(readback);
  Release(srvHeap);
  Release(samplerHeap);
  Release(rtvHeap);
  Release(dsvHeap);
  Release(tex.heap);
  Release(rtds.heap);
  Release(uav.heap);
  Release(msaa.heap);
  const HRESULT removed = Removed();
  Out("NWGI summary passed=%d failed=%d removed=0x%08lx result=%s\n", g_passed, g_failed, (unsigned long)removed,
      !g_failed && SUCCEEDED(removed) ? "PASS" : "FAIL");
  Release(g.list);
  Release(g.alloc);
  Release(g.fence);
  Release(g.queue);
  Release(g_dev);
  Release(adapter);
  Release(factory);
  return g_failed ? 1 : 0;
}
