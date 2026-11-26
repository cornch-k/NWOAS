/* NWOAS P53 (from the P51 probe; P53 addition: poolramp and --pool-receipt, see below; the P51 tests are
 * unchanged; turn 2: --pool-receipt also prints pool-bounds, what sized segment 3). P51 (from the P50 probe; P51 additions: layered draws judged per case, shadowatlas, layercopy,
 * drawbuf0none, see below): OpenGL probe for the ARM64 OpenGL ICD (AppleAgxOpenGL64.dll), one run gives
 * every line the hardware verdict needs. Through Microsoft's opengl32.dll, so through whatever ICD the adapter
 * registers.
 *
 * Usage: nwgl_probe.exe [test ...] [--timeout seconds] [--isolate]
 *        nwgl_probe.exe --pool-receipt     (no GL: prints the KMD pool receipt and the Windows memory line, exit 0)
 *   --ramp-steps N  poolramp's last step (1..15, default 15 = 3.75 GiB); for the builder VM self-check only
 *   tests (default: all, in this order): info buffers cubemap readback layered recover blenderinit shared xfb
 *   msaa compute shadowatlas layercopy drawbuf0none poolramp
 *   poolramp (P53) Blender's heavy scene failed the 512 MiB EEVEE shadow atlas (1024x1024x128 R32UI 2D array)
 *            with E_OUTOFMEMORY from pfnAllocateCb while the probe's 2 GiB case allocated it. This builds the
 *            pool up the way an application does -- per 256 MiB step 12 RGBA8 2048x2048 textures (16 MiB) and
 *            1024 buffers of 64 KiB, thousands of live objects -- to 3.75 GiB or the first refused object, and
 *            from 2 GiB on tries the atlas (glTexStorage3D, last texel written and read, deleted) after every
 *            step; on a refusal also 64 and 32 layers. Every step prints the Windows memory line (available
 *            physical / commit, DXGI local budget and usage) and the KMD pool receipt (segment 3 promise,
 *            admission cap, last refusal and its reason). Then "churn" (when 3.25 GiB or more was held): the
 *            newest 1 GiB is deleted and the atlas tried at once, after glFinish, after 100 ms and after 1 s.
 *            Judged: the atlas at 2 GiB held, and after everything is deleted (glFinish, 1 s) the atlas and a
 *            normal draw. The ramp past 2 GiB and the churn are printed, not judged.
 *   --pool-receipt  reads Wom1M2PoolDemand (HKLM\SYSTEM\CurrentControlSet\Enum\ACPI\APPL0002\0\Device
 *            Parameters, the KMD's segment-3 receipt, render_pool_demand.h v16) and prints it decoded; meant
 *            for right after an application (Blender) exits.
 *   --isolate  run every selected test in a new process of this program (same --timeout), so a test that
 *              faults the driver or the process cannot take the following tests with it; each child's lines
 *              are followed by "NWGL isolate test=<name> exit=<code>" (0 PASS, 1 FAIL, 3 watchdog, other: the
 *              child's exception code), then the summary of the children.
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
 *            a 64 KiB uniform buffer (Blender's failing call), 500 create/delete cycles and 20000 live 64 KiB
 *            buffers (P50: 2782 held 4096 per process; live_ms is the time to make them), then one more buffer
 *            and a draw after they are deleted, glGetError after each step.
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
 *   readback (P50) textures written through one-layer framebuffers (clears, one drawn triangle) and read
 *            back with glGetTexImage, glReadPixels and glGetTextureSubImage (4.5; "skipped" without it):
 *            2D, the 6 faces of a cube map, 3 layers of a 2D array, 4 slices of a 3D texture, mip levels 1
 *            and 2; RGBA8, RGBA16F, R32F, DEPTH24_STENCIL8 (depth and stencil), RGBA32UI and R32I. One line
 *            per case and method with want= / got=.
 *   layered  (P50, judged per case since P51) a cube map attached layered (glFramebufferTexture, 6 layers):
 *            glClear must reach all 6 faces (2782 refused it: reject-private-escape ... 00002020 00000006).
 *            P51 cases, each on a new 8x8 cube map (or 2D array) cleared to black, every face/layer checked
 *            at its centre against the colour of its layer:
 *              vs-layer     instanced draw, the vertex shader writes gl_Layer = gl_InstanceID
 *                           (ARB_shader_viewport_layer_array; the old layered_draw, 2783: faces_ok=0/6)
 *              gs-layer     a geometry shader emits the triangle pair once per layer with gl_Layer = i
 *              fs-layer     vertex shader writes gl_Layer, the fragment shader colours by gl_Layer
 *              no-layer     an ordinary draw (no gl_Layer): only layer 0 is drawn (GL), 1..5 stay black
 *              array-layer  a 4-layer 2D array with the vs-layer shader
 *              viewport     a 2D framebuffer, two viewports (glViewportIndexedf), the vertex shader writes
 *                           gl_ViewportIndex = gl_InstanceID (no layers)
 *              scissor-clear  a scissored glClear on the layered cube (Mesa draws it: st clear_with_quad,
 *                           an instanced quad whose TGSI vertex shader writes the layer); inside the 4x4
 *                           scissor green, outside red, on all 6 faces
 *              shared-context  the vs-layer program linked and first drawn in a second context sharing the
 *                           main one, then drawn in the main one (the Asahi screen has shareable shaders)
 *            then a normal draw. "skipped=1" when the GL extension/version a case needs is absent (not judged).
 *   shadowatlas (P51) Blender 4.5 EEVEE's shadow update on OpenGL (eevee_shadow.cc ShadowTechnique::
 *            ATOMIC_RASTER, eevee_surf_shadow_frag.glsl, eevee_surf_lib.glsl shadow_viewport_layer_set): an
 *            attachment-less framebuffer (GL_FRAMEBUFFER_DEFAULT_WIDTH/HEIGHT) of 1024, 8192 (Blender's
 *            32 x 256) and 16384 pixels, 16 viewports of 1, 2, 4 .. 32 pages (multi_viewports_), the vertex
 *            shader writes gl_ViewportIndex and a flat view id, the fragment shader does imageAtomicMin into
 *            an R32UI 2D-array atlas (uimage2DArray) at the page texel, plus two writes at out-of-range
 *            layers (-1 and the layer count, which EEVEE uses for "no page") that must change nothing. The
 *            atlas is read back and every view's covered/uncovered corner checked. 16384 is printed, not
 *            judged. Then "empty-layered": the same empty framebuffer with GL_FRAMEBUFFER_DEFAULT_LAYERS = 4,
 *            gl_Layer written by the vertex shader and read by the fragment shader to pick the atlas layer.
 *            Then "alloc": EEVEE's atlas sizes, 1024x1024 R32UI 2D arrays of 32, 64 and 128 layers (128 MiB,
 *            256 MiB and 512 MiB = the default shadow pool), each written at its last layer and read back
 *            (B16's reject-wgl-resource 0x8007000e 00000d07 00000400 is this texture: 2D_ARRAY R32_UINT
 *            1024 wide), "alloc-pressure" (not judged): the 512 MiB one again while 32 other 64 MiB
 *            textures are live, and "alloc-slots" (not judged): again while 4000 64 KiB buffers are live.
 *   layercopy (P51) layered textures through glBlitFramebuffer (2D-array layer to layer, cube face to face,
 *            via glFramebufferTextureLayer; and both framebuffers attached layered with glFramebufferTexture,
 *            where GL blits layer 0 only), glCopyImageSubData (whole cube map = 6 faces, 2D-array layers
 *            1..2 into 0..1) and glGenerateMipmap (cube map and 2D array, level 3 = 1x1), each checked
 *            per face/layer.
 *   drawbuf0none (P51) colour buffer 0 unbound while 1 is bound: glDrawBuffers({GL_NONE,
 *            GL_COLOR_ATTACHMENT1}) with both attached, and attachment 1 only; the triangle must land in
 *            attachment 1 and leave attachment 0 untouched (B15's reject-batch 6 0x10: 2783/2784 dropped
 *            such draws).
 *   recover  (P50) failures on purpose -- a 3.5 GiB buffer, a 16384x16384 RGBA32F texture, a layered gl_Layer
 *            draw (refused by 2783/2784; P51 draws it, so it no longer counts in provoked=) -- then a new
 *            buffer, a draw into a 2D framebuffer, glReadPixels and a fence; PASS needs only the steps after the
 *            failures (the failures may succeed on another driver: then
 *            "provoked=0").
 *   blenderinit (P50) Blender 4.5's GPU start-up as its sources do it (GHOST_ContextWGL.cc, GHOST_SystemWin32.cc
 *            createOffscreenContext, gl_backend.cc capabilities_init/detect_workarounds/detect_mip_render_
 *            workaround, gl_context.cc GLContext(), gpu_context.cc GPUSecondaryContext): a dummy context for
 *            the WGL extension list, wglChoosePixelFormatARB, core 4.6 down to 4.3, the capability queries,
 *            the cube-map check, a secondary context on a hidden STATIC window sharing the first one, used on
 *            a worker thread (shader compile + fence), then the main window: clear, draw, SwapBuffers.
 * Run it in the logged-in user's session (prlctl exec --current-user ... in the builder VM; P47: in the
 * SYSTEM session ChoosePixelFormat faulted inside ntdll on the Parallels VM). */
#define COBJMACROS
#include <windows.h>
#include <GL/gl.h>
#include <dxgi1_4.h>
#include <psapi.h>
#include "render_pool_demand.h" /* drivers/apple-agx/render-admission/include: the KMD receipt layout */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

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
/* P50 */
#define GL_TEXTURE_2D_ARRAY 0x8C1A
#define GL_TEXTURE_3D 0x806F
#define GL_TEXTURE_WRAP_R 0x8072
#define GL_RGBA32F 0x8814
#define GL_R32F 0x822E
#define GL_RED_INTEGER 0x8D94
#define GL_RGBA_INTEGER 0x8D99
#define GL_RGBA32UI 0x8D70
#define GL_R32I 0x8235
#define GL_DEPTH24_STENCIL8 0x88F0
#define GL_DEPTH_STENCIL 0x84F9
#define GL_UNSIGNED_INT_24_8 0x84FA
#define GL_DEPTH_STENCIL_ATTACHMENT 0x821A
#define GL_HALF_FLOAT 0x140B
#define GL_UNPACK_ALIGNMENT_ 0x0CF5
#define GL_TEXTURE_CUBE_MAP_SEAMLESS 0x884F
#define GL_MAX_GEOMETRY_TEXTURE_IMAGE_UNITS 0x8C29
#define GL_MAX_VERTEX_UNIFORM_COMPONENTS 0x8B4A
#define GL_MAX_FRAGMENT_UNIFORM_COMPONENTS 0x8B49
#define GL_MAX_ELEMENTS_INDICES 0x80E9
#define GL_MAX_ELEMENTS_VERTICES 0x80E8
#define GL_MAX_VARYING_FLOATS 0x8B4B
#define GL_MAX_COMPUTE_SHADER_STORAGE_BLOCKS 0x90DB
#define GL_SHADER_STORAGE_BUFFER_OFFSET_ALIGNMENT 0x90DF
#define GL_MAX_FRAGMENT_UNIFORM_BLOCKS 0x8A2D
#define GL_MAX_VERTEX_SHADER_STORAGE_BLOCKS 0x90D6
#define GL_MAX_FRAGMENT_SHADER_STORAGE_BLOCKS 0x90DA
#define GL_COLOR 0x1800
#define GL_DEPTH 0x1801
#define GL_STENCIL 0x1802
#define GL_FRAMEBUFFER_DEFAULT_WIDTH 0x9310
#define GL_FRAMEBUFFER_DEFAULT_HEIGHT 0x9311
#define GL_FRAMEBUFFER_DEFAULT_LAYERS 0x9312
#define GL_R32UI 0x8236
#define GL_READ_WRITE 0x88BA
#define GL_SHADER_IMAGE_ACCESS_BARRIER_BIT 0x00000020
#define GL_TEXTURE_UPDATE_BARRIER_BIT 0x00000100
#define GL_FRAMEBUFFER_BARRIER_BIT 0x00000400
#define GL_COLOR_ATTACHMENT1 0x8CE1
#define GL_GEOMETRY_SHADER 0x8DD9
#define GL_TEXTURE_CUBE_MAP_POSITIVE_X_ 0x8515
#define WGL_DRAW_TO_WINDOW_ARB 0x2001
#define WGL_SUPPORT_OPENGL_ARB 0x2010
#define WGL_DOUBLE_BUFFER_ARB 0x2011
#define WGL_PIXEL_TYPE_ARB 0x2013
#define WGL_TYPE_RGBA_ARB 0x202B
#define WGL_COLOR_BITS_ARB 0x2014
#define WGL_ALPHA_BITS_ARB 0x201B
#define WGL_DEPTH_BITS_ARB 0x2022
#define WGL_STENCIL_BITS_ARB 0x2023
#define WGL_ACCELERATION_ARB 0x2003
#define WGL_FULL_ACCELERATION_ARB 0x2027
#define WGL_CONTEXT_FLAGS_ARB 0x2094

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
  X(void, glMemoryBarrier, (GLbitfield))                                                                    \
  X(void, glFramebufferTexture2D, (GLenum, GLenum, GLenum, GLuint, GLint))                                  \
  X(void, glFramebufferTextureLayer, (GLenum, GLenum, GLuint, GLint, GLint))                                \
  X(void, glTexImage3D, (GLenum, GLint, GLint, GLsizei, GLsizei, GLsizei, GLint, GLenum, GLenum, const void *)) \
  X(void, glClearBufferfv, (GLenum, GLint, const GLfloat *))                                                \
  X(void, glClearBufferuiv, (GLenum, GLint, const GLuint *))                                                \
  X(void, glClearBufferiv, (GLenum, GLint, const GLint *))                                                  \
  X(void, glClearBufferfi, (GLenum, GLint, GLfloat, GLint))                                                 \
  X(void, glDrawArraysInstanced, (GLenum, GLint, GLsizei, GLsizei))                                         \
  X(void, glGetTextureSubImage, (GLuint, GLint, GLint, GLint, GLint, GLsizei, GLsizei, GLsizei, GLenum, GLenum, \
                                 GLsizei, void *))                                                          \
  X(void, glFramebufferParameteri, (GLenum, GLenum, GLint))                                                 \
  X(void, glViewportIndexedf, (GLuint, GLfloat, GLfloat, GLfloat, GLfloat))                                 \
  X(void, glBindImageTexture, (GLuint, GLuint, GLint, GLboolean, GLint, GLenum, GLenum))                    \
  X(void, glCopyImageSubData, (GLuint, GLenum, GLint, GLint, GLint, GLint, GLuint, GLenum, GLint, GLint, GLint, \
                               GLint, GLsizei, GLsizei, GLsizei))                                           \
  X(void, glGenerateMipmap, (GLenum))                                                                       \
  X(void, glDrawBuffers, (GLsizei, const GLenum *))                                                         \
  X(GLint, glGetUniformLocation, (GLuint, const GLchar *))                                                  \
  X(void, glUniform1i, (GLint, GLint))                                                                      \
  X(void, glTexSubImage3D, (GLenum, GLint, GLint, GLint, GLint, GLsizei, GLsizei, GLsizei, GLenum, GLenum,  \
                            const void *))                                                                  \
  X(void, glTexStorage2D, (GLenum, GLsizei, GLenum, GLsizei, GLsizei))                                      \
  X(void, glTexStorage3D, (GLenum, GLsizei, GLenum, GLsizei, GLsizei, GLsizei))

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

/* P51: vs + gs + fs (gs and fs may be NULL) */
static GLuint program_gs(const char *vs, const char *gs, const char *fs) {
  GLuint p = p_glCreateProgram(), a = 0, g = 0, f = 0;
  GLint ok = 0;
  if (!(a = shader(GL_VERTEX_SHADER, vs))) return 0;
  if (gs && !(g = shader(GL_GEOMETRY_SHADER, gs))) return 0;
  if (fs && !(f = shader(GL_FRAGMENT_SHADER, fs))) return 0;
  p_glAttachShader(p, a);
  if (g) p_glAttachShader(p, g);
  if (f) p_glAttachShader(p, f);
  p_glLinkProgram(p);
  p_glGetProgramiv(p, GL_LINK_STATUS, &ok);
  p_glDeleteShader(a);
  if (g) p_glDeleteShader(g);
  if (f) p_glDeleteShader(f);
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
  /* live: 20000 64 KiB buffers at once (P50: 2782 stopped at 4088) */
  {
    enum { LIVE = 20000 };
    GLuint *ids = (GLuint *)calloc(LIVE, sizeof(GLuint));
    int made = 0, first_fail = -1;
    GLenum fail_error = GL_NO_ERROR;
    ULONGLONG live_start = GetTickCount64();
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
      ULONGLONG live_ms = GetTickCount64() - live_start;
      p_glDeleteBuffers(LIVE, ids);
      drain();
      free(ids);
      printf("NWGL buffers live_ms=%llu\n", live_ms);
    }
    printf("NWGL buffers live wanted=%d made=%d first_failure=%d error=0x%x\n", LIVE, made, first_fail,
           fail_error);
    bad += made != LIVE;
    /* P50: after the live buffers are gone (or a failure), a new buffer and a draw still work */
    {
      GLuint fbo, rb, prog = program(k_vs, k_fs_green, NULL, NULL), vao = 0, vbo = 0, b = 0;
      unsigned char px[4] = {0};
      fbo = framebuffer(1, &rb);
      glViewport(0, 0, 64, 64);
      glClearColor(0, 0, 1, 1);
      glClear(GL_COLOR_BUFFER_BIT);
      p_glGenBuffers(1, &b);
      p_glBindBuffer(GL_ARRAY_BUFFER, b);
      p_glBufferData(GL_ARRAY_BUFFER, 65536, pattern, GL_STATIC_DRAW);
      GLenum after_alloc = glGetError();
      if (prog) {
        p_glUseProgram(prog);
        triangle(&vao, &vbo);
      }
      glReadPixels(32, 32, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, px);
      GLenum after_draw = glGetError();
      int after_ok = prog && after_alloc == GL_NO_ERROR && after_draw == GL_NO_ERROR && px[0] == 0 &&
                     px[1] == 255 && px[2] == 0;
      printf("NWGL buffers after alloc=0x%x draw=0x%x centre=%u,%u,%u,%u ok=%d\n", after_alloc, after_draw, px[0],
             px[1], px[2], px[3], after_ok);
      bad += !after_ok;
      p_glUseProgram(0);
      if (prog) p_glDeleteProgram(prog);
      p_glDeleteBuffers(1, &b);
      if (vbo) p_glDeleteBuffers(1, &vbo);
      if (vao) p_glDeleteVertexArrays(1, &vao);
      p_glBindFramebuffer(GL_FRAMEBUFFER, 0);
      p_glDeleteFramebuffers(1, &fbo);
      p_glDeleteRenderbuffers(1, &rb);
      drain();
    }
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

/* ------------------------------------------------------------------------------------------- P50 readback */
/* Texture contents are written through one-layer framebuffers (the way applications fill single faces,
 * layers and levels) and read back three ways. Values are exact in every format used (0, 1, 0.5, 0.25 and
 * multiples of 1/255 x 255). */
typedef struct {
  const char *name;
  GLenum target, internal, format, type;
  int w, h, d, levels; /* d: layers (array), slices (3D), 6 (cube) */
  int kind;            /* 0 float colour, 1 RGBA8, 2 uint, 3 int, 4 depth-stencil */
  int ncomp;           /* components read back (format) */
} RB_CASE;

static const RB_CASE k_rb_cases[] = {
    {"2d-rgba8", GL_TEXTURE_2D, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, 16, 16, 1, 1, 1, 4},
    {"2d-rgba16f", GL_TEXTURE_2D, GL_RGBA16F, GL_RGBA, GL_FLOAT, 16, 16, 1, 1, 0, 4},
    {"2d-r32f", GL_TEXTURE_2D, GL_R32F, GL_RED, GL_FLOAT, 16, 16, 1, 1, 0, 1},
    {"2d-rgba32ui", GL_TEXTURE_2D, GL_RGBA32UI, GL_RGBA_INTEGER, GL_UNSIGNED_INT, 16, 16, 1, 1, 2, 4},
    {"2d-r32i", GL_TEXTURE_2D, GL_R32I, GL_RED_INTEGER, GL_INT, 16, 16, 1, 1, 3, 1},
    {"2d-d24s8", GL_TEXTURE_2D, GL_DEPTH24_STENCIL8, GL_DEPTH_STENCIL, GL_UNSIGNED_INT_24_8, 16, 16, 1, 1, 4, 1},
    {"2d-mips-rgba8", GL_TEXTURE_2D, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, 16, 16, 1, 3, 1, 4},
    {"cube-rgba16f", GL_TEXTURE_CUBE_MAP, GL_RGBA16F, GL_RGBA, GL_FLOAT, 8, 8, 6, 2, 0, 4},
    {"cube-rgba8", GL_TEXTURE_CUBE_MAP, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, 8, 8, 6, 1, 1, 4},
    {"array-rgba8", GL_TEXTURE_2D_ARRAY, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, 8, 8, 3, 2, 1, 4},
    {"array-r32f", GL_TEXTURE_2D_ARRAY, GL_R32F, GL_RED, GL_FLOAT, 8, 8, 3, 1, 0, 1},
    {"3d-rgba8", GL_TEXTURE_3D, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, 8, 8, 4, 1, 1, 4},
    {"3d-rgba16f", GL_TEXTURE_3D, GL_RGBA16F, GL_RGBA, GL_FLOAT, 8, 8, 4, 1, 0, 4},
};

/* the value written into (level, layer): distinct per layer and level */
static void rb_value(const RB_CASE *c, int level, int layer, double out[4]) {
  static const double colours[8][4] = {{1, 0, 0, 1},      {0, 1, 0, 1},  {0, 0, 1, 1},   {1, 1, 0, 0.5},
                                       {0, 1, 1, 0.25},   {1, 0, 1, 1},  {0.5, 0.25, 1, 0}, {0.25, 0.5, 0, 1}};
  const double *col = colours[(layer + level * 3) & 7];
  for (int i = 0; i < 4; ++i) out[i] = col[i];
  if (c->kind == 2) for (int i = 0; i < 4; ++i) out[i] = (double)(1000u * (unsigned)(layer + 1) + 17u * (unsigned)level + (unsigned)i);
  if (c->kind == 3) out[0] = -(double)(1000 * (layer + 1) + 17 * level + 5);
  if (c->kind == 0 && c->ncomp == 1) out[0] = 0.25 * (layer + 1) + 0.0625 * level; /* distinct per layer */
  if (c->kind == 4) { out[0] = layer ? 0.75 : 0.25; out[1] = (double)(7 + layer + level); }
}

static int rb_dims(const RB_CASE *c, int level, int *w, int *h) {
  *w = c->w >> level; *h = c->h >> level;
  if (*w < 1) *w = 1;
  if (*h < 1) *h = 1;
  return c->target == GL_TEXTURE_3D ? ((c->d >> level) < 1 ? 1 : (c->d >> level)) : c->d;
}

static GLuint rb_create(const RB_CASE *c) {
  GLuint tex = 0;
  glGenTextures(1, &tex);
  glBindTexture(c->target, tex);
  glTexParameteri(c->target, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(c->target, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  glTexParameteri(c->target, GL_TEXTURE_MAX_LEVEL, c->levels - 1);
  GLenum upload_format = c->format, upload_type = c->type;
  for (int level = 0; level < c->levels; ++level) {
    int w, h, d = rb_dims(c, level, &w, &h);
    if (c->target == GL_TEXTURE_2D)
      glTexImage2D(GL_TEXTURE_2D, level, c->internal, w, h, 0, upload_format, upload_type, NULL);
    else if (c->target == GL_TEXTURE_CUBE_MAP)
      for (int f = 0; f < 6; ++f)
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + f, level, c->internal, w, h, 0, upload_format, upload_type, NULL);
    else
      p_glTexImage3D(c->target, level, c->internal, w, h, d, 0, upload_format, upload_type, NULL);
  }
  return tex;
}

/* attach (level, layer) alone */
static void rb_attach(const RB_CASE *c, GLuint tex, int level, int layer) {
  GLenum point = c->kind == 4 ? GL_DEPTH_STENCIL_ATTACHMENT : GL_COLOR_ATTACHMENT0;
  if (c->target == GL_TEXTURE_2D)
    p_glFramebufferTexture2D(GL_FRAMEBUFFER, point, GL_TEXTURE_2D, tex, level);
  else if (c->target == GL_TEXTURE_CUBE_MAP)
    p_glFramebufferTexture2D(GL_FRAMEBUFFER, point, GL_TEXTURE_CUBE_MAP_POSITIVE_X + layer, tex, level);
  else
    p_glFramebufferTextureLayer(GL_FRAMEBUFFER, point, tex, level, layer);
  if (c->kind == 4) {
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
  } else {
    glDrawBuffer(GL_COLOR_ATTACHMENT0);
    glReadBuffer(GL_COLOR_ATTACHMENT0);
  }
}

static void rb_clear(const RB_CASE *c, int level, int layer) {
  double v[4];
  rb_value(c, level, layer, v);
  if (c->kind == 0 || c->kind == 1) {
    GLfloat f[4] = {(GLfloat)v[0], (GLfloat)v[1], (GLfloat)v[2], (GLfloat)v[3]};
    p_glClearBufferfv(GL_COLOR, 0, f);
  } else if (c->kind == 2) {
    GLuint u[4] = {(GLuint)v[0], (GLuint)v[1], (GLuint)v[2], (GLuint)v[3]};
    p_glClearBufferuiv(GL_COLOR, 0, u);
  } else if (c->kind == 3) {
    GLint i4[4] = {(GLint)v[0], 0, 0, 1};
    p_glClearBufferiv(GL_COLOR, 0, i4);
  } else {
    glDepthMask(GL_TRUE);
    glStencilMask(0xff);
    p_glClearBufferfi(GL_DEPTH_STENCIL, 0, (GLfloat)v[0], (GLint)v[1]);
  }
}

/* compare one texel read back (data at `texel`) with the expected value; text into got */
static int rb_match(const RB_CASE *c, const void *data, size_t texel, int stencil_part, const double want[4],
                    char *got, size_t got_size) {
  int ok = 1;
  if (c->kind == 4) {
    unsigned packed = ((const unsigned *)data)[texel];
    double depth = (double)(packed >> 8) / 16777215.0;
    unsigned stencil = packed & 0xffu;
    snprintf(got, got_size, "%.4f/%u", depth, stencil);
    (void)stencil_part;
    return fabs(depth - want[0]) < 1e-4 && stencil == (unsigned)want[1];
  }
  char *p = got;
  size_t left = got_size;
  for (int i = 0; i < c->ncomp; ++i) {
    double g;
    if (c->kind == 1) g = ((const unsigned char *)data)[texel * 4 + i] / 255.0;
    else if (c->kind == 0) g = ((const float *)data)[texel * c->ncomp + i];
    else if (c->kind == 2) g = ((const unsigned *)data)[texel * 4 + i];
    else g = ((const int *)data)[texel * c->ncomp + i];
    double tol = c->kind == 1 ? 1.0 / 255.0 : 0.0;
    if (fabs(g - want[i]) > tol) ok = 0;
    int n = snprintf(p, left, i ? ",%g" : "%g", g);
    if (n < 0 || (size_t)n >= left) break;
    p += n;
    left -= (size_t)n;
  }
  return ok;
}

static size_t rb_texel_bytes(const RB_CASE *c) {
  if (c->kind == 1) return 4;
  if (c->kind == 4) return 4;
  return (size_t)c->ncomp * 4u;
}

static void rb_want_text(const RB_CASE *c, const double v[4], char *out, size_t size) {
  if (c->kind == 4) snprintf(out, size, "%.4f/%u", v[0], (unsigned)v[1]);
  else if (c->ncomp == 1) snprintf(out, size, "%g", v[0]);
  else snprintf(out, size, "%g,%g,%g,%g", v[0], v[1], v[2], v[3]);
}

static int rb_report(const char *name, const char *method, int level, int layer, const RB_CASE *c,
                     const void *data, size_t texel, const double want[4]) {
  char got[96], wanted[96];
  int ok = rb_match(c, data, texel, 0, want, got, sizeof(got));
  GLenum e = check(method);
  rb_want_text(c, want, wanted, sizeof(wanted));
  printf("NWGL readback case=%s method=%s level=%d layer=%d want=%s got=%s ok=%d\n", name, method, level, layer,
         wanted, got, ok && e == GL_NO_ERROR);
  return ok && e == GL_NO_ERROR;
}

static int test_readback(void) {
  int bad = 0, cases = 0, start_errors = g_errors;
  GLuint fbo = 0;
  int have_sub = p_glGetTextureSubImage != NULL;
  if (!p_glFramebufferTexture2D || !p_glFramebufferTextureLayer || !p_glTexImage3D || !p_glClearBufferfv) {
    printf("NWGL readback missing_procs=1 result=FAIL\n");
    return 0;
  }
  if (!have_sub) printf("NWGL readback method=gettexturesubimage skipped=1 (no glGetTextureSubImage)\n");
  glPixelStorei(GL_PACK_ALIGNMENT, 1);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
  for (size_t ci = 0; ci < sizeof(k_rb_cases) / sizeof(k_rb_cases[0]); ++ci) {
    const RB_CASE *c = &k_rb_cases[ci];
    drain();
    p_glGenFramebuffers(1, &fbo); /* a new framebuffer per case: no attachment of an earlier case stays */
    GLuint tex = rb_create(c);
    check("create");
    p_glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    /* write every (level, layer) through a one-layer framebuffer */
    for (int level = 0; level < c->levels; ++level) {
      int w, h, d = rb_dims(c, level, &w, &h);
      for (int layer = 0; layer < d; ++layer) {
        rb_attach(c, tex, level, layer);
        GLenum status = p_glCheckFramebufferStatus(GL_FRAMEBUFFER);
        if (status != GL_FRAMEBUFFER_COMPLETE) {
          printf("NWGL readback case=%s level=%d layer=%d status=0x%x ok=0\n", c->name, level, layer, status);
          ++bad;
          continue;
        }
        glViewport(0, 0, w, h);
        rb_clear(c, level, layer);
        check("clear");
      }
    }
    /* glReadPixels of every (level, layer) from its framebuffer: the centre texel */
    for (int level = 0; level < c->levels; ++level) {
      int w, h, d = rb_dims(c, level, &w, &h);
      for (int layer = 0; layer < d; ++layer) {
        unsigned char texel[16] = {0};
        double want[4];
        rb_value(c, level, layer, want);
        rb_attach(c, tex, level, layer);
        if (c->kind == 4) {
          /* depth through GL_DEPTH_STENCIL, packed 24/8 */
          glReadPixels(w / 2, h / 2, 1, 1, GL_DEPTH_STENCIL, GL_UNSIGNED_INT_24_8, texel);
        } else {
          glReadPixels(w / 2, h / 2, 1, 1, c->format, c->type, texel);
        }
        bad += !rb_report(c->name, "readpixels", level, layer, c, texel, 0, want);
        ++cases;
      }
    }
    p_glBindFramebuffer(GL_FRAMEBUFFER, 0);
    /* glGetTexImage of every level: whole image (all layers), checked at the centre of every layer */
    for (int level = 0; level < c->levels; ++level) {
      int w, h, d = rb_dims(c, level, &w, &h);
      size_t layer_texels = (size_t)w * h, bytes = layer_texels * (size_t)d * rb_texel_bytes(c);
      unsigned char *image = (unsigned char *)calloc(1, bytes ? bytes : 1);
      if (!image) { ++bad; continue; }
      glBindTexture(c->target, tex);
      for (int layer = 0; layer < d; ++layer) {
        double want[4];
        rb_value(c, level, layer, want);
        if (c->target == GL_TEXTURE_CUBE_MAP) {
          glGetTexImage(GL_TEXTURE_CUBE_MAP_POSITIVE_X + layer, level, c->format, c->type, image);
          bad += !rb_report(c->name, "gettexteximage", level, layer, c, image, (size_t)(h / 2) * w + w / 2, want);
        } else {
          if (layer == 0) glGetTexImage(c->target, level, c->format, c->type, image);
          bad += !rb_report(c->name, "gettexteximage", level, layer, c, image,
                            (size_t)layer * layer_texels + (size_t)(h / 2) * w + w / 2, want);
        }
        ++cases;
      }
      /* glGetTextureSubImage: one texel of every layer */
      if (have_sub)
        for (int layer = 0; layer < d; ++layer) {
          unsigned char texel[16] = {0};
          double want[4];
          rb_value(c, level, layer, want);
          p_glGetTextureSubImage(tex, level, w / 2, h / 2, layer, 1, 1, 1, c->format, c->type, sizeof(texel), texel);
          bad += !rb_report(c->name, "gettexturesubimage", level, layer, c, texel, 0, want);
          ++cases;
        }
      free(image);
    }
    glDeleteTextures(1, &tex);
    p_glDeleteFramebuffers(1, &fbo);
    fbo = 0;
    drain();
  }
  /* a 3D texture filled by upload (no framebuffer), read back by glGetTexImage: separates the readback of
   * slices from writing them through glFramebufferTextureLayer */
  {
    unsigned char up[8 * 8 * 4 * 4], down[8 * 8 * 4 * 4];
    GLuint tex = 0;
    for (int z = 0; z < 4; ++z)
      for (int i = 0; i < 64; ++i) {
        unsigned char *px = up + ((size_t)z * 64 + i) * 4;
        px[0] = (unsigned char)(40 * z + 10); px[1] = (unsigned char)(255 - 40 * z); px[2] = (unsigned char)z;
        px[3] = 255;
      }
    memset(down, 0, sizeof(down));
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_3D, tex);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAX_LEVEL, 0);
    p_glTexImage3D(GL_TEXTURE_3D, 0, GL_RGBA8, 8, 8, 4, 0, GL_RGBA, GL_UNSIGNED_BYTE, up);
    glGetTexImage(GL_TEXTURE_3D, 0, GL_RGBA, GL_UNSIGNED_BYTE, down);
    GLenum e = check("3d-upload");
    int same = !memcmp(up, down, sizeof(up));
    printf("NWGL readback case=3d-upload method=gettexteximage slices=4 same=%d gl_error=0x%x ok=%d\n", same, e,
           same && e == GL_NO_ERROR);
    bad += !(same && e == GL_NO_ERROR);
    ++cases;
    glDeleteTextures(1, &tex);
  }
  /* one drawn triangle (not only clears) in a 2D RGBA8 texture, read back by glGetTexImage */
  p_glGenFramebuffers(1, &fbo);
  {
    GLuint tex = 0, prog = program(k_vs, k_fs_green, NULL, NULL), vao = 0, vbo = 0;
    unsigned char *image = (unsigned char *)calloc(64 * 64, 4);
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 64, 64, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    p_glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    p_glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
    glDrawBuffer(GL_COLOR_ATTACHMENT0);
    glViewport(0, 0, 64, 64);
    glClearColor(0, 0, 1, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    if (prog) { p_glUseProgram(prog); triangle(&vao, &vbo); p_glUseProgram(0); }
    p_glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glBindTexture(GL_TEXTURE_2D, tex);
    if (image) glGetTexImage(GL_TEXTURE_2D, 0, GL_RGBA, GL_UNSIGNED_BYTE, image);
    GLenum e = check("draw-gettexteximage");
    int ok = prog && image && e == GL_NO_ERROR && image[(32 * 64 + 32) * 4 + 1] == 255 &&
             image[(32 * 64 + 32) * 4 + 0] == 0 && image[2] == 255;
    printf("NWGL readback case=2d-draw method=gettexteximage centre=%u,%u,%u corner=%u,%u,%u ok=%d\n",
           image ? image[(32 * 64 + 32) * 4] : 0, image ? image[(32 * 64 + 32) * 4 + 1] : 0,
           image ? image[(32 * 64 + 32) * 4 + 2] : 0, image ? image[0] : 0, image ? image[1] : 0,
           image ? image[2] : 0, ok);
    bad += !ok;
    ++cases;
    free(image);
    if (prog) p_glDeleteProgram(prog);
    if (vbo) p_glDeleteBuffers(1, &vbo);
    if (vao) p_glDeleteVertexArrays(1, &vao);
    glDeleteTextures(1, &tex);
  }
  p_glDeleteFramebuffers(1, &fbo);
  glPixelStorei(GL_PACK_ALIGNMENT, 4);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
  drain();
  int ok = !bad;
  printf("NWGL readback checks=%d failed=%d gl_errors=%d result=%s\n", cases, bad, g_errors - start_errors,
         ok ? "PASS" : "FAIL");
  return ok;
}

/* ------------------------------------------------------------------------------------------- P50 layered */
static const char *k_vs_layer =
    "#version 430 core\n"
    "#extension GL_ARB_shader_viewport_layer_array : require\n"
    "layout(location = 0) in vec2 position;\n"
    "void main() { gl_Position = vec4(position, 0.0, 1.0); gl_Layer = gl_InstanceID; }\n";
static const char *k_fs_layer_colour =
    "#version 330 core\n"
    "layout(location = 0) out vec4 color;\n"
    "void main() { color = vec4(0.0, 1.0, 0.0, 1.0); }\n";

/* a cube map, 8x8 RGBA8, attached layered to a new framebuffer (returned) */
static GLuint layered_cube(GLuint *tex) {
  GLuint fb = 0;
  glGenTextures(1, tex);
  glBindTexture(GL_TEXTURE_CUBE_MAP, *tex);
  for (int f = 0; f < 6; ++f)
    glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + f, 0, GL_RGBA8, 8, 8, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAX_LEVEL, 0);
  p_glGenFramebuffers(1, &fb);
  p_glBindFramebuffer(GL_FRAMEBUFFER, fb);
  p_glFramebufferTexture(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, *tex, 0);
  glDrawBuffer(GL_COLOR_ATTACHMENT0);
  glViewport(0, 0, 8, 8);
  return fb;
}

/* how many faces have colour rgb at the centre */
static int cube_faces_with(GLuint tex, unsigned r, unsigned g, unsigned b, char *faces, size_t size) {
  int n = 0;
  unsigned char image[8 * 8 * 4];
  faces[0] = 0;
  glBindTexture(GL_TEXTURE_CUBE_MAP, tex);
  for (int f = 0; f < 6; ++f) {
    memset(image, 0, sizeof(image));
    glGetTexImage(GL_TEXTURE_CUBE_MAP_POSITIVE_X + f, 0, GL_RGBA, GL_UNSIGNED_BYTE, image);
    const unsigned char *px = image + (4 * 8 + 4) * 4;
    int hit = px[0] == r && px[1] == g && px[2] == b;
    n += hit;
    size_t used = strlen(faces);
    snprintf(faces + used, size - used, "%s%u.%u.%u", f ? "/" : "", px[0], px[1], px[2]);
  }
  return n;
}

/* a 2D framebuffer draw after whatever happened before: the normal path still works */
static int normal_draw_works(const char *label) {
  GLuint fbo, rb, prog = program(k_vs, k_fs_green, NULL, NULL), vao = 0, vbo = 0;
  unsigned char px[4] = {0};
  drain();
  fbo = framebuffer(1, &rb);
  glViewport(0, 0, 64, 64);
  glClearColor(0, 0, 1, 1);
  glClear(GL_COLOR_BUFFER_BIT);
  if (prog) { p_glUseProgram(prog); triangle(&vao, &vbo); p_glUseProgram(0); }
  glReadPixels(32, 32, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, px);
  GLsync sync = p_glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
  GLenum wait = sync ? p_glClientWaitSync(sync, GL_SYNC_FLUSH_COMMANDS_BIT, 5000000000ull) : GL_WAIT_FAILED;
  if (sync) p_glDeleteSync(sync);
  GLenum e = glGetError();
  int ok = prog && px[0] == 0 && px[1] == 255 && px[2] == 0 && e == GL_NO_ERROR &&
           (wait == GL_ALREADY_SIGNALED || wait == GL_CONDITION_SATISFIED);
  printf("NWGL %s step=%s centre=%u,%u,%u fence=0x%x gl_error=0x%x ok=%d\n", g_test, label, px[0], px[1], px[2], wait,
         e, ok);
  if (prog) p_glDeleteProgram(prog);
  if (vbo) p_glDeleteBuffers(1, &vbo);
  if (vao) p_glDeleteVertexArrays(1, &vao);
  p_glBindFramebuffer(GL_FRAMEBUFFER, 0);
  p_glDeleteFramebuffers(1, &fbo);
  p_glDeleteRenderbuffers(1, &rb);
  drain();
  return ok;
}

/* instanced draw of a full-screen triangle pair with gl_Layer = instance: 0 when the shader is unavailable */
static int layered_draw(GLuint fb, int instances) {
  static const float quad[] = {-1, -1, 1, -1, -1, 1, 1, -1, 1, 1, -1, 1};
  GLuint prog, vao = 0, vbo = 0;
  if (!has_ext_in(g_core_ext, "GL_ARB_shader_viewport_layer_array") || !p_glDrawArraysInstanced) return 0;
  prog = program(k_vs_layer, k_fs_layer_colour, NULL, NULL);
  if (!prog) return 0;
  p_glBindFramebuffer(GL_FRAMEBUFFER, fb);
  p_glUseProgram(prog);
  p_glGenVertexArrays(1, &vao);
  p_glBindVertexArray(vao);
  p_glGenBuffers(1, &vbo);
  p_glBindBuffer(GL_ARRAY_BUFFER, vbo);
  p_glBufferData(GL_ARRAY_BUFFER, sizeof(quad), quad, GL_STATIC_DRAW);
  p_glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), NULL);
  p_glEnableVertexAttribArray(0);
  p_glDrawArraysInstanced(GL_TRIANGLES, 0, 6, instances);
  p_glUseProgram(0);
  glFlush();
  p_glDeleteProgram(prog);
  p_glDeleteBuffers(1, &vbo);
  p_glDeleteVertexArrays(1, &vao);
  return 1;
}

/* P51: the colour of layer i in the layered cases */
static const unsigned char k_layer_rgb[8][3] = {{0, 255, 0},   {0, 0, 255},     {255, 255, 0}, {0, 255, 255},
                                                {255, 0, 255}, {255, 255, 255}, {128, 0, 0},   {0, 128, 0}};
static const char *k_vs_layer_rgb =
    "#version 430 core\n"
    "#extension GL_ARB_shader_viewport_layer_array : require\n"
    "layout(location = 0) in vec2 position;\n"
    "flat out vec3 v_rgb;\n"
    "vec3 rgb(int i) {\n"
    "  vec3 t[8] = vec3[8](vec3(0,1,0), vec3(0,0,1), vec3(1,1,0), vec3(0,1,1), vec3(1,0,1), vec3(1,1,1),\n"
    "                      vec3(128.0/255.0,0,0), vec3(0,128.0/255.0,0));\n"
    "  return t[i & 7];\n"
    "}\n"
    "void main() { gl_Position = vec4(position, 0.0, 1.0); gl_Layer = gl_InstanceID; v_rgb = rgb(gl_InstanceID); }\n";
static const char *k_fs_rgb =
    "#version 330 core\n"
    "flat in vec3 v_rgb;\n"
    "layout(location = 0) out vec4 color;\n"
    "void main() { color = vec4(v_rgb, 1.0); }\n";
static const char *k_fs_by_layer =
    "#version 430 core\n"
    "flat in vec3 v_rgb;\n"
    "layout(location = 0) out vec4 color;\n"
    "void main() {\n"
    "  vec3 t[8] = vec3[8](vec3(0,1,0), vec3(0,0,1), vec3(1,1,0), vec3(0,1,1), vec3(1,0,1), vec3(1,1,1),\n"
    "                      vec3(128.0/255.0,0,0), vec3(0,128.0/255.0,0));\n"
    "  color = vec4(t[gl_Layer & 7], 1.0);\n"
    "}\n";
static const char *k_vs_pass =
    "#version 330 core\n"
    "layout(location = 0) in vec2 position;\n"
    "void main() { gl_Position = vec4(position, 0.0, 1.0); }\n";
static const char *k_gs_layers =
    "#version 330 core\n"
    "layout(triangles) in;\n"
    "layout(triangle_strip, max_vertices = 18) out;\n"
    "flat out vec3 v_rgb;\n"
    "void main() {\n"
    "  vec3 t[6] = vec3[6](vec3(0,1,0), vec3(0,0,1), vec3(1,1,0), vec3(0,1,1), vec3(1,0,1), vec3(1,1,1));\n"
    "  for (int l = 0; l < 6; ++l) {\n"
    "    for (int v = 0; v < 3; ++v) { gl_Layer = l; v_rgb = t[l]; gl_Position = gl_in[v].gl_Position; EmitVertex(); }\n"
    "    EndPrimitive();\n"
    "  }\n"
    "}\n";
static const char *k_vs_viewport =
    "#version 430 core\n"
    "#extension GL_ARB_shader_viewport_layer_array : require\n"
    "layout(location = 0) in vec2 position;\n"
    "flat out vec3 v_rgb;\n"
    "void main() { gl_Position = vec4(position, 0.0, 1.0); gl_ViewportIndex = gl_InstanceID;\n"
    "  v_rgb = gl_InstanceID == 0 ? vec3(0,1,0) : vec3(0,0,1); }\n";

/* a new framebuffer with tex (a new 8x8 cube map, or a 2D array of `layers` 8x8 layers) attached layered,
   cleared to black */
static GLuint layered_target(GLenum target, int layers, GLuint *tex) {
  GLuint fb = 0;
  glGenTextures(1, tex);
  glBindTexture(target, *tex);
  if (target == GL_TEXTURE_CUBE_MAP) {
    for (int f = 0; f < 6; ++f)
      glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + f, 0, GL_RGBA8, 8, 8, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  } else {
    p_glTexImage3D(target, 0, GL_RGBA8, 8, 8, layers, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  }
  glTexParameteri(target, GL_TEXTURE_MAX_LEVEL, 0);
  p_glGenFramebuffers(1, &fb);
  p_glBindFramebuffer(GL_FRAMEBUFFER, fb);
  p_glFramebufferTexture(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, *tex, 0);
  glDrawBuffer(GL_COLOR_ATTACHMENT0);
  glViewport(0, 0, 8, 8);
  glClearColor(0, 0, 0, 1);
  glClear(GL_COLOR_BUFFER_BIT);
  return fb;
}

/* the centre texel of every layer of an 8x8 RGBA8 tex against want[layer]; returns the matching layers */
static int layers_match(GLenum target, GLuint tex, int layers, const unsigned char (*want)[3], char *got,
                        size_t size) {
  int n = 0;
  unsigned char *image = (unsigned char *)calloc((size_t)8 * 8 * 4 * (size_t)layers, 1);
  got[0] = 0;
  if (!image) return 0;
  glBindTexture(target, tex);
  if (target == GL_TEXTURE_CUBE_MAP) {
    for (int f = 0; f < layers; ++f)
      glGetTexImage(GL_TEXTURE_CUBE_MAP_POSITIVE_X + f, 0, GL_RGBA, GL_UNSIGNED_BYTE, image + (size_t)f * 256);
  } else {
    glGetTexImage(target, 0, GL_RGBA, GL_UNSIGNED_BYTE, image);
  }
  for (int l = 0; l < layers; ++l) {
    const unsigned char *px = image + (size_t)l * 256 + (4 * 8 + 4) * 4;
    n += px[0] == want[l][0] && px[1] == want[l][1] && px[2] == want[l][2];
    size_t used = strlen(got);
    snprintf(got + used, size - used, "%s%u.%u.%u", l ? "/" : "", px[0], px[1], px[2]);
  }
  free(image);
  return n;
}

static void full_quad(GLuint *vao, GLuint *vbo) {
  static const float quad[] = {-1, -1, 1, -1, -1, 1, 1, -1, 1, 1, -1, 1};
  p_glGenVertexArrays(1, vao);
  p_glBindVertexArray(*vao);
  p_glGenBuffers(1, vbo);
  p_glBindBuffer(GL_ARRAY_BUFFER, *vbo);
  p_glBufferData(GL_ARRAY_BUFFER, sizeof(quad), quad, GL_STATIC_DRAW);
  p_glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), NULL);
  p_glEnableVertexAttribArray(0);
}

/* one layered case: returns 1 PASS, 0 FAIL, -1 skipped. only_layer0: an ordinary green draw, which GL puts on
   layer 0 only. */
static int layered_case(const char *name, GLenum target, int layers, const char *vs, const char *gs,
                        const char *fs, int instances, int only_layer0) {
  GLuint tex = 0, fb, prog, vao = 0, vbo = 0;
  unsigned char want[8][3];
  char got[160];
  int need_ext = strstr(vs, "GL_ARB_shader_viewport_layer_array") != NULL;
  if ((need_ext && !has_ext_in(g_core_ext, "GL_ARB_shader_viewport_layer_array")) || !p_glDrawArraysInstanced) {
    printf("NWGL layered case=%s skipped=1\n", name);
    return -1;
  }
  drain();
  fb = layered_target(target, layers, &tex);
  GLenum status = p_glCheckFramebufferStatus(GL_FRAMEBUFFER);
  prog = program_gs(vs, gs, fs);
  if (!prog) {
    printf("NWGL layered case=%s program=0 ok=0\n", name);
    p_glBindFramebuffer(GL_FRAMEBUFFER, 0);
    p_glDeleteFramebuffers(1, &fb);
    glDeleteTextures(1, &tex);
    return 0;
  }
  p_glUseProgram(prog);
  full_quad(&vao, &vbo);
  if (instances > 1)
    p_glDrawArraysInstanced(GL_TRIANGLES, 0, 6, instances);
  else
    glDrawArrays(GL_TRIANGLES, 0, 6);
  p_glUseProgram(0);
  p_glBindFramebuffer(GL_FRAMEBUFFER, 0);
  for (int l = 0; l < layers; ++l) {
    int drawn = only_layer0 ? l == 0 : l < (instances > 1 ? instances : layers);
    for (int c = 0; c < 3; ++c)
      want[l][c] = (unsigned char)(drawn ? (only_layer0 ? (c == 1 ? 255 : 0) : k_layer_rgb[l][c]) : 0);
  }
  int matched = layers_match(target, tex, layers, (const unsigned char(*)[3])want, got, sizeof(got));
  GLenum e = glGetError();
  drain();
  int ok = status == GL_FRAMEBUFFER_COMPLETE && matched == layers && e == GL_NO_ERROR;
  printf("NWGL layered case=%s layers=%d faces_ok=%d/%d faces=%s status=0x%x gl_error=0x%x ok=%d\n", name, layers,
         matched, layers, got, status, e, ok);
  p_glDeleteProgram(prog);
  p_glDeleteBuffers(1, &vbo);
  p_glDeleteVertexArrays(1, &vao);
  p_glDeleteFramebuffers(1, &fb);
  glDeleteTextures(1, &tex);
  return ok;
}

/* two viewports (left and right half of a 64x64 framebuffer), gl_ViewportIndex = instance */
static int viewport_case(void) {
  GLuint fbo, rb, prog, vao = 0, vbo = 0;
  unsigned char left[4] = {0}, right[4] = {0};
  if (!has_ext_in(g_core_ext, "GL_ARB_shader_viewport_layer_array") || !p_glViewportIndexedf) {
    printf("NWGL layered case=viewport skipped=1\n");
    return -1;
  }
  drain();
  fbo = framebuffer(1, &rb);
  glViewport(0, 0, 64, 64);
  glClearColor(0, 0, 0, 1);
  glClear(GL_COLOR_BUFFER_BIT);
  prog = program_gs(k_vs_viewport, NULL, k_fs_rgb);
  if (prog) {
    p_glViewportIndexedf(0, 0, 0, 32, 64);
    p_glViewportIndexedf(1, 32, 0, 32, 64);
    p_glUseProgram(prog);
    full_quad(&vao, &vbo);
    p_glDrawArraysInstanced(GL_TRIANGLES, 0, 6, 2);
    p_glUseProgram(0);
  }
  glReadPixels(16, 32, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, left);
  glReadPixels(48, 32, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, right);
  GLenum e = glGetError();
  drain();
  int ok = prog && left[0] == 0 && left[1] == 255 && left[2] == 0 && right[0] == 0 && right[1] == 0 &&
           right[2] == 255 && e == GL_NO_ERROR;
  printf("NWGL layered case=viewport left=%u.%u.%u right=%u.%u.%u gl_error=0x%x ok=%d\n", left[0], left[1], left[2],
         right[0], right[1], right[2], e, ok);
  glViewport(0, 0, 64, 64);
  if (prog) p_glDeleteProgram(prog);
  if (vbo) p_glDeleteBuffers(1, &vbo);
  if (vao) p_glDeleteVertexArrays(1, &vao);
  p_glBindFramebuffer(GL_FRAMEBUFFER, 0);
  p_glDeleteFramebuffers(1, &fbo);
  p_glDeleteRenderbuffers(1, &rb);
  return ok;
}

/* Mesa's own layered clear: a scissored glClear on a layered framebuffer is drawn by the state tracker
   (st_cb_clear.c clear_with_quad: an instanced quad whose vertex shader writes the layer), not pipe->clear.
   Every face must be green inside the 4x4 scissor and stay red outside it. */
static int scissor_clear_case(void) {
  GLuint tex = 0, fb;
  unsigned char image[8 * 8 * 4];
  char got[160] = "";
  int inside_ok = 0, outside_ok = 0;
  drain();
  fb = layered_cube(&tex);
  glClearColor(1, 0, 0, 1);
  glClear(GL_COLOR_BUFFER_BIT);
  glEnable(GL_SCISSOR_TEST);
  glScissor(0, 0, 4, 4);
  glClearColor(0, 1, 0, 1);
  glClear(GL_COLOR_BUFFER_BIT);
  glDisable(GL_SCISSOR_TEST);
  p_glBindFramebuffer(GL_FRAMEBUFFER, 0);
  glBindTexture(GL_TEXTURE_CUBE_MAP, tex);
  for (int f = 0; f < 6; ++f) {
    memset(image, 0, sizeof(image));
    glGetTexImage(GL_TEXTURE_CUBE_MAP_POSITIVE_X + f, 0, GL_RGBA, GL_UNSIGNED_BYTE, image);
    const unsigned char *in = image + (1 * 8 + 1) * 4, *out = image + (6 * 8 + 6) * 4;
    inside_ok += in[0] == 0 && in[1] == 255 && in[2] == 0;
    outside_ok += out[0] == 255 && out[1] == 0 && out[2] == 0;
    size_t used = strlen(got);
    snprintf(got + used, sizeof(got) - used, "%s%u.%u.%u|%u.%u.%u", f ? "/" : "", in[0], in[1], in[2], out[0],
             out[1], out[2]);
  }
  GLenum e = glGetError();
  drain();
  int ok = inside_ok == 6 && outside_ok == 6 && e == GL_NO_ERROR;
  printf("NWGL layered case=scissor-clear layers=6 inside_ok=%d/6 outside_ok=%d/6 faces=%s gl_error=0x%x ok=%d\n",
         inside_ok, outside_ok, got, e, ok);
  p_glDeleteFramebuffers(1, &fb);
  glDeleteTextures(1, &tex);
  return ok;
}

/* the vs-layer program linked and first drawn in a second context that shares the main one, then drawn in the
   main one: the Asahi screen has shareable shaders, so the Gallium shader the main context binds was made by
   the other context (Blender compiles on worker contexts) */
static int shared_layer_case(void) {
  int attribs[] = {WGL_CONTEXT_MAJOR_VERSION_ARB, g_major, WGL_CONTEXT_MINOR_VERSION_ARB, g_minor,
                   WGL_CONTEXT_PROFILE_MASK_ARB, WGL_CONTEXT_CORE_PROFILE_BIT_ARB, 0};
  HGLRC other;
  GLuint prog, tex = 0, fb, vao = 0, vbo = 0;
  char got[160];
  if (!has_ext_in(g_core_ext, "GL_ARB_shader_viewport_layer_array") || !p_wglCreateContextAttribsARB ||
      !p_glDrawArraysInstanced || !g_core) {
    printf("NWGL layered case=shared-context skipped=1\n");
    return -1;
  }
  drain();
  other = p_wglCreateContextAttribsARB(g_dc, g_ctx, attribs);
  if (!other || !wglMakeCurrent(g_dc, other)) {
    printf("NWGL layered case=shared-context created=%d error=%lu ok=0\n", other != NULL, GetLastError());
    if (other) wglDeleteContext(other);
    wglMakeCurrent(g_dc, g_ctx);
    return 0;
  }
  prog = program_gs(k_vs_layer_rgb, NULL, k_fs_rgb);
  if (prog) {
    GLuint t2 = 0, v2 = 0, b2 = 0, f2 = layered_target(GL_TEXTURE_CUBE_MAP, 6, &t2);
    p_glUseProgram(prog);
    full_quad(&v2, &b2);
    p_glDrawArraysInstanced(GL_TRIANGLES, 0, 6, 6);
    p_glUseProgram(0);
    glFinish();
    p_glBindFramebuffer(GL_FRAMEBUFFER, 0);
    p_glDeleteFramebuffers(1, &f2);
    p_glDeleteVertexArrays(1, &v2);
    p_glDeleteBuffers(1, &b2);
    glDeleteTextures(1, &t2);
  }
  wglMakeCurrent(g_dc, g_ctx);
  drain();
  if (!prog) {
    printf("NWGL layered case=shared-context program=0 ok=0\n");
    wglDeleteContext(other);
    return 0;
  }
  fb = layered_target(GL_TEXTURE_CUBE_MAP, 6, &tex);
  p_glUseProgram(prog);
  full_quad(&vao, &vbo);
  p_glDrawArraysInstanced(GL_TRIANGLES, 0, 6, 6);
  p_glUseProgram(0);
  p_glBindFramebuffer(GL_FRAMEBUFFER, 0);
  int matched = layers_match(GL_TEXTURE_CUBE_MAP, tex, 6, k_layer_rgb, got, sizeof(got));
  GLenum e = glGetError();
  drain();
  int ok = matched == 6 && e == GL_NO_ERROR;
  printf("NWGL layered case=shared-context layers=6 faces_ok=%d/6 faces=%s gl_error=0x%x ok=%d\n", matched, got, e,
         ok);
  p_glDeleteFramebuffers(1, &fb);
  p_glDeleteVertexArrays(1, &vao);
  p_glDeleteBuffers(1, &vbo);
  glDeleteTextures(1, &tex);
  wglDeleteContext(other);
  p_glDeleteProgram(prog);
  return ok;
}

static int test_layered(void) {
  GLuint tex = 0, fb;
  char faces[128];
  int start_errors = g_errors, bad = 0;
  drain();
  fb = layered_cube(&tex);
  GLenum status = p_glCheckFramebufferStatus(GL_FRAMEBUFFER);
  glClearColor(1, 0, 0, 1);
  glClear(GL_COLOR_BUFFER_BIT);
  check("layered-clear");
  p_glBindFramebuffer(GL_FRAMEBUFFER, 0);
  int cleared = cube_faces_with(tex, 255, 0, 0, faces, sizeof(faces));
  GLenum clear_error = check("layered-clear-read");
  printf("NWGL layered clear status=0x%x layers=6 faces_ok=%d/6 faces=%s gl_error=0x%x\n", status, cleared, faces,
         clear_error);
  p_glDeleteFramebuffers(1, &fb);
  glDeleteTextures(1, &tex);
  bad += !(status == GL_FRAMEBUFFER_COMPLETE && cleared == 6 && clear_error == GL_NO_ERROR);
  /* P51: the layered draws, judged */
  int r[8];
  r[0] = layered_case("vs-layer", GL_TEXTURE_CUBE_MAP, 6, k_vs_layer_rgb, NULL, k_fs_rgb, 6, 0);
  r[1] = layered_case("gs-layer", GL_TEXTURE_CUBE_MAP, 6, k_vs_pass, k_gs_layers, k_fs_rgb, 1, 0);
  if (g_major > 4 || (g_major == 4 && g_minor >= 3)) {
    r[2] = layered_case("fs-layer", GL_TEXTURE_CUBE_MAP, 6, k_vs_layer_rgb, NULL, k_fs_by_layer, 6, 0);
  } else {
    printf("NWGL layered case=fs-layer skipped=1\n");
    r[2] = -1;
  }
  r[3] = layered_case("no-layer", GL_TEXTURE_CUBE_MAP, 6, k_vs, NULL, k_fs_green, 1, 1);
  r[4] = layered_case("array-layer", GL_TEXTURE_2D_ARRAY, 4, k_vs_layer_rgb, NULL, k_fs_rgb, 4, 0);
  r[5] = viewport_case();
  r[6] = scissor_clear_case();
  r[7] = shared_layer_case();
  int skipped = 0;
  for (int i = 0; i < 8; ++i) {
    bad += r[i] == 0;
    skipped += r[i] < 0;
  }
  int after = normal_draw_works("after-layered");
  bad += !after;
  int ok = !bad;
  printf("NWGL layered cases=8 skipped=%d failed_checks=%d gl_errors=%d result=%s\n", skipped, bad,
         g_errors - start_errors, ok ? "PASS" : "FAIL");
  return ok;
}

/* ------------------------------------------------------------------------------------------- P50 recover */
static int test_recover(void) {
  int provoked = 0, ok_steps = 1;
  drain();
  /* 1: an absurd buffer */
  {
    GLuint b = 0;
    p_glGenBuffers(1, &b);
    p_glBindBuffer(GL_ARRAY_BUFFER, b);
    p_glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)0xE0000000ull, NULL, GL_STATIC_DRAW);
    GLenum e = glGetError();
    printf("NWGL recover step=huge-buffer bytes=3758096384 gl_error=0x%x\n", e);
    provoked += e != GL_NO_ERROR;
    p_glBindBuffer(GL_ARRAY_BUFFER, 0);
    p_glDeleteBuffers(1, &b);
    drain();
  }
  ok_steps &= normal_draw_works("after-huge-buffer");
  /* 2: an absurd texture (16384^2 RGBA32F = 4 GiB) */
  {
    GLuint t = 0;
    glGenTextures(1, &t);
    glBindTexture(GL_TEXTURE_2D, t);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, 16384, 16384, 0, GL_RGBA, GL_FLOAT, NULL);
    GLenum e = glGetError();
    printf("NWGL recover step=huge-texture size=16384x16384 format=RGBA32F gl_error=0x%x\n", e);
    provoked += e != GL_NO_ERROR;
    glDeleteTextures(1, &t);
    drain();
  }
  ok_steps &= normal_draw_works("after-huge-texture");
  /* 3: a refused submission (a layered gl_Layer draw; see test_layered) */
  {
    GLuint tex = 0, fb = layered_cube(&tex);
    char faces[128];
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    int drawn = layered_draw(fb, 6);
    p_glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glFinish();
    int green = drawn ? cube_faces_with(tex, 0, 255, 0, faces, sizeof(faces)) : 0;
    printf("NWGL recover step=layered-draw ran=%d faces_ok=%d/6 gl_error=0x%x\n", drawn, green, glGetError());
    provoked += drawn && green != 6;
    drain();
    p_glDeleteFramebuffers(1, &fb);
    glDeleteTextures(1, &tex);
  }
  ok_steps &= normal_draw_works("after-layered-draw");
  /* and the allocation path after everything: 100 new buffers */
  {
    GLuint ids[100];
    int made = 0;
    p_glGenBuffers(100, ids);
    for (int i = 0; i < 100; ++i) {
      p_glBindBuffer(GL_ARRAY_BUFFER, ids[i]);
      p_glBufferData(GL_ARRAY_BUFFER, 65536, NULL, GL_STATIC_DRAW);
      if (glGetError() == GL_NO_ERROR) ++made;
    }
    p_glBindBuffer(GL_ARRAY_BUFFER, 0);
    p_glDeleteBuffers(100, ids);
    printf("NWGL recover step=after-alloc made=%d/100\n", made);
    ok_steps &= made == 100;
    drain();
  }
  printf("NWGL recover provoked=%d result=%s\n", provoked, ok_steps ? "PASS" : "FAIL");
  return ok_steps;
}

/* ------------------------------------------------------------------------------------------- P50 blenderinit */
typedef BOOL(WINAPI *PFN_CHOOSEPF)(HDC, const int *, const FLOAT *, UINT, int *, UINT *);
typedef const char *(WINAPI *PFN_EXTSTRING)(HDC);

typedef struct {
  HGLRC ctx;
  HDC dc;
  int current, compiled, fence_wait, gl_error;
  DWORD error;
} BLENDER_WORKER;

static DWORD WINAPI blender_worker(LPVOID param) {
  BLENDER_WORKER *w = (BLENDER_WORKER *)param;
  SetLastError(0);
  w->current = wglMakeCurrent(w->dc, w->ctx) ? 1 : 0;
  w->error = GetLastError();
  if (!w->current) return 0;
  GLuint prog = program(k_vs, k_fs_magenta, NULL, NULL);
  w->compiled = prog != 0;
  GLsync sync = p_glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
  w->fence_wait = sync ? (int)p_glClientWaitSync(sync, GL_SYNC_FLUSH_COMMANDS_BIT, 5000000000ull) : 0;
  if (sync) p_glDeleteSync(sync);
  if (prog) p_glDeleteProgram(prog);
  w->gl_error = (int)glGetError();
  wglMakeCurrent(NULL, NULL);
  return 0;
}

/* GHOST_ContextWGL::initializeDrawingContext on (wnd, dc): pixel format through wglChoosePixelFormatARB with
 * the attributes of makeAttribList (GHOST_ContextWGL.cc 275: OpenGL, window, double buffer, full acceleration,
 * RGBA, 24 colour bits, and 8 alpha bits when needAlpha -- the off-screen context of createOffscreenContext
 * asks for alpha, the window context does not; no stereo), the first returned format, then core 4.6 .. 4.3 with
 * the shared context (flags only for a debug context, reset notification strategy 0 = not given). */
static HGLRC blender_context(HDC dc, HGLRC share, PFN_CHOOSEPF choose, const char *label, int need_alpha,
                             int *minor_out) {
  int attribs[] = {WGL_SUPPORT_OPENGL_ARB, 1, WGL_DRAW_TO_WINDOW_ARB, 1, WGL_DOUBLE_BUFFER_ARB, 1,
                   WGL_ACCELERATION_ARB, WGL_FULL_ACCELERATION_ARB, WGL_PIXEL_TYPE_ARB, WGL_TYPE_RGBA_ARB,
                   WGL_COLOR_BITS_ARB, 24, need_alpha ? WGL_ALPHA_BITS_ARB : 0, 8, 0};
  int formats[32] = {0};
  UINT count = 0;
  PIXELFORMATDESCRIPTOR pfd;
  SetLastError(0);
  BOOL chose = choose ? choose(dc, attribs, NULL, 32, formats, &count) : FALSE;
  DWORD choose_error = GetLastError();
  int format = chose && count ? formats[0] : 0;
  ZeroMemory(&pfd, sizeof(pfd));
  if (format) DescribePixelFormat(dc, format, sizeof(pfd), &pfd);
  SetLastError(0);
  BOOL set = format && SetPixelFormat(dc, format, &pfd);
  printf("NWGL blenderinit step=%s-pixelformat choose=%d count=%u format=%d set=%d error=%lu/%lu\n", label, chose,
         count, format, set, choose_error, GetLastError());
  for (int minor = 6; minor >= 3; --minor) {
    int cattr[] = {WGL_CONTEXT_PROFILE_MASK_ARB, WGL_CONTEXT_CORE_PROFILE_BIT_ARB, WGL_CONTEXT_MAJOR_VERSION_ARB, 4,
                   WGL_CONTEXT_MINOR_VERSION_ARB, minor, 0};
    SetLastError(0);
    HGLRC ctx = p_wglCreateContextAttribsARB ? p_wglCreateContextAttribsARB(dc, share, cattr) : NULL;
    if (ctx) {
      *minor_out = minor;
      printf("NWGL blenderinit step=%s-context version=4.%d share=%d ok=1\n", label, minor, share != NULL);
      return ctx;
    }
    printf("NWGL blenderinit step=%s-context version=4.%d ok=0 error=0x%lx\n", label, minor, GetLastError());
  }
  return NULL;
}

static int test_blenderinit(void) {
  int bad = 0, start_errors = g_errors;
  HGLRC prev = wglGetCurrentContext();
  HDC prev_dc = wglGetCurrentDC();
  drain();
  /* GHOST's dummy window/context: the WGL extension list (DummyContextWGL) */
  PFN_EXTSTRING ext_string = (PFN_EXTSTRING)wglGetProcAddress("wglGetExtensionsStringARB");
  const char *wgl_ext = ext_string ? ext_string(g_dc) : NULL;
  int has_pf = wgl_ext && strstr(wgl_ext, "WGL_ARB_pixel_format") != NULL;
  int has_cc = wgl_ext && strstr(wgl_ext, "WGL_ARB_create_context") != NULL;
  int has_prof = wgl_ext && strstr(wgl_ext, "WGL_ARB_create_context_profile") != NULL;
  PFN_CHOOSEPF choose = (PFN_CHOOSEPF)wglGetProcAddress("wglChoosePixelFormatARB");
  printf("NWGL blenderinit step=wgl-extensions pixel_format=%d create_context=%d profile=%d choose=%d\n", has_pf,
         has_cc, has_prof, choose != NULL);
  bad += !has_pf || !has_cc || !has_prof || !choose;
  /* the main window (GHOST_WindowWin32 with CS_OWNDC) and its context */
  HWND wnd = CreateWindowA("NwglProbe", "nwgl-blender-main", WS_OVERLAPPEDWINDOW, 0, 0, 128, 96, NULL, NULL,
                           GetModuleHandleA(NULL), NULL);
  HDC dc = wnd ? GetDC(wnd) : NULL;
  int minor = 0, sminor = 0;
  HGLRC main_ctx = dc ? blender_context(dc, NULL, choose, "main", 0, &minor) : NULL;
  SetLastError(0);
  int current = main_ctx && wglMakeCurrent(dc, main_ctx);
  printf("NWGL blenderinit step=main-current ok=%d error=%lu\n", current, GetLastError());
  if (!current) {
    printf("NWGL blenderinit result=FAIL\n");
    if (main_ctx) wglDeleteContext(main_ctx);
    if (dc) ReleaseDC(wnd, dc);
    if (wnd) DestroyWindow(wnd);
    wglMakeCurrent(prev_dc, prev);
    return 0;
  }
  /* GLContext(): the default attribute VBO */
  {
    float data[4] = {0, 0, 0, 1};
    GLuint vbo = 0;
    p_glGenBuffers(1, &vbo);
    p_glBindBuffer(GL_ARRAY_BUFFER, vbo);
    p_glBufferData(GL_ARRAY_BUFFER, sizeof(data), data, GL_STATIC_DRAW);
    p_glBindBuffer(GL_ARRAY_BUFFER, 0);
    bad += check("glcontext-default-vbo") != GL_NO_ERROR;
    p_glDeleteBuffers(1, &vbo);
  }
  /* GLBackend::capabilities_init: the queries in the order of gl_backend.cc */
  {
    static const GLenum queries[] = {GL_MAX_TEXTURE_SIZE, GL_MAX_ARRAY_TEXTURE_LAYERS, GL_MAX_TEXTURE_IMAGE_UNITS,
                                     GL_MAX_VERTEX_TEXTURE_IMAGE_UNITS, GL_MAX_GEOMETRY_TEXTURE_IMAGE_UNITS,
                                     GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS, GL_MAX_VERTEX_UNIFORM_COMPONENTS,
                                     GL_MAX_FRAGMENT_UNIFORM_COMPONENTS, GL_MAX_ELEMENTS_INDICES,
                                     GL_MAX_ELEMENTS_VERTICES, GL_MAX_VERTEX_ATTRIBS, GL_MAX_VARYING_FLOATS,
                                     GL_MAX_IMAGE_UNITS, GL_NUM_EXTENSIONS, GL_MAX_SHADER_STORAGE_BUFFER_BINDINGS,
                                     GL_MAX_COMPUTE_SHADER_STORAGE_BLOCKS, GL_SHADER_STORAGE_BUFFER_OFFSET_ALIGNMENT,
                                     GL_MAX_3D_TEXTURE_SIZE, GL_MAX_CUBE_MAP_TEXTURE_SIZE,
                                     GL_MAX_FRAGMENT_UNIFORM_BLOCKS, GL_MAX_UNIFORM_BLOCK_SIZE,
                                     GL_MAX_VERTEX_SHADER_STORAGE_BLOCKS, GL_MAX_FRAGMENT_SHADER_STORAGE_BLOCKS};
    int failed_queries = 0;
    for (size_t i = 0; i < sizeof(queries) / sizeof(queries[0]); ++i) {
      GLint v = -1;
      glGetIntegerv(queries[i], &v);
      if (glGetError() != GL_NO_ERROR || v < 0) {
        printf("NWGL blenderinit step=caps query=0x%x value=%d ok=0\n", queries[i], v);
        ++failed_queries;
      }
    }
    GLint count = 0, wg[3] = {0};
    glGetIntegerv(GL_NUM_EXTENSIONS, &count);
    for (GLint i = 0; i < count && p_glGetStringi; ++i) (void)p_glGetStringi(GL_EXTENSIONS, (GLuint)i);
    for (GLuint i = 0; i < 3; ++i) p_glGetIntegeri_v(GL_MAX_COMPUTE_WORK_GROUP_COUNT, i, &wg[i]);
    GLint64 ssbo = 0;
    p_glGetInteger64v(GL_MAX_SHADER_STORAGE_BLOCK_SIZE, &ssbo);
    failed_queries += check("caps") != GL_NO_ERROR;
    printf("NWGL blenderinit step=caps extensions=%d work_groups=%d,%d,%d ssbo=%lld failed=%d\n", count, wg[0], wg[1],
           wg[2], (long long)ssbo, failed_queries);
    bad += failed_queries != 0;
  }
  /* detect_workarounds -> detect_mip_render_workaround (gl_backend.cc), on this context */
  {
    const char *saved = g_test;
    int cube = test_cubemap();
    g_test = saved;
    printf("NWGL blenderinit step=mip-render-workaround cubemap=%s\n", cube ? "PASS" : "FAIL");
    bad += !cube;
  }
  /* GPUSecondaryContext: created on the main thread (createOffscreenContext: STATIC window "BlenderGLEW",
   * its own DC, a context sharing the first), released, the main context made current again, then used on
   * a worker thread */
  {
    HWND swnd = CreateWindowA("STATIC", "BlenderGLEW", WS_OVERLAPPEDWINDOW | WS_CLIPSIBLINGS | WS_CLIPCHILDREN, 0, 0,
                              64, 64, NULL, NULL, GetModuleHandleA(NULL), NULL);
    HDC sdc = swnd ? GetDC(swnd) : NULL;
    HGLRC sctx = sdc ? blender_context(sdc, main_ctx, choose, "secondary", 1, &sminor) : NULL;
    SetLastError(0);
    int scur = sctx && wglMakeCurrent(sdc, sctx);
    DWORD serr = GetLastError();
    if (scur) {
      float data[4] = {0, 0, 0, 1};
      GLuint vbo = 0;
      p_glGenBuffers(1, &vbo);
      p_glBindBuffer(GL_ARRAY_BUFFER, vbo);
      p_glBufferData(GL_ARRAY_BUFFER, sizeof(data), data, GL_STATIC_DRAW);
      p_glDeleteBuffers(1, &vbo);
    }
    SetLastError(0);
    int released = scur && wglMakeCurrent(sdc, NULL);
    DWORD rerr = GetLastError();
    int restored = wglMakeCurrent(dc, main_ctx);
    printf("NWGL blenderinit step=secondary-create window=%d dc=%d ctx=%d current=%d error=%lu released=%d "
           "error=%lu restored=%d\n",
           swnd != NULL, sdc != NULL, sctx != NULL, scur, serr, released, rerr, restored);
    bad += !sctx || !scur || !restored;
    if (sctx) {
      BLENDER_WORKER w = {sctx, sdc, 0, 0, 0, 0, 0};
      HANDLE t = CreateThread(NULL, 0, blender_worker, &w, 0, NULL);
      DWORD done = t ? WaitForSingleObject(t, 30000) : WAIT_FAILED;
      if (t) CloseHandle(t);
      int wok = done == WAIT_OBJECT_0 && w.current && w.compiled && w.gl_error == 0 &&
                (w.fence_wait == GL_ALREADY_SIGNALED || w.fence_wait == GL_CONDITION_SATISFIED);
      printf("NWGL blenderinit step=secondary-worker done=%d current=%d error=%lu compiled=%d fence=0x%x "
             "gl_error=0x%x ok=%d\n",
             done == WAIT_OBJECT_0, w.current, w.error, w.compiled, w.fence_wait, w.gl_error, wok);
      bad += !wok;
      if (done == WAIT_OBJECT_0) wglDeleteContext(sctx);
    }
    if (sdc) ReleaseDC(swnd, sdc);
    if (swnd) DestroyWindow(swnd);
  }
  /* the main window's first frame: default framebuffer clear, a draw, SwapBuffers */
  {
    GLuint prog = program(k_vs, k_fs_green, NULL, NULL), vao = 0, vbo = 0;
    unsigned char px[4] = {0};
    p_glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, 128, 96);
    glClearColor(0.2f, 0.2f, 0.2f, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    if (prog) { p_glUseProgram(prog); triangle(&vao, &vbo); p_glUseProgram(0); }
    glReadPixels(64, 48, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, px);
    SetLastError(0);
    BOOL swapped = SwapBuffers(dc);
    DWORD serr = GetLastError();
    GLenum e = check("frame");
    int fok = prog && px[1] == 255 && px[0] == 0 && e == GL_NO_ERROR && swapped;
    printf("NWGL blenderinit step=frame centre=%u,%u,%u swap=%d error=%lu ok=%d\n", px[0], px[1], px[2], swapped,
           serr, fok);
    bad += !fok;
    if (prog) p_glDeleteProgram(prog);
    if (vbo) p_glDeleteBuffers(1, &vbo);
    if (vao) p_glDeleteVertexArrays(1, &vao);
  }
  wglMakeCurrent(NULL, NULL);
  wglDeleteContext(main_ctx);
  ReleaseDC(wnd, dc);
  DestroyWindow(wnd);
  wglMakeCurrent(prev_dc, prev);
  drain();
  int ok = !bad;
  printf("NWGL blenderinit main=4.%d secondary=4.%d failed_checks=%d gl_errors=%d result=%s\n", minor, sminor, bad,
         g_errors - start_errors, ok ? "PASS" : "FAIL");
  return ok;
}

/* ------------------------------------------------------------------------------------------- P51 shadowatlas */
#define GL_MAX_FRAMEBUFFER_WIDTH_ 0x9315
static const char *k_vs_shadow =
    "#version 430 core\n"
    "#extension GL_ARB_shader_viewport_layer_array : require\n"
    "layout(location = 0) in vec2 position;\n"
    "uniform int u_view;\n"
    "uniform int u_viewport;\n"
    "uniform int u_depth;\n"
    "flat out int v_view;\n"
    "flat out uint v_depth;\n"
    "void main() { gl_Position = vec4(position, 0.0, 1.0); gl_ViewportIndex = u_viewport; v_view = u_view;\n"
    "  v_depth = uint(u_depth); }\n";
static const char *k_fs_shadow =
    "#version 430 core\n"
    "layout(r32ui, binding = 0) uniform coherent uimage2DArray u_atlas;\n"
    "uniform int u_shift;\n"
    "flat in int v_view;\n"
    "flat in uint v_depth;\n"
    "void main() { ivec2 t = ivec2(gl_FragCoord.xy) >> u_shift; imageAtomicMin(u_atlas, ivec3(t, v_view), v_depth); }\n";
static const char *k_vs_shadow_layer =
    "#version 430 core\n"
    "#extension GL_ARB_shader_viewport_layer_array : require\n"
    "layout(location = 0) in vec2 position;\n"
    "uniform int u_view;\n"
    "uniform int u_depth;\n"
    "flat out uint v_depth;\n"
    "void main() { gl_Position = vec4(position, 0.0, 1.0); gl_Layer = u_view; v_depth = uint(u_depth); }\n";
static const char *k_fs_shadow_layer =
    "#version 430 core\n"
    "layout(r32ui, binding = 0) uniform coherent uimage2DArray u_atlas;\n"
    "uniform int u_shift;\n"
    "flat in uint v_depth;\n"
    "void main() { ivec2 t = ivec2(gl_FragCoord.xy) >> u_shift;\n"
    "  imageAtomicMin(u_atlas, ivec3(t, gl_Layer), v_depth); }\n";

enum { ATLAS = 128, ATLAS_LAYERS = 4 };

/* a 128x128x4 R32UI atlas filled with 0xffffffff, bound as image unit 0 */
static GLuint atlas_create(void) {
  GLuint t = 0;
  unsigned *fill = (unsigned *)malloc((size_t)ATLAS * ATLAS * ATLAS_LAYERS * 4);
  if (!fill) return 0;
  memset(fill, 0xff, (size_t)ATLAS * ATLAS * ATLAS_LAYERS * 4);
  glGenTextures(1, &t);
  glBindTexture(GL_TEXTURE_2D_ARRAY, t);
  p_glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_R32UI, ATLAS, ATLAS, ATLAS_LAYERS, 0, GL_RED_INTEGER, GL_UNSIGNED_INT,
                 fill);
  glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  free(fill);
  p_glBindImageTexture(0, t, 0, GL_TRUE, 0, GL_READ_WRITE, GL_R32UI);
  return t;
}

static unsigned *atlas_read(GLuint t) {
  unsigned *back = (unsigned *)calloc((size_t)ATLAS * ATLAS * ATLAS_LAYERS, 4);
  if (!back) return NULL;
  p_glMemoryBarrier(GL_TEXTURE_UPDATE_BARRIER_BIT | GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);
  glBindTexture(GL_TEXTURE_2D_ARRAY, t);
  glGetTexImage(GL_TEXTURE_2D_ARRAY, 0, GL_RED_INTEGER, GL_UNSIGNED_INT, back);
  return back;
}

static unsigned atlas_at(const unsigned *a, int layer, int x, int y) {
  return a[((size_t)layer * ATLAS + (size_t)y) * ATLAS + (size_t)x];
}

static GLuint empty_framebuffer(int size, int layers) {
  GLuint fb = 0;
  p_glGenFramebuffers(1, &fb);
  p_glBindFramebuffer(GL_FRAMEBUFFER, fb);
  p_glFramebufferParameteri(GL_FRAMEBUFFER, GL_FRAMEBUFFER_DEFAULT_WIDTH, size);
  p_glFramebufferParameteri(GL_FRAMEBUFFER, GL_FRAMEBUFFER_DEFAULT_HEIGHT, size);
  if (layers > 1) p_glFramebufferParameteri(GL_FRAMEBUFFER, GL_FRAMEBUFFER_DEFAULT_LAYERS, layers);
  return fb;
}

static int log2i(int v) {
  int n = 0;
  while ((1 << n) < v) ++n;
  return n;
}

/* EEVEE's ATOMIC_RASTER on an attachment-less framebuffer of fb x fb pixels */
static int shadow_case(GLuint prog, int fb_size) {
  static const int views[4] = {0, 1, 2, 15}; /* viewport per view: 1, 2, 4 and 32 pages */
  const int page = fb_size / 32, shift = log2i(fb_size / ATLAS);
  GLuint atlas = atlas_create(), fb, vao = 0, vbo = 0;
  int bad = 0;
  char detail[256] = "";
  drain();
  fb = empty_framebuffer(fb_size, 1);
  GLenum status = p_glCheckFramebufferStatus(GL_FRAMEBUFFER);
  for (int i = 0; i < 16; ++i) {
    int tiles = (1 << i) < 32 ? (1 << i) : 32;
    p_glViewportIndexedf((GLuint)i, 0, 0, (GLfloat)(tiles * page), (GLfloat)(tiles * page));
  }
  p_glUseProgram(prog);
  p_glUniform1i(p_glGetUniformLocation(prog, "u_shift"), shift);
  full_quad(&vao, &vbo);
  for (int v = 0; v < 4; ++v) {
    p_glUniform1i(p_glGetUniformLocation(prog, "u_view"), v);
    p_glUniform1i(p_glGetUniformLocation(prog, "u_viewport"), views[v]);
    p_glUniform1i(p_glGetUniformLocation(prog, "u_depth"), 100 * (v + 1));
    glDrawArrays(GL_TRIANGLES, 0, 6);
  }
  /* EEVEE's "no page": out-of-range layers (-1 and the layer count) must change nothing */
  for (int k = 0; k < 2; ++k) {
    p_glUniform1i(p_glGetUniformLocation(prog, "u_view"), k ? ATLAS_LAYERS : -1);
    p_glUniform1i(p_glGetUniformLocation(prog, "u_viewport"), 15);
    p_glUniform1i(p_glGetUniformLocation(prog, "u_depth"), 0);
    glDrawArrays(GL_TRIANGLES, 0, 6);
  }
  p_glUseProgram(0);
  p_glBindFramebuffer(GL_FRAMEBUFFER, 0);
  unsigned *a = atlas_read(atlas);
  GLenum e = glGetError();
  for (int v = 0; v < 4 && a; ++v) {
    int tiles = (1 << views[v]) < 32 ? (1 << views[v]) : 32;
    int covered = tiles * page >> shift; /* atlas texels the viewport covers */
    unsigned in = atlas_at(a, v, covered - 1, covered - 1), out = covered < ATLAS ? atlas_at(a, v, covered, covered)
                                                                                     : 0xffffffffu;
    unsigned zeros = 0;
    for (int y = 0; y < ATLAS; ++y)
      for (int x = 0; x < ATLAS; ++x) zeros += atlas_at(a, v, x, y) == 0u;
    int ok = in == 100u * (unsigned)(v + 1) && out == 0xffffffffu && zeros == 0;
    bad += !ok;
    size_t used = strlen(detail);
    snprintf(detail + used, sizeof(detail) - used, " v%d=%u/%x/z%u", v, in, out, zeros);
  }
  if (!a) bad = 1;
  int ok = status == GL_FRAMEBUFFER_COMPLETE && !bad && e == GL_NO_ERROR;
  printf("NWGL shadowatlas case=atomic fb=%d page=%d status=0x%x%s gl_error=0x%x ok=%d\n", fb_size, page, status,
         detail, e, ok);
  free(a);
  p_glDeleteBuffers(1, &vbo);
  p_glDeleteVertexArrays(1, &vao);
  p_glDeleteFramebuffers(1, &fb);
  glDeleteTextures(1, &atlas);
  drain();
  return ok;
}

/* the same atlas through an empty framebuffer of 4 layers: gl_Layer written by the vertex shader and read by
   the fragment shader */
static int shadow_layered_case(void) {
  const int fb_size = 1024, shift = log2i(fb_size / ATLAS);
  GLuint prog = program_gs(k_vs_shadow_layer, NULL, k_fs_shadow_layer), atlas, fb, vao = 0, vbo = 0;
  char detail[160] = "";
  int bad = 0;
  if (!prog) {
    printf("NWGL shadowatlas case=empty-layered program=0 ok=0\n");
    return 0;
  }
  drain();
  atlas = atlas_create();
  fb = empty_framebuffer(fb_size, ATLAS_LAYERS);
  GLenum status = p_glCheckFramebufferStatus(GL_FRAMEBUFFER);
  glViewport(0, 0, fb_size, fb_size);
  p_glUseProgram(prog);
  p_glUniform1i(p_glGetUniformLocation(prog, "u_shift"), shift);
  full_quad(&vao, &vbo);
  for (int v = 0; v < ATLAS_LAYERS; ++v) {
    p_glUniform1i(p_glGetUniformLocation(prog, "u_view"), v);
    p_glUniform1i(p_glGetUniformLocation(prog, "u_depth"), 10 + v);
    glDrawArrays(GL_TRIANGLES, 0, 6);
  }
  p_glUseProgram(0);
  p_glBindFramebuffer(GL_FRAMEBUFFER, 0);
  unsigned *a = atlas_read(atlas);
  GLenum e = glGetError();
  for (int v = 0; v < ATLAS_LAYERS && a; ++v) {
    unsigned c = atlas_at(a, v, 5, 5), corner = atlas_at(a, v, ATLAS - 1, ATLAS - 1);
    bad += c != 10u + (unsigned)v || corner != 10u + (unsigned)v;
    size_t used = strlen(detail);
    snprintf(detail + used, sizeof(detail) - used, " l%d=%u/%u", v, c, corner);
  }
  if (!a) bad = 1;
  int ok = status == GL_FRAMEBUFFER_COMPLETE && !bad && e == GL_NO_ERROR;
  printf("NWGL shadowatlas case=empty-layered fb=%d layers=%d status=0x%x%s gl_error=0x%x ok=%d\n", fb_size,
         ATLAS_LAYERS, status, detail, e, ok);
  free(a);
  p_glDeleteProgram(prog);
  p_glDeleteBuffers(1, &vbo);
  p_glDeleteVertexArrays(1, &vao);
  p_glDeleteFramebuffers(1, &fb);
  glDeleteTextures(1, &atlas);
  drain();
  return ok;
}

/* EEVEE's atlas allocation: 1024x1024 R32UI 2D array of `layers` layers, written and read at the last texel */
static int shadow_alloc_case(int layers) {
  GLuint t = 0;
  unsigned value = 0x12345678u, back = 0;
  drain();
  glGenTextures(1, &t);
  glBindTexture(GL_TEXTURE_2D_ARRAY, t);
  p_glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_R32UI, 1024, 1024, layers, 0, GL_RED_INTEGER, GL_UNSIGNED_INT, NULL);
  GLenum e_alloc = glGetError();
  GLenum e_rw = GL_NO_ERROR;
  if (e_alloc == GL_NO_ERROR) {
    p_glTexSubImage3D(GL_TEXTURE_2D_ARRAY, 0, 1023, 1023, layers - 1, 1, 1, 1, GL_RED_INTEGER, GL_UNSIGNED_INT, &value);
    if (p_glGetTextureSubImage)
      p_glGetTextureSubImage(t, 0, 1023, 1023, layers - 1, 1, 1, 1, GL_RED_INTEGER, GL_UNSIGNED_INT, sizeof(back),
                             &back);
    e_rw = glGetError();
  }
  glDeleteTextures(1, &t);
  drain();
  int ok = e_alloc == GL_NO_ERROR && e_rw == GL_NO_ERROR && (!p_glGetTextureSubImage || back == value);
  printf("NWGL shadowatlas case=alloc size=1024x1024x%d bytes=%llu alloc=0x%x readback=0x%x/0x%x ok=%d\n", layers,
         (unsigned long long)layers << 22, e_alloc, back, e_rw, ok);
  return ok;
}

/* the 512 MiB atlas after 2 GiB of other textures are live (B16's heavy scene had much else allocated): printed,
   not judged; shows whether the GPU pool, rather than the size, refuses it */
static void shadow_alloc_pressure(void) {
  enum { HELD = 32 };
  GLuint held[HELD];
  int made = 0;
  drain();
  glGenTextures(HELD, held);
  for (int i = 0; i < HELD; ++i) {
    glBindTexture(GL_TEXTURE_2D, held[i]);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 4096, 4096, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL); /* 64 MiB */
    if (glGetError() != GL_NO_ERROR) break;
    ++made;
  }
  printf("NWGL shadowatlas case=alloc-pressure held_mib=%d judged=0\n", made * 64);
  shadow_alloc_case(128);
  glDeleteTextures(HELD, held);
  drain();
}

/* the 512 MiB atlas while 4000 small buffers are live (B16's two reject-screen-create lines name 4037 and 4079
   live slots): printed, not judged */
static void shadow_alloc_slots(void) {
  enum { HELD = 4000 };
  GLuint *held = (GLuint *)calloc(HELD, sizeof(GLuint));
  int made = 0;
  if (!held) return;
  drain();
  p_glGenBuffers(HELD, held);
  for (int i = 0; i < HELD; ++i) {
    p_glBindBuffer(GL_ARRAY_BUFFER, held[i]);
    p_glBufferData(GL_ARRAY_BUFFER, 65536, NULL, GL_STATIC_DRAW);
    if (glGetError() != GL_NO_ERROR) break;
    ++made;
  }
  p_glBindBuffer(GL_ARRAY_BUFFER, 0);
  printf("NWGL shadowatlas case=alloc-slots held_buffers=%d judged=0\n", made);
  shadow_alloc_case(128);
  p_glDeleteBuffers(HELD, held);
  free(held);
  drain();
}

static int test_shadowatlas(void) {
  static const int sizes[3] = {1024, 8192, 16384};
  int bad = 0, start_errors = g_errors;
  GLint max_w = 0;
  if (!has_ext_in(g_core_ext, "GL_ARB_shader_viewport_layer_array") || !p_glViewportIndexedf ||
      !p_glFramebufferParameteri || !p_glBindImageTexture) {
    /* without the extension only the allocations run (judged FAIL: the rest is what this test is for) */
    printf("NWGL shadowatlas case=atomic skipped=1\n");
    shadow_alloc_case(32);
    shadow_alloc_case(64);
    shadow_alloc_case(128);
    shadow_alloc_slots();
    printf("NWGL shadowatlas skipped=1 result=FAIL\n");
    return 0;
  }
  glGetIntegerv(GL_MAX_FRAMEBUFFER_WIDTH_, &max_w);
  GLuint prog = program_gs(k_vs_shadow, NULL, k_fs_shadow);
  for (int i = 0; i < 3; ++i) {
    if (sizes[i] > max_w) {
      printf("NWGL shadowatlas case=atomic fb=%d skipped=1 max=%d\n", sizes[i], max_w);
      bad += i < 2;
      continue;
    }
    int ok = prog ? shadow_case(prog, sizes[i]) : 0;
    if (i < 2) bad += !ok; /* 16384: printed, not judged */
  }
  if (prog) p_glDeleteProgram(prog);
  bad += !shadow_layered_case();
  bad += !shadow_alloc_case(32);
  bad += !shadow_alloc_case(64);
  bad += !shadow_alloc_case(128);
  shadow_alloc_pressure();
  shadow_alloc_slots();
  bad += !normal_draw_works("after-shadowatlas");
  int ok = !bad;
  printf("NWGL shadowatlas failed_checks=%d gl_errors=%d result=%s\n", bad, g_errors - start_errors,
         ok ? "PASS" : "FAIL");
  return ok;
}

/* ------------------------------------------------------------------------------------------- P51 layercopy */
/* a new texture (GL_TEXTURE_CUBE_MAP: 6 faces; GL_TEXTURE_2D_ARRAY: `layers`) of size x size, `levels` levels,
   level 0 of layer i filled with k_layer_rgb[i] (zero when !fill) */
static GLuint uniform_layers(GLenum target, int size, int layers, int levels, int fill) {
  GLuint t = 0;
  unsigned char *data = (unsigned char *)calloc((size_t)size * size * 4 * (size_t)layers, 1);
  glGenTextures(1, &t);
  glBindTexture(target, t);
  for (int l = 0; l < layers && data && fill; ++l)
    for (int p = 0; p < size * size; ++p) {
      unsigned char *px = data + ((size_t)l * size * size + (size_t)p) * 4;
      px[0] = k_layer_rgb[l][0];
      px[1] = k_layer_rgb[l][1];
      px[2] = k_layer_rgb[l][2];
      px[3] = 255;
    }
  for (int lv = 0; lv < levels; ++lv) {
    int s = size >> lv;
    if (target == GL_TEXTURE_CUBE_MAP) {
      for (int f = 0; f < 6; ++f)
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + f, lv, GL_RGBA8, s, s, 0, GL_RGBA, GL_UNSIGNED_BYTE,
                     lv == 0 && data ? data + (size_t)f * size * size * 4 : NULL);
    } else {
      p_glTexImage3D(target, lv, GL_RGBA8, s, s, layers, 0, GL_RGBA, GL_UNSIGNED_BYTE, lv == 0 ? data : NULL);
    }
  }
  glTexParameteri(target, GL_TEXTURE_BASE_LEVEL, 0);
  glTexParameteri(target, GL_TEXTURE_MAX_LEVEL, levels - 1);
  glTexParameteri(target, GL_TEXTURE_MIN_FILTER, levels > 1 ? GL_LINEAR_MIPMAP_LINEAR : GL_NEAREST);
  free(data);
  return t;
}

/* pixel (0,0) of every layer at `level` against want[layer] */
static int level_match(GLenum target, GLuint t, int size, int layers, int level,
                       const unsigned char (*want)[3], char *got, size_t got_size) {
  int s = size >> level, n = 0;
  size_t layer_bytes = (size_t)s * s * 4;
  unsigned char *image = (unsigned char *)calloc(layer_bytes * (size_t)layers, 1);
  got[0] = 0;
  if (!image) return 0;
  glBindTexture(target, t);
  if (target == GL_TEXTURE_CUBE_MAP) {
    for (int f = 0; f < layers; ++f)
      glGetTexImage(GL_TEXTURE_CUBE_MAP_POSITIVE_X + f, level, GL_RGBA, GL_UNSIGNED_BYTE, image + (size_t)f * layer_bytes);
  } else {
    glGetTexImage(target, level, GL_RGBA, GL_UNSIGNED_BYTE, image);
  }
  for (int l = 0; l < layers; ++l) {
    const unsigned char *px = image + (size_t)l * layer_bytes;
    n += px[0] == want[l][0] && px[1] == want[l][1] && px[2] == want[l][2];
    size_t used = strlen(got);
    snprintf(got + used, got_size - used, "%s%u.%u.%u", l ? "/" : "", px[0], px[1], px[2]);
  }
  free(image);
  return n;
}

static int copy_report(const char *name, int matched, int layers, const char *got) {
  GLenum e = glGetError();
  drain();
  int ok = matched == layers && e == GL_NO_ERROR;
  printf("NWGL layercopy case=%s layers_ok=%d/%d layers=%s gl_error=0x%x ok=%d\n", name, matched, layers, got, e, ok);
  return ok;
}

static int test_layercopy(void) {
  unsigned char want[8][3];
  char got[160];
  int bad = 0, start_errors = g_errors;
  GLuint rfb = 0, dfb = 0;
  drain();
  p_glGenFramebuffers(1, &rfb);
  p_glGenFramebuffers(1, &dfb);
  /* blit: 2D array 16x16x3, layer i -> layer 2-i */
  {
    GLuint src = uniform_layers(GL_TEXTURE_2D_ARRAY, 16, 3, 1, 1), dst = uniform_layers(GL_TEXTURE_2D_ARRAY, 16, 3, 1, 0);
    for (int i = 0; i < 3; ++i) {
      p_glBindFramebuffer(GL_READ_FRAMEBUFFER, rfb);
      p_glFramebufferTextureLayer(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, src, 0, i);
      p_glBindFramebuffer(GL_DRAW_FRAMEBUFFER, dfb);
      p_glFramebufferTextureLayer(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, dst, 0, 2 - i);
      p_glBlitFramebuffer(0, 0, 16, 16, 0, 0, 16, 16, GL_COLOR_BUFFER_BIT, GL_NEAREST);
      memcpy(want[2 - i], k_layer_rgb[i], 3);
    }
    p_glBindFramebuffer(GL_FRAMEBUFFER, 0);
    bad += !copy_report("blit-array", level_match(GL_TEXTURE_2D_ARRAY, dst, 16, 3, 0, (const unsigned char(*)[3])want,
                                                  got, sizeof(got)), 3, got);
    glDeleteTextures(1, &src);
    glDeleteTextures(1, &dst);
  }
  /* blit between framebuffers attached layered (glFramebufferTexture): GL reads and writes layer 0 only
     (GL 4.6 18.3.2) */
  {
    GLuint src = uniform_layers(GL_TEXTURE_2D_ARRAY, 16, 3, 1, 1), dst = uniform_layers(GL_TEXTURE_2D_ARRAY, 16, 3, 1, 0);
    p_glBindFramebuffer(GL_READ_FRAMEBUFFER, rfb);
    p_glFramebufferTexture(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, src, 0);
    p_glBindFramebuffer(GL_DRAW_FRAMEBUFFER, dfb);
    p_glFramebufferTexture(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, dst, 0);
    p_glBlitFramebuffer(0, 0, 16, 16, 0, 0, 16, 16, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    memcpy(want[0], k_layer_rgb[0], 3);
    memset(want[1], 0, 3);
    memset(want[2], 0, 3);
    p_glBindFramebuffer(GL_FRAMEBUFFER, 0);
    bad += !copy_report("blit-layered", level_match(GL_TEXTURE_2D_ARRAY, dst, 16, 3, 0,
                                                    (const unsigned char(*)[3])want, got, sizeof(got)), 3, got);
    glDeleteTextures(1, &src);
    glDeleteTextures(1, &dst);
  }
  /* blit: cube face f -> face f */
  {
    GLuint src = uniform_layers(GL_TEXTURE_CUBE_MAP, 16, 6, 1, 1), dst = uniform_layers(GL_TEXTURE_CUBE_MAP, 16, 6, 1, 0);
    for (int f = 0; f < 6; ++f) {
      p_glBindFramebuffer(GL_READ_FRAMEBUFFER, rfb);
      p_glFramebufferTextureLayer(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, src, 0, f);
      p_glBindFramebuffer(GL_DRAW_FRAMEBUFFER, dfb);
      p_glFramebufferTextureLayer(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, dst, 0, f);
      p_glBlitFramebuffer(0, 0, 16, 16, 0, 0, 16, 16, GL_COLOR_BUFFER_BIT, GL_NEAREST);
      memcpy(want[f], k_layer_rgb[f], 3);
    }
    p_glBindFramebuffer(GL_FRAMEBUFFER, 0);
    bad += !copy_report("blit-cube", level_match(GL_TEXTURE_CUBE_MAP, dst, 16, 6, 0, (const unsigned char(*)[3])want,
                                                 got, sizeof(got)), 6, got);
    glDeleteTextures(1, &src);
    glDeleteTextures(1, &dst);
  }
  /* glCopyImageSubData: the whole cube map (6 faces as depth 6) */
  if (p_glCopyImageSubData) {
    GLuint src = uniform_layers(GL_TEXTURE_CUBE_MAP, 8, 6, 1, 1), dst = uniform_layers(GL_TEXTURE_CUBE_MAP, 8, 6, 1, 0);
    p_glCopyImageSubData(src, GL_TEXTURE_CUBE_MAP, 0, 0, 0, 0, dst, GL_TEXTURE_CUBE_MAP, 0, 0, 0, 0, 8, 8, 6);
    for (int f = 0; f < 6; ++f) memcpy(want[f], k_layer_rgb[f], 3);
    bad += !copy_report("copyimage-cube", level_match(GL_TEXTURE_CUBE_MAP, dst, 8, 6, 0,
                                                      (const unsigned char(*)[3])want, got, sizeof(got)), 6, got);
    glDeleteTextures(1, &src);
    glDeleteTextures(1, &dst);
    /* 2D array layers 1..2 -> 0..1 */
    src = uniform_layers(GL_TEXTURE_2D_ARRAY, 8, 3, 1, 1);
    dst = uniform_layers(GL_TEXTURE_2D_ARRAY, 8, 3, 1, 0);
    p_glCopyImageSubData(src, GL_TEXTURE_2D_ARRAY, 0, 0, 0, 1, dst, GL_TEXTURE_2D_ARRAY, 0, 0, 0, 0, 8, 8, 2);
    memcpy(want[0], k_layer_rgb[1], 3);
    memcpy(want[1], k_layer_rgb[2], 3);
    memset(want[2], 0, 3);
    bad += !copy_report("copyimage-array", level_match(GL_TEXTURE_2D_ARRAY, dst, 8, 3, 0,
                                                       (const unsigned char(*)[3])want, got, sizeof(got)), 3, got);
    glDeleteTextures(1, &src);
    glDeleteTextures(1, &dst);
  } else {
    printf("NWGL layercopy case=copyimage skipped=1\n");
  }
  /* glGenerateMipmap: level 3 (1x1) of an 8x8 cube map and 2D array */
  if (p_glGenerateMipmap) {
    GLuint cube = uniform_layers(GL_TEXTURE_CUBE_MAP, 8, 6, 4, 1), arr = uniform_layers(GL_TEXTURE_2D_ARRAY, 8, 3, 4, 1);
    glBindTexture(GL_TEXTURE_CUBE_MAP, cube);
    p_glGenerateMipmap(GL_TEXTURE_CUBE_MAP);
    glBindTexture(GL_TEXTURE_2D_ARRAY, arr);
    p_glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
    for (int f = 0; f < 6; ++f) memcpy(want[f], k_layer_rgb[f], 3);
    bad += !copy_report("mipmap-cube", level_match(GL_TEXTURE_CUBE_MAP, cube, 8, 6, 3, (const unsigned char(*)[3])want,
                                                   got, sizeof(got)), 6, got);
    bad += !copy_report("mipmap-array", level_match(GL_TEXTURE_2D_ARRAY, arr, 8, 3, 3,
                                                    (const unsigned char(*)[3])want, got, sizeof(got)), 3, got);
    glDeleteTextures(1, &cube);
    glDeleteTextures(1, &arr);
  } else {
    printf("NWGL layercopy case=mipmap skipped=1\n");
  }
  p_glBindFramebuffer(GL_FRAMEBUFFER, 0);
  p_glDeleteFramebuffers(1, &rfb);
  p_glDeleteFramebuffers(1, &dfb);
  bad += !normal_draw_works("after-layercopy");
  int ok = !bad;
  printf("NWGL layercopy failed_checks=%d gl_errors=%d result=%s\n", bad, g_errors - start_errors, ok ? "PASS" : "FAIL");
  return ok;
}

/* ------------------------------------------------------------------------------------------- P51 drawbuf0none */
static const char *k_fs_out1 =
    "#version 330 core\n"
    "layout(location = 1) out vec4 c1;\n"
    "void main() { c1 = vec4(0.0, 1.0, 0.0, 1.0); }\n";

static int drawbuf_case(int both) {
  static const GLfloat blue[4] = {0, 0, 1, 1};
  GLuint fbo = 0, rb[2] = {0, 0}, prog = program(k_vs, k_fs_out1, NULL, NULL), vao = 0, vbo = 0;
  unsigned char a[4] = {0}, b[4] = {0};
  drain();
  p_glGenFramebuffers(1, &fbo);
  p_glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  p_glGenRenderbuffers(2, rb);
  for (int i = 0; i < 2; ++i) {
    p_glBindRenderbuffer(GL_RENDERBUFFER, rb[i]);
    p_glRenderbufferStorage(GL_RENDERBUFFER, GL_RGBA8, 64, 64);
  }
  if (both) p_glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, rb[0]);
  p_glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_RENDERBUFFER, rb[1]);
  GLenum status = p_glCheckFramebufferStatus(GL_FRAMEBUFFER);
  {
    const GLenum all[2] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
    const GLenum second[2] = {GL_NONE, GL_COLOR_ATTACHMENT1};
    p_glDrawBuffers(2, both ? all : second);
    if (both) p_glClearBufferfv(GL_COLOR, 0, blue);
    p_glClearBufferfv(GL_COLOR, 1, blue);
    p_glDrawBuffers(2, second);
  }
  glViewport(0, 0, 64, 64);
  if (prog) {
    p_glUseProgram(prog);
    triangle(&vao, &vbo);
    p_glUseProgram(0);
  }
  glReadBuffer(GL_COLOR_ATTACHMENT1);
  glReadPixels(32, 32, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, b);
  if (both) {
    glReadBuffer(GL_COLOR_ATTACHMENT0);
    glReadPixels(32, 32, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, a);
  }
  GLenum e = glGetError();
  drain();
  int ok = prog && status == GL_FRAMEBUFFER_COMPLETE && b[0] == 0 && b[1] == 255 && b[2] == 0 &&
           (!both || (a[0] == 0 && a[1] == 0 && a[2] == 255)) && e == GL_NO_ERROR;
  printf("NWGL drawbuf0none case=%s status=0x%x attachment1=%u.%u.%u attachment0=%s%u.%u.%u gl_error=0x%x ok=%d\n",
         both ? "both-attached" : "only-attachment1", status, b[0], b[1], b[2], both ? "" : "-", a[0], a[1], a[2], e,
         ok);
  if (prog) p_glDeleteProgram(prog);
  if (vbo) p_glDeleteBuffers(1, &vbo);
  if (vao) p_glDeleteVertexArrays(1, &vao);
  p_glBindFramebuffer(GL_FRAMEBUFFER, 0);
  p_glDeleteFramebuffers(1, &fbo);
  p_glDeleteRenderbuffers(2, rb);
  return ok;
}

static int test_drawbuf0none(void) {
  int start_errors = g_errors, bad = 0;
  if (!p_glDrawBuffers) {
    printf("NWGL drawbuf0none skipped=1 result=FAIL\n");
    return 0;
  }
  bad += !drawbuf_case(1);
  bad += !drawbuf_case(0);
  bad += !normal_draw_works("after-drawbuf0none");
  int ok = !bad;
  printf("NWGL drawbuf0none failed_checks=%d gl_errors=%d result=%s\n", bad, g_errors - start_errors,
         ok ? "PASS" : "FAIL");
  return ok;
}

/* ------------------------------------------------------------------------------------------- P53 poolramp */
/* The KMD's segment-3 receipt (pool_windows.c AdmissionMemoryPoolUnlock stages it when the promised or
   committed size moves by 16 MiB or a failure count changes; a worker writes it, so it can lag by one step).
   Same key as nwoas_scripts/gpucov/probe/nwgpuprobe_mem.inc. */
static const wchar_t k_pool_key[] = L"SYSTEM\\CurrentControlSet\\Enum\\ACPI\\APPL0002\\0\\Device Parameters";
#define MIB_OF(bytes) ((unsigned long long)((bytes) >> 20))

static void pool_receipt_line(const char *when) {
  static unsigned char raw[8192];
  ADMISSION_POOL_DEMAND_RECEIPT r;
  DWORD bytes = sizeof(raw);
  LONG rc = RegGetValueW(HKEY_LOCAL_MACHINE, k_pool_key, L"Wom1M2PoolDemand", RRF_RT_REG_BINARY, NULL, raw, &bytes);
  if (rc != ERROR_SUCCESS) {
    printf("NWGL %s pool when=%s read=0 error=%ld\n", g_test, when, rc);
    return;
  }
  ZeroMemory(&r, sizeof(r));
  memcpy(&r, raw, bytes < sizeof(r) ? bytes : sizeof(r));
  if (r.Version != ADMISSION_POOL_DEMAND_RECEIPT_VERSION || r.Bytes != sizeof(r) || bytes != sizeof(r)) {
    printf("NWGL %s pool when=%s read=1 version=%u bytes=%u value_bytes=%lu expected=%u/%u layout=mismatch\n", g_test,
           when, r.Version, r.Bytes, bytes, ADMISSION_POOL_DEMAND_RECEIPT_VERSION, (unsigned)sizeof(r));
    return;
  }
  const unsigned long long g = r.GranuleBytes ? r.GranuleBytes : 65536ull;
  const ADMISSION_POOL_RESERVE_FAILURE *f = &r.LastReserveFailure;
  printf("NWGL %s pool when=%s read=1 version=%u segment_mib=%llu admit_mib=%llu base_segment_mib=%llu ram_mib=%llu "
         "reserved_mib=%llu peak_reserved_mib=%llu promised_mib=%llu held_mib=%llu committed_mib=%llu "
         "reserved_allocations=%llu reserve_failures=%llu floor_refusals=%llu segment_refusals=%llu "
         "headroom_refusals=%llu refusals_low_nosignal_backing_arith=%llu,%llu,%llu,%llu new_slab_failures=%llu "
         "pressure_waits=%llu pressure_failed=%llu native_staging_mib=%llu\n",
         g_test, when, r.Version, MIB_OF(r.SegmentBytes), MIB_OF(r.AdmitGranules * g), MIB_OF(r.BaseSegmentBytes),
         MIB_OF(r.RamBytes), MIB_OF(r.ReservedBytes), MIB_OF(r.PeakReservedBytes), MIB_OF(r.TotalPromisedBytes),
         MIB_OF(r.HeldGranules * g), MIB_OF(r.Stats.CommittedGranules * g), r.ReservedAllocations, r.ReserveFailures,
         r.FloorRefusals, r.SegmentRefusals, r.HeadroomRefusals, r.RefusalCounts[0], r.RefusalCounts[1],
         r.RefusalCounts[2], r.RefusalCounts[3], r.NewSlabFailures, r.PressureWaits, r.PressureFailed,
         MIB_OF(r.NativeStagingBytes));
  /* P53 turn 2: what bounds segment 3 (pool_windows.c AdmissionPoolDemandStart; render_pool_demand.c
     AdmissionPoolDemandSegmentBytesShare): min(window capacity, broker - 256 MiB, share - aperture reserve),
     64 MiB steps. The window capacity itself is not in the receipt: segment < both other bounds means the
     window decided. share = VidMm's TotalSystemMemoryAvailableForGraphics as the KMD read the machine policy */
  printf("NWGL %s pool-bounds when=%s segment_mib=%llu broker_mib=%llu broker_bound_mib=%llu graphics_share_mib=%llu "
         "share_bound_mib=%llu base_segment_mib=%llu pool_percent=%u policy_percent=%u policy_max_percent=%u "
         "policy_cpu_only_mib=%u policy_flags=0x%x\n",
         g_test, when, MIB_OF(r.SegmentBytes), MIB_OF(r.BrokerBytes),
         r.BrokerBytes > (256ull << 20) ? MIB_OF(r.BrokerBytes - (256ull << 20)) : 0ull, MIB_OF(r.GraphicsShareBytes),
         r.GraphicsShareBytes > (256ull << 20) ? MIB_OF(r.GraphicsShareBytes - (256ull << 20)) : 0ull,
         MIB_OF(r.BaseSegmentBytes), r.PoolPercent, r.PolicyPercent, r.PolicyMaxPercent, r.PolicyCpuOnlyMiB,
         r.PolicyFlags);
  /* reason: render_pool_demand.h ADMISSION_POOL_REFUSAL_* (0 none recorded, 1 low memory, 2 no signal,
     3 backing pages, 4 arithmetic, 5 headroom, 6 segment = the P38 admission cap) */
  printf("NWGL %s pool-last-refusal when=%s reason=%u request_bytes=0x%llx reserved_mib=%llu held_mib=%llu "
         "committed_mib=%llu high=%u low=%u required_mib=%llu reserve_cap_mib=%llu private_mib=%llu time_ms=%llu\n",
         g_test, when, f->Reason, f->RequestBytes, MIB_OF(f->ReservedBytes), MIB_OF(f->HeldBytes),
         MIB_OF(f->CommittedBytes), f->HighMemory, f->LowMemory, MIB_OF(f->RequiredGranules * g),
         MIB_OF(f->ReserveCapGranules * g), MIB_OF(f->PrivateGranules * g), f->TimeMs);
}

static IDXGIAdapter3 *g_dxgi_adapter;
static unsigned g_dxgi_vendor;
static int dxgi_memory(DXGI_QUERY_VIDEO_MEMORY_INFO *loc, DXGI_QUERY_VIDEO_MEMORY_INFO *non) {
  ZeroMemory(loc, sizeof(*loc));
  ZeroMemory(non, sizeof(*non));
  if (!g_dxgi_adapter) {
    IDXGIFactory1 *f = NULL;
    if (FAILED(CreateDXGIFactory1(&IID_IDXGIFactory1, (void **)&f)) || !f) return 0;
    for (UINT i = 0; !g_dxgi_adapter && i < 8u; ++i) {
      IDXGIAdapter1 *a = NULL;
      DXGI_ADAPTER_DESC1 d;
      if (IDXGIFactory1_EnumAdapters1(f, i, &a) != S_OK || !a) break;
      if (SUCCEEDED(IDXGIAdapter1_GetDesc1(a, &d)) && !(d.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) &&
          SUCCEEDED(IDXGIAdapter1_QueryInterface(a, &IID_IDXGIAdapter3, (void **)&g_dxgi_adapter)))
        g_dxgi_vendor = d.VendorId;
      IDXGIAdapter1_Release(a);
    }
    IDXGIFactory1_Release(f);
    if (!g_dxgi_adapter) return 0;
  }
  return SUCCEEDED(IDXGIAdapter3_QueryVideoMemoryInfo(g_dxgi_adapter, 0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, loc)) &&
         SUCCEEDED(IDXGIAdapter3_QueryVideoMemoryInfo(g_dxgi_adapter, 0, DXGI_MEMORY_SEGMENT_GROUP_NON_LOCAL, non));
}

/* Windows memory as the UMD's measure-memory-system/-process lines see it, plus DXGI's local budget/usage */
static void memory_line(const char *when) {
  MEMORYSTATUSEX m;
  PROCESS_MEMORY_COUNTERS_EX p;
  DXGI_QUERY_VIDEO_MEMORY_INFO loc, non;
  ZeroMemory(&m, sizeof(m));
  ZeroMemory(&p, sizeof(p));
  m.dwLength = sizeof(m);
  p.cb = sizeof(p);
  int have_m = GlobalMemoryStatusEx(&m) != FALSE;
  int have_p = K32GetProcessMemoryInfo(GetCurrentProcess(), (PROCESS_MEMORY_COUNTERS *)&p, sizeof(p)) != FALSE;
  int have_d = dxgi_memory(&loc, &non);
  printf("NWGL %s memory when=%s os=%d avail_phys_mib=%llu total_phys_mib=%llu avail_commit_mib=%llu "
         "total_commit_mib=%llu load=%lu process=%d private_mib=%llu dxgi=%d vendor=0x%x local_budget_mib=%llu "
         "local_usage_mib=%llu nonlocal_budget_mib=%llu nonlocal_usage_mib=%llu\n",
         g_test, when, have_m, MIB_OF(m.ullAvailPhys), MIB_OF(m.ullTotalPhys), MIB_OF(m.ullAvailPageFile),
         MIB_OF(m.ullTotalPageFile), m.dwMemoryLoad, have_p, MIB_OF((unsigned long long)p.PrivateUsage), have_d,
         g_dxgi_vendor, MIB_OF(loc.Budget), MIB_OF(loc.CurrentUsage), MIB_OF(non.Budget), MIB_OF(non.CurrentUsage));
}

/* EEVEE's atlas as Blender's GL backend creates it (immutable storage, one level): written at the last texel,
   read back, deleted. Returns 1 when it allocated and the texel came back. */
static int ramp_atlas(int layers, GLenum *alloc_error) {
  GLuint t = 0;
  unsigned value = 0x5a5a0000u | (unsigned)layers, back = 0;
  GLenum e_rw = GL_NO_ERROR;
  drain();
  glGenTextures(1, &t);
  glBindTexture(GL_TEXTURE_2D_ARRAY, t);
  if (p_glTexStorage3D)
    p_glTexStorage3D(GL_TEXTURE_2D_ARRAY, 1, GL_R32UI, 1024, 1024, layers);
  else
    p_glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_R32UI, 1024, 1024, layers, 0, GL_RED_INTEGER, GL_UNSIGNED_INT, NULL);
  GLenum e_alloc = glGetError();
  if (e_alloc == GL_NO_ERROR) {
    p_glTexSubImage3D(GL_TEXTURE_2D_ARRAY, 0, 1023, 1023, layers - 1, 1, 1, 1, GL_RED_INTEGER, GL_UNSIGNED_INT, &value);
    if (p_glGetTextureSubImage)
      p_glGetTextureSubImage(t, 0, 1023, 1023, layers - 1, 1, 1, 1, GL_RED_INTEGER, GL_UNSIGNED_INT, sizeof(back),
                             &back);
    e_rw = glGetError();
  }
  glBindTexture(GL_TEXTURE_2D_ARRAY, 0);
  glDeleteTextures(1, &t);
  drain();
  if (alloc_error) *alloc_error = e_alloc;
  return e_alloc == GL_NO_ERROR && e_rw == GL_NO_ERROR && (!p_glGetTextureSubImage || back == value);
}

enum { RAMP_STEPS = 15, RAMP_STEP_TEX = 12, RAMP_STEP_BUF = 1024 }; /* 12 x 16 MiB + 1024 x 64 KiB = 256 MiB */
static GLuint g_ramp_tex[RAMP_STEPS * RAMP_STEP_TEX];
static GLuint g_ramp_buf[RAMP_STEPS * RAMP_STEP_BUF];
static int g_ramp_tex_made, g_ramp_buf_made;
static int g_ramp_steps = RAMP_STEPS; /* --ramp-steps N (VM self-check only) */

static unsigned long long ramp_held_mib(void) {
  return (unsigned long long)g_ramp_tex_made * 16u + (unsigned long long)g_ramp_buf_made / 16u;
}

/* one 256 MiB step; 0 (with the first refused object's error) when an object is refused */
static int ramp_step(GLenum *error, const char **what) {
  static const unsigned char texel[4] = {1, 2, 3, 4};
  *error = GL_NO_ERROR;
  *what = "-";
  for (int i = 0; i < RAMP_STEP_TEX; ++i) {
    GLuint t = 0;
    glGenTextures(1, &t);
    glBindTexture(GL_TEXTURE_2D, t);
    if (p_glTexStorage2D)
      p_glTexStorage2D(GL_TEXTURE_2D, 1, GL_RGBA8, 2048, 2048);
    else
      glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 2048, 2048, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    GLenum e = glGetError();
    if (e == GL_NO_ERROR) {
      glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, texel); /* used, as in an app */
      e = glGetError();
    }
    glBindTexture(GL_TEXTURE_2D, 0);
    if (e != GL_NO_ERROR) {
      glDeleteTextures(1, &t);
      *error = e;
      *what = "texture";
      return 0;
    }
    g_ramp_tex[g_ramp_tex_made++] = t;
  }
  for (int i = 0; i < RAMP_STEP_BUF; ++i) {
    GLuint b = 0;
    p_glGenBuffers(1, &b);
    p_glBindBuffer(GL_ARRAY_BUFFER, b);
    p_glBufferData(GL_ARRAY_BUFFER, 65536, NULL, GL_STATIC_DRAW);
    GLenum e = glGetError();
    p_glBindBuffer(GL_ARRAY_BUFFER, 0);
    if (e != GL_NO_ERROR) {
      p_glDeleteBuffers(1, &b);
      *error = e;
      *what = "buffer";
      return 0;
    }
    g_ramp_buf[g_ramp_buf_made++] = b;
  }
  return 1;
}

/* deletes the newest `steps` steps' objects (at most what exists) */
static void ramp_release(int steps) {
  int tex = steps * RAMP_STEP_TEX, buf = steps * RAMP_STEP_BUF;
  if (tex > g_ramp_tex_made) tex = g_ramp_tex_made;
  if (buf > g_ramp_buf_made) buf = g_ramp_buf_made;
  if (tex) glDeleteTextures(tex, &g_ramp_tex[g_ramp_tex_made - tex]);
  if (buf) p_glDeleteBuffers(buf, &g_ramp_buf[g_ramp_buf_made - buf]);
  g_ramp_tex_made -= tex;
  g_ramp_buf_made -= buf;
  drain();
}

static int test_poolramp(void) {
  int judged_2g = -1, first_fail_mib = -1, ok_release = 0, ok_draw = 0, start_errors = g_errors;
  char when[48];
  g_ramp_tex_made = g_ramp_buf_made = 0;
  drain();
  memory_line("start");
  pool_receipt_line("start");
  printf("NWGL poolramp storage=%d step_mib=256 steps_max=%d atlas=1024x1024xN R32UI\n", p_glTexStorage3D != NULL,
         g_ramp_steps);
  for (int s = 0; s < g_ramp_steps; ++s) {
    GLenum held_error;
    const char *what;
    DWORD t0 = GetTickCount();
    int made = ramp_step(&held_error, &what);
    DWORD step_ms = GetTickCount() - t0;
    unsigned long long held = ramp_held_mib();
    snprintf(when, sizeof(when), "step%d", s + 1);
    if (!made) {
      printf("NWGL poolramp step=%d held_mib=%llu objects=%d held_refused=%s error=0x%x step_ms=%lu\n", s + 1, held,
             g_ramp_tex_made + g_ramp_buf_made, what, held_error, step_ms);
      memory_line(when);
      pool_receipt_line(when);
      break;
    }
    if (held < 2048u) {
      printf("NWGL poolramp step=%d held_mib=%llu objects=%d step_ms=%lu\n", s + 1, held,
             g_ramp_tex_made + g_ramp_buf_made, step_ms);
      continue;
    }
    GLenum e128 = 0, e64 = 0, e32 = 0;
    int a128 = ramp_atlas(128, &e128), a64 = -1, a32 = -1;
    if (!a128) {
      a64 = ramp_atlas(64, &e64);
      a32 = ramp_atlas(32, &e32);
      if (first_fail_mib < 0) first_fail_mib = (int)held;
    }
    if (held == 2048u) judged_2g = a128;
    printf("NWGL poolramp step=%d held_mib=%llu objects=%d step_ms=%lu atlas128=%d/0x%x atlas64=%d/0x%x "
           "atlas32=%d/0x%x\n",
           s + 1, held, g_ramp_tex_made + g_ramp_buf_made, step_ms, a128, e128, a64, e64, a32, e32);
    memory_line(when);
    pool_receipt_line(when);
  }
  unsigned long long peak = ramp_held_mib();
  printf("NWGL poolramp ramp peak_held_mib=%llu first_atlas_failure_held_mib=%d judged_2g=%d\n", peak, first_fail_mib,
         judged_2g);
  if (peak >= 3328u) {
    /* churn: Blender frees and allocates while it renders; does a promise just given back count at once? */
    ramp_release(4);
    GLenum e = 0;
    int now = ramp_atlas(128, &e), fin = -1, ms100 = -1, s1 = -1;
    if (!now) {
      glFinish();
      fin = ramp_atlas(128, &e);
    }
    if (!now && !fin) {
      Sleep(100);
      ms100 = ramp_atlas(128, &e);
    }
    if (!now && !fin && !ms100) {
      Sleep(1000);
      s1 = ramp_atlas(128, &e);
    }
    printf("NWGL poolramp churn held_mib=%llu freed_mib=%llu now=%d finish=%d after_100ms=%d after_1s=%d last_error=0x%x\n",
           ramp_held_mib(), peak - ramp_held_mib(), now, fin, ms100, s1, e);
    memory_line("churn");
    pool_receipt_line("churn");
  }
  ramp_release(RAMP_STEPS);
  glFinish();
  Sleep(1000);
  {
    GLenum e = 0;
    ok_release = ramp_atlas(128, &e);
    printf("NWGL poolramp step=after-release held_mib=%llu atlas128=%d/0x%x ok=%d\n", ramp_held_mib(), ok_release, e,
           ok_release);
  }
  memory_line("end");
  pool_receipt_line("end");
  ok_draw = normal_draw_works("after-poolramp");
  int ok = judged_2g == 1 && ok_release && ok_draw;
  printf("NWGL poolramp judged_2g=%d after_release=%d draw=%d gl_errors=%d result=%s\n", judged_2g, ok_release,
         ok_draw, g_errors - start_errors, ok ? "PASS" : "FAIL");
  return ok;
}

/* ------------------------------------------------------------------------------------------- harness */
static const struct {
  const char *name;
  int (*fn)(void);
} k_tests[] = {{"info", test_info},         {"buffers", test_buffers}, {"cubemap", test_cubemap},
               {"readback", test_readback}, {"layered", test_layered}, {"recover", test_recover},
               {"blenderinit", test_blenderinit}, {"shared", test_shared}, {"xfb", test_xfb},
               {"msaa", test_msaa},         {"compute", test_compute}, {"shadowatlas", test_shadowatlas},
               {"layercopy", test_layercopy}, {"drawbuf0none", test_drawbuf0none},
               {"poolramp", test_poolramp}};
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

/* P50 --isolate: every selected test in a child process of this program (inherits stdout/stderr) */
static int run_isolated(const int *selected) {
  char self[MAX_PATH];
  int passed = 0, failed = 0;
  char summary[1024] = "";
  if (!GetModuleFileNameA(NULL, self, sizeof(self))) {
    printf("NWGL isolate step=self error=%lu result=FAIL\n", GetLastError());
    return 1;
  }
  printf("NWGL start isolate=1 pid=%lu timeout_s=%lu\n", GetCurrentProcessId(), g_timeout_ms / 1000);
  for (size_t t = 0; t < TEST_COUNT; ++t) {
    if (!selected[t]) continue;
    char cmd[MAX_PATH + 96];
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    DWORD code = 0xffffffffu;
    snprintf(cmd, sizeof(cmd), "\"%s\" %s --timeout %lu --ramp-steps %d", self, k_tests[t].name, g_timeout_ms / 1000,
             g_ramp_steps);
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
    si.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE);
    si.hStdError = GetStdHandle(STD_ERROR_HANDLE);
    fflush(stdout);
    fflush(stderr);
    if (!CreateProcessA(NULL, cmd, NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi)) {
      printf("NWGL isolate test=%s spawn_error=%lu exit=-1\n", k_tests[t].name, GetLastError());
    } else {
      /* the child's own watchdog ends it after the timeout; wait a little longer */
      DWORD w = WaitForSingleObject(pi.hProcess, g_timeout_ms + 30000u);
      if (w != WAIT_OBJECT_0) {
        TerminateProcess(pi.hProcess, 4);
        WaitForSingleObject(pi.hProcess, 5000);
      }
      GetExitCodeProcess(pi.hProcess, &code);
      CloseHandle(pi.hThread);
      CloseHandle(pi.hProcess);
      fflush(stdout);
      printf("NWGL isolate test=%s exit=0x%lx%s\n", k_tests[t].name, code, w != WAIT_OBJECT_0 ? " hung=1" : "");
    }
    code == 0 ? ++passed : ++failed;
    {
      char one[48];
      snprintf(one, sizeof(one), "%s=%s ", k_tests[t].name, code == 0 ? "PASS" : "FAIL");
      strcat(summary, one);
    }
  }
  printf("NWGL summary isolate=1 %spassed=%d failed=%d\n", summary, passed, failed);
  fflush(stdout);
  return failed ? 1 : 0;
}

int main(int argc, char **argv) {
  int selected[TEST_COUNT] = {0}, any = 0, passed = 0, failed = 0, isolate = 0;
  int results[TEST_COUNT];
  setvbuf(stdout, NULL, _IONBF, 0);
  for (int i = 1; i < argc; ++i) {
    if (!strcmp(argv[i], "--timeout") && i + 1 < argc) {
      g_timeout_ms = (DWORD)atoi(argv[++i]) * 1000u;
      continue;
    }
    if (!strcmp(argv[i], "--isolate")) {
      isolate = 1;
      continue;
    }
    if (!strcmp(argv[i], "--ramp-steps") && i + 1 < argc) {
      int n = atoi(argv[++i]);
      g_ramp_steps = n < 1 ? 1 : n > RAMP_STEPS ? RAMP_STEPS : n;
      continue;
    }
    if (!strcmp(argv[i], "--pool-receipt")) {
      /* P53: no GL context; the receipt right after an application exits */
      g_test = "poolreceipt";
      memory_line("now");
      pool_receipt_line("now");
      fflush(stdout);
      return 0;
    }
    int known = 0;
    for (size_t t = 0; t < TEST_COUNT; ++t)
      if (!strcmp(argv[i], k_tests[t].name)) selected[t] = any = known = 1;
    if (!known) printf("NWGL start unknown_argument=\"%s\"\n", argv[i]);
  }
  if (!any)
    for (size_t t = 0; t < TEST_COUNT; ++t) selected[t] = 1;
  if (isolate) return run_isolated(selected);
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
  char summary[1024] = "";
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
