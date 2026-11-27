// NWOAS P54 turn 3: SM 6.0 (DXIL) shaders shaped like Godot 4.7's scene shaders, compiled by the Windows SDK's dxc
// at build time (build.ps1 -> dxil_shaders.h). 2789 hardware: every DXBC (SM 5.1) stage of nwd3d12_godotinit passed
// while Godot's DXIL draws stayed invisible (P54-HW-RESULTS.md 3rd). Godot binds:
//   - push constants as root constants at register b1700000000 (ROOT_CONSTANT_REGISTER = 1e8 * (16 + 1),
//     drivers/d3d12/rendering_shader_container_d3d12.h 78)
//   - uniform set s binding b at register s * 1e8 + b * 1e5 (rendering_shader_container_d3d12.cpp 668)
//   - dynamic storage buffers (instance data) through a root SRV, uniform buffers as CBVs in descriptor tables,
//     material textures as a descriptor array read with a dynamic index
// GODOT_REGS=1 uses those register numbers, GODOT_REGS=0 small ones (to tell a register-number problem apart).
#ifndef GODOT_REGS
#define GODOT_REGS 1
#endif
#if GODOT_REGS
#define R_PUSH b1700000000
#define R_SCENE b100000000
#define R_INST t100100000
#define R_PALETTE t100200000
#define R_TEX t200000000
#else
#define R_PUSH b0
#define R_SCENE b1
#define R_INST t1
#define R_PALETTE t2
#define R_TEX t8
#endif

#ifndef PUSH8
#define PUSH8 0
#endif
#if PUSH8
// P54 turn 4: Godot's ubershader push constants are 8 dwords (instance index, uv offset, two motion-vector offsets,
// sc_packed_0..2, uc_packed_0); its colour and depth-prepass pixel shaders read uc_packed_0 & 3 (cull mode) and
// discard by SV_IsFrontFace (pso-4408-12-eb0d061f-ps / -13-38203963-ps: cbufferLoadLegacy(push, 1).w & 3)
struct Push { uint instance_base; uint material; float depth; float scale; uint sc0; uint sc1; uint sc2; uint uc0; };
#else
struct Push { uint instance_base; uint material; float depth; float scale; };
#endif
ConstantBuffer<Push> push : register(R_PUSH);
struct Scene { float4x4 view_proj; float4 tint; };
ConstantBuffer<Scene> scene : register(R_SCENE);
ByteAddressBuffer instances : register(R_INST);   // 3 float4 rows (a 3x4 transform) per instance, 48 bytes
StructuredBuffer<float4> palette : register(R_PALETTE);
Texture2D<float4> textures[] : register(R_TEX);  // unbounded, dynamic index
SamplerState smp : register(s0);

struct VI { float3 pos : TEXCOORD0; float4 nt : TEXCOORD1; float2 uv : TEXCOORD2; };
struct VO {
  float4 pos : SV_Position;
  float4 col : COLOR0;
  float2 uv : TEXCOORD0;
  nointerpolation uint mat : TEXCOORD1;
};

VO vs_main(VI i, uint iid : SV_InstanceID, uint vid : SV_VertexID) {
  const uint inst = push.instance_base + iid;
  const float4 r0 = asfloat(instances.Load4(inst * 48));
  const float4 r1 = asfloat(instances.Load4(inst * 48 + 16));
  const float4 r2 = asfloat(instances.Load4(inst * 48 + 32));
  const float4 local = float4(i.pos * push.scale, 1);
  const float3 world = float3(dot(r0, local), dot(r1, local), dot(r2, local));
  float4 clip = mul(scene.view_proj, float4(world, 1));
  clip.z = push.depth * clip.w; // Godot's reverse Z: the near surface has the larger depth
  VO o;
  o.pos = clip;
  o.col = palette[inst] * scene.tint;
  o.uv = i.uv + float2(vid > 100000u ? 1.0 : 0.0, 0.0) + i.nt.xy * 0.0;
  o.mat = push.material;
  return o;
}

// the same position with another output layout (Godot's depth prepass and colour pass are different variants)
struct VOD { float4 pos : SV_Position; };
VOD vs_depth(VI i, uint iid : SV_InstanceID) {
  const uint inst = push.instance_base + iid;
  const float4 r0 = asfloat(instances.Load4(inst * 48));
  const float4 r1 = asfloat(instances.Load4(inst * 48 + 16));
  const float4 r2 = asfloat(instances.Load4(inst * 48 + 32));
  const float4 local = float4(i.pos * push.scale, 1);
  const float3 world = float3(dot(r0, local), dot(r1, local), dot(r2, local));
  float4 clip = mul(scene.view_proj, float4(world, 1));
  clip.z = push.depth * clip.w;
  VOD o;
  o.pos = clip;
  return o;
}

struct PO { float4 c0 : SV_Target0; float4 c1 : SV_Target1; float4 c2 : SV_Target2; };
PO ps_main(VO i) {
  PO o;
  const float4 t = textures[NonUniformResourceIndex(i.mat)].Sample(smp, i.uv);
  o.c0 = i.col * t;
  o.c1 = float4(1, 0, 0, 1);
  o.c2 = float4(0, 1, 0, 1);
  return o;
}

float4 ps_one(VO i) : SV_Target0 {
  return i.col * textures[NonUniformResourceIndex(i.mat)].Sample(smp, i.uv);
}

// depth prepass pixel shader (Godot's prepass has one; it writes nothing here)
void ps_depth(VOD i) {}

// ---- P54 turn 4: the features Godot's colour pass PS (eb0d061f) uses beyond the turn-3 shaders ----
// SV_IsFrontFace as a colour: front green, back red
float4 ps_face(VO i, bool ff : SV_IsFrontFace) : SV_Target0 {
  return ff ? float4(0, 1, 0, 1) : float4(1, 0, 0, 1);
}

#if PUSH8
// Godot's ubershader cull emulation (the PSO culls nothing): uc_packed_0 & 3 = 2 discards back faces,
// 1 front faces (the first two blocks of eb0d061f-ps and the whole of 38203963-ps)
float4 ps_cull(VO i, bool ff : SV_IsFrontFace) : SV_Target0 {
  const uint mode = push.uc0 & 3u;
  if (mode == 2u && !ff) discard;
  if (mode == 1u && ff) discard;
  return i.col * textures[NonUniformResourceIndex(i.mat)].Sample(smp, i.uv);
}
#endif

// Godot's clustered-light loop (eb0d061f-ps 950-1005): a wave-uniform range from WaveActiveMin / WaveActiveMax,
// each 32-bit word of the mask merged with WaveActiveBitOr, all through WaveReadLaneFirst. Magenta if the bit of the
// pixel's own cell is missing (the loop is bounded to 8 words so a wrong range cannot hang the GPU)
float4 ps_wave(VO i) : SV_Target0 {
  const uint cell = uint(i.pos.x) / 4u; // 0..15 across the 64-pixel target
  const uint lo = WaveReadLaneFirst(WaveActiveMin(cell >> 5));
  const uint hi = WaveReadLaneFirst(WaveActiveMax((cell >> 5) + 1u));
  uint mine = 0;
  for (uint w = lo; w < hi && w < lo + 8u; ++w) {
    const uint bits = ((cell >> 5) == w) ? (1u << (cell & 31u)) : 0u;
    const uint merged = WaveReadLaneFirst(WaveActiveBitOr(bits));
    if ((cell >> 5) == w) mine = merged & (1u << (cell & 31u));
  }
  const float4 t = textures[NonUniformResourceIndex(i.mat)].Sample(smp, i.uv);
  return mine ? i.col * t : float4(1, 0, 1, 1);
}

// half-precision packing (eb0d061f-ps: legacyF32ToF16 / legacyF16ToF32, 5 each)
float4 ps_half(VO i) : SV_Target0 {
  const uint h = f32tof16(i.col.r) | (f32tof16(i.col.g) << 16);
  const float4 c = float4(f16tof32(h), f16tof32(h >> 16), i.col.b, i.col.a);
  return c * textures[NonUniformResourceIndex(i.mat)].Sample(smp, i.uv);
}

// ---- P54 turn 7: Godot's VS I/O layout (pso-4408-20-2c296d4b-vs): inputs TEXCOORD0 / TEXCOORD1 / TEXCOORD4 in rows
// 0..2 (the PSO names its third element TEXCOORD4), outputs TEXCOORD0..2 linear, TEXCOORD3 nointerpolation uint, then
// SV_Position in the last row (4)
struct VIG { float3 pos : TEXCOORD0; float4 nt : TEXCOORD1; float2 uv : TEXCOORD4; };
struct VOG {
  float4 t0 : TEXCOORD0;
  float4 t1 : TEXCOORD1;
  float4 t2 : TEXCOORD2;
  nointerpolation uint t3 : TEXCOORD3;
  float4 pos : SV_Position;
};
VOG vs_gio(VIG i, uint iid : SV_InstanceID) {
  const uint inst = push.instance_base + iid;
  const float4 r0 = asfloat(instances.Load4(inst * 48));
  const float4 r1 = asfloat(instances.Load4(inst * 48 + 16));
  const float4 r2 = asfloat(instances.Load4(inst * 48 + 32));
  const float4 local = float4(i.pos * push.scale, 1);
  const float3 world = float3(dot(r0, local), dot(r1, local), dot(r2, local));
  float4 clip = mul(scene.view_proj, float4(world, 1));
  clip.z = push.depth * clip.w;
  VOG o;
  o.t0 = palette[inst] * scene.tint;
  o.t1 = i.nt * 0.0;
  o.t2 = float4(i.uv, 0, 0);
  o.t3 = push.material;
  o.pos = clip;
  return o;
}
float4 ps_gio(VOG i) : SV_Target0 {
  return (i.t0 + i.t1) * textures[NonUniformResourceIndex(i.t3)].Sample(smp, i.t2.xy);
}

// ---- P54 turn 9: a VS that declares NSRV extra raw buffer SRVs (t300000 + k, one descriptor table) and reads each
// once, like Godot's 3D VS (11 SRVs bound to the VS: instances, transforms, lights, decals, cluster, ...). The sum is
// masked with uc_packed_0 (0 at run time) so it cannot change the result, yet the compiler must keep every read.
#ifndef NSRV
#define NSRV 0
#endif
#if NSRV > 0
ByteAddressBuffer xs0 : register(t300000);
#define XS0 acc += xs0.Load(4 * 0);
#else
#define XS0
#endif
#if NSRV > 1
ByteAddressBuffer xs1 : register(t300001);
#define XS1 acc += xs1.Load(4 * 1);
#else
#define XS1
#endif
#if NSRV > 2
ByteAddressBuffer xs2 : register(t300002);
#define XS2 acc += xs2.Load(4 * 2);
#else
#define XS2
#endif
#if NSRV > 3
ByteAddressBuffer xs3 : register(t300003);
#define XS3 acc += xs3.Load(4 * 3);
#else
#define XS3
#endif
#if NSRV > 4
ByteAddressBuffer xs4 : register(t300004);
#define XS4 acc += xs4.Load(4 * 4);
#else
#define XS4
#endif
#if NSRV > 5
ByteAddressBuffer xs5 : register(t300005);
#define XS5 acc += xs5.Load(4 * 5);
#else
#define XS5
#endif
#if NSRV > 6
ByteAddressBuffer xs6 : register(t300006);
#define XS6 acc += xs6.Load(4 * 6);
#else
#define XS6
#endif
#if NSRV > 7
ByteAddressBuffer xs7 : register(t300007);
#define XS7 acc += xs7.Load(4 * 7);
#else
#define XS7
#endif
#if NSRV > 8
ByteAddressBuffer xs8 : register(t300008);
#define XS8 acc += xs8.Load(4 * 8);
#else
#define XS8
#endif
#if NSRV > 9
ByteAddressBuffer xs9 : register(t300009);
#define XS9 acc += xs9.Load(4 * 9);
#else
#define XS9
#endif
#if NSRV > 10
ByteAddressBuffer xs10 : register(t300010);
#define XS10 acc += xs10.Load(4 * 10);
#else
#define XS10
#endif
#if NSRV > 11
ByteAddressBuffer xs11 : register(t300011);
#define XS11 acc += xs11.Load(4 * 11);
#else
#define XS11
#endif
#if NSRV > 12
ByteAddressBuffer xs12 : register(t300012);
#define XS12 acc += xs12.Load(4 * 12);
#else
#define XS12
#endif
#if NSRV > 13
ByteAddressBuffer xs13 : register(t300013);
#define XS13 acc += xs13.Load(4 * 13);
#else
#define XS13
#endif
#if NSRV > 14
ByteAddressBuffer xs14 : register(t300014);
#define XS14 acc += xs14.Load(4 * 14);
#else
#define XS14
#endif
#if NSRV > 15
ByteAddressBuffer xs15 : register(t300015);
#define XS15 acc += xs15.Load(4 * 15);
#else
#define XS15
#endif
#if PUSH8
VO vs_srv(VI i, uint iid : SV_InstanceID, uint vid : SV_VertexID) {
  uint acc = 0;
  XS0 XS1 XS2 XS3 XS4 XS5 XS6 XS7 XS8 XS9 XS10 XS11 XS12 XS13 XS14 XS15
  VO o = vs_main(i, iid, vid);
  o.uv.x += float(acc & push.uc0);
  return o;
}
#endif

// ---- P54 turn 9: the vertex attributes Godot's 3D VS fetches and no earlier probe VS did (2795 dumps: the 3D VS
// reads attribute components 0.3 and 1.0..1.3, the probe's only 0.0..0.2 and 2.x): the w of the R32G32B32_FLOAT
// position (1 by D3D's default) and the R16G16B16A16_UNORM TEXCOORD1. Here VB1 holds (0xffff, 0, 0x8000, 0xffff) per
// vertex, so nt = (1, 0, 0.5, 1); position and colour depend on pos.w and nt, so a wrong fetch moves or darkens them.
#if PUSH8
struct VIA { float4 pos : TEXCOORD0; float4 nt : TEXCOORD1; float2 uv : TEXCOORD2; };
VO vs_attr(VIA i, uint iid : SV_InstanceID) {
  const uint inst = push.instance_base + iid;
  const float4 r0 = asfloat(instances.Load4(inst * 48));
  const float4 r1 = asfloat(instances.Load4(inst * 48 + 16));
  const float4 r2 = asfloat(instances.Load4(inst * 48 + 32));
  const float4 local = float4(i.pos.xyz * push.scale * i.pos.w, 1); // w must be 1
  const float3 world = float3(dot(r0, local), dot(r1, local), dot(r2, local));
  float4 clip = mul(scene.view_proj, float4(world, 1));
  clip.z = push.depth * clip.w;
  VO o;
  o.pos = clip;
  o.col = palette[inst] * scene.tint * float4(i.nt.x, 1, 1, i.nt.w) + float4(i.nt.y, 0, i.nt.z - 0.5, 0);
  o.uv = i.uv;
  o.mat = push.material;
  return o;
}
#endif
