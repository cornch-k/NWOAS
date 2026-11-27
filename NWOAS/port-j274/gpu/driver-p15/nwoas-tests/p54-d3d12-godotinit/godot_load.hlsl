// NWOAS P54 turn 10: the shape of Godot 4.7.2 Mobile's tonemap pass (2796 dump tfb8223ee-*-s4-frontend.nir): a
// full-screen triangle whose PS reads the 3D colour buffer (R10G10B10A2_UNORM) with Texture2DArray.Load at the pixel's
// integer position, layer 0, level 0 (NIR txf with a vec3 coordinate; Godot declares input_color as texture2DArray
// even when the colour texture is a plain 2D one). LOAD_ARRAY=1 reads through Texture2DArray, 0 through Texture2D.
// One SRV at t0 in a pixel-visible descriptor table, no other bindings.
#ifndef LOAD_ARRAY
#define LOAD_ARRAY 1
#endif
#if LOAD_ARRAY
Texture2DArray<float4> input_color : register(t0);
#else
Texture2D<float4> input_color : register(t0);
#endif

float4 vs_tri(uint vid : SV_VertexID) : SV_Position {
  const float2 p = float2((vid << 1) & 2, vid & 2);
  return float4(p * float2(2, -2) + float2(-1, 1), 0, 1);
}

float4 ps_load(float4 pos : SV_Position) : SV_Target0 {
#if LOAD_ARRAY
  return input_color.Load(int4(int2(pos.xy), 0, 0));
#else
  return input_color.Load(int3(int2(pos.xy), 0));
#endif
}
