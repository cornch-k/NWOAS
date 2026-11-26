/* NWOAS P48: OpenGL probe for the ARM64 OpenGL ICD (AppleAgxOpenGL64.dll), one run gives every line the
 * hardware verdict needs. Through Microsoft's opengl32.dll, so through whatever ICD the adapter registers.
 *
 * Usage: nwgl_probe.exe [test ...] [--timeout seconds]
 *   tests (default: all, in this order): info buffers cubemap shared xfb msaa compute
 * Every test ends with one line
 *   NWGL <test> ... result=PASS|FAIL
 * and a failing (or faulting) test does not stop the next one. The last line is
 *   NWGL summary info=PASS|FAIL ... passed=N failed=M
 * A watchdog ends the process after --timeout seconds (default 300) with "NWGL watchdog ...".
 * Output is ASCII. Exit code 0 only when every test passed.
 *
 *   info     strings, profile, GLSL, the whole extension list, main limits, and for every version 3.0..4.6
 *            the extensions Mesa's version.c requires that this driver does not list. PASS: a core context
 *            of 4.3 or higher and GLSL 4.30 or higher without MESA_GL_VERSION_OVERRIDE /
 *            MESA_GLSL_VERSION_OVERRIDE in the environment.
 *   buffers  glBufferData / glBufferSubData / glMapBufferRange / glGetBufferSubData at 64 KiB .. 256 MiB,
 *            a 64 KiB uniform buffer (Blender's failing call), 500 create/delete cycles and 5000 live 64 KiB
 *            buffers (more than the 4096 allocations one umd_* device holds), glGetError after each step.
 *   cubemap  Blender's start-up check (detect_mip_render_workaround): an RGBA16F 2x2 cube map with two
 *            levels, level 1 attached layered to a framebuffer, cleared, read back with glGetTexImage.
 *   shared   24 extra contexts sharing the main one (the draw hook had room for 16 per process); then
 *            Blender's secondary context: a hidden STATIC window, wglCreateContextAttribsARB with the main
 *            context as share context, made current on the main thread and back (GetLastError printed),
 *            then current on a worker thread that waits for the main thread's fence, reads the main
 *            thread's buffer, creates a buffer and a program and a fence; meanwhile both threads allocate
 *            300 buffers each at the same time; the main thread then waits for the worker's fence
 *            (glClientWaitSync) and draws with the worker's program and reads the worker's buffer.
 *   xfb      transform feedback of 4 points with GL_RASTERIZER_DISCARD, GL_PRIMITIVES_GENERATED and
 *            GL_TRANSFORM_FEEDBACK_PRIMITIVES_WRITTEN; with ARB_transform_feedback_overflow_query, an
 *            overflowing capture.
 *   msaa     a 4x multisampled framebuffer: GL_SAMPLES, clear, triangle, resolve with glBlitFramebuffer,
 *            centre / corner / partially covered edge pixels.
 *   compute  a compute shader writes 256 values into a shader storage buffer (GL 4.3).
 * Run it in the logged-in user's session (prlctl exec --current-user ... in the builder VM; P47: in the
 * SYSTEM session ChoosePixelFormat faulted inside ntdll on the Parallels VM). */
#include <windows.h>
#include <GL/gl.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef char GLchar;
typedef ptrdiff_t GLsizeiptr;
typedef ptrdiff_t GLintptr;
typedef unsigned long long GLuint64;
typedef long long GLint64;
typedef struct __GLsync *GLsync;

#define WGL_CONTEXT_MAJOR_VERSION_ARB 0x2091
#define WGL_CONTEXT_MINOR_VERSION_ARB 0x2092
#define WGL_CONTEXT_PROFILE_MASK_ARB 0x9126
#define WGL_CONTEXT_CORE_PROFILE_BIT_ARB 0x00000001
#define GL_SHADING_LANGUAGE_VERSION 0x8B8C
#define GL_NUM_EXTENSIONS 0x821D
#define GL_MAJOR_VERSION 0x821B
#define GL_MINOR_VERSION 0x821C
#define GL_CONTEXT_FLAGS 0x821E
#define GL_CONTEXT_PROFILE_MASK 0x9126
#define GL_MAX_SAMPLES 0x8D57
#define GL_MAX_COLOR_TEXTURE_SAMPLES 0x910E
#define GL_MAX_DEPTH_TEXTURE_SAMPLES 0x910F
#define GL_MAX_INTEGER_SAMPLES 0x9110
#define GL_MAX_3D_TEXTURE_SIZE 0x8073
#define GL_MAX_ARRAY_TEXTURE_LAYERS 0x88FF
#define GL_MAX_CUBE_MAP_TEXTURE_SIZE 0x851C
#define GL_MAX_RENDERBUFFER_SIZE 0x84E8
#define GL_MAX_COLOR_ATTACHMENTS 0x8CDF
#define GL_MAX_DRAW_BUFFERS 0x8824
#define GL_MAX_UNIFORM_BLOCK_SIZE 0x8A30
#define GL_MAX_VERTEX_UNIFORM_BLOCKS 0x8A2B
#define GL_MAX_COMBINED_UNIFORM_BLOCKS 0x8A2E
#define GL_UNIFORM_BUFFER_OFFSET_ALIGNMENT 0x8A34
#define GL_MAX_SHADER_STORAGE_BLOCK_SIZE 0x90DE
#define GL_MAX_SHADER_STORAGE_BUFFER_BINDINGS 0x90DD
#define GL_MAX_TEXTURE_BUFFER_SIZE 0x8C2B
#define GL_MAX_COMPUTE_WORK_GROUP_INVOCATIONS 0x90EB
#define GL_MAX_COMPUTE_SHARED_MEMORY_SIZE 0x8262
#define GL_MAX_COMPUTE_WORK_GROUP_COUNT 0x91BE
#define GL_MAX_COMPUTE_WORK_GROUP_SIZE 0x91BF
#define GL_MAX_TRANSFORM_FEEDBACK_BUFFERS 0x8E70
#define GL_MAX_TRANSFORM_FEEDBACK_SEPARATE_COMPONENTS 0x8C80
#define GL_MAX_TRANSFORM_FEEDBACK_INTERLEAVED_COMPONENTS 0x8C8A
#define GL_MAX_VERTEX_ATTRIBS 0x8869
#define GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS 0x8B4D
#define GL_MAX_TEXTURE_IMAGE_UNITS 0x8872
#define GL_MAX_VERTEX_TEXTURE_IMAGE_UNITS 0x8B4C
#define GL_MAX_VIEWPORTS 0x825B
#define GL_MAX_VERTEX_ATTRIB_STRIDE 0x82E5
#define GL_MAX_IMAGE_UNITS 0x8F38
#define GL_MAX_GEOMETRY_OUTPUT_VERTICES 0x8DE0
#define GL_MAX_TESS_GEN_LEVEL 0x8E7E
#define GL_MAX_FRAMEBUFFER_LAYERS 0x9317
#define GL_MAX_FRAMEBUFFER_SAMPLES 0x9318
#define GL_ARRAY_BUFFER 0x8892
#define GL_UNIFORM_BUFFER 0x8A11
#define GL_SHADER_STORAGE_BUFFER 0x90D2
#define GL_TRANSFORM_FEEDBACK_BUFFER 0x8C8E
#define GL_STATIC_DRAW 0x88E4
#define GL_STREAM_DRAW 0x88E0
#define GL_DYNAMIC_DRAW 0x88E8
#define GL_DYNAMIC_COPY 0x88EA
#define GL_STATIC_READ 0x88E5
#define GL_MAP_READ_BIT 0x0001
#define GL_MAP_WRITE_BIT 0x0002
#define GL_MAP_INVALIDATE_RANGE_BIT 0x0004
#define GL_BUFFER_SIZE 0x8764
#define GL_SYNC_GPU_COMMANDS_COMPLETE 0x9117
#define GL_SYNC_FLUSH_COMMANDS_BIT 0x00000001
#define GL_ALREADY_SIGNALED 0x911A
#define GL_TIMEOUT_EXPIRED 0x911B
#define GL_CONDITION_SATISFIED 0x911C
#define GL_WAIT_FAILED 0x911D
#define GL_TIMEOUT_IGNORED 0xFFFFFFFFFFFFFFFFull
#define GL_FRAMEBUFFER 0x8D40
#define GL_READ_FRAMEBUFFER 0x8CA8
#define GL_DRAW_FRAMEBUFFER 0x8CA9
#define GL_RENDERBUFFER 0x8D41
#define GL_COLOR_ATTACHMENT0 0x8CE0
#define GL_FRAMEBUFFER_COMPLETE 0x8CD5
#define GL_RGBA8 0x8058
#define GL_SAMPLES 0x80A9
#define GL_TEXTURE_CUBE_MAP 0x8513
#define GL_TEXTURE_CUBE_MAP_POSITIVE_X 0x8515
#define GL_RGBA16F 0x881A
#define GL_TEXTURE_BASE_LEVEL 0x813C
#define GL_TEXTURE_MAX_LEVEL 0x813D
#define GL_VERTEX_SHADER 0x8B31
#define GL_FRAGMENT_SHADER 0x8B30
#define GL_COMPUTE_SHADER 0x91B9
#define GL_COMPILE_STATUS 0x8B81
#define GL_LINK_STATUS 0x8B82
#define GL_RASTERIZER_DISCARD 0x8C89
#define GL_INTERLEAVED_ATTRIBS 0x8C8C
#define GL_PRIMITIVES_GENERATED 0x8C87
#define GL_TRANSFORM_FEEDBACK_PRIMITIVES_WRITTEN 0x8C88
#define GL_QUERY_RESULT 0x8866
#define GL_TRANSFORM_FEEDBACK_OVERFLOW 0x82EC
#define GL_ALL_BARRIER_BITS 0xFFFFFFFFu

/* every entry point past OpenGL 1.1, loaded with wglGetProcAddress */
#define GL_FUNCS(X)                                                                                         \
  X(const GLubyte *, glGetStringi, (GLenum, GLuint))                                                        \
  X(void, glGetInteger64v, (GLenum, GLint64 *))                                                             \
  X(void, glGetIntegeri_v, (GLenum, GLuint, GLint *))                                                       \
  X(void, glGenBuffers, (GLsizei, GLuint *))                                                                \
  X(void, glDeleteBuffers, (GLsizei, const GLuint *))                                                       \
  X(void, glBindBuffer, (GLenum, GLuint))                                                                   \
  X(void, glBindBufferBase, (GLenum, GLuint, GLuint))                                                       \
  X(void, glBufferData, (GLenum, GLsizeiptr, const void *, GLenum))                                         \
  X(void, glBufferSubData, (GLenum, GLintptr, GLsizeiptr, const void *))                                    \
  X(void, glGetBufferSubData, (GLenum, GLintptr, GLsizeiptr, void *))                                       \
  X(void *, glMapBufferRange, (GLenum, GLintptr, GLsizeiptr, GLbitfield))                                   \
  X(GLboolean, glUnmapBuffer, (GLenum))                                                                     \
  X(void, glGetBufferParameteriv, (GLenum, GLenum, GLint *))                                                \
  X(void, glGenFramebuffers, (GLsizei, GLuint *))                                                           \
  X(void, glDeleteFramebuffers, (GLsizei, const GLuint *))                                                  \
  X(void, glBindFramebuffer, (GLenum, GLuint))                                                              \
  X(void, glGenRenderbuffers, (GLsizei, GLuint *))                                                          \
  X(void, glDeleteRenderbuffers, (GLsizei, const GLuint *))                                                 \
  X(void, glBindRenderbuffer, (GLenum, GLuint))                                                             \
  X(void, glRenderbufferStorage, (GLenum, GLenum, GLsizei, GLsizei))                                        \
  X(void, glRenderbufferStorageMultisample, (GLenum, GLsizei, GLenum, GLsizei, GLsizei))                    \
  X(void, glFramebufferRenderbuffer, (GLenum, GLenum, GLenum, GLuint))                                      \
  X(void, glFramebufferTexture, (GLenum, GLenum, GLuint, GLint))                                            \
  X(GLenum, glCheckFramebufferStatus, (GLenum))                                                             \
  X(void, glBlitFramebuffer, (GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLbitfield, GLenum))  \
  X(GLuint, glCreateShader, (GLenum))                                                                       \
  X(void, glShaderSource, (GLuint, GLsizei, const GLchar *const *, const GLint *))                          \
  X(void, glCompileShader, (GLuint))                                                                        \
  X(void, glGetShaderiv, (GLuint, GLenum, GLint *))                                                         \
  X(void, glGetShaderInfoLog, (GLuint, GLsizei, GLsizei *, GLchar *))                                       \
  X(void, glDeleteShader, (GLuint))                                                                         \
  X(GLuint, glCreateProgram, (void))                                                                        \
  X(void, glAttachShader, (GLuint, GLuint))                                                                 \
  X(void, glLinkProgram, (GLuint))                                                                          \
  X(void, glGetProgramiv, (GLuint, GLenum, GLint *))                                                        \
  X(void, glGetProgramInfoLog, (GLuint, GLsizei, GLsizei *, GLchar *))                                      \
  X(void, glUseProgram, (GLuint))                                                                           \
  X(void, glDeleteProgram, (GLuint))                                                                        \
  X(void, glTransformFeedbackVaryings, (GLuint, GLsizei, const GLchar *const *, GLenum))                    \
  X(void, glGenVertexArrays, (GLsizei, GLuint *))                                                           \
  X(void, glBindVertexArray, (GLuint))                                                                      \
  X(void, glDeleteVertexArrays, (GLsizei, const GLuint *))                                                  \
  X(void, glVertexAttribPointer, (GLuint, GLint, GLenum, GLboolean, GLsizei, const void *))                 \
  X(void, glEnableVertexAttribArray, (GLuint))                                                              \
  X(GLsync, glFenceSync, (GLenum, GLbitfield))                                                              \
  X(GLenum, glClientWaitSync, (GLsync, GLbitfield, GLuint64))                                               \
  X(void, glWaitSync, (GLsync, GLbitfield, GLuint64))                                                       \
  X(void, glDeleteSync, (GLsync))                                                                           \
  X(void, glBeginTransformFeedback, (GLenum))                                                               \
  X(void, glEndTransformFeedback, (void))                                                                   \
  X(void, glGenQueries, (GLsizei, GLuint *))                                                                \
  X(void, glDeleteQueries, (GLsizei, const GLuint *))                                                       \
  X(void, glBeginQuery, (GLenum, GLuint))                                                                   \
  X(void, glEndQuery, (GLenum))                                                                             \
  X(void, glGetQueryObjectuiv, (GLuint, GLenum, GLuint *))                                                  \
  X(void, glDispatchCompute, (GLuint, GLuint, GLuint))                                                      \
  X(void, glMemoryBarrier, (GLbitfield))

#define X(ret, name, params)                                                                                \
  typedef ret(APIENTRY *PFN_##name) params;                                                                 \
  static PFN_##name p_##name;
GL_FUNCS(X)
#undef X
typedef HGLRC(WINAPI *PFN_CREATECTX)(HDC, HGLRC, const int *);
static PFN_CREATECTX p_wglCreateContextAttribsARB;

static HWND g_wnd;
static HDC g_dc;
static HGLRC g_legacy, g_ctx;
static int g_format, g_major, g_minor, g_core;
static PIXELFORMATDESCRIPTOR g_pfd;
static char g_legacy_version[160] = "-", g_legacy_ext[16384] = "";
static const char *g_test = "start";
static const char *g_step = "start";
static int g_errors;

static void clean(char *s) {
  for (; *s; ++s)
    if ((unsigned char)*s < 0x20 || (unsigned char)*s > 0x7e || *s == '"') *s = (*s == '"') ? '\'' : ' ';
}

static void gl_string(char *dst, size_t size, GLenum name) {
  const char *s = (const char *)glGetString(name);
  snprintf(dst, size, "%s", s ? s : "(null)");
  clean(dst);
}

/* glGetError after one step: prints and counts every pending error */
static GLenum check(const char *step) {
  GLenum first = GL_NO_ERROR, e;
  int n = 0;
  while ((e = glGetError()) != GL_NO_ERROR && n++ < 8) {
    if (first == GL_NO_ERROR) first = e;
    printf("NWGL %s step=%s gl_error=0x%x\n", g_test, step, e);
    ++g_errors;
  }
  return first;
}

static void drain(void) {
  int n = 0;
  while (glGetError() != GL_NO_ERROR && n++ < 16) {
  }
}

static int missing_procs(const char *names) {
  /* names: space-separated p_ pointers checked by the caller; this only prints */
  printf("NWGL %s missing_procs=\"%s\"\n", g_test, names);
  return 1;
}

static GLuint shader(GLenum type, const char *src) {
  GLuint s = p_glCreateShader(type);
  GLint ok = 0;
  p_glShaderSource(s, 1, &src, NULL);
  p_glCompileShader(s);
  p_glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
  if (!ok) {
    char log[512] = {0};
    p_glGetShaderInfoLog(s, sizeof(log) - 1, NULL, log);
    clean(log);
    printf("NWGL %s step=compile type=0x%x log=\"%s\"\n", g_test, type, log);
    p_glDeleteShader(s);
    return 0;
  }
  return s;
}

/* vs/fs (fs may be NULL) or a compute shader (cs); varyings for transform feedback */
static GLuint program(const char *vs, const char *fs, const char *cs, const char *varying) {
  GLuint p = p_glCreateProgram(), a = 0, b = 0;
  GLint ok = 0;
  if (cs) {
    if (!(a = shader(GL_COMPUTE_SHADER, cs))) return 0;
  } else {
    if (!(a = shader(GL_VERTEX_SHADER, vs))) return 0;
    if (fs && !(b = shader(GL_FRAGMENT_SHADER, fs))) return 0;
  }
  p_glAttachShader(p, a);
  if (b) p_glAttachShader(p, b);
  if (varying) p_glTransformFeedbackVaryings(p, 1, &varying, GL_INTERLEAVED_ATTRIBS);
  p_glLinkProgram(p);
  p_glGetProgramiv(p, GL_LINK_STATUS, &ok);
  p_glDeleteShader(a);
  if (b) p_glDeleteShader(b);
  if (!ok) {
    char log[512] = {0};
    p_glGetProgramInfoLog(p, sizeof(log) - 1, NULL, log);
    clean(log);
    printf("NWGL %s step=link log=\"%s\"\n", g_test, log);
    p_glDeleteProgram(p);
    return 0;
  }
  return p;
}

static const char *k_vs =
    "#version 330 core\n"
    "layout(location = 0) in vec2 position;\n"
    "void main() { gl_Position = vec4(position, 0.0, 1.0); }\n";
static const char *k_fs_green =
    "#version 330 core\n"
    "layout(location = 0) out vec4 color;\n"
    "void main() { color = vec4(0.0, 1.0, 0.0, 1.0); }\n";
static const char *k_fs_magenta =
    "#version 330 core\n"
    "layout(location = 0) out vec4 color;\n"
    "void main() { color = vec4(1.0, 0.0, 1.0, 1.0); }\n";

/* a 64x64 RGBA8 framebuffer object (single sample unless samples > 1) */
static GLuint framebuffer(int samples, GLuint *rb_out) {
  GLuint fbo = 0, rb = 0;
  p_glGenFramebuffers(1, &fbo);
  p_glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  p_glGenRenderbuffers(1, &rb);
  p_glBindRenderbuffer(GL_RENDERBUFFER, rb);
  if (samples > 1)
    p_glRenderbufferStorageMultisample(GL_RENDERBUFFER, samples, GL_RGBA8, 64, 64);
  else
    p_glRenderbufferStorage(GL_RENDERBUFFER, GL_RGBA8, 64, 64);
  p_glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, rb);
  *rb_out = rb;
  return fbo;
}

/* one triangle (-0.5,-0.5) (0.5,-0.5) (0,0.5) with the bound program */
static void triangle(GLuint *vao, GLuint *vbo) {
  static const float v[] = {-0.5f, -0.5f, 0.5f, -0.5f, 0.0f, 0.5f};
  p_glGenVertexArrays(1, vao);
  p_glBindVertexArray(*vao);
  p_glGenBuffers(1, vbo);
  p_glBindBuffer(GL_ARRAY_BUFFER, *vbo);
  p_glBufferData(GL_ARRAY_BUFFER, sizeof(v), v, GL_STATIC_DRAW);
  p_glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), NULL);
  p_glEnableVertexAttribArray(0);
  glDrawArrays(GL_TRIANGLES, 0, 3);
}

static int has_ext_in(const char *list, const char *name) {
  size_t n = strlen(name);
  for (const char *p = list; (p = strstr(p, name)) != NULL; p += n)
    if ((p == list || p[-1] == ' ') && (p[n] == ' ' || p[n] == 0)) return 1;
  return 0;
}

static char g_core_ext[32768];
static void collect_core_extensions(void) {
  GLint n = 0;
  size_t used = 0;
  g_core_ext[0] = 0;
  if (!p_glGetStringi) return;
  glGetIntegerv(GL_NUM_EXTENSIONS, &n);
  for (GLint i = 0; i < n; ++i) {
    const char *e = (const char *)p_glGetStringi(GL_EXTENSIONS, (GLuint)i);
    size_t len = e ? strlen(e) : 0;
    if (!e || used + len + 2 >= sizeof(g_core_ext)) break;
    memcpy(g_core_ext + used, e, len);
    used += len;
    g_core_ext[used++] = ' ';
    g_core_ext[used] = 0;
  }
}

static int has_ext(const char *name) { return has_ext_in(g_core_ext, name) || has_ext_in(g_legacy_ext, name); }

/* ---------------------------------------------------------------------------------------------- info */
static const struct {
  const char *version;
  const char *extensions;
} k_gates[] = {
    /* Mesa src/mesa/main/version.c compute_version (the pinned Mesa); ARB_color_buffer_float is not
       required for core profiles. Constant conditions are in the limit lines. */
    {"3.0", "GL_ARB_depth_buffer_float GL_ARB_half_float_vertex GL_ARB_map_buffer_range GL_ARB_shader_texture_lod "
            "GL_ARB_texture_float GL_ARB_texture_rg GL_ARB_texture_compression_rgtc GL_EXT_draw_buffers2 "
            "GL_ARB_framebuffer_object GL_EXT_framebuffer_sRGB GL_EXT_packed_float GL_EXT_texture_array "
            "GL_EXT_texture_integer GL_EXT_texture_shared_exponent GL_EXT_transform_feedback "
            "GL_NV_conditional_render"},
    {"3.1", "GL_ARB_draw_instanced GL_ARB_uniform_buffer_object GL_EXT_texture_snorm GL_NV_primitive_restart "
            "GL_NV_texture_rectangle"},
    {"3.2", "GL_ARB_depth_clamp GL_ARB_draw_elements_base_vertex GL_ARB_fragment_coord_conventions "
            "GL_EXT_provoking_vertex GL_ARB_seamless_cube_map GL_ARB_sync GL_ARB_texture_multisample "
            "GL_EXT_vertex_array_bgra"},
    {"3.3", "GL_ARB_blend_func_extended GL_ARB_explicit_attrib_location GL_ARB_instanced_arrays "
            "GL_ARB_shader_bit_encoding GL_ARB_texture_rgb10_a2ui GL_ARB_timer_query "
            "GL_ARB_vertex_type_2_10_10_10_rev GL_EXT_texture_swizzle"},
    {"4.0", "GL_ARB_draw_buffers_blend GL_ARB_draw_indirect GL_ARB_gpu_shader5 GL_ARB_gpu_shader_fp64 "
            "GL_ARB_sample_shading GL_ARB_tessellation_shader GL_ARB_texture_buffer_object_rgb32 "
            "GL_ARB_texture_cube_map_array GL_ARB_texture_query_lod GL_ARB_transform_feedback2 "
            "GL_ARB_transform_feedback3"},
    {"4.1", "GL_ARB_ES2_compatibility GL_ARB_shader_precision GL_ARB_vertex_attrib_64bit GL_ARB_viewport_array"},
    {"4.2", "GL_ARB_base_instance GL_ARB_conservative_depth GL_ARB_internalformat_query "
            "GL_ARB_shader_atomic_counters GL_ARB_shader_image_load_store GL_ARB_shading_language_420pack "
            "GL_ARB_shading_language_packing GL_ARB_texture_compression_bptc GL_ARB_transform_feedback_instanced"},
    {"4.3", "GL_ARB_ES3_compatibility GL_ARB_arrays_of_arrays GL_ARB_compute_shader GL_ARB_copy_image "
            "GL_ARB_explicit_uniform_location GL_ARB_fragment_layer_viewport GL_ARB_framebuffer_no_attachments "
            "GL_ARB_internalformat_query2 GL_ARB_robust_buffer_access_behavior GL_ARB_shader_image_size "
            "GL_ARB_shader_storage_buffer_object GL_ARB_stencil_texturing GL_ARB_texture_buffer_range "
            "GL_ARB_texture_query_levels GL_ARB_texture_view"},
    {"4.4", "GL_ARB_buffer_storage GL_ARB_enhanced_layouts GL_ARB_query_buffer_object "
            "GL_ARB_texture_mirror_clamp_to_edge GL_ARB_texture_stencil8 GL_ARB_vertex_type_10f_11f_11f_rev"},
    {"4.5", "GL_ARB_ES3_1_compatibility GL_ARB_clip_control GL_ARB_conditional_render_inverted "
            "GL_ARB_cull_distance GL_ARB_derivative_control GL_ARB_shader_texture_image_samples "
            "GL_NV_texture_barrier"},
    {"4.6", "GL_ARB_gl_spirv GL_ARB_spirv_extensions GL_ARB_indirect_parameters GL_ARB_polygon_offset_clamp "
            "GL_ARB_shader_atomic_counter_ops GL_ARB_shader_draw_parameters GL_ARB_shader_group_vote "
            "GL_ARB_texture_filter_anisotropic GL_ARB_transform_feedback_overflow_query"},
};

static void limit(const char *name, GLenum e) {
  GLint64 v = -1;
  if (p_glGetInteger64v) p_glGetInteger64v(e, &v);
  else {
    GLint i = -1;
    glGetIntegerv(e, &i);
    v = i;
  }
  drain();
  printf("NWGL info limit %s=%lld\n", name, (long long)v);
}

static int test_info(void) {
  char env1[64] = "-", env2[64] = "-", env3[16] = "-", env4[16] = "-", icd[MAX_PATH] = "-";
  char vendor[160], renderer[160], version[160], glsl[160];
  GetEnvironmentVariableA("MESA_GL_VERSION_OVERRIDE", env1, sizeof(env1));
  GetEnvironmentVariableA("MESA_GLSL_VERSION_OVERRIDE", env2, sizeof(env2));
  GetEnvironmentVariableA("APPLE_AGX_ICD_GL_CAPS", env3, sizeof(env3));
  GetEnvironmentVariableA("APPLE_AGX_ICD_SERIALIZE", env4, sizeof(env4));
  HMODULE m = GetModuleHandleA("AppleAgxOpenGL64.dll");
  if (m) GetModuleFileNameA(m, icd, sizeof(icd));
  clean(icd);
  printf("NWGL info env MESA_GL_VERSION_OVERRIDE=%s MESA_GLSL_VERSION_OVERRIDE=%s APPLE_AGX_ICD_GL_CAPS=%s "
         "APPLE_AGX_ICD_SERIALIZE=%s icd=\"%s\"\n",
         env1, env2, env3, env4, icd);
  printf("NWGL info legacy version=\"%s\"\n", g_legacy_version);
  gl_string(vendor, sizeof(vendor), GL_VENDOR);
  gl_string(renderer, sizeof(renderer), GL_RENDERER);
  gl_string(version, sizeof(version), GL_VERSION);
  gl_string(glsl, sizeof(glsl), GL_SHADING_LANGUAGE_VERSION);
  GLint major = 0, minor = 0, profile = 0, flags = 0;
  glGetIntegerv(GL_MAJOR_VERSION, &major);
  glGetIntegerv(GL_MINOR_VERSION, &minor);
  glGetIntegerv(GL_CONTEXT_PROFILE_MASK, &profile);
  glGetIntegerv(GL_CONTEXT_FLAGS, &flags);
  drain();
  printf("NWGL info core requested=%d.%d core=%d vendor=\"%s\" renderer=\"%s\" version=\"%s\" glsl=\"%s\" "
         "GL_MAJOR=%d GL_MINOR=%d profile_mask=0x%x flags=0x%x\n",
         g_major, g_minor, g_core, vendor, renderer, version, glsl, major, minor, profile, flags);
  /* extensions, 8 per line */
  {
    int count = 0;
    char line[1024] = "";
    const char *p = g_core ? g_core_ext : g_legacy_ext;
    while (*p) {
      const char *e = strchr(p, ' ');
      size_t len = e ? (size_t)(e - p) : strlen(p);
      if (len) {
        if (strlen(line) + len + 2 < sizeof(line)) {
          strncat(line, p, len);
          strcat(line, " ");
        }
        if (++count % 8 == 0) {
          printf("NWGL info ext %s\n", line);
          line[0] = 0;
        }
      }
      if (!e) break;
      p = e + 1;
    }
    if (line[0]) printf("NWGL info ext %s\n", line);
    printf("NWGL info extensions=%d (%s list)\n", count, g_core ? "core" : "legacy");
  }
  limit("MAX_SAMPLES", GL_MAX_SAMPLES);
  limit("MAX_COLOR_TEXTURE_SAMPLES", GL_MAX_COLOR_TEXTURE_SAMPLES);
  limit("MAX_DEPTH_TEXTURE_SAMPLES", GL_MAX_DEPTH_TEXTURE_SAMPLES);
  limit("MAX_INTEGER_SAMPLES", GL_MAX_INTEGER_SAMPLES);
  limit("MAX_FRAMEBUFFER_SAMPLES", GL_MAX_FRAMEBUFFER_SAMPLES);
  limit("MAX_TEXTURE_SIZE", GL_MAX_TEXTURE_SIZE);
  limit("MAX_3D_TEXTURE_SIZE", GL_MAX_3D_TEXTURE_SIZE);
  limit("MAX_CUBE_MAP_TEXTURE_SIZE", GL_MAX_CUBE_MAP_TEXTURE_SIZE);
  limit("MAX_ARRAY_TEXTURE_LAYERS", GL_MAX_ARRAY_TEXTURE_LAYERS);
  limit("MAX_RENDERBUFFER_SIZE", GL_MAX_RENDERBUFFER_SIZE);
  limit("MAX_FRAMEBUFFER_LAYERS", GL_MAX_FRAMEBUFFER_LAYERS);
  limit("MAX_COLOR_ATTACHMENTS", GL_MAX_COLOR_ATTACHMENTS);
  limit("MAX_DRAW_BUFFERS", GL_MAX_DRAW_BUFFERS);
  limit("MAX_VERTEX_ATTRIBS", GL_MAX_VERTEX_ATTRIBS);
  limit("MAX_VERTEX_ATTRIB_STRIDE", GL_MAX_VERTEX_ATTRIB_STRIDE);
  limit("MAX_TEXTURE_IMAGE_UNITS", GL_MAX_TEXTURE_IMAGE_UNITS);
  limit("MAX_VERTEX_TEXTURE_IMAGE_UNITS", GL_MAX_VERTEX_TEXTURE_IMAGE_UNITS);
  limit("MAX_COMBINED_TEXTURE_IMAGE_UNITS", GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS);
  limit("MAX_UNIFORM_BLOCK_SIZE", GL_MAX_UNIFORM_BLOCK_SIZE);
  limit("MAX_VERTEX_UNIFORM_BLOCKS", GL_MAX_VERTEX_UNIFORM_BLOCKS);
  limit("MAX_COMBINED_UNIFORM_BLOCKS", GL_MAX_COMBINED_UNIFORM_BLOCKS);
  limit("UNIFORM_BUFFER_OFFSET_ALIGNMENT", GL_UNIFORM_BUFFER_OFFSET_ALIGNMENT);
  limit("MAX_SHADER_STORAGE_BLOCK_SIZE", GL_MAX_SHADER_STORAGE_BLOCK_SIZE);
  limit("MAX_SHADER_STORAGE_BUFFER_BINDINGS", GL_MAX_SHADER_STORAGE_BUFFER_BINDINGS);
  limit("MAX_TEXTURE_BUFFER_SIZE", GL_MAX_TEXTURE_BUFFER_SIZE);
  limit("MAX_IMAGE_UNITS", GL_MAX_IMAGE_UNITS);
  limit("MAX_TRANSFORM_FEEDBACK_BUFFERS", GL_MAX_TRANSFORM_FEEDBACK_BUFFERS);
  limit("MAX_TRANSFORM_FEEDBACK_SEPARATE_COMPONENTS", GL_MAX_TRANSFORM_FEEDBACK_SEPARATE_COMPONENTS);
  limit("MAX_TRANSFORM_FEEDBACK_INTERLEAVED_COMPONENTS", GL_MAX_TRANSFORM_FEEDBACK_INTERLEAVED_COMPONENTS);
  limit("MAX_GEOMETRY_OUTPUT_VERTICES", GL_MAX_GEOMETRY_OUTPUT_VERTICES);
  limit("MAX_TESS_GEN_LEVEL", GL_MAX_TESS_GEN_LEVEL);
  limit("MAX_VIEWPORTS", GL_MAX_VIEWPORTS);
  limit("MAX_COMPUTE_WORK_GROUP_INVOCATIONS", GL_MAX_COMPUTE_WORK_GROUP_INVOCATIONS);
  limit("MAX_COMPUTE_SHARED_MEMORY_SIZE", GL_MAX_COMPUTE_SHARED_MEMORY_SIZE);
  if (p_glGetIntegeri_v) {
    GLint c[3] = {-1, -1, -1}, s[3] = {-1, -1, -1};
    for (GLuint i = 0; i < 3; ++i) {
      p_glGetIntegeri_v(GL_MAX_COMPUTE_WORK_GROUP_COUNT, i, &c[i]);
      p_glGetIntegeri_v(GL_MAX_COMPUTE_WORK_GROUP_SIZE, i, &s[i]);
    }
    drain();
    printf("NWGL info limit MAX_COMPUTE_WORK_GROUP_COUNT=%d,%d,%d MAX_COMPUTE_WORK_GROUP_SIZE=%d,%d,%d\n", c[0], c[1],
           c[2], s[0], s[1], s[2]);
  }
  /* which extension keeps each version back */
  for (size_t g = 0; g < sizeof(k_gates) / sizeof(k_gates[0]); ++g) {
    char missing[1024] = "";
    const char *p = k_gates[g].extensions;
    while (*p) {
      char name[96];
      const char *e = strchr(p, ' ');
      size_t len = e ? (size_t)(e - p) : strlen(p);
      if (len && len < sizeof(name)) {
        memcpy(name, p, len);
        name[len] = 0;
        if (!has_ext(name) && strlen(missing) + len + 2 < sizeof(missing)) {
          strcat(missing, name);
          strcat(missing, " ");
        }
      }
      if (!e) break;
      p = e + 1;
    }
    printf("NWGL info gate=%s missing=%s\n", k_gates[g].version, missing[0] ? missing : "-");
  }
  int glsl_major = 0, glsl_minor = 0;
  sscanf(glsl, "%d.%d", &glsl_major, &glsl_minor);
  int overridden = strcmp(env1, "-") != 0 || strcmp(env2, "-") != 0;
  int ok = g_core && (major > 4 || (major == 4 && minor >= 3)) && (glsl_major * 100 + glsl_minor >= 430) &&
           !overridden;
  printf("NWGL info version=\"%s\" glsl=\"%s\" GL_MAJOR=%d GL_MINOR=%d profile_mask=0x%x override=%d result=%s\n",
         version, glsl, major, minor, profile, overridden, ok ? "PASS" : "FAIL");
  return ok;
}

/* ------------------------------------------------------------------------------------------- buffers */
static int test_buffers(void) {
  static const GLsizeiptr sizes[] = {64 << 10, 256 << 10, 1 << 20, 4 << 20, 16 << 20, 64 << 20, 256 << 20};
  int bad = 0, start_errors = g_errors;
  unsigned char *pattern = (unsigned char *)malloc(65536), *back = (unsigned char *)malloc(65536);
  if (!pattern || !back) return 0;
  for (int i = 0; i < 65536; ++i) pattern[i] = (unsigned char)(i * 7 + 3);
  for (size_t k = 0; k < sizeof(sizes) / sizeof(sizes[0]); ++k) {
    GLsizeiptr size = sizes[k], part = size < 65536 ? size : 65536;
    GLuint b = 0;
    GLint got = -1;
    GLenum e_data, e_sub, e_map = GL_NO_ERROR, e_get;
    int map_ok = 0, verify = 1;
    p_glGenBuffers(1, &b);
    p_glBindBuffer(GL_ARRAY_BUFFER, b);
    p_glBufferData(GL_ARRAY_BUFFER, size, NULL, GL_DYNAMIC_DRAW);
    e_data = check("bufferdata");
    p_glGetBufferParameteriv(GL_ARRAY_BUFFER, GL_BUFFER_SIZE, &got);
    p_glBufferSubData(GL_ARRAY_BUFFER, 0, part, pattern);
    e_sub = check("buffersubdata");
    unsigned char *map =
        (unsigned char *)p_glMapBufferRange(GL_ARRAY_BUFFER, size - 4096, 4096, GL_MAP_WRITE_BIT | GL_MAP_INVALIDATE_RANGE_BIT);
    if (map) {
      for (int i = 0; i < 4096; ++i) map[i] = (unsigned char)(255 - (i & 0xff));
      map_ok = p_glUnmapBuffer(GL_ARRAY_BUFFER) == GL_TRUE;
    }
    e_map = check("mapbufferrange");
    memset(back, 0, 65536);
    p_glGetBufferSubData(GL_ARRAY_BUFFER, 0, part, back);
    for (GLsizeiptr i = 0; i < part && i < size - 4096; ++i)
      if (back[i] != pattern[i]) { verify = 0; break; }
    p_glGetBufferSubData(GL_ARRAY_BUFFER, size - 4096, 4096, back);
    for (int i = 0; i < 4096; ++i)
      if (back[i] != (unsigned char)(255 - (i & 0xff))) { verify = 0; break; }
    e_get = check("getbuffersubdata");
    p_glDeleteBuffers(1, &b);
    check("deletebuffers");
    int ok = e_data == GL_NO_ERROR && e_sub == GL_NO_ERROR && e_map == GL_NO_ERROR && e_get == GL_NO_ERROR &&
             got == (GLint)size && map_ok && verify;
    printf("NWGL buffers size=%lld data=0x%x size_got=%d sub=0x%x map=%d map_error=0x%x verify=%d ok=%d\n",
           (long long)size, e_data, got, e_sub, map_ok, e_map, verify, ok);
    bad += !ok;
  }
  /* the call Blender reported: a 64 KiB uniform buffer, then glBufferSubData of 64 KiB */
  {
    GLuint u = 0;
    GLint got = -1;
    p_glGenBuffers(1, &u);
    p_glBindBuffer(GL_UNIFORM_BUFFER, u);
    p_glBufferData(GL_UNIFORM_BUFFER, 65536, NULL, GL_DYNAMIC_DRAW);
    GLenum e1 = check("ubo-bufferdata");
    p_glGetBufferParameteriv(GL_UNIFORM_BUFFER, GL_BUFFER_SIZE, &got);
    p_glBufferSubData(GL_UNIFORM_BUFFER, 0, 65536, pattern);
    GLenum e2 = check("ubo-buffersubdata");
    p_glBindBufferBase(GL_UNIFORM_BUFFER, 0, u);
    GLenum e3 = check("ubo-bindbase");
    p_glBindBufferBase(GL_UNIFORM_BUFFER, 0, 0);
    p_glDeleteBuffers(1, &u);
    printf("NWGL buffers ubo data=0x%x size_got=%d sub=0x%x bind=0x%x\n", e1, got, e2, e3);
    bad += e1 != GL_NO_ERROR || e2 != GL_NO_ERROR || e3 != GL_NO_ERROR || got != 65536;
  }
  /* churn: create, fill, delete */
  int churn_fail = -1;
  for (int i = 0; i < 500; ++i) {
    GLuint b = 0;
    p_glGenBuffers(1, &b);
    p_glBindBuffer(GL_ARRAY_BUFFER, b);
    p_glBufferData(GL_ARRAY_BUFFER, 65536, NULL, GL_STREAM_DRAW);
    p_glBufferSubData(GL_ARRAY_BUFFER, 0, 65536, pattern);
    p_glDeleteBuffers(1, &b);
    if (glGetError() != GL_NO_ERROR && churn_fail < 0) churn_fail = i;
  }
  drain();
  printf("NWGL buffers churn cycles=500 first_failure=%d\n", churn_fail);
  bad += churn_fail >= 0;
  /* live: 5000 64 KiB buffers at once */
  {
    enum { LIVE = 5000 };
    GLuint *ids = (GLuint *)calloc(LIVE, sizeof(GLuint));
    int made = 0, first_fail = -1;
    GLenum fail_error = GL_NO_ERROR;
    if (ids) {
      p_glGenBuffers(LIVE, ids);
      for (int i = 0; i < LIVE; ++i) {
        p_glBindBuffer(GL_ARRAY_BUFFER, ids[i]);
        p_glBufferData(GL_ARRAY_BUFFER, 65536, NULL, GL_STATIC_DRAW);
        p_glBufferSubData(GL_ARRAY_BUFFER, 0, 16, pattern);
        GLenum e = glGetError();
        if (e != GL_NO_ERROR) {
          first_fail = i;
          fail_error = e;
          break;
        }
        ++made;
      }
      glFinish();
      p_glDeleteBuffers(LIVE, ids);
      drain();
      free(ids);
    }
    printf("NWGL buffers live wanted=%d made=%d first_failure=%d error=0x%x\n", LIVE, made, first_fail,
           fail_error);
    bad += made != LIVE;
  }
  p_glBindBuffer(GL_ARRAY_BUFFER, 0);
  free(pattern);
  free(back);
  int ok = !bad;
  printf("NWGL buffers failed_checks=%d gl_errors=%d result=%s\n", bad, g_errors - start_errors,
         ok ? "PASS" : "FAIL");
  return ok;
}

/* ------------------------------------------------------------------------------------------- cubemap */
static int test_cubemap(void) {
  float source[2 * 2 * 4 * 6], back[4 * 4] = {0};
  const float clear[4] = {1.0f, 0.5f, 0.0f, 0.0f};
  GLuint tex = 0, fb = 0;
  int start_errors = g_errors;
  memset(source, 0, sizeof(source));
  drain();
  glGenTextures(1, &tex);
  glBindTexture(GL_TEXTURE_CUBE_MAP, tex);
  check("bindtexture");
  for (int mip = 0; mip < 2; ++mip)
    for (int face = 0; face < 6; ++face) {
      int width = 2 >> mip;
      glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, mip, GL_RGBA16F, width, width, 0, GL_RGBA, GL_FLOAT,
                   source);
      char step[32];
      snprintf(step, sizeof(step), "teximage-mip%d-face%d", mip, face);
      check(step);
    }
  glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_BASE_LEVEL, 0);
  glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAX_LEVEL, 0);
  check("texparameter");
  p_glGenFramebuffers(1, &fb);
  p_glBindFramebuffer(GL_FRAMEBUFFER, fb);
  p_glFramebufferTexture(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, tex, 1);
  check("framebuffertexture");
  GLenum status = p_glCheckFramebufferStatus(GL_FRAMEBUFFER);
  glDrawBuffer(GL_COLOR_ATTACHMENT0);
  check("drawbuffer");
  glViewport(0, 0, 1, 1);
  glClearColor(clear[0], clear[1], clear[2], clear[3]);
  glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
  glClear(GL_COLOR_BUFFER_BIT);
  check("clear");
  p_glBindFramebuffer(GL_FRAMEBUFFER, 0);
  glGetTexImage(GL_TEXTURE_CUBE_MAP_POSITIVE_X, 1, GL_RGBA, GL_FLOAT, back);
  check("gettexteximage");
  int same = back[0] == clear[0] && back[1] == clear[1] && back[2] == clear[2] && back[3] == clear[3];
  p_glDeleteFramebuffers(1, &fb);
  glDeleteTextures(1, &tex);
  check("delete");
  int errors = g_errors - start_errors;
  int ok = status == GL_FRAMEBUFFER_COMPLETE && errors == 0;
  printf("NWGL cubemap status=0x%x read=%.3f,%.3f,%.3f,%.3f matches_clear=%d gl_errors=%d result=%s\n", status, back[0],
         back[1], back[2], back[3], same, errors, ok ? "PASS" : "FAIL");
  /* matches_clear=0 only means Blender would turn on its mip-render workaround; not a failure here */
  glViewport(0, 0, 64, 64);
  return ok;
}

/* -------------------------------------------------------------------------------------------- shared */
typedef struct {
  HDC dc;
  HGLRC ctx;
  GLuint main_buffer, worker_buffer, worker_program;
  GLsync main_fence, worker_fence;
  HANDLE started, go, done;
  int current, main_wait, main_verify, allocs_failed, program_ok;
  DWORD current_error;
  GLenum errors_seen;
} SHARED_JOB;

static const int k_concurrent_allocs = 300;

static int alloc_loop(const unsigned char *pattern) {
  int failed = 0;
  for (int i = 0; i < k_concurrent_allocs; ++i) {
    GLuint b = 0;
    p_glGenBuffers(1, &b);
    p_glBindBuffer(GL_ARRAY_BUFFER, b);
    p_glBufferData(GL_ARRAY_BUFFER, 65536, NULL, GL_DYNAMIC_DRAW);
    p_glBufferSubData(GL_ARRAY_BUFFER, 0, 4096, pattern);
    p_glDeleteBuffers(1, &b);
    if (glGetError() != GL_NO_ERROR) ++failed;
  }
  return failed;
}

static DWORD WINAPI shared_worker(LPVOID param) {
  SHARED_JOB *job = (SHARED_JOB *)param;
  unsigned char pattern[4096], back[256];
  for (int i = 0; i < 4096; ++i) pattern[i] = (unsigned char)(0x5a ^ i);
  __try {
    job->current = wglMakeCurrent(job->dc, job->ctx) ? 1 : 0;
    job->current_error = job->current ? 0 : GetLastError();
    SetEvent(job->started);
    if (!job->current) return 0;
    /* the main thread's fence and buffer */
    job->main_wait = (int)p_glClientWaitSync(job->main_fence, GL_SYNC_FLUSH_COMMANDS_BIT, 5000000000ull);
    memset(back, 0, sizeof(back));
    p_glBindBuffer(GL_ARRAY_BUFFER, job->main_buffer);
    p_glGetBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(back), back);
    job->main_verify = 1;
    for (int i = 0; i < (int)sizeof(back); ++i)
      if (back[i] != (unsigned char)(0xa5 ^ i)) job->main_verify = 0;
    /* objects for the main thread */
    p_glGenBuffers(1, &job->worker_buffer);
    p_glBindBuffer(GL_ARRAY_BUFFER, job->worker_buffer);
    p_glBufferData(GL_ARRAY_BUFFER, 65536, NULL, GL_STATIC_DRAW);
    p_glBufferSubData(GL_ARRAY_BUFFER, 0, 4096, pattern);
    job->worker_program = program(k_vs, k_fs_magenta, NULL, NULL);
    job->program_ok = job->worker_program != 0;
    /* allocate at the same time as the main thread */
    WaitForSingleObject(job->go, 10000);
    job->allocs_failed = alloc_loop(pattern);
    job->errors_seen = glGetError();
    job->worker_fence = p_glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
    glFlush();
    SetEvent(job->done);
    wglMakeCurrent(NULL, NULL);
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    printf("NWGL shared step=worker-exception code=0x%08lx\n", GetExceptionCode());
    job->current = -1;
    SetEvent(job->started);
    SetEvent(job->done);
  }
  return 0;
}

static int test_shared(void) {
  int attribs[] = {WGL_CONTEXT_MAJOR_VERSION_ARB, g_major, WGL_CONTEXT_MINOR_VERSION_ARB, g_minor,
                   WGL_CONTEXT_PROFILE_MASK_ARB, WGL_CONTEXT_CORE_PROFILE_BIT_ARB, 0};
  const int *use_attribs = g_core ? attribs : NULL;
  int bad = 0;
  if (!p_wglCreateContextAttribsARB || !p_glFenceSync || !p_glClientWaitSync) {
    missing_procs("wglCreateContextAttribsARB glFenceSync glClientWaitSync");
    printf("NWGL shared result=FAIL\n");
    return 0;
  }
  /* 1. many contexts sharing the main one */
  {
    enum { EXTRA = 24 };
    HGLRC extra[EXTRA] = {0};
    int made = 0, first_fail = -1;
    DWORD fail_error = 0;
    for (int i = 0; i < EXTRA; ++i) {
      SetLastError(0);
      extra[i] = p_wglCreateContextAttribsARB(g_dc, g_ctx, use_attribs);
      if (!extra[i]) {
        if (first_fail < 0) { first_fail = i; fail_error = GetLastError(); }
        continue;
      }
      ++made;
    }
    /* make each current once (contexts are created lazily by some ICDs) */
    int current_fail = 0;
    for (int i = 0; i < EXTRA; ++i)
      if (extra[i]) {
        if (!wglMakeCurrent(g_dc, extra[i])) ++current_fail;
        else {
          glClear(GL_COLOR_BUFFER_BIT);
          glFinish();
        }
      }
    wglMakeCurrent(g_dc, g_ctx);
    for (int i = 0; i < EXTRA; ++i)
      if (extra[i]) wglDeleteContext(extra[i]);
    printf("NWGL shared contexts wanted=%d made=%d current_fail=%d first_failure=%d error=%lu\n", EXTRA, made,
           current_fail, first_fail, fail_error);
    bad += made != EXTRA || current_fail;
  }
  /* 2. Blender's secondary context */
  HWND wnd = CreateWindowA("STATIC", "nwgl-secondary", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN | WS_CLIPSIBLINGS, 0, 0,
                           64, 64, NULL, NULL, GetModuleHandleA(NULL), NULL);
  HDC dc = wnd ? GetDC(wnd) : NULL;
  DWORD le;
  int set = 0;
  if (dc) {
    SetLastError(0);
    set = SetPixelFormat(dc, g_format, &g_pfd) ? 1 : 0;
  }
  le = GetLastError();
  printf("NWGL shared step=window wnd=%d dc=%d setpixelformat=%d error=%lu\n", wnd != NULL, dc != NULL, set, le);
  if (!dc || !set) {
    printf("NWGL shared result=FAIL\n");
    if (dc) ReleaseDC(wnd, dc);
    if (wnd) DestroyWindow(wnd);
    return 0;
  }
  SHARED_JOB job;
  memset(&job, 0, sizeof(job));
  job.dc = dc;
  SetLastError(0);
  job.ctx = p_wglCreateContextAttribsARB(dc, g_ctx, use_attribs);
  le = GetLastError();
  printf("NWGL shared step=create ctx=%d error=%lu\n", job.ctx != NULL, le);
  if (!job.ctx) {
    printf("NWGL shared result=FAIL\n");
    ReleaseDC(wnd, dc);
    DestroyWindow(wnd);
    return 0;
  }
  /* current on the main thread and back, as GHOST_ContextWGL::initializeDrawingContext */
  SetLastError(0);
  int mc = wglMakeCurrent(dc, job.ctx) ? 1 : 0;
  le = GetLastError();
  if (mc) {
    glClear(GL_COLOR_BUFFER_BIT);
    check("secondary-clear-main-thread");
  }
  SetLastError(0);
  int back_main = wglMakeCurrent(g_dc, g_ctx) ? 1 : 0;
  printf("NWGL shared step=current-main-thread ok=%d error=%lu restore=%d restore_error=%lu\n", mc, le, back_main,
         GetLastError());
  bad += !mc || !back_main;
  /* the main thread's buffer and fence for the worker */
  unsigned char pattern[4096];
  for (int i = 0; i < 4096; ++i) pattern[i] = (unsigned char)(0xa5 ^ i);
  p_glGenBuffers(1, &job.main_buffer);
  p_glBindBuffer(GL_ARRAY_BUFFER, job.main_buffer);
  p_glBufferData(GL_ARRAY_BUFFER, 65536, NULL, GL_STATIC_DRAW);
  p_glBufferSubData(GL_ARRAY_BUFFER, 0, 4096, pattern);
  job.main_fence = p_glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
  glFlush();
  check("main-buffer-fence");
  job.started = CreateEventA(NULL, TRUE, FALSE, NULL);
  job.go = CreateEventA(NULL, TRUE, FALSE, NULL);
  job.done = CreateEventA(NULL, TRUE, FALSE, NULL);
  HANDLE thread = CreateThread(NULL, 0, shared_worker, &job, 0, NULL);
  DWORD started = thread ? WaitForSingleObject(job.started, 20000) : WAIT_FAILED;
  printf("NWGL shared step=worker-current started=%d current=%d error=%lu\n", started == WAIT_OBJECT_0, job.current,
         job.current_error);
  int main_allocs_failed = 0;
  DWORD done = WAIT_FAILED;
  if (started == WAIT_OBJECT_0 && job.current == 1) {
    SetEvent(job.go);
    main_allocs_failed = alloc_loop(pattern); /* while the worker runs its own loop */
    done = WaitForSingleObject(job.done, 30000);
  }
  printf("NWGL shared step=worker main_fence_wait=0x%x main_buffer_verify=%d program=%d worker_allocs_failed=%d "
         "main_allocs_failed=%d worker_gl_error=0x%x done=%d\n",
         job.main_wait, job.main_verify, job.program_ok, job.allocs_failed, main_allocs_failed, job.errors_seen,
         done == WAIT_OBJECT_0);
  bad += job.current != 1 || done != WAIT_OBJECT_0 ||
         (job.main_wait != GL_ALREADY_SIGNALED && job.main_wait != GL_CONDITION_SATISFIED) || !job.main_verify ||
         !job.program_ok || job.allocs_failed || main_allocs_failed;
  /* the worker's fence, buffer and program on the main thread */
  if (done == WAIT_OBJECT_0 && job.worker_fence) {
    GLenum w = p_glClientWaitSync(job.worker_fence, GL_SYNC_FLUSH_COMMANDS_BIT, 5000000000ull);
    unsigned char back[256];
    int verify = 1;
    memset(back, 0, sizeof(back));
    p_glBindBuffer(GL_ARRAY_BUFFER, job.worker_buffer);
    p_glGetBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(back), back);
    for (int i = 0; i < (int)sizeof(back); ++i)
      if (back[i] != (unsigned char)(0x5a ^ i)) verify = 0;
    GLuint rb = 0, vao = 0, vbo = 0, fbo = framebuffer(1, &rb);
    unsigned char centre[4] = {0};
    glViewport(0, 0, 64, 64);
    glClearColor(0.0f, 0.0f, 1.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    if (job.worker_program) {
      p_glUseProgram(job.worker_program);
      triangle(&vao, &vbo);
      glFinish();
      glReadPixels(32, 28, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, centre);
      p_glUseProgram(0);
    }
    GLenum e = check("use-worker-objects");
    int drew = centre[0] >= 253 && centre[1] <= 2 && centre[2] >= 253;
    printf("NWGL shared step=main-uses-worker fence_wait=0x%x buffer_verify=%d centre=%u,%u,%u,%u gl_error=0x%x\n", w,
           verify, centre[0], centre[1], centre[2], centre[3], e);
    bad += (w != GL_ALREADY_SIGNALED && w != GL_CONDITION_SATISFIED) || !verify || !drew || e != GL_NO_ERROR;
    p_glBindFramebuffer(GL_FRAMEBUFFER, 0);
    p_glDeleteFramebuffers(1, &fbo);
    p_glDeleteRenderbuffers(1, &rb);
    if (vao) p_glDeleteVertexArrays(1, &vao);
    if (vbo) p_glDeleteBuffers(1, &vbo);
    p_glDeleteSync(job.worker_fence);
  } else
    bad++;
  if (thread) {
    DWORD joined = WaitForSingleObject(thread, 20000);
    if (joined != WAIT_OBJECT_0) printf("NWGL shared step=join timeout=1\n");
    else CloseHandle(thread);
  }
  if (job.worker_program) p_glDeleteProgram(job.worker_program);
  if (job.worker_buffer) p_glDeleteBuffers(1, &job.worker_buffer);
  p_glDeleteBuffers(1, &job.main_buffer);
  if (job.main_fence) p_glDeleteSync(job.main_fence);
  drain();
  SetLastError(0);
  int deleted = wglDeleteContext(job.ctx) ? 1 : 0;
  le = GetLastError();
  ReleaseDC(wnd, dc);
  DestroyWindow(wnd);
  printf("NWGL shared step=cleanup delete=%d error=%lu\n", deleted, le);
  CloseHandle(job.started);
  CloseHandle(job.go);
  CloseHandle(job.done);
  int ok = !bad;
  printf("NWGL shared failed_checks=%d result=%s\n", bad, ok ? "PASS" : "FAIL");
  return ok;
}

/* ----------------------------------------------------------------------------------------------- xfb */
static int test_xfb(void) {
  static const char *vs =
      "#version 330 core\n"
      "out vec4 v_out;\n"
      "void main() { v_out = vec4(float(gl_VertexID), 1.0, 2.0, 3.0); gl_Position = vec4(0.0); }\n";
  int start_errors = g_errors, bad = 0;
  GLuint prog = program(vs, NULL, NULL, "v_out");
  if (!prog) {
    printf("NWGL xfb program=0 result=FAIL\n");
    return 0;
  }
  GLuint vao = 0, tfb = 0, q[2] = {0};
  float out[16];
  GLuint generated = 0, written = 0;
  p_glGenVertexArrays(1, &vao);
  p_glBindVertexArray(vao);
  p_glGenBuffers(1, &tfb);
  p_glBindBuffer(GL_TRANSFORM_FEEDBACK_BUFFER, tfb);
  p_glBufferData(GL_TRANSFORM_FEEDBACK_BUFFER, sizeof(out), NULL, GL_DYNAMIC_COPY);
  p_glBindBufferBase(GL_TRANSFORM_FEEDBACK_BUFFER, 0, tfb);
  check("tfb-buffer");
  p_glGenQueries(2, q);
  p_glUseProgram(prog);
  glEnable(GL_RASTERIZER_DISCARD);
  GLenum e_enable = check("enable-rasterizer-discard");
  p_glBeginQuery(GL_PRIMITIVES_GENERATED, q[0]);
  p_glBeginQuery(GL_TRANSFORM_FEEDBACK_PRIMITIVES_WRITTEN, q[1]);
  p_glBeginTransformFeedback(GL_POINTS);
  glDrawArrays(GL_POINTS, 0, 4);
  p_glEndTransformFeedback();
  p_glEndQuery(GL_TRANSFORM_FEEDBACK_PRIMITIVES_WRITTEN);
  p_glEndQuery(GL_PRIMITIVES_GENERATED);
  glDisable(GL_RASTERIZER_DISCARD);
  GLenum e_disable = check("disable-rasterizer-discard");
  p_glGetQueryObjectuiv(q[0], GL_QUERY_RESULT, &generated);
  p_glGetQueryObjectuiv(q[1], GL_QUERY_RESULT, &written);
  memset(out, 0, sizeof(out));
  p_glGetBufferSubData(GL_TRANSFORM_FEEDBACK_BUFFER, 0, sizeof(out), out);
  check("readback");
  int values = 1;
  for (int i = 0; i < 4; ++i)
    if (out[i * 4] != (float)i || out[i * 4 + 1] != 1.0f || out[i * 4 + 2] != 2.0f || out[i * 4 + 3] != 3.0f)
      values = 0;
  printf("NWGL xfb enable=0x%x disable=0x%x generated=%u written=%u v0=%.1f,%.1f,%.1f,%.1f v3=%.1f,%.1f,%.1f,%.1f "
         "values=%d\n",
         e_enable, e_disable, generated, written, out[0], out[1], out[2], out[3], out[12], out[13], out[14], out[15],
         values);
  bad += e_enable != GL_NO_ERROR || e_disable != GL_NO_ERROR || generated != 4 || written != 4 || !values;
  /* overflow: room for 2 of 4 points */
  int overflow_ext = has_ext("GL_ARB_transform_feedback_overflow_query");
  if (overflow_ext) {
    GLuint short_tfb = 0, oq = 0, overflowed = 0;
    p_glGenBuffers(1, &short_tfb);
    p_glBindBuffer(GL_TRANSFORM_FEEDBACK_BUFFER, short_tfb);
    p_glBufferData(GL_TRANSFORM_FEEDBACK_BUFFER, 2 * 16, NULL, GL_DYNAMIC_COPY);
    p_glBindBufferBase(GL_TRANSFORM_FEEDBACK_BUFFER, 0, short_tfb);
    p_glGenQueries(1, &oq);
    glEnable(GL_RASTERIZER_DISCARD);
    p_glBeginQuery(GL_TRANSFORM_FEEDBACK_OVERFLOW, oq);
    p_glBeginTransformFeedback(GL_POINTS);
    glDrawArrays(GL_POINTS, 0, 4);
    p_glEndTransformFeedback();
    p_glEndQuery(GL_TRANSFORM_FEEDBACK_OVERFLOW);
    glDisable(GL_RASTERIZER_DISCARD);
    p_glGetQueryObjectuiv(oq, GL_QUERY_RESULT, &overflowed);
    GLenum e = check("overflow-query");
    printf("NWGL xfb overflow_query overflowed=%u gl_error=0x%x\n", overflowed, e);
    bad += overflowed != 1 || e != GL_NO_ERROR;
    p_glDeleteQueries(1, &oq);
    p_glDeleteBuffers(1, &short_tfb);
  }
  p_glUseProgram(0);
  p_glBindBufferBase(GL_TRANSFORM_FEEDBACK_BUFFER, 0, 0);
  p_glDeleteQueries(2, q);
  p_glDeleteBuffers(1, &tfb);
  p_glDeleteVertexArrays(1, &vao);
  p_glDeleteProgram(prog);
  drain();
  int ok = !bad;
  printf("NWGL xfb overflow_ext=%d gl_errors=%d result=%s\n", overflow_ext, g_errors - start_errors,
         ok ? "PASS" : "FAIL");
  return ok;
}

/* ---------------------------------------------------------------------------------------------- msaa */
static int test_msaa(void) {
  GLint max_samples = 0, samples = -1;
  int start_errors = g_errors;
  glGetIntegerv(GL_MAX_SAMPLES, &max_samples);
  drain();
  GLuint prog = program(k_vs, k_fs_green, NULL, NULL);
  GLuint ms_rb = 0, ms_fbo = framebuffer(4, &ms_rb);
  GLenum status = p_glCheckFramebufferStatus(GL_FRAMEBUFFER);
  glGetIntegerv(GL_SAMPLES, &samples);
  check("msaa-framebuffer");
  GLuint vao = 0, vbo = 0;
  glViewport(0, 0, 64, 64);
  glClearColor(0.0f, 0.0f, 1.0f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
  if (prog) {
    p_glUseProgram(prog);
    triangle(&vao, &vbo);
    p_glUseProgram(0);
  }
  check("msaa-draw");
  GLuint rb = 0, fbo = framebuffer(1, &rb);
  p_glBindFramebuffer(GL_READ_FRAMEBUFFER, ms_fbo);
  p_glBindFramebuffer(GL_DRAW_FRAMEBUFFER, fbo);
  p_glBlitFramebuffer(0, 0, 64, 64, 0, 0, 64, 64, GL_COLOR_BUFFER_BIT, GL_NEAREST);
  GLenum e_resolve = check("resolve");
  p_glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  unsigned char centre[4] = {0}, corner[4] = {0}, row[64 * 4];
  glFinish();
  glReadPixels(32, 28, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, centre);
  glReadPixels(2, 2, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, corner);
  /* row y=40 crosses both slanted edges of the triangle */
  glReadPixels(0, 40, 64, 1, GL_RGBA, GL_UNSIGNED_BYTE, row);
  check("readpixels");
  int mixed = 0;
  for (int x = 0; x < 64; ++x)
    if (row[x * 4 + 1] > 8 && row[x * 4 + 1] < 247) ++mixed;
  printf("NWGL msaa max_samples=%d status=0x%x samples=%d resolve=0x%x centre=%u,%u,%u,%u corner=%u,%u,%u,%u "
         "edge_mixed=%d\n",
         max_samples, status, samples, e_resolve, centre[0], centre[1], centre[2], centre[3], corner[0], corner[1],
         corner[2], corner[3], mixed);
  int ok = prog && max_samples >= 4 && status == GL_FRAMEBUFFER_COMPLETE && samples == 4 && e_resolve == GL_NO_ERROR &&
           centre[0] <= 2 && centre[1] >= 253 && centre[2] <= 2 && corner[0] <= 2 && corner[1] <= 2 &&
           corner[2] >= 253 && mixed > 0 && g_errors == start_errors;
  p_glBindFramebuffer(GL_FRAMEBUFFER, 0);
  p_glDeleteFramebuffers(1, &fbo);
  p_glDeleteRenderbuffers(1, &rb);
  p_glDeleteFramebuffers(1, &ms_fbo);
  p_glDeleteRenderbuffers(1, &ms_rb);
  if (vao) p_glDeleteVertexArrays(1, &vao);
  if (vbo) p_glDeleteBuffers(1, &vbo);
  if (prog) p_glDeleteProgram(prog);
  drain();
  printf("NWGL msaa gl_errors=%d result=%s\n", g_errors - start_errors, ok ? "PASS" : "FAIL");
  return ok;
}

/* ------------------------------------------------------------------------------------------- compute */
static int test_compute(void) {
  static const char *cs =
      "#version 430 core\n"
      "layout(local_size_x = 64) in;\n"
      "layout(std430, binding = 0) buffer Values { uint v[]; };\n"
      "void main() { uint i = gl_GlobalInvocationID.x; v[i] = i * 3u + 1u; }\n";
  int start_errors = g_errors;
  if (!p_glDispatchCompute || !p_glMemoryBarrier) {
    missing_procs("glDispatchCompute glMemoryBarrier");
    printf("NWGL compute result=FAIL\n");
    return 0;
  }
  GLuint prog = program(NULL, NULL, cs, NULL);
  if (!prog) {
    printf("NWGL compute program=0 result=FAIL\n");
    return 0;
  }
  unsigned values[256];
  GLuint ssbo = 0;
  memset(values, 0, sizeof(values));
  p_glGenBuffers(1, &ssbo);
  p_glBindBuffer(GL_SHADER_STORAGE_BUFFER, ssbo);
  p_glBufferData(GL_SHADER_STORAGE_BUFFER, sizeof(values), values, GL_DYNAMIC_COPY);
  p_glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, ssbo);
  p_glUseProgram(prog);
  p_glDispatchCompute(4, 1, 1);
  p_glMemoryBarrier(GL_ALL_BARRIER_BITS);
  GLenum e = check("dispatch");
  p_glGetBufferSubData(GL_SHADER_STORAGE_BUFFER, 0, sizeof(values), values);
  check("readback");
  int wrong = 0;
  for (unsigned i = 0; i < 256; ++i)
    if (values[i] != i * 3u + 1u) ++wrong;
  printf("NWGL compute dispatch=0x%x v0=%u v255=%u wrong=%d\n", e, values[0], values[255], wrong);
  p_glUseProgram(0);
  p_glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, 0);
  p_glDeleteBuffers(1, &ssbo);
  p_glDeleteProgram(prog);
  drain();
  int ok = !wrong && g_errors == start_errors;
  printf("NWGL compute gl_errors=%d result=%s\n", g_errors - start_errors, ok ? "PASS" : "FAIL");
  return ok;
}

/* ------------------------------------------------------------------------------------------- harness */
static const struct {
  const char *name;
  int (*fn)(void);
} k_tests[] = {{"info", test_info},   {"buffers", test_buffers}, {"cubemap", test_cubemap}, {"shared", test_shared},
               {"xfb", test_xfb},     {"msaa", test_msaa},       {"compute", test_compute}};
#define TEST_COUNT (sizeof(k_tests) / sizeof(k_tests[0]))

static DWORD g_timeout_ms = 300000;
static DWORD WINAPI watchdog(LPVOID param) {
  (void)param;
  Sleep(g_timeout_ms);
  printf("NWGL watchdog test=%s step=%s seconds=%lu result=FAIL\n", g_test, g_step, g_timeout_ms / 1000);
  fflush(stdout);
  ExitProcess(3);
  return 0;
}

static void describe_exception(EXCEPTION_POINTERS *info, char *out, size_t size) {
  char module[MAX_PATH] = "?";
  HMODULE owner = NULL;
  void *address = info->ExceptionRecord->ExceptionAddress;
  if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                         (LPCSTR)address, &owner))
    GetModuleFileNameA(owner, module, sizeof(module));
  clean(module);
  snprintf(out, size, "code=0x%08lx module=\"%s\"+0x%llx", info->ExceptionRecord->ExceptionCode, module,
           (unsigned long long)((ULONG_PTR)address - (ULONG_PTR)owner));
}

static char g_exception[512];
static int filter(EXCEPTION_POINTERS *info) {
  describe_exception(info, g_exception, sizeof(g_exception));
  return EXCEPTION_EXECUTE_HANDLER;
}

static int run_guarded(int index) {
  int ok = 0;
  g_exception[0] = 0;
  __try {
    ok = k_tests[index].fn();
  } __except (filter(GetExceptionInformation())) {
    printf("NWGL %s exception %s result=FAIL\n", k_tests[index].name, g_exception);
    ok = 0;
    wglMakeCurrent(g_dc, g_ctx);
  }
  drain();
  return ok;
}

static int make_contexts(void) {
  WNDCLASSA wc;
  ZeroMemory(&wc, sizeof(wc));
  wc.style = CS_OWNDC;
  wc.lpfnWndProc = DefWindowProcA;
  wc.hInstance = GetModuleHandleA(NULL);
  wc.lpszClassName = "NwglProbe";
  RegisterClassA(&wc);
  g_wnd = CreateWindowA("NwglProbe", "nwgl-probe", WS_OVERLAPPEDWINDOW, 0, 0, 64, 64, NULL, NULL, wc.hInstance, NULL);
  if (!g_wnd) {
    printf("NWGL start step=window error=%lu result=FAIL\n", GetLastError());
    return 0;
  }
  g_dc = GetDC(g_wnd);
  ZeroMemory(&g_pfd, sizeof(g_pfd));
  g_pfd.nSize = sizeof(g_pfd);
  g_pfd.nVersion = 1;
  g_pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
  g_pfd.iPixelType = PFD_TYPE_RGBA;
  g_pfd.cColorBits = 32;
  g_pfd.cAlphaBits = 8;
  g_pfd.cDepthBits = 24;
  g_step = "pixelformat";
  g_format = ChoosePixelFormat(g_dc, &g_pfd);
  if (!g_format || !SetPixelFormat(g_dc, g_format, &g_pfd)) {
    printf("NWGL start step=pixelformat format=%d error=%lu result=FAIL\n", g_format, GetLastError());
    return 0;
  }
  DescribePixelFormat(g_dc, g_format, sizeof(g_pfd), &g_pfd);
  printf("NWGL start pixelformat=%d flags=0x%lx generic=%d\n", g_format, g_pfd.dwFlags,
         (g_pfd.dwFlags & PFD_GENERIC_FORMAT) ? 1 : 0);
  g_step = "legacy-context";
  g_legacy = wglCreateContext(g_dc);
  if (!g_legacy || !wglMakeCurrent(g_dc, g_legacy)) {
    printf("NWGL start step=legacy-context error=%lu result=FAIL\n", GetLastError());
    return 0;
  }
  gl_string(g_legacy_version, sizeof(g_legacy_version), GL_VERSION);
  {
    const char *e = (const char *)glGetString(GL_EXTENSIONS);
    snprintf(g_legacy_ext, sizeof(g_legacy_ext), "%s", e ? e : "");
  }
  p_wglCreateContextAttribsARB = (PFN_CREATECTX)wglGetProcAddress("wglCreateContextAttribsARB");
  g_step = "core-context";
  static const int versions[][2] = {{4, 6}, {4, 5}, {4, 4}, {4, 3}, {3, 3}};
  for (size_t v = 0; v < sizeof(versions) / sizeof(versions[0]) && p_wglCreateContextAttribsARB && !g_ctx; ++v) {
    int attribs[] = {WGL_CONTEXT_MAJOR_VERSION_ARB, versions[v][0], WGL_CONTEXT_MINOR_VERSION_ARB, versions[v][1],
                     WGL_CONTEXT_PROFILE_MASK_ARB, WGL_CONTEXT_CORE_PROFILE_BIT_ARB, 0};
    SetLastError(0);
    g_ctx = p_wglCreateContextAttribsARB(g_dc, NULL, attribs);
    printf("NWGL start core-request=%d.%d ok=%d error=0x%lx\n", versions[v][0], versions[v][1], g_ctx != NULL,
           g_ctx ? 0ul : GetLastError());
    if (g_ctx) {
      g_major = versions[v][0];
      g_minor = versions[v][1];
      g_core = 1;
    }
  }
  if (g_ctx) {
    wglMakeCurrent(NULL, NULL);
    wglDeleteContext(g_legacy);
    g_legacy = NULL;
    if (!wglMakeCurrent(g_dc, g_ctx)) {
      printf("NWGL start step=core-current error=%lu result=FAIL\n", GetLastError());
      return 0;
    }
  } else {
    /* no core context: the tests run (and mostly fail) on the legacy one */
    g_ctx = g_legacy;
    g_legacy = NULL;
  }
#define X(ret, name, params) p_##name = (PFN_##name)wglGetProcAddress(#name);
  GL_FUNCS(X)
#undef X
  {
    char missing[2048] = "";
#define X(ret, name, params)                                                                                        \
  if (!p_##name && strlen(missing) + sizeof(#name) + 2 < sizeof(missing)) {                                         \
    strcat(missing, #name);                                                                                         \
    strcat(missing, " ");                                                                                           \
  }
    GL_FUNCS(X)
#undef X
    printf("NWGL start core=%d version=%d.%d missing_procs=%s\n", g_core, g_major, g_minor,
           missing[0] ? missing : "-");
  }
  collect_core_extensions();
  return 1;
}

int main(int argc, char **argv) {
  int selected[TEST_COUNT] = {0}, any = 0, passed = 0, failed = 0;
  int results[TEST_COUNT];
  setvbuf(stdout, NULL, _IONBF, 0);
  for (int i = 1; i < argc; ++i) {
    if (!strcmp(argv[i], "--timeout") && i + 1 < argc) {
      g_timeout_ms = (DWORD)atoi(argv[++i]) * 1000u;
      continue;
    }
    for (size_t t = 0; t < TEST_COUNT; ++t)
      if (!strcmp(argv[i], k_tests[t].name)) selected[t] = any = 1;
  }
  if (!any)
    for (size_t t = 0; t < TEST_COUNT; ++t) selected[t] = 1;
  CreateThread(NULL, 0, watchdog, NULL, 0, NULL);
  printf("NWGL start arch=%s pid=%lu timeout_s=%lu\n",
#if defined(_M_ARM64)
         "arm64",
#elif defined(_M_X64)
         "x64",
#else
         "x86",
#endif
         GetCurrentProcessId(), g_timeout_ms / 1000);
  int have = 0;
  __try {
    have = make_contexts();
  } __except (filter(GetExceptionInformation())) {
    printf("NWGL start exception during=%s %s result=FAIL\n", g_step, g_exception);
    have = 0;
  }
  for (size_t t = 0; t < TEST_COUNT; ++t) {
    results[t] = -1;
    if (!selected[t]) continue;
    g_test = k_tests[t].name;
    g_step = "run";
    if (!have) {
      printf("NWGL %s no_context=1 result=FAIL\n", g_test);
      results[t] = 0;
    } else
      results[t] = run_guarded((int)t);
    results[t] ? ++passed : ++failed;
  }
  char summary[512] = "";
  for (size_t t = 0; t < TEST_COUNT; ++t)
    if (results[t] >= 0) {
      char one[48];
      snprintf(one, sizeof(one), "%s=%s ", k_tests[t].name, results[t] ? "PASS" : "FAIL");
      strcat(summary, one);
    }
  printf("NWGL summary %spassed=%d failed=%d\n", summary, passed, failed);
  if (have) {
    wglMakeCurrent(NULL, NULL);
    wglDeleteContext(g_ctx);
    ReleaseDC(g_wnd, g_dc);
    DestroyWindow(g_wnd);
  }
  fflush(stdout);
  return failed ? 1 : 0;
}
