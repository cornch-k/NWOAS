// NWOAS P54 turn 2: draws with Godot 4.7's D3D12 state, each read back and checked pixel by pixel.
// 2788 hardware: Godot's draws were all accepted (hr 0) but its frame held only the clear colour. Every stage below
// draws one way Godot draws (see PATCHES.md P54 turn 2 for the Godot source lines) and prints the pixels it read:
//   g-index16, g-index32-base     vertex buffer + input layout, 16-bit / 32-bit indices (start index, base vertex)
//   g-stride0                     Godot's default attributes: vertex buffers of stride 0 for the missing attributes
//   g-instanced, g-vs-structured  per-instance vertex data; instance data from a StructuredBuffer in the VS
//   g-rgba16f, g-r11g11b10        Godot's colour formats (typeless RGBA16 + FLOAT view, R11G11B10)
//   g-depth-less                  ordinary depth: clear 1, LESS
//   g-depth-reverse-d32/-d24s8/-d32s8  Godot's reverse Z: clear 0, GREATER_EQUAL, depth write
//   g-prepass-equal               Godot Forward+: depth-only prepass (0 RTVs) then the colour pass with EQUAL, no
//                                 depth write, another vertex shader variant, D32S8 (render_scene_buffers_rd.cpp 816)
//   g-mobile                      Godot Mobile: D24S8, clear depth+stencil 0, GREATER_EQUAL with write, one pass
//   g-mrt3, g-mrt3-null           3 render targets (Godot's opaque blend state has 3); RTV 1 and 2 null
//   g-viewport-scissor, g-blend, g-cull
//   g-tonemap                     HDR quad into RGBA16F, then a full-screen pass reading it through an SRV table
//   g-dynamic-persistent          Godot's dynamic persistent buffers: an UPLOAD buffer mapped once and written every
//                                 frame, bound through a root CBV and a root raw SRV at per-frame offsets, plus a
//                                 descriptor-table CBV; two frames in flight
//   g-msaa-resolve                4x RGBA8 drawn and resolved (skipped without 4x)
// Pixels print as r,g,b,a in 0..255 (RGBA8) or as floats; a stage FAILs when a checked pixel differs from what it
// wants (tolerance 2/255 for RGBA8, 1/64 relative for floats) or when the device was removed.

static const char kGodotHlsl[] =
    "cbuffer C : register(b0) { float4 color; float4 offs; };\n" // offs: x, y, scale, z
    "StructuredBuffer<float4> inst : register(t1);\n"
    "Texture2D<float4> src : register(t0);\n"
    "struct VI { float3 pos : TEXCOORD0; float2 ioff : TEXCOORD1; float4 vcol : TEXCOORD2; };\n"
    "struct VO { float4 pos : SV_Position; float4 col : COLOR0; };\n"
    "VO vs_main(VI i) { VO o; o.pos = float4(i.pos.xy * offs.z + offs.xy + i.ioff, offs.w, 1); o.col = i.vcol; return o; }\n"
    // a second variant of the same position (Godot compiles the prepass and the colour pass as different variants)
    "struct VO2 { float4 pos : SV_Position; float4 col : COLOR0; float4 extra : TEXCOORD5; };\n"
    "VO2 vs_variant(VI i) { VO2 o; o.pos = float4(i.pos.xy * offs.z + offs.xy + i.ioff, offs.w, 1); o.col = i.vcol;\n"
    "  o.extra = float4(i.pos * 2.0, 1); return o; }\n"
    "VO vs_struct(VI i, uint iid : SV_InstanceID) { VO o;\n"
    "  o.pos = float4(i.pos.xy * offs.z + inst[iid].xy, offs.w, 1); o.col = color; return o; }\n"
    "float4 ps_const(VO i) : SV_Target { return color; }\n"
    "float4 ps_vcol(VO i) : SV_Target { return i.col * color; }\n"
    "float4 ps_variant(VO2 i) : SV_Target { return color + i.extra * 0.0; }\n"
    "struct MO { float4 a : SV_Target0; float4 b : SV_Target1; float4 c : SV_Target2; };\n"
    "MO ps_mrt(VO i) { MO o; o.a = color; o.b = float4(1, 0, 0, 1); o.c = float4(0, 1, 0, 1); return o; }\n"
    // Godot's dynamic persistent buffers: a root CBV (scene data) and a root raw SRV (instance data) into an UPLOAD
    // heap buffer mapped once and written every frame at base + size * frame (rendering_device_driver_d3d12.cpp
    // 903-911, 946-955, 4851-4862), plus a CBV in a descriptor table (uniform sets, 3503-3514)
    "cbuffer Dyn : register(b1) { float4 dcolor; float4 doffs; };\n"
    "ByteAddressBuffer dinst : register(t2);\n"
    "cbuffer Tab : register(b3) { float4 toffs; };\n"
    "VO vs_dyn(VI i, uint iid : SV_InstanceID) { VO o; float2 io = asfloat(dinst.Load2(iid * 8));\n"
    "  o.pos = float4(i.pos.xy * doffs.z + doffs.xy + io + toffs.xy, doffs.w, 1); o.col = dcolor; return o; }\n"
    "float4 ps_dyn(VO i) : SV_Target { return i.col; }\n"
    "float4 vs_full(uint id : SV_VertexID) : SV_Position {\n"
    "  float2 p = float2((id << 1) & 2, id & 2); return float4(p * float2(2, -2) + float2(-1, 1), 0, 1); }\n"
    "SamplerState pts : register(s0);\n"
    "float4 ps_sample(float4 p : SV_Position) : SV_Target { return src.Sample(pts, p.xy / 64.0); }\n"
    "float4 ps_tonemap(float4 p : SV_Position) : SV_Target {\n"
    "  float4 c = src.Load(int3(p.xy, 0)); return float4(c.rgb / (1.0 + c.rgb), 1); }\n";

struct GState {
  Gpu *g;
  ID3D12RootSignature *root;
  Heap rt, buf, ms;
  ID3D12Resource *geometry; // vertices and indices (placed buffer, DEFAULT heap, filled through a copy)
  ID3D12Resource *zero;     // 16 zero bytes: Godot's default attribute buffer (stride 0)
  ID3D12Resource *white;    // 16 bytes of float 1.0
  ID3D12Resource *insts;    // per-instance offsets (float2 x 4) and the structured offsets (float4 x 4)
  ID3D12DescriptorHeap *rtvHeap, *dsvHeap, *srvHeap;
  UINT rtvInc, dsvInc, srvInc, rtvNext, dsvNext;
  ID3D12Resource *upload, *readback;
  ID3DBlob *vs, *vsVariant, *vsStruct, *vsFull, *psConst, *psVcol, *psVariant, *psMrt, *psTonemap, *vsDyn, *psDyn, *psSample;
  UINT64 vbOffset, ib16Offset, ib32Offset; // inside `geometry`
};

// geometry: vertex 0..3 = a unit square (-1..1 scaled by offs.z), 4..7 = another copy (base vertex 4);
// indices16 = {0,2,1,0,3,2} (clockwise on the render target); indices32 = {9 x 6, 0,2,1,0,3,2} (start index 6,
// base vertex 4)
static const float kQuad[] = {-1, -1, 0, 1, -1, 0, 1, 1, 0, -1, 1, 0};

static ID3D12Resource *PlacedBuffer(Heap &h, UINT64 bytes, D3D12_RESOURCE_STATES state, HRESULT *phr) {
  D3D12_RESOURCE_DESC d = {};
  d.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
  d.Width = bytes;
  d.Height = 1;
  d.DepthOrArraySize = 1;
  d.MipLevels = 1;
  d.SampleDesc.Count = 1;
  d.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
  ID3D12Resource *r = nullptr;
  UINT64 size = 0, align = 0;
  *phr = Place(h, d, state, nullptr, &r, &size, &align);
  return r;
}

static ID3D12PipelineState *GodotPso(GState &s, ID3DBlob *vs, ID3DBlob *ps, UINT rts, const DXGI_FORMAT *fmts,
                                     DXGI_FORMAT dsv, BOOL depth, BOOL write, D3D12_COMPARISON_FUNC func,
                                     D3D12_CULL_MODE cull, BOOL ccw, BOOL blend, UINT samples, bool perInstance,
                                     bool stride0, HRESULT *phr) {
  D3D12_INPUT_ELEMENT_DESC el[3] = {
      {"TEXCOORD", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
      {"TEXCOORD", 1, DXGI_FORMAT_R32G32_FLOAT, 1, 0,
       perInstance ? D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA : D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA,
       perInstance ? 1u : 0u},
      {"TEXCOORD", 2, DXGI_FORMAT_R32G32B32A32_FLOAT, 2, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0},
  };
  (void)stride0;
  D3D12_GRAPHICS_PIPELINE_STATE_DESC pd = {};
  pd.pRootSignature = s.root;
  pd.VS = {vs->GetBufferPointer(), vs->GetBufferSize()};
  if (ps) pd.PS = {ps->GetBufferPointer(), ps->GetBufferSize()};
  for (UINT i = 0; i < 8; ++i) {
    pd.BlendState.RenderTarget[i].RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
    pd.BlendState.RenderTarget[i].SrcBlend = pd.BlendState.RenderTarget[i].SrcBlendAlpha = D3D12_BLEND_ONE;
    pd.BlendState.RenderTarget[i].DestBlend = pd.BlendState.RenderTarget[i].DestBlendAlpha = D3D12_BLEND_ZERO;
    pd.BlendState.RenderTarget[i].BlendOp = pd.BlendState.RenderTarget[i].BlendOpAlpha = D3D12_BLEND_OP_ADD;
    pd.BlendState.RenderTarget[i].LogicOp = D3D12_LOGIC_OP_NOOP;
  }
  if (blend) {
    pd.BlendState.RenderTarget[0].BlendEnable = TRUE;
    pd.BlendState.RenderTarget[0].SrcBlend = D3D12_BLEND_SRC_ALPHA;
    pd.BlendState.RenderTarget[0].DestBlend = D3D12_BLEND_INV_SRC_ALPHA;
  }
  pd.SampleMask = UINT_MAX;
  pd.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID;
  pd.RasterizerState.CullMode = cull;
  pd.RasterizerState.FrontCounterClockwise = ccw;
  pd.RasterizerState.DepthClipEnable = TRUE;
  pd.RasterizerState.MultisampleEnable = samples > 1;
  pd.RasterizerState.AntialiasedLineEnable = TRUE; // Godot sets it
  pd.DepthStencilState.DepthEnable = depth;
  pd.DepthStencilState.DepthWriteMask = write ? D3D12_DEPTH_WRITE_MASK_ALL : D3D12_DEPTH_WRITE_MASK_ZERO;
  pd.DepthStencilState.DepthFunc = func;
  pd.InputLayout = {el, 3};
  pd.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
  pd.NumRenderTargets = rts;
  for (UINT i = 0; i < rts; ++i) pd.RTVFormats[i] = fmts[i];
  pd.DSVFormat = dsv;
  pd.SampleDesc.Count = samples;
  pd.SampleDesc.Quality = samples > 1 ? DXGI_STANDARD_MULTISAMPLE_QUALITY_PATTERN : 0;
  ID3D12PipelineState *pso = nullptr;
  *phr = g_dev->CreateGraphicsPipelineState(&pd, IID_PPV_ARGS(&pso));
  return pso;
}

struct Target {
  ID3D12Resource *res = nullptr;
  D3D12_CPU_DESCRIPTOR_HANDLE view = {};
  DXGI_FORMAT viewFormat = DXGI_FORMAT_UNKNOWN;
  D3D12_RESOURCE_STATES state = D3D12_RESOURCE_STATE_COPY_DEST;
};

static HRESULT MakeTarget(GState &s, Heap &h, DXGI_FORMAT typeless, DXGI_FORMAT view, UINT w, UINT hgt, bool depth,
                          UINT samples, Target *t) {
  D3D12_RESOURCE_DESC d = TexDesc(D3D12_RESOURCE_DIMENSION_TEXTURE2D, typeless, w, hgt, 1, 1,
                                  depth ? D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL : D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET,
                                  samples);
  D3D12_CLEAR_VALUE cv = {};
  cv.Format = view;
  UINT64 size = 0, align = 0;
  HRESULT hr = Place(h, d, D3D12_RESOURCE_STATE_COPY_DEST, &cv, &t->res, &size, &align);
  if (FAILED(hr)) return hr;
  t->viewFormat = view;
  if (depth) {
    t->view = s.dsvHeap->GetCPUDescriptorHandleForHeapStart();
    t->view.ptr += (SIZE_T)(s.dsvNext++) * s.dsvInc;
    D3D12_DEPTH_STENCIL_VIEW_DESC v = {};
    v.Format = view;
    v.ViewDimension = samples > 1 ? D3D12_DSV_DIMENSION_TEXTURE2DMS : D3D12_DSV_DIMENSION_TEXTURE2D;
    g_dev->CreateDepthStencilView(t->res, &v, t->view);
  } else {
    t->view = s.rtvHeap->GetCPUDescriptorHandleForHeapStart();
    t->view.ptr += (SIZE_T)(s.rtvNext++) * s.rtvInc;
    D3D12_RENDER_TARGET_VIEW_DESC v = {};
    v.Format = view;
    v.ViewDimension = samples > 1 ? D3D12_RTV_DIMENSION_TEXTURE2DMS : D3D12_RTV_DIMENSION_TEXTURE2D;
    g_dev->CreateRenderTargetView(t->res, &v, t->view);
  }
  return S_OK;
}

static void To(ID3D12GraphicsCommandList *l, Target &t, D3D12_RESOURCE_STATES next) {
  if (t.state == next) return;
  Barrier(l, t.res, t.state, next);
  t.state = next;
}

// common state of a draw: root signature, root constants, viewport, scissor, IA
static void Begin(GState &s, ID3D12GraphicsCommandList *l, UINT w, UINT h, bool perInstance, bool stride0) {
  ID3D12DescriptorHeap *heaps[] = {s.srvHeap};
  l->SetDescriptorHeaps(1, heaps);
  l->SetGraphicsRootSignature(s.root);
  D3D12_VIEWPORT vp = {0, 0, (float)w, (float)h, 0, 1};
  D3D12_RECT sc = {0, 0, (LONG)w, (LONG)h};
  l->RSSetViewports(1, &vp);
  l->RSSetScissorRects(1, &sc);
  l->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
  D3D12_VERTEX_BUFFER_VIEW vb[3] = {};
  vb[0] = {s.geometry->GetGPUVirtualAddress() + s.vbOffset, 8 * 12, 12};
  // Godot binds a default buffer with stride 0 for attributes a mesh lacks (or per-instance data)
  vb[1] = perInstance ? D3D12_VERTEX_BUFFER_VIEW{s.insts->GetGPUVirtualAddress(), 32, 8}
                      : D3D12_VERTEX_BUFFER_VIEW{s.zero->GetGPUVirtualAddress(), 16, 0};
  vb[2] = {s.white->GetGPUVirtualAddress(), 16, 0};
  (void)stride0;
  l->IASetVertexBuffers(0, 3, vb);
  D3D12_INDEX_BUFFER_VIEW ib = {s.geometry->GetGPUVirtualAddress() + s.ib16Offset, 12, DXGI_FORMAT_R16_UINT};
  l->IASetIndexBuffer(&ib);
  D3D12_GPU_DESCRIPTOR_HANDLE t1 = s.srvHeap->GetGPUDescriptorHandleForHeapStart();
  t1.ptr += (UINT64)41 * s.srvInc; // structured instance offsets
  l->SetGraphicsRootDescriptorTable(2, t1);
}

static void Constants(ID3D12GraphicsCommandList *l, const float color[4], float x, float y, float scale, float z) {
  const float c[8] = {color[0], color[1], color[2], color[3], x, y, scale, z};
  l->SetGraphicsRoot32BitConstants(0, 8, c, 0);
}

static float Half(uint16_t h) {
  const uint32_t sign = (h >> 15) & 1, exp = (h >> 10) & 31, man = h & 1023;
  float f = exp == 0 ? (float)man / 1024.0f / 16384.0f : exp == 31 ? 65504.0f : (1.0f + (float)man / 1024.0f) * powf(2.0f, (float)exp - 15.0f);
  return sign ? -f : f;
}
static float Small(uint32_t bits, uint32_t manBits) { // unsigned small float (R11G11B10)
  const uint32_t exp = bits >> manBits, man = bits & ((1u << manBits) - 1);
  if (!exp) return (float)man / (float)(1u << manBits) * powf(2.0f, -14.0f);
  return (1.0f + (float)man / (float)(1u << manBits)) * powf(2.0f, (float)exp - 15.0f);
}

// reads subresource 0 of t into readback; px/py pixels decoded into out[n][4] (floats)
static HRESULT ReadPixels(GState &s, Target &t, UINT n, const UINT *px, const UINT *py, float (*out)[4]) {
  ID3D12GraphicsCommandList *l = s.g->list;
  To(l, t, D3D12_RESOURCE_STATE_COPY_SOURCE);
  D3D12_PLACED_SUBRESOURCE_FOOTPRINT fp = {};
  CopyOut(l, t.res, 0, s.readback, &fp);
  HRESULT hr = Submit(*s.g);
  if (FAILED(hr)) return hr;
  unsigned char *p = nullptr;
  D3D12_RANGE all = {0, (SIZE_T)fp.Footprint.RowPitch * fp.Footprint.Height}, none = {0, 0};
  hr = s.readback->Map(0, &all, (void **)&p);
  if (FAILED(hr)) return hr;
  for (UINT i = 0; i < n; ++i) {
    const unsigned char *row = p + (size_t)py[i] * fp.Footprint.RowPitch;
    switch (t.viewFormat) {
    case DXGI_FORMAT_R16G16B16A16_FLOAT: {
      const uint16_t *h = (const uint16_t *)row + px[i] * 4;
      for (int c = 0; c < 4; ++c) out[i][c] = Half(h[c]);
    } break;
    case DXGI_FORMAT_R10G10B10A2_UNORM: { // P54 turn 10: Godot Mobile's colour buffer (2796 pass-submit 0x72)
      const uint32_t v = ((const uint32_t *)row)[px[i]];
      out[i][0] = (v & 0x3ff) / 1023.0f;
      out[i][1] = ((v >> 10) & 0x3ff) / 1023.0f;
      out[i][2] = ((v >> 20) & 0x3ff) / 1023.0f;
      out[i][3] = (v >> 30) / 3.0f;
    } break;
    case DXGI_FORMAT_R11G11B10_FLOAT: {
      const uint32_t v = ((const uint32_t *)row)[px[i]];
      out[i][0] = Small(v & 0x7ff, 6);
      out[i][1] = Small((v >> 11) & 0x7ff, 6);
      out[i][2] = Small(v >> 22, 5);
      out[i][3] = 1.0f;
    } break;
    default: {
      const unsigned char *b = row + px[i] * 4;
      for (int c = 0; c < 4; ++c) out[i][c] = b[c] / 255.0f;
    } break;
    }
  }
  s.readback->Unmap(0, &none);
  return S_OK;
}

static bool Near(const float a[4], const float b[4], float tol) {
  for (int c = 0; c < 4; ++c) {
    const float d = a[c] - b[c], lim = tol * (1.0f + fabsf(b[c]));
    if (d > lim || d < -lim) return false;
  }
  return true;
}

// a stage result: pixels printed as "name=r,g,b,a" (r..a floats), each checked against want
struct Check {
  char text[640];
  int bad;
  size_t used;
};
static void Pixel(Check &c, const char *name, const float got[4], const float want[4], float tol) {
  const bool ok = Near(got, want, tol);
  if (!ok) ++c.bad;
  const int n = snprintf(c.text + c.used, sizeof(c.text) - c.used, " %s=%.3f,%.3f,%.3f,%.3f%s", name, got[0], got[1],
                         got[2], got[3], ok ? "" : "(want");
  if (n > 0) c.used += (size_t)n < sizeof(c.text) - c.used ? (size_t)n : sizeof(c.text) - c.used - 1;
  if (!ok) {
    const int m = snprintf(c.text + c.used, sizeof(c.text) - c.used, " %.3f,%.3f,%.3f,%.3f)", want[0], want[1],
                           want[2], want[3]);
    if (m > 0) c.used += (size_t)m < sizeof(c.text) - c.used ? (size_t)m : sizeof(c.text) - c.used - 1;
  }
}

static const float kRed[4] = {1, 0, 0, 1}, kGreen[4] = {0, 1, 0, 1}, kBlue[4] = {0, 0, 1, 1},
                   kClear[4] = {0.2f, 0.3f, 0.45f, 1}, kTol8 = 2.0f / 255.0f;

// one colour target 64x64 RGBA8, optional depth; draws quads (x, y, scale, z, colour) with the given PSO, then reads
// the centre and a corner
static void QuadStage(GState &s, const char *name, ID3D12PipelineState *pso, HRESULT psoHr, Target *depth,
                      float depthClear, UINT clearFlags, UINT nquads, const float (*quads)[4], const float (*colors)[4],
                      const float want[4], bool index32 = false, bool perInstance = false, UINT instances = 1) {
  ID3D12GraphicsCommandList *l = s.g->list;
  Target rt;
  HRESULT hr = FAILED(psoHr) ? psoHr : MakeTarget(s, s.rt, DXGI_FORMAT_R8G8B8A8_TYPELESS, DXGI_FORMAT_R8G8B8A8_UNORM, 64,
                                                   64, false, 1, &rt);
  Check c = {};
  if (SUCCEEDED(hr)) {
    To(l, rt, D3D12_RESOURCE_STATE_RENDER_TARGET);
    if (depth) To(l, *depth, D3D12_RESOURCE_STATE_DEPTH_WRITE);
    l->ClearRenderTargetView(rt.view, kClear, 0, nullptr);
    if (depth) l->ClearDepthStencilView(depth->view, (D3D12_CLEAR_FLAGS)clearFlags, depthClear, 0, 0, nullptr);
    l->OMSetRenderTargets(1, &rt.view, FALSE, depth ? &depth->view : nullptr);
    Begin(s, l, 64, 64, perInstance, false);
    l->SetPipelineState(pso);
    if (index32) {
      D3D12_INDEX_BUFFER_VIEW ib = {s.geometry->GetGPUVirtualAddress() + s.ib32Offset, 48, DXGI_FORMAT_R32_UINT};
      l->IASetIndexBuffer(&ib);
    }
    for (UINT q = 0; q < nquads; ++q) {
      Constants(l, colors[q], quads[q][0], quads[q][1], quads[q][2], quads[q][3]);
      if (index32) l->DrawIndexedInstanced(6, instances, 6, 4, 0);
      else l->DrawIndexedInstanced(6, instances, 0, 0, 0);
    }
    const UINT px[2] = {32, 2}, py[2] = {32, 2};
    float got[2][4] = {};
    hr = ReadPixels(s, rt, 2, px, py, got);
    if (SUCCEEDED(hr)) {
      Pixel(c, "centre", got[0], want, kTol8);
      Pixel(c, "corner", got[1], kClear, kTol8);
    }
  }
  Step(name, SUCCEEDED(hr) && !c.bad, hr, "%s", c.text);
  Release(rt.res);
}

#include "godot_stages_dxil.inc" // turn 3: DXIL (SM 6) draws and the steps after the 3D pass

static void GodotStages(Gpu &g, bool msaaOk) {
  GState s = {};
  s.g = &g;
  HRESULT hr = MakeHeap(s.rt, 32ull << 20, D3D12_HEAP_FLAG_ALLOW_ONLY_RT_DS_TEXTURES, 0);
  if (SUCCEEDED(hr)) hr = MakeHeap(s.buf, 4ull << 20, D3D12_HEAP_FLAG_ALLOW_ONLY_BUFFERS, 0);
  if (SUCCEEDED(hr) && msaaOk)
    hr = MakeHeap(s.ms, 8ull << 20, D3D12_HEAP_FLAG_ALLOW_ONLY_RT_DS_TEXTURES, D3D12_DEFAULT_MSAA_RESOURCE_PLACEMENT_ALIGNMENT);
  // shaders
  struct { ID3DBlob **out; const char *entry, *target; } shaders[] = {
      {&s.vs, "vs_main", "vs_5_1"}, {&s.vsVariant, "vs_variant", "vs_5_1"}, {&s.vsStruct, "vs_struct", "vs_5_1"},
      {&s.vsFull, "vs_full", "vs_5_1"}, {&s.psConst, "ps_const", "ps_5_1"}, {&s.psVcol, "ps_vcol", "ps_5_1"},
      {&s.psVariant, "ps_variant", "ps_5_1"}, {&s.psMrt, "ps_mrt", "ps_5_1"}, {&s.psTonemap, "ps_tonemap", "ps_5_1"},
      {&s.vsDyn, "vs_dyn", "vs_5_1"}, {&s.psDyn, "ps_dyn", "ps_5_1"}, {&s.psSample, "ps_sample", "ps_5_1"}};
  for (auto &sh : shaders)
    if (SUCCEEDED(hr)) *sh.out = Compile(kGodotHlsl, sh.entry, sh.target, &hr);
  // root signature 1.1: [0] 8 root constants b0 (all stages), [1] SRV table t0 (pixel), [2] SRV table t1 (vertex)
  if (SUCCEEDED(hr)) {
    D3D12_DESCRIPTOR_RANGE1 r0 = {D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 0, 0, D3D12_DESCRIPTOR_RANGE_FLAG_DATA_STATIC_WHILE_SET_AT_EXECUTE, 0};
    D3D12_DESCRIPTOR_RANGE1 r1 = {D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 1, 0, D3D12_DESCRIPTOR_RANGE_FLAG_DATA_STATIC_WHILE_SET_AT_EXECUTE, 0};
    D3D12_ROOT_PARAMETER1 p[3] = {};
    p[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
    p[0].Constants.Num32BitValues = 8;
    p[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
    p[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    p[1].DescriptorTable = {1, &r0};
    p[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    p[2].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    p[2].DescriptorTable = {1, &r1};
    p[2].ShaderVisibility = D3D12_SHADER_VISIBILITY_VERTEX;
    D3D12_VERSIONED_ROOT_SIGNATURE_DESC rd = {};
    rd.Version = D3D_ROOT_SIGNATURE_VERSION_1_1;
    rd.Desc_1_1.NumParameters = 3;
    rd.Desc_1_1.pParameters = p;
    rd.Desc_1_1.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT; // Godot sets it (container 751)
    D3D12_STATIC_SAMPLER_DESC pts = {}; // s0 point clamp (turn 3: ps_sample of the copy stages)
    pts.Filter = D3D12_FILTER_MIN_MAG_MIP_POINT;
    pts.AddressU = pts.AddressV = pts.AddressW = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
    pts.MaxLOD = D3D12_FLOAT32_MAX;
    pts.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    rd.Desc_1_1.NumStaticSamplers = 1;
    rd.Desc_1_1.pStaticSamplers = &pts;
    ID3DBlob *sig = nullptr, *err = nullptr;
    hr = D3D12SerializeVersionedRootSignature(&rd, &sig, &err);
    Release(err);
    if (SUCCEEDED(hr)) hr = g_dev->CreateRootSignature(0, sig->GetBufferPointer(), sig->GetBufferSize(), IID_PPV_ARGS(&s.root));
    Release(sig);
  }
  // descriptor heaps
  if (SUCCEEDED(hr)) {
    // P54 turn 8: 1024 RTV / DSV descriptors (MakeTarget and the null RTVs take a new one each; 85 stages)
    D3D12_DESCRIPTOR_HEAP_DESC d = {D3D12_DESCRIPTOR_HEAP_TYPE_RTV, 1024, D3D12_DESCRIPTOR_HEAP_FLAG_NONE, 0};
    hr = g_dev->CreateDescriptorHeap(&d, IID_PPV_ARGS(&s.rtvHeap));
    d.Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
    if (SUCCEEDED(hr)) hr = g_dev->CreateDescriptorHeap(&d, IID_PPV_ARGS(&s.dsvHeap));
    d = {D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, 64, D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE, 0}; // CBV/SRV/UAV stays 64
    if (SUCCEEDED(hr)) hr = g_dev->CreateDescriptorHeap(&d, IID_PPV_ARGS(&s.srvHeap));
    s.rtvInc = g_dev->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
    s.dsvInc = g_dev->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_DSV);
    s.srvInc = g_dev->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
  }
  // buffers: placed in a buffer heap (D3D12MA places Godot's small buffers), filled through copies like Godot's uploads
  HRESULT bh = S_OK;
  if (SUCCEEDED(hr)) {
    s.upload = Buffer(D3D12_HEAP_TYPE_UPLOAD, 1 << 20, D3D12_RESOURCE_STATE_GENERIC_READ, &bh);
    s.readback = Buffer(D3D12_HEAP_TYPE_READBACK, 1 << 20, D3D12_RESOURCE_STATE_COPY_DEST, &bh);
    HRESULT h1 = S_OK, h2 = S_OK, h3 = S_OK, h4 = S_OK;
    s.zero = PlacedBuffer(s.buf, 256, D3D12_RESOURCE_STATE_COPY_DEST, &h1);     // offset 0 of the heap
    s.white = PlacedBuffer(s.buf, 256, D3D12_RESOURCE_STATE_COPY_DEST, &h2);
    s.insts = PlacedBuffer(s.buf, 256, D3D12_RESOURCE_STATE_COPY_DEST, &h3);
    s.geometry = PlacedBuffer(s.buf, 1024, D3D12_RESOURCE_STATE_COPY_DEST, &h4); // at a non-zero heap offset
    hr = !s.upload || !s.readback ? bh : FAILED(h1) ? h1 : FAILED(h2) ? h2 : FAILED(h3) ? h3 : h4;
  }
  if (SUCCEEDED(hr)) {
    unsigned char *p = nullptr;
    D3D12_RANGE none = {0, 0};
    hr = s.upload->Map(0, &none, (void **)&p);
    if (SUCCEEDED(hr)) {
      memset(p, 0, 4096);
      float *white = (float *)(p + 256);
      for (int i = 0; i < 4; ++i) white[i] = 1.0f;
      float *io = (float *)(p + 512); // per-instance float2 x 4, then float4 x 4 at +32
      const float offs[4][2] = {{-0.5f, -0.5f}, {0.5f, -0.5f}, {-0.5f, 0.5f}, {0.5f, 0.5f}};
      for (int i = 0; i < 4; ++i) {
        io[2 * i] = offs[i][0];
        io[2 * i + 1] = offs[i][1];
        io[8 + 4 * i] = offs[i][0] * 1.0f - 0.0f;
        io[8 + 4 * i + 1] = 0.0f;
      }
      io[8 + 0] = -0.5f; // structured: instance 0 left, instance 1 right
      io[8 + 4] = 0.5f;
      unsigned char *geo = p + 768;
      s.vbOffset = 0;
      memcpy(geo, kQuad, sizeof(kQuad));
      memcpy(geo + sizeof(kQuad), kQuad, sizeof(kQuad)); // vertices 4..7
      s.ib16Offset = 2 * sizeof(kQuad);                  // 96
      // clockwise on the render target (D3D's default front face; y points down there)
      const uint16_t i16[6] = {0, 2, 1, 0, 3, 2};
      memcpy(geo + s.ib16Offset, i16, sizeof(i16));
      s.ib32Offset = 128;
      const uint32_t i32[12] = {9, 9, 9, 9, 9, 9, 0, 2, 1, 0, 3, 2};
      memcpy(geo + s.ib32Offset, i32, sizeof(i32));
      s.upload->Unmap(0, nullptr);
      ID3D12GraphicsCommandList *l = g.list;
      l->CopyBufferRegion(s.zero, 0, s.upload, 0, 256);
      l->CopyBufferRegion(s.white, 0, s.upload, 256, 256);
      l->CopyBufferRegion(s.insts, 0, s.upload, 512, 256);
      l->CopyBufferRegion(s.geometry, 0, s.upload, 768, 1024);
      ID3D12Resource *bufs[4] = {s.zero, s.white, s.insts, s.geometry};
      for (ID3D12Resource *b : bufs)
        Barrier(l, b, D3D12_RESOURCE_STATE_COPY_DEST,
                b == s.geometry ? D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER | D3D12_RESOURCE_STATE_INDEX_BUFFER
                : b == s.insts ? D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER | D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE
                               : D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER);
      hr = Submit(g);
      // structured SRV (t1): 4 float4 at byte 32 of insts
      D3D12_SHADER_RESOURCE_VIEW_DESC v = {};
      v.Format = DXGI_FORMAT_UNKNOWN;
      v.ViewDimension = D3D12_SRV_DIMENSION_BUFFER;
      v.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
      v.Buffer.FirstElement = 2;
      v.Buffer.NumElements = 4;
      v.Buffer.StructureByteStride = 16;
      D3D12_CPU_DESCRIPTOR_HANDLE h = s.srvHeap->GetCPUDescriptorHandleForHeapStart();
      h.ptr += (SIZE_T)41 * s.srvInc;
      g_dev->CreateShaderResourceView(s.insts, &v, h);
    }
  }
  if (!Step("g-setup", SUCCEEDED(hr), hr, "")) return;
  if (g_diagSwap) { // P54 turn 5: only x-sm6-diag-swap (godot_stages_dxil.inc)
    DxilStages(s);
    return;
  }

  const DXGI_FORMAT rgba8[1] = {DXGI_FORMAT_R8G8B8A8_UNORM};
  const D3D12_CULL_MODE BACK = D3D12_CULL_MODE_BACK, NONE = D3D12_CULL_MODE_NONE;
  const D3D12_COMPARISON_FUNC ALWAYS = D3D12_COMPARISON_FUNC_ALWAYS;
  const float one[1][4] = {{0, 0, 0.5f, 0.5f}}; // one quad: centre, scale .5 (pixels 16..47), z .5
  // 1. 16-bit indices
  {
    HRESULT ph;
    ID3D12PipelineState *pso = GodotPso(s, s.vs, s.psConst, 1, rgba8, DXGI_FORMAT_UNKNOWN, FALSE, FALSE, ALWAYS, BACK,
                                        FALSE, FALSE, 1, false, true, &ph);
    const float c[1][4] = {{0, 1, 0, 1}};
    QuadStage(s, "g-index16", pso, ph, nullptr, 0, 0, 1, one, c, kGreen);
    // 2. 32-bit indices, start index 6, base vertex 4
    QuadStage(s, "g-index32-base", pso, ph, nullptr, 0, 0, 1, one, c, kGreen, true);
    Release(pso);
  }
  // 3. stride-0 default attribute (colour from the stride-0 white buffer) through ps_vcol
  {
    HRESULT ph;
    ID3D12PipelineState *pso = GodotPso(s, s.vs, s.psVcol, 1, rgba8, DXGI_FORMAT_UNKNOWN, FALSE, FALSE, ALWAYS, BACK,
                                        FALSE, FALSE, 1, false, true, &ph);
    const float c[1][4] = {{1, 0, 0, 1}};
    QuadStage(s, "g-stride0", pso, ph, nullptr, 0, 0, 1, one, c, kRed);
    Release(pso);
  }
  // 4. instanced (per-instance offsets, 4 instances of a 0.4-scaled quad): quadrant centres
  {
    HRESULT ph;
    ID3D12PipelineState *pso = GodotPso(s, s.vs, s.psConst, 1, rgba8, DXGI_FORMAT_UNKNOWN, FALSE, FALSE, ALWAYS, BACK,
                                        FALSE, FALSE, 1, true, false, &ph);
    Target rt;
    HRESULT h = FAILED(ph) ? ph : MakeTarget(s, s.rt, DXGI_FORMAT_R8G8B8A8_TYPELESS, DXGI_FORMAT_R8G8B8A8_UNORM, 64, 64, false, 1, &rt);
    Check c = {};
    if (SUCCEEDED(h)) {
      ID3D12GraphicsCommandList *l = g.list;
      To(l, rt, D3D12_RESOURCE_STATE_RENDER_TARGET);
      l->ClearRenderTargetView(rt.view, kClear, 0, nullptr);
      l->OMSetRenderTargets(1, &rt.view, FALSE, nullptr);
      Begin(s, l, 64, 64, true, false);
      l->SetPipelineState(pso);
      Constants(l, kBlue, 0, 0, 0.2f, 0.5f);
      l->DrawIndexedInstanced(6, 4, 0, 0, 0);
      const UINT px[5] = {16, 48, 16, 48, 32}, py[5] = {48, 48, 16, 16, 32}; // NDC y up -> pixel y down
      float got[5][4] = {};
      h = ReadPixels(s, rt, 5, px, py, got);
      if (SUCCEEDED(h)) {
        const char *names[5] = {"inst0", "inst1", "inst2", "inst3", "centre"};
        for (int i = 0; i < 5; ++i) Pixel(c, names[i], got[i], i < 4 ? kBlue : kClear, kTol8);
      }
    }
    Step("g-instanced", SUCCEEDED(h) && !c.bad, h, "%s", c.text);
    Release(rt.res);
    Release(pso);
  }
  // 5. instance data from a StructuredBuffer read in the VS (Godot's instance transforms are storage buffers)
  {
    HRESULT ph;
    ID3D12PipelineState *pso = GodotPso(s, s.vsStruct, s.psConst, 1, rgba8, DXGI_FORMAT_UNKNOWN, FALSE, FALSE, ALWAYS,
                                        BACK, FALSE, FALSE, 1, false, true, &ph);
    Target rt;
    HRESULT h = FAILED(ph) ? ph : MakeTarget(s, s.rt, DXGI_FORMAT_R8G8B8A8_TYPELESS, DXGI_FORMAT_R8G8B8A8_UNORM, 64, 64, false, 1, &rt);
    Check c = {};
    if (SUCCEEDED(h)) {
      ID3D12GraphicsCommandList *l = g.list;
      To(l, rt, D3D12_RESOURCE_STATE_RENDER_TARGET);
      l->ClearRenderTargetView(rt.view, kClear, 0, nullptr);
      l->OMSetRenderTargets(1, &rt.view, FALSE, nullptr);
      Begin(s, l, 64, 64, false, true);
      l->SetPipelineState(pso);
      Constants(l, kGreen, 0, 0, 0.2f, 0.5f);
      l->DrawIndexedInstanced(6, 2, 0, 0, 0);
      const UINT px[3] = {16, 48, 32}, py[3] = {32, 32, 32};
      float got[3][4] = {};
      h = ReadPixels(s, rt, 3, px, py, got);
      if (SUCCEEDED(h)) {
        Pixel(c, "left", got[0], kGreen, kTol8);
        Pixel(c, "right", got[1], kGreen, kTol8);
        Pixel(c, "centre", got[2], kClear, kTol8);
      }
    }
    Step("g-vs-structured", SUCCEEDED(h) && !c.bad, h, "%s", c.text);
    Release(rt.res);
    Release(pso);
  }
  // 6/7. Godot colour formats
  {
    struct { const char *name; DXGI_FORMAT res, view; float color[4]; } fmts[2] = {
        {"g-rgba16f", DXGI_FORMAT_R16G16B16A16_TYPELESS, DXGI_FORMAT_R16G16B16A16_FLOAT, {0.25f, 0.5f, 2.0f, 1.0f}},
        {"g-r11g11b10", DXGI_FORMAT_R11G11B10_FLOAT, DXGI_FORMAT_R11G11B10_FLOAT, {0.25f, 0.5f, 1.5f, 1.0f}}};
    for (auto &f : fmts) {
      HRESULT ph;
      ID3D12PipelineState *pso = GodotPso(s, s.vs, s.psConst, 1, &f.view, DXGI_FORMAT_UNKNOWN, FALSE, FALSE, ALWAYS,
                                          BACK, FALSE, FALSE, 1, false, true, &ph);
      Target rt;
      HRESULT h = FAILED(ph) ? ph : MakeTarget(s, s.rt, f.res, f.view, 64, 64, false, 1, &rt);
      Check c = {};
      if (SUCCEEDED(h)) {
        ID3D12GraphicsCommandList *l = g.list;
        To(l, rt, D3D12_RESOURCE_STATE_RENDER_TARGET);
        const float black[4] = {0, 0, 0, 1};
        l->ClearRenderTargetView(rt.view, black, 0, nullptr);
        l->OMSetRenderTargets(1, &rt.view, FALSE, nullptr);
        Begin(s, l, 64, 64, false, true);
        l->SetPipelineState(pso);
        Constants(l, f.color, 0, 0, 0.5f, 0.5f);
        l->DrawIndexedInstanced(6, 1, 0, 0, 0);
        const UINT px[2] = {32, 2}, py[2] = {32, 2};
        float got[2][4] = {};
        h = ReadPixels(s, rt, 2, px, py, got);
        if (SUCCEEDED(h)) {
          Pixel(c, "centre", got[0], f.color, 1.0f / 64.0f);
          Pixel(c, "corner", got[1], black, 1.0f / 64.0f);
        }
      }
      Step(f.name, SUCCEEDED(h) && !c.bad, h, "%s", c.text);
      Release(rt.res);
      Release(pso);
    }
  }
  // 8-11. depth: ordinary, reverse Z on D32 / D24S8 / D32S8 (red z .3, green z .6, blue z .4 -> green; LESS: red .6,
  // green .3, blue .8 -> green)
  {
    struct { const char *name; DXGI_FORMAT res, dsv; D3D12_COMPARISON_FUNC func; float clear; UINT flags; float z[3]; } cases[4] = {
        {"g-depth-less", DXGI_FORMAT_R32_TYPELESS, DXGI_FORMAT_D32_FLOAT, D3D12_COMPARISON_FUNC_LESS, 1.0f, 1, {0.6f, 0.3f, 0.8f}},
        {"g-depth-reverse-d32", DXGI_FORMAT_R32_TYPELESS, DXGI_FORMAT_D32_FLOAT, D3D12_COMPARISON_FUNC_GREATER_EQUAL, 0.0f, 1, {0.3f, 0.6f, 0.4f}},
        {"g-depth-reverse-d24s8", DXGI_FORMAT_R24G8_TYPELESS, DXGI_FORMAT_D24_UNORM_S8_UINT, D3D12_COMPARISON_FUNC_GREATER_EQUAL, 0.0f, 3, {0.3f, 0.6f, 0.4f}},
        {"g-depth-reverse-d32s8", DXGI_FORMAT_R32G8X24_TYPELESS, DXGI_FORMAT_D32_FLOAT_S8X24_UINT, D3D12_COMPARISON_FUNC_GREATER_EQUAL, 0.0f, 3, {0.3f, 0.6f, 0.4f}}};
    for (auto &k : cases) {
      HRESULT ph;
      ID3D12PipelineState *pso = GodotPso(s, s.vs, s.psConst, 1, rgba8, k.dsv, TRUE, TRUE, k.func, BACK, FALSE, FALSE,
                                          1, false, true, &ph);
      Target ds;
      HRESULT h = FAILED(ph) ? ph : MakeTarget(s, s.rt, k.res, k.dsv, 64, 64, true, 1, &ds);
      const float quads[3][4] = {{0, 0, 0.5f, k.z[0]}, {0, 0, 0.5f, k.z[1]}, {0, 0, 0.5f, k.z[2]}};
      const float colors[3][4] = {{1, 0, 0, 1}, {0, 1, 0, 1}, {0, 0, 1, 1}};
      QuadStage(s, k.name, pso, h, SUCCEEDED(h) ? &ds : nullptr, k.clear, k.flags, 3, quads, colors, kGreen);
      Release(ds.res);
      Release(pso);
    }
  }
  // 12. Godot Forward+: depth-only prepass (0 RTVs, GREATER_EQUAL, write) then the colour pass with EQUAL, no write,
  // another VS variant, D32S8 cleared depth+stencil to 0
  {
    HRESULT p1, p2;
    ID3D12PipelineState *pre = GodotPso(s, s.vs, s.psConst, 0, nullptr, DXGI_FORMAT_D32_FLOAT_S8X24_UINT, TRUE, TRUE,
                                        D3D12_COMPARISON_FUNC_GREATER_EQUAL, BACK, FALSE, FALSE, 1, false, true, &p1);
    ID3D12PipelineState *col = GodotPso(s, s.vsVariant, s.psVariant, 1, rgba8, DXGI_FORMAT_D32_FLOAT_S8X24_UINT, TRUE,
                                        FALSE, D3D12_COMPARISON_FUNC_EQUAL, BACK, FALSE, FALSE, 1, false, true, &p2);
    Target ds, rt;
    HRESULT h = FAILED(p1) ? p1 : FAILED(p2) ? p2
              : MakeTarget(s, s.rt, DXGI_FORMAT_R32G8X24_TYPELESS, DXGI_FORMAT_D32_FLOAT_S8X24_UINT, 64, 64, true, 1, &ds);
    if (SUCCEEDED(h)) h = MakeTarget(s, s.rt, DXGI_FORMAT_R8G8B8A8_TYPELESS, DXGI_FORMAT_R8G8B8A8_UNORM, 64, 64, false, 1, &rt);
    Check c = {};
    if (SUCCEEDED(h)) {
      ID3D12GraphicsCommandList *l = g.list;
      To(l, ds, D3D12_RESOURCE_STATE_DEPTH_WRITE);
      To(l, rt, D3D12_RESOURCE_STATE_RENDER_TARGET);
      // prepass: two quads, the near one (z .6) covers the centre, the far one (z .3) is larger
      l->ClearDepthStencilView(ds.view, D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL, 0.0f, 0, 0, nullptr);
      l->OMSetRenderTargets(0, nullptr, FALSE, &ds.view);
      Begin(s, l, 64, 64, false, true);
      l->SetPipelineState(pre);
      Constants(l, kRed, 0, 0, 0.8f, 0.3f);
      l->DrawIndexedInstanced(6, 1, 0, 0, 0);
      Constants(l, kRed, 0, 0, 0.4f, 0.6f);
      l->DrawIndexedInstanced(6, 1, 0, 0, 0);
      // colour pass: the same quads with EQUAL; the far quad shows only outside the near one
      l->ClearRenderTargetView(rt.view, kClear, 0, nullptr);
      l->OMSetRenderTargets(1, &rt.view, FALSE, &ds.view);
      Begin(s, l, 64, 64, false, true);
      l->SetPipelineState(col);
      Constants(l, kBlue, 0, 0, 0.8f, 0.3f);
      l->DrawIndexedInstanced(6, 1, 0, 0, 0);
      Constants(l, kGreen, 0, 0, 0.4f, 0.6f);
      l->DrawIndexedInstanced(6, 1, 0, 0, 0);
      const UINT px[3] = {32, 10, 1}, py[3] = {32, 32, 1};
      float got[3][4] = {};
      h = ReadPixels(s, rt, 3, px, py, got);
      if (SUCCEEDED(h)) {
        Pixel(c, "near", got[0], kGreen, kTol8);
        Pixel(c, "far", got[1], kBlue, kTol8);
        Pixel(c, "corner", got[2], kClear, kTol8);
      }
    }
    Step("g-prepass-equal", SUCCEEDED(h) && !c.bad, h, "%s", c.text);
    Release(rt.res);
    Release(ds.res);
    Release(pre);
    Release(col);
  }
  // 13. Godot Mobile: one pass, D24S8 cleared depth+stencil 0, GREATER_EQUAL with write
  {
    HRESULT ph;
    ID3D12PipelineState *pso = GodotPso(s, s.vs, s.psConst, 1, rgba8, DXGI_FORMAT_D24_UNORM_S8_UINT, TRUE, TRUE,
                                        D3D12_COMPARISON_FUNC_GREATER_EQUAL, BACK, FALSE, FALSE, 1, false, true, &ph);
    Target ds;
    HRESULT h = FAILED(ph) ? ph : MakeTarget(s, s.rt, DXGI_FORMAT_R24G8_TYPELESS, DXGI_FORMAT_D24_UNORM_S8_UINT, 64, 64, true, 1, &ds);
    const float quads[2][4] = {{0, 0, 0.8f, 0.3f}, {0, 0, 0.4f, 0.6f}};
    const float colors[2][4] = {{0, 0, 1, 1}, {0, 1, 0, 1}};
    QuadStage(s, "g-mobile", pso, h, SUCCEEDED(h) ? &ds : nullptr, 0.0f, 3, 2, quads, colors, kGreen);
    Release(ds.res);
    Release(pso);
  }
  // 14/15. three render targets (Godot's opaque colour pass: blend_state_color_opaque = create_disabled(3)), and the
  // same with RTV 1 and 2 null descriptors
  for (int nulls = 0; nulls < 2; ++nulls) {
    const DXGI_FORMAT f3[3] = {DXGI_FORMAT_R8G8B8A8_UNORM, DXGI_FORMAT_R8G8B8A8_UNORM, DXGI_FORMAT_R8G8B8A8_UNORM};
    HRESULT ph;
    ID3D12PipelineState *pso = GodotPso(s, s.vs, s.psMrt, 3, f3, DXGI_FORMAT_UNKNOWN, FALSE, FALSE, ALWAYS, BACK, FALSE,
                                        FALSE, 1, false, true, &ph);
    Target rts[3];
    HRESULT h = ph;
    for (int i = 0; i < 3 && SUCCEEDED(h); ++i)
      if (!nulls || !i) h = MakeTarget(s, s.rt, DXGI_FORMAT_R8G8B8A8_TYPELESS, DXGI_FORMAT_R8G8B8A8_UNORM, 64, 64, false, 1, &rts[i]);
    Check c = {};
    if (SUCCEEDED(h)) {
      ID3D12GraphicsCommandList *l = g.list;
      D3D12_CPU_DESCRIPTOR_HANDLE views[3];
      for (int i = 0; i < 3; ++i) {
        if (rts[i].res) {
          To(l, rts[i], D3D12_RESOURCE_STATE_RENDER_TARGET);
          l->ClearRenderTargetView(rts[i].view, kClear, 0, nullptr);
          views[i] = rts[i].view;
        } else {
          views[i] = s.rtvHeap->GetCPUDescriptorHandleForHeapStart();
          views[i].ptr += (SIZE_T)(s.rtvNext++) * s.rtvInc;
          D3D12_RENDER_TARGET_VIEW_DESC v = {};
          v.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
          v.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;
          g_dev->CreateRenderTargetView(nullptr, &v, views[i]); // Godot's null RTV
        }
      }
      l->OMSetRenderTargets(3, views, FALSE, nullptr);
      Begin(s, l, 64, 64, false, true);
      l->SetPipelineState(pso);
      Constants(l, kBlue, 0, 0, 0.5f, 0.5f);
      l->DrawIndexedInstanced(6, 1, 0, 0, 0);
      const UINT px[1] = {32}, py[1] = {32};
      const float *wants[3] = {kBlue, kRed, kGreen};
      for (int i = 0; i < 3 && SUCCEEDED(h); ++i) {
        if (!rts[i].res) continue;
        float got[1][4] = {};
        h = ReadPixels(s, rts[i], 1, px, py, got);
        const char *names[3] = {"rt0", "rt1", "rt2"};
        if (SUCCEEDED(h)) Pixel(c, names[i], got[0], wants[i], kTol8);
      }
    }
    Step(nulls ? "g-mrt3-null" : "g-mrt3", SUCCEEDED(h) && !c.bad, h, "%s", c.text);
    for (auto &t : rts) Release(t.res);
    Release(pso);
  }
  // 16. viewport and scissor: viewport (16,16,32,32), scissor (20,20)-(40,40), a quad covering the whole viewport
  {
    HRESULT ph;
    ID3D12PipelineState *pso = GodotPso(s, s.vs, s.psConst, 1, rgba8, DXGI_FORMAT_UNKNOWN, FALSE, FALSE, ALWAYS, NONE,
                                        FALSE, FALSE, 1, false, true, &ph);
    Target rt;
    HRESULT h = FAILED(ph) ? ph : MakeTarget(s, s.rt, DXGI_FORMAT_R8G8B8A8_TYPELESS, DXGI_FORMAT_R8G8B8A8_UNORM, 64, 64, false, 1, &rt);
    Check c = {};
    if (SUCCEEDED(h)) {
      ID3D12GraphicsCommandList *l = g.list;
      To(l, rt, D3D12_RESOURCE_STATE_RENDER_TARGET);
      l->ClearRenderTargetView(rt.view, kClear, 0, nullptr);
      l->OMSetRenderTargets(1, &rt.view, FALSE, nullptr);
      Begin(s, l, 64, 64, false, true);
      D3D12_VIEWPORT vp = {16, 16, 32, 32, 0, 1};
      D3D12_RECT sc = {20, 20, 40, 40};
      l->RSSetViewports(1, &vp);
      l->RSSetScissorRects(1, &sc);
      l->SetPipelineState(pso);
      Constants(l, kRed, 0, 0, 1.0f, 0.5f);
      l->DrawIndexedInstanced(6, 1, 0, 0, 0);
      const UINT px[3] = {30, 18, 44}, py[3] = {30, 18, 44};
      float got[3][4] = {};
      h = ReadPixels(s, rt, 3, px, py, got);
      if (SUCCEEDED(h)) {
        Pixel(c, "inside", got[0], kRed, kTol8);
        Pixel(c, "viewport_only", got[1], kClear, kTol8);
        Pixel(c, "outside", got[2], kClear, kTol8);
      }
    }
    Step("g-viewport-scissor", SUCCEEDED(h) && !c.bad, h, "%s", c.text);
    Release(rt.res);
    Release(pso);
  }
  // 17. blending: SRC_ALPHA / INV_SRC_ALPHA of (1,0,0,.5) over the clear colour
  {
    HRESULT ph;
    ID3D12PipelineState *pso = GodotPso(s, s.vs, s.psConst, 1, rgba8, DXGI_FORMAT_UNKNOWN, FALSE, FALSE, ALWAYS, BACK,
                                        FALSE, TRUE, 1, false, true, &ph);
    const float c[1][4] = {{1, 0, 0, 0.5f}};
    // alpha: SrcBlendAlpha ONE, DestBlendAlpha ZERO -> .5
    const float want[4] = {0.5f + 0.5f * kClear[0], 0.5f * kClear[1], 0.5f * kClear[2], 0.5f};
    QuadStage(s, "g-blend", pso, ph, nullptr, 0, 0, 1, one, c, want);
    Release(pso);
  }
  // 18. culling: front = clockwise (FrontCounterClockwise FALSE) culled BACK shows; CCW front culled BACK is hidden;
  // CCW front culled FRONT shows (the quad is clockwise on screen)
  {
    struct { const char *name; BOOL ccw; D3D12_CULL_MODE cull; bool shows; } k[3] = {
        {"cw-back", FALSE, D3D12_CULL_MODE_BACK, true}, {"ccw-back", TRUE, D3D12_CULL_MODE_BACK, false},
        {"ccw-front", TRUE, D3D12_CULL_MODE_FRONT, true}};
    Check c = {};
    HRESULT h = S_OK;
    for (auto &kk : k) {
      HRESULT ph;
      ID3D12PipelineState *pso = GodotPso(s, s.vs, s.psConst, 1, rgba8, DXGI_FORMAT_UNKNOWN, FALSE, FALSE, ALWAYS,
                                          kk.cull, kk.ccw, FALSE, 1, false, true, &ph);
      Target rt;
      h = FAILED(ph) ? ph : MakeTarget(s, s.rt, DXGI_FORMAT_R8G8B8A8_TYPELESS, DXGI_FORMAT_R8G8B8A8_UNORM, 64, 64, false, 1, &rt);
      if (SUCCEEDED(h)) {
        ID3D12GraphicsCommandList *l = g.list;
        To(l, rt, D3D12_RESOURCE_STATE_RENDER_TARGET);
        l->ClearRenderTargetView(rt.view, kClear, 0, nullptr);
        l->OMSetRenderTargets(1, &rt.view, FALSE, nullptr);
        Begin(s, l, 64, 64, false, true);
        l->SetPipelineState(pso);
        Constants(l, kRed, 0, 0, 0.5f, 0.5f);
        l->DrawIndexedInstanced(6, 1, 0, 0, 0);
        const UINT px[1] = {32}, py[1] = {32};
        float got[1][4] = {};
        h = ReadPixels(s, rt, 1, px, py, got);
        if (SUCCEEDED(h)) Pixel(c, kk.name, got[0], kk.shows ? kRed : kClear, kTol8);
      }
      Release(rt.res);
      Release(pso);
      if (FAILED(h)) break;
    }
    Step("g-cull", SUCCEEDED(h) && !c.bad, h, "%s", c.text);
  }
  // 19. tonemap: an HDR quad into RGBA16F, then a full-screen pass reading it (SRV table t0) into RGBA8
  {
    const DXGI_FORMAT f16[1] = {DXGI_FORMAT_R16G16B16A16_FLOAT};
    HRESULT p1, p2;
    ID3D12PipelineState *scene = GodotPso(s, s.vs, s.psConst, 1, f16, DXGI_FORMAT_UNKNOWN, FALSE, FALSE, ALWAYS, BACK,
                                          FALSE, FALSE, 1, false, true, &p1);
    ID3D12PipelineState *tone = GodotPso(s, s.vsFull, s.psTonemap, 1, rgba8, DXGI_FORMAT_UNKNOWN, FALSE, FALSE, ALWAYS,
                                         NONE, FALSE, FALSE, 1, false, true, &p2);
    Target hdr, out;
    HRESULT h = FAILED(p1) ? p1 : FAILED(p2) ? p2
              : MakeTarget(s, s.rt, DXGI_FORMAT_R16G16B16A16_TYPELESS, DXGI_FORMAT_R16G16B16A16_FLOAT, 64, 64, false, 1, &hdr);
    if (SUCCEEDED(h)) h = MakeTarget(s, s.rt, DXGI_FORMAT_R8G8B8A8_TYPELESS, DXGI_FORMAT_R8G8B8A8_UNORM, 64, 64, false, 1, &out);
    Check c = {};
    if (SUCCEEDED(h)) {
      D3D12_SHADER_RESOURCE_VIEW_DESC v = {};
      v.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
      v.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
      v.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
      v.Texture2D.MipLevels = 1;
      D3D12_CPU_DESCRIPTOR_HANDLE hcpu = s.srvHeap->GetCPUDescriptorHandleForHeapStart();
      hcpu.ptr += (SIZE_T)40 * s.srvInc;
      g_dev->CreateShaderResourceView(hdr.res, &v, hcpu);
      ID3D12GraphicsCommandList *l = g.list;
      To(l, hdr, D3D12_RESOURCE_STATE_RENDER_TARGET);
      const float black[4] = {0, 0, 0, 1};
      l->ClearRenderTargetView(hdr.view, black, 0, nullptr);
      l->OMSetRenderTargets(1, &hdr.view, FALSE, nullptr);
      Begin(s, l, 64, 64, false, true);
      l->SetPipelineState(scene);
      const float hdrColor[4] = {3.0f, 1.0f, 0.25f, 1.0f};
      Constants(l, hdrColor, 0, 0, 0.5f, 0.5f);
      l->DrawIndexedInstanced(6, 1, 0, 0, 0);
      To(l, hdr, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
      To(l, out, D3D12_RESOURCE_STATE_RENDER_TARGET);
      l->ClearRenderTargetView(out.view, black, 0, nullptr);
      l->OMSetRenderTargets(1, &out.view, FALSE, nullptr);
      Begin(s, l, 64, 64, false, true);
      l->SetPipelineState(tone);
      D3D12_GPU_DESCRIPTOR_HANDLE t0 = s.srvHeap->GetGPUDescriptorHandleForHeapStart();
      t0.ptr += (UINT64)40 * s.srvInc;
      l->SetGraphicsRootDescriptorTable(1, t0);
      l->DrawInstanced(3, 1, 0, 0);
      const UINT px[2] = {32, 2}, py[2] = {32, 2};
      float got[2][4] = {};
      h = ReadPixels(s, out, 2, px, py, got);
      const float want[4] = {0.75f, 0.5f, 0.2f, 1.0f}, wantOut[4] = {0, 0, 0, 1};
      if (SUCCEEDED(h)) {
        Pixel(c, "quad", got[0], want, 3.0f / 255.0f);
        Pixel(c, "outside", got[1], wantOut, kTol8);
      }
    }
    Step("g-tonemap", SUCCEEDED(h) && !c.bad, h, "%s", c.text);
    Release(hdr.res);
    Release(out.res);
    Release(scene);
    Release(tone);
  }
  // 20. Godot's dynamic persistent buffers (see the shader comment): an UPLOAD buffer mapped once, never unmapped;
  // frame k writes its scene data (colour k, position) at k * 256 and its instance offset at 768 + k * 256, binds them
  // through a root CBV and a root raw SRV at those offsets, and a table CBV (DEFAULT buffer) adds a constant offset.
  // Frames 0 and 1 are executed back to back (frame 1's data written after frame 0 was submitted, before it is
  // known to be done), frame 2 after both completed; each frame draws into its own target, all read at the end.
  {
    HRESULT h = S_OK;
    ID3D12RootSignature *droot = nullptr;
    {
      D3D12_DESCRIPTOR_RANGE1 r = {D3D12_DESCRIPTOR_RANGE_TYPE_CBV, 1, 3, 0, D3D12_DESCRIPTOR_RANGE_FLAG_DATA_STATIC_WHILE_SET_AT_EXECUTE, 0};
      D3D12_ROOT_PARAMETER1 p[3] = {};
      p[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
      p[0].Descriptor = {1, 0, D3D12_ROOT_DESCRIPTOR_FLAG_NONE};
      p[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
      p[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_SRV;
      p[1].Descriptor = {2, 0, D3D12_ROOT_DESCRIPTOR_FLAG_NONE};
      p[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_VERTEX;
      p[2].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
      p[2].DescriptorTable = {1, &r};
      p[2].ShaderVisibility = D3D12_SHADER_VISIBILITY_VERTEX;
      D3D12_VERSIONED_ROOT_SIGNATURE_DESC rd = {};
      rd.Version = D3D_ROOT_SIGNATURE_VERSION_1_1;
      rd.Desc_1_1.NumParameters = 3;
      rd.Desc_1_1.pParameters = p;
      rd.Desc_1_1.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;
      ID3DBlob *sig = nullptr, *err = nullptr;
      h = D3D12SerializeVersionedRootSignature(&rd, &sig, &err);
      Release(err);
      if (SUCCEEDED(h)) h = g_dev->CreateRootSignature(0, sig->GetBufferPointer(), sig->GetBufferSize(), IID_PPV_ARGS(&droot));
      Release(sig);
    }
    ID3D12PipelineState *pso = nullptr;
    if (SUCCEEDED(h)) {
      ID3D12RootSignature *keep = s.root;
      s.root = droot;
      pso = GodotPso(s, s.vsDyn, s.psDyn, 1, rgba8, DXGI_FORMAT_UNKNOWN, FALSE, FALSE, ALWAYS, BACK, FALSE, FALSE, 1,
                     false, true, &h);
      s.root = keep;
    }
    ID3D12Resource *dyn = SUCCEEDED(h) ? Buffer(D3D12_HEAP_TYPE_UPLOAD, 4096, D3D12_RESOURCE_STATE_GENERIC_READ, &h) : nullptr;
    HRESULT th = S_OK;
    ID3D12Resource *tab = SUCCEEDED(h) ? PlacedBuffer(s.buf, 256, D3D12_RESOURCE_STATE_COPY_DEST, &th) : nullptr;
    if (SUCCEEDED(h)) h = th;
    ID3D12CommandAllocator *alloc2 = nullptr;
    ID3D12GraphicsCommandList *list2 = nullptr;
    if (SUCCEEDED(h)) h = g_dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&alloc2));
    if (SUCCEEDED(h)) h = g_dev->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, alloc2, nullptr, IID_PPV_ARGS(&list2));
    Target rts[3];
    for (int k = 0; k < 3 && SUCCEEDED(h); ++k)
      h = MakeTarget(s, s.rt, DXGI_FORMAT_R8G8B8A8_TYPELESS, DXGI_FORMAT_R8G8B8A8_UNORM, 64, 64, false, 1, &rts[k]);
    unsigned char *mapped = nullptr;
    if (SUCCEEDED(h)) {
      D3D12_RANGE none = {0, 0};
      h = dyn->Map(0, &none, (void **)&mapped); // persistent: Godot unmaps only when the buffer is freed
    }
    Check c = {};
    if (SUCCEEDED(h)) {
      // the table CBV: a DEFAULT buffer {toffs = (0, 0.25)} filled by a copy, its view in the shader-visible heap
      float *u = nullptr;
      D3D12_RANGE none = {0, 0};
      h = s.upload->Map(0, &none, (void **)&u);
      if (SUCCEEDED(h)) {
        memset(u, 0, 256);
        u[1] = 0.25f;
        s.upload->Unmap(0, nullptr);
        g.list->CopyBufferRegion(tab, 0, s.upload, 0, 256);
        Barrier(g.list, tab, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER);
        h = Submit(g);
        D3D12_CONSTANT_BUFFER_VIEW_DESC cv = {tab->GetGPUVirtualAddress(), 256};
        D3D12_CPU_DESCRIPTOR_HANDLE hc = s.srvHeap->GetCPUDescriptorHandleForHeapStart();
        hc.ptr += (SIZE_T)42 * s.srvInc;
        g_dev->CreateConstantBufferView(&cv, hc);
      }
      const float colors[3][4] = {{1, 0, 0, 1}, {0, 1, 0, 1}, {0, 0, 1, 1}};
      const float xs[3] = {-0.25f, 0.25f, 0.0f}; // instance offset x per frame (+ the table's y .25)
      auto writeFrame = [&](int k) {
        float *d = (float *)(mapped + 256 * k);
        memcpy(d, colors[k], 16);
        d[4] = 0; d[5] = 0; d[6] = 0.2f; d[7] = 0.5f; // offs: x, y, scale, z
        float *io = (float *)(mapped + 768 + 256 * k);
        io[0] = xs[k];
        io[1] = 0.0f;
      };
      auto recordFrame = [&](ID3D12GraphicsCommandList *l, int k) {
        To(l, rts[k], D3D12_RESOURCE_STATE_RENDER_TARGET);
        l->ClearRenderTargetView(rts[k].view, kClear, 0, nullptr);
        l->OMSetRenderTargets(1, &rts[k].view, FALSE, nullptr);
        Begin(s, l, 64, 64, false, true);
        l->SetGraphicsRootSignature(droot);
        l->SetPipelineState(pso);
        l->SetGraphicsRootConstantBufferView(0, dyn->GetGPUVirtualAddress() + 256 * k);
        l->SetGraphicsRootShaderResourceView(1, dyn->GetGPUVirtualAddress() + 768 + 256 * k);
        D3D12_GPU_DESCRIPTOR_HANDLE tg = s.srvHeap->GetGPUDescriptorHandleForHeapStart();
        tg.ptr += (UINT64)42 * s.srvInc;
        l->SetGraphicsRootDescriptorTable(2, tg);
        l->DrawIndexedInstanced(6, 1, 0, 0, 0);
        To(l, rts[k], D3D12_RESOURCE_STATE_COPY_SOURCE);
      };
      if (SUCCEEDED(h)) {
        // frame 0 on the main list, executed without waiting
        writeFrame(0);
        recordFrame(g.list, 0);
        h = g.list->Close();
        if (SUCCEEDED(h)) {
          ID3D12CommandList *one0[] = {g.list};
          g.queue->ExecuteCommandLists(1, one0);
        }
        // frame 1: written while frame 0 may still run, on the second list
        if (SUCCEEDED(h)) {
          writeFrame(1);
          recordFrame(list2, 1);
          h = list2->Close();
        }
        if (SUCCEEDED(h)) {
          ID3D12CommandList *one1[] = {list2};
          g.queue->ExecuteCommandLists(1, one1);
          h = g.queue->Signal(g.fence, ++g.value);
        }
        if (SUCCEEDED(h) && g.fence->GetCompletedValue() < g.value) {
          h = g.fence->SetEventOnCompletion(g.value, g.event);
          if (SUCCEEDED(h) && WaitForSingleObject(g.event, 10000) != WAIT_OBJECT_0) h = HRESULT_FROM_WIN32(WAIT_TIMEOUT);
        }
        if (SUCCEEDED(h)) h = g.alloc->Reset();
        if (SUCCEEDED(h)) h = g.list->Reset(g.alloc, nullptr);
        // frame 2 after both completed
        if (SUCCEEDED(h)) {
          writeFrame(2);
          recordFrame(g.list, 2);
          h = Submit(g);
        }
      }
      for (int k = 0; k < 3 && SUCCEEDED(h); ++k) {
        // centre of frame k's quad: x = xs[k], y = .25 (NDC y up) -> pixel (32 + 32 x, 32 - 32 * .25)
        const UINT px[2] = {(UINT)(32 + 32 * xs[k]), 2}, py[2] = {24, 2};
        float got[2][4] = {};
        h = ReadPixels(s, rts[k], 2, px, py, got);
        char nm[16];
        snprintf(nm, sizeof(nm), "frame%d", k);
        if (SUCCEEDED(h)) {
          Pixel(c, nm, got[0], colors[k], kTol8);
          Pixel(c, "corner", got[1], kClear, kTol8);
        }
      }
      dyn->Unmap(0, nullptr);
    }
    Step("g-dynamic-persistent", SUCCEEDED(h) && !c.bad, h, "%s", c.text);
    for (auto &t : rts) Release(t.res);
    Release(list2);
    Release(alloc2);
    Release(tab);
    Release(dyn);
    Release(pso);
    Release(droot);
  }

  // turn 3: DXIL (SM 6) draws shaped like Godot's, then the steps after the 3D pass
  DxilStages(s);
  CopyStages(s);
  ClearRectStages(s); // P54 turn 10: clears with rects (Godot's shadow atlas cells)

  // 21. MSAA: 4x RGBA8 drawn, resolved into a 1x target, read (skipped when 4x is not reported)
  if (msaaOk && s.ms.heap) {
    HRESULT ph;
    ID3D12PipelineState *pso = GodotPso(s, s.vs, s.psConst, 1, rgba8, DXGI_FORMAT_UNKNOWN, FALSE, FALSE, ALWAYS, BACK,
                                        FALSE, FALSE, 4, false, true, &ph);
    Target ms, one1;
    HRESULT h = FAILED(ph) ? ph : MakeTarget(s, s.ms, DXGI_FORMAT_R8G8B8A8_TYPELESS, DXGI_FORMAT_R8G8B8A8_UNORM, 64, 64, false, 4, &ms);
    if (SUCCEEDED(h)) h = MakeTarget(s, s.rt, DXGI_FORMAT_R8G8B8A8_TYPELESS, DXGI_FORMAT_R8G8B8A8_UNORM, 64, 64, false, 1, &one1);
    Check c = {};
    if (SUCCEEDED(h)) {
      ID3D12GraphicsCommandList *l = g.list;
      To(l, ms, D3D12_RESOURCE_STATE_RENDER_TARGET);
      l->ClearRenderTargetView(ms.view, kClear, 0, nullptr);
      l->OMSetRenderTargets(1, &ms.view, FALSE, nullptr);
      Begin(s, l, 64, 64, false, true);
      l->SetPipelineState(pso);
      Constants(l, kGreen, 0, 0, 0.5f, 0.5f);
      l->DrawIndexedInstanced(6, 1, 0, 0, 0);
      To(l, ms, D3D12_RESOURCE_STATE_RESOLVE_SOURCE);
      To(l, one1, D3D12_RESOURCE_STATE_RESOLVE_DEST);
      l->ResolveSubresource(one1.res, 0, ms.res, 0, DXGI_FORMAT_R8G8B8A8_UNORM);
      const UINT px[2] = {32, 2}, py[2] = {32, 2};
      float got[2][4] = {};
      h = ReadPixels(s, one1, 2, px, py, got);
      if (SUCCEEDED(h)) {
        Pixel(c, "centre", got[0], kGreen, kTol8);
        Pixel(c, "corner", got[1], kClear, kTol8);
      }
    }
    Step("g-msaa-resolve", SUCCEEDED(h) && !c.bad, h, "%s", c.text);
    Release(ms.res);
    Release(one1.res);
    Release(pso);
  } else {
    Step("g-msaa-resolve", true, S_OK, "skipped=1 (4x RGBA8 not reported)");
  }

  ID3DBlob *blobs[] = {s.vs,      s.vsVariant, s.vsStruct, s.vsFull, s.psConst, s.psVcol,
                       s.psVariant, s.psMrt,  s.psTonemap, s.vsDyn, s.psDyn, s.psSample};
  for (ID3DBlob *b : blobs)
    if (b) b->Release();
  Release(s.root);
  Release(s.geometry);
  Release(s.zero);
  Release(s.white);
  Release(s.insts);
  Release(s.upload);
  Release(s.readback);
  Release(s.rtvHeap);
  Release(s.dsvHeap);
  Release(s.srvHeap);
  Release(s.rt.heap);
  Release(s.buf.heap);
  Release(s.ms.heap);
}
