# P48 실기 결과 (판 2782, 맥미니 M1, 2026-11-27 03:44~03:52) — 지휘 세션 기록

결론: **판 문제(A)는 실기에서 풀렸습니다**(강제 설정 없이 4.6 코어·호환, GLSL 4.60, 확장 212개, MAX_SAMPLES 4, gate 3.0~4.6 모두 missing 없음). **공유 컨텍스트·변환 피드백·멀티샘플·컴퓨트·버퍼(64 KiB~256 MiB, 500번 반복)는 PASS**입니다. **남은 막힘은 하나의 첫 실패**입니다: `glGetTexImage`(큐브맵) 경로에서 `reject-private-escape hr=0x80070057 … 00002020 00000006 00000001`이 나오고, 이어 `reject-batch 3`, `reject-batch 4`가 찍힌 뒤 백엔드가 Failed(상태 3)로 굳어 이후 모든 자원 생성이 `reject-wgl-resource hr=0x8007000e`가 됩니다. **Blender 4.5.9(강제 설정 없음)도 정확히 같은 첫 줄에서 시작해 같은 식으로 무너집니다.**

설치: VC 30.0.2782.0, 설치 직후(풀 끈 부팅) 장치는 CM_PROB_FAILED_POST_START였고 다시 시작한 뒤 정상(2781 때와 같음). OpenGLDriverName은 드라이버 저장소의 AppleAgxOpenGL64.dll(있음). P2·P3은 돌리지 않았습니다(A가 P1으로 확인됐고, shared가 잠금 켠 상태에서 PASS).
아래는 출력 원문입니다(확장·한계값 줄은 P1a에만).

## 다음 차례에 필요한 것

1. `0x2020` private escape가 왜 `E_INVALIDARG`로 거절되는지(큐브맵·배열 층·밉 읽기의 인자? KMD 쪽 검사? UMD가 만든 인자?)를 코드로 찾아 고치기. D3D 쪽에서 같은 escape가 통과하는 경우(`measure-scene-escape hr=0 … 00002020 00000101` 기록 있음)와 무엇이 다른지 대조.
2. 한 번의 실패로 백엔드가 영구히 Failed가 되지 않게: 실패한 그 호출만 GL 오류로 돌리고 이후 호출은 계속 되게.
3. 살아 있는 BO 4096개 한도(P1b: made=4088에서 0x505, `reject-screen-create … 00001000`)를 실제 앱이 쓸 만큼 늘리기.
4. `nwgl_probe`의 cubemap 시험이 실기에서 PASS가 되게, 그리고 한 시험의 실패가 뒤 시험을 끌고 가지 않게(시험마다 새 프로세스 또는 실패 뒤 상태 회복).

## P1a: info cubemap shared xfb msaa compute (한 프로세스)

```
APPS G3 nwgl_probe p1a (2782) env "rem none" tests "info cubemap shared xfb msaa compute" in the user session, refusal trace
rc=
FILE p1a.txt 10273
FILE p1a-trace.log 9118
NWGL start arch=arm64 pid=9036 timeout_s=300
NWGL start pixelformat=75 flags=0x8225 generic=0
NWGL start core-request=4.6 ok=1 error=0x0
NWGL start core=1 version=4.6 missing_procs=-
NWGL info env MESA_GL_VERSION_OVERRIDE=- MESA_GLSL_VERSION_OVERRIDE=- APPLE_AGX_ICD_GL_CAPS=- APPLE_AGX_ICD_SERIALIZE=- icd="C:\Windows\System32\DriverStore\FileRepository\appleagxrenderadmission.arm64xwow.inf_arm64_926775a81bcfe291\AppleAgxOpenGL64.dll"
NWGL info legacy version="4.6 (Compatibility Profile) Mesa 26.3.0-devel"
NWGL info core requested=4.6 core=1 vendor="Mesa" renderer="Apple M1 (G13G)" version="4.6 (Core Profile) Mesa 26.3.0-devel" glsl="4.60" GL_MAJOR=4 GL_MINOR=6 profile_mask=0x1 flags=0x0
NWGL info ext GL_AMD_conservative_depth GL_AMD_draw_buffers_blend GL_AMD_gpu_shader_int64 GL_AMD_multi_draw_indirect GL_AMD_query_buffer_object GL_AMD_seamless_cubemap_per_texture GL_AMD_shader_stencil_export GL_AMD_shader_trinary_minmax 
NWGL info ext GL_AMD_texture_texture4 GL_AMD_vertex_shader_layer GL_AMD_vertex_shader_viewport_index GL_ANGLE_texture_compression_dxt3 GL_ANGLE_texture_compression_dxt5 GL_ARB_ES2_compatibility GL_ARB_ES3_1_compatibility GL_ARB_ES3_2_compatibility 
NWGL info ext GL_ARB_ES3_compatibility GL_ARB_arrays_of_arrays GL_ARB_base_instance GL_ARB_blend_func_extended GL_ARB_buffer_storage GL_ARB_clear_buffer_object GL_ARB_clear_texture GL_ARB_clip_control 
NWGL info ext GL_ARB_compressed_texture_pixel_storage GL_ARB_compute_shader GL_ARB_compute_variable_group_size GL_ARB_conditional_render_inverted GL_ARB_conservative_depth GL_ARB_copy_buffer GL_ARB_copy_image GL_ARB_cull_distance 
NWGL info ext GL_ARB_debug_output GL_ARB_depth_buffer_float GL_ARB_depth_clamp GL_ARB_derivative_control GL_ARB_direct_state_access GL_ARB_draw_buffers GL_ARB_draw_buffers_blend GL_ARB_draw_elements_base_vertex 
NWGL info ext GL_ARB_draw_indirect GL_ARB_draw_instanced GL_ARB_enhanced_layouts GL_ARB_explicit_attrib_location GL_ARB_explicit_uniform_location GL_ARB_fragment_coord_conventions GL_ARB_fragment_layer_viewport GL_ARB_fragment_shader 
NWGL info ext GL_ARB_framebuffer_no_attachments GL_ARB_framebuffer_object GL_ARB_framebuffer_sRGB GL_ARB_get_program_binary GL_ARB_get_texture_sub_image GL_ARB_gl_spirv GL_ARB_gpu_shader5 GL_ARB_gpu_shader_fp64 
NWGL info ext GL_ARB_gpu_shader_int64 GL_ARB_half_float_pixel GL_ARB_half_float_vertex GL_ARB_indirect_parameters GL_ARB_instanced_arrays GL_ARB_internalformat_query GL_ARB_internalformat_query2 GL_ARB_invalidate_subdata 
NWGL info ext GL_ARB_map_buffer_alignment GL_ARB_map_buffer_range GL_ARB_multi_bind GL_ARB_multi_draw_indirect GL_ARB_occlusion_query2 GL_ARB_parallel_shader_compile GL_ARB_pixel_buffer_object GL_ARB_point_sprite 
NWGL info ext GL_ARB_polygon_offset_clamp GL_ARB_program_interface_query GL_ARB_provoking_vertex GL_ARB_query_buffer_object GL_ARB_robust_buffer_access_behavior GL_ARB_robustness GL_ARB_sample_shading GL_ARB_sampler_objects 
NWGL info ext GL_ARB_seamless_cube_map GL_ARB_seamless_cubemap_per_texture GL_ARB_separate_shader_objects GL_ARB_shader_atomic_counter_ops GL_ARB_shader_atomic_counters GL_ARB_shader_ballot GL_ARB_shader_bit_encoding GL_ARB_shader_draw_parameters 
NWGL info ext GL_ARB_shader_group_vote GL_ARB_shader_image_load_store GL_ARB_shader_image_size GL_ARB_shader_objects GL_ARB_shader_precision GL_ARB_shader_stencil_export GL_ARB_shader_storage_buffer_object GL_ARB_shader_subroutine 
NWGL info ext GL_ARB_shader_texture_image_samples GL_ARB_shader_texture_lod GL_ARB_shader_viewport_layer_array GL_ARB_shading_language_420pack GL_ARB_shading_language_include GL_ARB_shading_language_packing GL_ARB_spirv_extensions GL_ARB_stencil_texturing 
NWGL info ext GL_ARB_sync GL_ARB_tessellation_shader GL_ARB_texture_barrier GL_ARB_texture_border_clamp GL_ARB_texture_buffer_object GL_ARB_texture_buffer_object_rgb32 GL_ARB_texture_buffer_range GL_ARB_texture_compression_bptc 
NWGL info ext GL_ARB_texture_compression_rgtc GL_ARB_texture_cube_map_array GL_ARB_texture_filter_anisotropic GL_ARB_texture_float GL_ARB_texture_gather GL_ARB_texture_mirror_clamp_to_edge GL_ARB_texture_multisample GL_ARB_texture_non_power_of_two 
NWGL info ext GL_ARB_texture_query_levels GL_ARB_texture_query_lod GL_ARB_texture_rectangle GL_ARB_texture_rg GL_ARB_texture_rgb10_a2ui GL_ARB_texture_stencil8 GL_ARB_texture_storage GL_ARB_texture_storage_multisample 
NWGL info ext GL_ARB_texture_swizzle GL_ARB_texture_view GL_ARB_timer_query GL_ARB_transform_feedback2 GL_ARB_transform_feedback3 GL_ARB_transform_feedback_instanced GL_ARB_transform_feedback_overflow_query GL_ARB_uniform_buffer_object 
NWGL info ext GL_ARB_vertex_array_bgra GL_ARB_vertex_array_object GL_ARB_vertex_attrib_64bit GL_ARB_vertex_attrib_binding GL_ARB_vertex_buffer_object GL_ARB_vertex_shader GL_ARB_vertex_type_10f_11f_11f_rev GL_ARB_vertex_type_2_10_10_10_rev 
NWGL info ext GL_ARB_viewport_array GL_ATI_blend_equation_separate GL_ATI_texture_float GL_EXT_EGL_image_storage GL_EXT_EGL_image_storage_compression GL_EXT_EGL_sync GL_EXT_abgr GL_EXT_blend_equation_separate 
NWGL info ext GL_EXT_debug_label GL_EXT_draw_buffers2 GL_EXT_draw_instanced GL_EXT_framebuffer_blit GL_EXT_framebuffer_multisample GL_EXT_framebuffer_multisample_blit_scaled GL_EXT_framebuffer_object GL_EXT_framebuffer_sRGB 
NWGL info ext GL_EXT_packed_depth_stencil GL_EXT_packed_float GL_EXT_pixel_buffer_object GL_EXT_polygon_offset_clamp GL_EXT_provoking_vertex GL_EXT_shader_framebuffer_fetch GL_EXT_shader_framebuffer_fetch_non_coherent GL_EXT_shader_image_load_formatted 
NWGL info ext GL_EXT_shader_integer_mix GL_EXT_texture_array GL_EXT_texture_compression_dxt1 GL_EXT_texture_compression_rgtc GL_EXT_texture_compression_s3tc GL_EXT_texture_filter_anisotropic GL_EXT_texture_integer GL_EXT_texture_sRGB 
NWGL info ext GL_EXT_texture_sRGB_R8 GL_EXT_texture_sRGB_RG8 GL_EXT_texture_sRGB_decode GL_EXT_texture_shadow_lod GL_EXT_texture_shared_exponent GL_EXT_texture_snorm GL_EXT_texture_storage GL_EXT_texture_swizzle 
NWGL info ext GL_EXT_timer_query GL_EXT_transform_feedback GL_EXT_vertex_array_bgra GL_EXT_vertex_attrib_64bit GL_IBM_multimode_draw_arrays GL_KHR_blend_equation_advanced GL_KHR_blend_equation_advanced_coherent GL_KHR_context_flush_control 
NWGL info ext GL_KHR_debug GL_KHR_no_error GL_KHR_parallel_shader_compile GL_KHR_robust_buffer_access_behavior GL_KHR_robustness GL_KHR_shader_subgroup GL_KHR_texture_compression_astc_hdr GL_KHR_texture_compression_astc_ldr 
NWGL info ext GL_KHR_texture_compression_astc_sliced_3d GL_MESA_framebuffer_flip_y GL_MESA_pack_invert GL_MESA_shader_integer_functions GL_MESA_texture_signed_rgba GL_NV_conditional_render GL_NV_copy_image GL_NV_depth_clamp 
NWGL info ext GL_NV_packed_depth_stencil GL_NV_texture_barrier GL_OES_EGL_image GL_S3_s3tc 
NWGL info extensions=212 (core list)
NWGL info limit MAX_SAMPLES=4
NWGL info limit MAX_COLOR_TEXTURE_SAMPLES=4
NWGL info limit MAX_DEPTH_TEXTURE_SAMPLES=4
NWGL info limit MAX_INTEGER_SAMPLES=4
NWGL info limit MAX_FRAMEBUFFER_SAMPLES=4
NWGL info limit MAX_TEXTURE_SIZE=16384
NWGL info limit MAX_3D_TEXTURE_SIZE=2048
NWGL info limit MAX_CUBE_MAP_TEXTURE_SIZE=16384
NWGL info limit MAX_ARRAY_TEXTURE_LAYERS=2048
NWGL info limit MAX_RENDERBUFFER_SIZE=16384
NWGL info limit MAX_FRAMEBUFFER_LAYERS=2048
NWGL info limit MAX_COLOR_ATTACHMENTS=8
NWGL info limit MAX_DRAW_BUFFERS=8
NWGL info limit MAX_VERTEX_ATTRIBS=16
NWGL info limit MAX_VERTEX_ATTRIB_STRIDE=2048
NWGL info limit MAX_TEXTURE_IMAGE_UNITS=16
NWGL info limit MAX_VERTEX_TEXTURE_IMAGE_UNITS=16
NWGL info limit MAX_COMBINED_TEXTURE_IMAGE_UNITS=80
NWGL info limit MAX_UNIFORM_BLOCK_SIZE=65536
NWGL info limit MAX_VERTEX_UNIFORM_BLOCKS=15
NWGL info limit MAX_COMBINED_UNIFORM_BLOCKS=75
NWGL info limit UNIFORM_BUFFER_OFFSET_ALIGNMENT=16
NWGL info limit MAX_SHADER_STORAGE_BLOCK_SIZE=134217728
NWGL info limit MAX_SHADER_STORAGE_BUFFER_BINDINGS=80
NWGL info limit MAX_TEXTURE_BUFFER_SIZE=268435456
NWGL info limit MAX_IMAGE_UNITS=256
NWGL info limit MAX_TRANSFORM_FEEDBACK_BUFFERS=4
NWGL info limit MAX_TRANSFORM_FEEDBACK_SEPARATE_COMPONENTS=128
NWGL info limit MAX_TRANSFORM_FEEDBACK_INTERLEAVED_COMPONENTS=128
NWGL info limit MAX_GEOMETRY_OUTPUT_VERTICES=256
NWGL info limit MAX_TESS_GEN_LEVEL=64
NWGL info limit MAX_VIEWPORTS=16
NWGL info limit MAX_COMPUTE_WORK_GROUP_INVOCATIONS=1024
NWGL info limit MAX_COMPUTE_SHARED_MEMORY_SIZE=32768
NWGL info limit MAX_COMPUTE_WORK_GROUP_COUNT=65535,65535,65535 MAX_COMPUTE_WORK_GROUP_SIZE=1024,1024,1024
NWGL info gate=3.0 missing=-
NWGL info gate=3.1 missing=-
NWGL info gate=3.2 missing=-
NWGL info gate=3.3 missing=-
NWGL info gate=4.0 missing=-
NWGL info gate=4.1 missing=-
NWGL info gate=4.2 missing=-
NWGL info gate=4.3 missing=-
NWGL info gate=4.4 missing=-
NWGL info gate=4.5 missing=-
NWGL info gate=4.6 missing=-
NWGL info version="4.6 (Core Profile) Mesa 26.3.0-devel" glsl="4.60" GL_MAJOR=4 GL_MINOR=6 profile_mask=0x1 override=0 result=PASS
NWGL cubemap step=gettexteximage gl_error=0x505
NWGL cubemap status=0x8cd5 read=0.000,0.000,0.000,0.000 matches_clear=0 gl_errors=1 result=FAIL
NWGL shared contexts wanted=24 made=0 current_fail=0 first_failure=0 error=0
NWGL shared step=window wnd=1 dc=1 setpixelformat=1 error=0
NWGL shared step=create ctx=0 error=0
NWGL shared result=FAIL
NWGL xfb step=tfb-buffer gl_error=0x505
NWGL xfb step=disable-rasterizer-discard gl_error=0x505
NWGL xfb step=readback gl_error=0x501
NWGL xfb enable=0x0 disable=0x505 generated=0 written=0 v0=0.0,0.0,0.0,0.0 v3=0.0,0.0,0.0,0.0 values=0
NWGL xfb step=overflow-query gl_error=0x505
NWGL xfb overflow_query overflowed=0 gl_error=0x505
NWGL xfb overflow_ext=1 gl_errors=4 result=FAIL
NWGL msaa step=msaa-draw gl_error=0x506
NWGL msaa step=resolve gl_error=0x506
NWGL msaa step=readpixels gl_error=0x506
NWGL msaa max_samples=4 status=0x8cd6 samples=0 resolve=0x506 centre=0,0,0,0 corner=0,0,0,0 edge_mixed=9
NWGL msaa gl_errors=3 result=FAIL
NWGL compute step=dispatch gl_error=0x505
NWGL compute step=readback gl_error=0x501
NWGL compute dispatch=0x505 v0=0 v255=0 wrong=256
NWGL compute gl_errors=2 result=FAIL
NWGL summary info=PASS cubemap=FAIL shared=FAIL xfb=FAIL msaa=FAIL compute=FAIL passed=1 failed=5
OUTLINES 105
---- TRACE
measure-wgl-p48 hr=0x00000000 00000001 00000001 00000001
measure-wgl-callbacks hr=0x00000000 00000001 00000001 00000001 00000001 00000001 00000001
measure-wgl-serial-create hr=0x00000000 00000001 00000001 00000001 00000000 00000000 00000001
measure-wgl-serial-create hr=0x00000000 00000002 00000002 00000002 00000000 00000000 00000001
measure-wgl-serial-create hr=0x00000000 00000003 00000003 00000003 00000000 00000000 00000001
measure-wgl-serial-destroy hr=0x00000000 00000002 00000003 00000003 00000000 00000000 00000001
measure-wgl-serial-destroy hr=0x00000000 00000001 00000003 00000003 00000000 00000000 00000001
reject-private-escape hr=0x80070057 00000001 80070057 00000001 00000001 00002020 00000006 00000001
reject-batch hr=0x80004005 00000003 000003f5 00000000 00000101
reject-batch hr=0x80004005 00000004 000404a4 00000000 00000000
reject-wgl-resource hr=0x8007000e 00005100 00000040 00010001 00000001 00000400 02000000 00000003 0000001f 0000000f
reject-wgl-resource hr=0x8007000e 00005100 00000020 00010001 00000001 00000400 02000000 00000003 0000001e 0000000f
reject-wgl-resource hr=0x8007000e 00005402 00000040 00010040 04000001 0000000a 00000000 00000003 0000001e 0000000f
reject-wgl-resource hr=0x8007000e 00005100 00000018 00010001 00000001 00000010 00000000 00000003 0000001e 0000000f
reject-wgl-resource hr=0x8007000e 00005402 00000040 00010040 00000001 0000000a 00000000 00000003 0000001e 0000000f
reject-wgl-resource hr=0x8007000e 00005100 00000400 00010001 00000001 00004000 02000000 00000003 0000001e 0000000f
TRACELINES 16
APPS G3 DONE
```

## P1c: shared xfb msaa compute (cubemap 없이, 한 프로세스)

```
APPS G3 nwgl_probe p1c (2782) env "rem none" tests "shared xfb msaa compute" in the user session, refusal trace
FILE p1c.txt 1360
FILE p1c-trace.log 30145
NWGL start arch=arm64 pid=9636 timeout_s=300
NWGL start pixelformat=75 flags=0x8225 generic=0
NWGL start core-request=4.6 ok=1 error=0x0
NWGL start core=1 version=4.6 missing_procs=-
NWGL shared contexts wanted=24 made=24 current_fail=0 first_failure=-1 error=0
NWGL shared step=window wnd=1 dc=1 setpixelformat=1 error=0
NWGL shared step=create ctx=1 error=203
NWGL shared step=current-main-thread ok=1 error=203 restore=1 restore_error=203
NWGL shared step=worker-current started=1 current=1 error=0
NWGL shared step=worker main_fence_wait=0x911a main_buffer_verify=1 program=1 worker_allocs_failed=0 main_allocs_failed=0 worker_gl_error=0x0 done=1
NWGL shared step=main-uses-worker fence_wait=0x911a buffer_verify=1 centre=255,0,255,255 gl_error=0x0
NWGL shared step=cleanup delete=1 error=0
NWGL shared failed_checks=0 result=PASS
NWGL xfb enable=0x0 disable=0x0 generated=4 written=4 v0=0.0,1.0,2.0,3.0 v3=3.0,1.0,2.0,3.0 values=1
NWGL xfb overflow_query overflowed=1 gl_error=0x0
NWGL xfb overflow_ext=1 gl_errors=0 result=PASS
NWGL msaa max_samples=4 status=0x8cd5 samples=4 resolve=0x0 centre=0,255,0,255 corner=0,0,255,255 edge_mixed=2
NWGL msaa gl_errors=0 result=PASS
NWGL compute dispatch=0x0 v0=1 v255=766 wrong=0
NWGL compute gl_errors=0 result=PASS
NWGL summary shared=PASS xfb=PASS msaa=PASS compute=PASS passed=4 failed=0
OUTLINES 21
---- TRACE
measure-wgl-p48 hr=0x00000000 00000001 00000001 00000001
measure-wgl-callbacks hr=0x00000000 00000001 00000001 00000001 00000001 00000001 00000001
measure-wgl-serial-create hr=0x00000000 00000001 00000001 00000001 00000000 00000000 00000001
measure-wgl-serial-create hr=0x00000000 00000002 00000002 00000002 00000000 00000000 00000001
measure-wgl-serial-create hr=0x00000000 00000003 00000003 00000003 00000000 00000000 00000001
measure-wgl-serial-destroy hr=0x00000000 00000002 00000003 00000003 00000000 00000000 00000001
measure-wgl-serial-destroy hr=0x00000000 00000001 00000003 00000003 00000000 00000000 00000001
measure-wgl-serial-create hr=0x00000000 00000002 00000003 00000004 00000000 00000000 00000001
measure-wgl-serial-create hr=0x00000000 00000003 00000003 00000005 00000000 00000000 00000001
measure-wgl-serial-destroy hr=0x00000000 00000002 00000003 00000005 00000000 00000000 00000001
measure-wgl-serial-create hr=0x00000000 00000003 00000003 00000006 00000000 00000000 00000001
measure-wgl-serial-create hr=0x00000000 00000004 00000004 00000007 00000000 00000000 00000001
measure-wgl-serial-destroy hr=0x00000000 00000003 00000004 00000007 00000000 00000000 00000001
measure-wgl-serial-create hr=0x00000000 00000004 00000004 00000008 00000000 00000000 00000001
measure-wgl-serial-create hr=0x00000000 00000005 00000005 00000009 00000000 00000000 00000001
measure-wgl-serial-destroy hr=0x00000000 00000004 00000005 00000009 00000000 00000000 00000001
measure-wgl-serial-create hr=0x00000000 00000005 00000005 0000000a 00000000 00000000 00000001
measure-wgl-serial-create hr=0x00000000 00000006 00000006 0000000b 00000000 00000000 00000001
measure-wgl-serial-destroy hr=0x00000000 00000005 00000006 0000000b 00000000 00000000 00000001
measure-wgl-serial-create hr=0x00000000 00000006 00000006 0000000c 00000000 00000000 00000001
measure-wgl-serial-create hr=0x00000000 00000007 00000007 0000000d 00000000 00000000 00000001
measure-wgl-serial-destroy hr=0x00000000 00000006 00000007 0000000d 00000000 00000000 00000001
measure-wgl-serial-create hr=0x00000000 00000007 00000007 0000000e 00000000 00000000 00000001
measure-wgl-serial-create hr=0x00000000 00000008 00000008 0000000f 00000000 00000000 00000001
measure-wgl-serial-destroy hr=0x00000000 00000007 00000008 0000000f 00000000 00000000 00000001
measure-wgl-serial-create hr=0x00000000 00000008 00000008 00000010 00000000 00000000 00000001
measure-wgl-serial-create hr=0x00000000 00000009 00000009 00000011 00000000 00000000 00000001
measure-wgl-serial-destroy hr=0x00000000 00000008 00000009 00000011 00000000 00000000 00000001
measure-wgl-serial-create hr=0x00000000 00000009 00000009 00000012 00000000 00000000 00000001
measure-wgl-serial-create hr=0x00000000 0000000a 0000000a 00000013 00000000 00000000 00000001
TRACELINES 106
APPS G3 DONE
```

## P1b: buffers

```
APPS G3 nwgl_probe p1b (2782) env "rem none" tests "buffers" in the user session, refusal trace
rc=
FILE p1b.txt 1132
FILE p1b-trace.log 2205
NWGL start arch=arm64 pid=9816 timeout_s=300
NWGL start pixelformat=75 flags=0x8225 generic=0
NWGL start core-request=4.6 ok=1 error=0x0
NWGL start core=1 version=4.6 missing_procs=-
NWGL buffers size=65536 data=0x0 size_got=65536 sub=0x0 map=1 map_error=0x0 verify=1 ok=1
NWGL buffers size=262144 data=0x0 size_got=262144 sub=0x0 map=1 map_error=0x0 verify=1 ok=1
NWGL buffers size=1048576 data=0x0 size_got=1048576 sub=0x0 map=1 map_error=0x0 verify=1 ok=1
NWGL buffers size=4194304 data=0x0 size_got=4194304 sub=0x0 map=1 map_error=0x0 verify=1 ok=1
NWGL buffers size=16777216 data=0x0 size_got=16777216 sub=0x0 map=1 map_error=0x0 verify=1 ok=1
NWGL buffers size=67108864 data=0x0 size_got=67108864 sub=0x0 map=1 map_error=0x0 verify=1 ok=1
NWGL buffers size=268435456 data=0x0 size_got=268435456 sub=0x0 map=1 map_error=0x0 verify=1 ok=1
NWGL buffers ubo data=0x0 size_got=65536 sub=0x0 bind=0x0
NWGL buffers churn cycles=500 first_failure=-1
NWGL buffers live wanted=5000 made=4088 first_failure=4088 error=0x505
NWGL buffers failed_checks=1 gl_errors=0 result=FAIL
NWGL summary buffers=FAIL passed=0 failed=1
OUTLINES 16
---- TRACE
measure-wgl-p48 hr=0x00000000 00000001 00000001 00000001
measure-wgl-callbacks hr=0x00000000 00000001 00000001 00000001 00000001 00000001 00000001
measure-wgl-serial-create hr=0x00000000 00000001 00000001 00000001 00000000 00000000 00000001
measure-wgl-serial-create hr=0x00000000 00000002 00000002 00000002 00000000 00000000 00000001
measure-wgl-serial-create hr=0x00000000 00000003 00000003 00000003 00000000 00000000 00000001
measure-wgl-serial-destroy hr=0x00000000 00000002 00000003 00000003 00000000 00000000 00000001
measure-wgl-serial-destroy hr=0x00000000 00000001 00000003 00000003 00000000 00000000 00000001
reject-screen-create hr=0x80004005 00001000 00000001 00010000 00000000 00000000 00000000 0000000f
reject-batch hr=0x80004005 00000005 00000005 00000010 00001001
reject-wgl-resource hr=0x8007000e 00005100 00010000 00010001 00000001 00000010 00000000 00000002 00001000 00000000
TRACELINES 10
APPS G3 DONE
```

## B13: Blender 4.5.9, 강제 설정 없음 (300초 뒤에도 실행 중, 창 제목 없음, cpu 2초, 출력 파일은 Blender가 잡고 있어 못 읽음, blender.crash.txt 생김)

```
APPS B13 BLENDER 4.5.9 GUI (2782 OpenGL ICD, no override): user session, GPU info, screenshot, quit; refusal trace
FILE b13-out.txt 239299
FILE b13-trace.log 333595
FILE b3-shot.png 
B13 STILL RUNNING cpu_s=2 ws_mb=89 title= responding=True
"1"개의 인수가 있는 "ReadLines"을(를) 호출하는 동안 예외가 발생했습니다. "'C:\NWOAS\apps\b13-out.txt' 파일은 다른 프로
세스에서 사용 중이므로 프로세스에서 액세스할 수 없습니다."
위치 줄:1 문자:199
 
B13 out lines=0
B13 crashfile=True
T reject-private-escape hr=0x80070057 00000001 80070057 00000001 00000001 00002020 00000006 00000001
T reject-batch hr=0x80004005 00000003 000003f5 00000000 00000101
T reject-batch hr=0x80004005 00000004 000404a4 00000000 00000000
T reject-wgl-resource hr=0x8007000e 00005100 00000010 00010001 00000001 00000010 00000000 00000003 00000027 00000014
T reject-wgl-resource hr=0x8007000e 00005100 00400000 00010001 00000001 00000010 02000000 00000003 00000027 00000014
T reject-wgl-resource hr=0x8007000e 00005100 00400000 00010001 00000001 00000010 02000000 00000003 00000027 00000014
T reject-wgl-resource hr=0x8007000e 00005100 00010000 00010001 00000001 00004000 02000000 00000003 00000027 00000014
T reject-wgl-resource hr=0x8007000e 00005100 00010000 00010001 00000001 00004000 02000000 00000003 00000027 00000014
T reject-wgl-resource hr=0x8007000e 00005100 00010000 00010001 00000001 00004000 02000000 00000003 00000027 00000014
T reject-wgl-resource hr=0x8007000e 00005100 00010000 00010001 00000001 00004000 02000000 00000003 00000027 00000014
T reject-wgl-resource hr=0x8007000e 00011a02 00000780 000103f1 01000001 0000000a 00000000 00000003 00000026 00000014
T reject-wgl-resource hr=0x8007000e 00005100 00000010 00010001 00000001 00000010 00000000 00000003 00000026 00000014
T reject-wgl-resource hr=0x8007000e 00005100 00400000 00010001 00000001 00000010 02000000 00000003 00000026 00000014
T reject-wgl-resource hr=0x8007000e 00005100 00400000 00010001 00000001 00000010 02000000 00000003 00000026 00000014
REJECTLINES 14
B13 KILLED LEFTOVER BLENDER
APPS B13 DONE
```
