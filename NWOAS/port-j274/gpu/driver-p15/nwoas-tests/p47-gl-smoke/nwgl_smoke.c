/* NWOAS P47: small OpenGL smoke test for the ARM64 OpenGL ICD (AppleAgxOpenGL64.dll).
 *
 * Through Microsoft's opengl32.dll (so through whatever ICD the adapter registers, or GDI Generic):
 *   1. a hidden window + legacy WGL context; prints GL_VENDOR / GL_RENDERER / GL_VERSION;
 *   2. WGL_ARB_create_context: asks for a 4.3 core profile context; prints the same strings and
 *      GL_SHADING_LANGUAGE_VERSION;
 *   3. draws one green triangle over a blue clear into a 64x64 RGBA8 framebuffer object with a
 *      GLSL 4.30 program and checks glReadPixels (centre green, corner blue).
 * Every stage prints an "NWGL stage=..." line; the last line is
 *   NWGL vendor="..." renderer="..." version="..." glsl="..." core43=0|1 ... result=PASS|FAIL
 * Exit code 0 only for PASS. A stage that cannot run (no 4.3 core context on GDI Generic or a virtual
 * GPU) gives result=FAIL with the stage named; the program itself does not crash.
 * Usage: nwgl_smoke.exe [major minor]   (default 4 3)
 * Run it in the logged-in user's session (prlctl exec --current-user ...): under the plain prlctl exec
 * service session (SYSTEM, session 0) ChoosePixelFormat faulted inside ntdll on the Parallels VM
 * (stage=exception during=pixelformat), which the fault handler reports as result=FAIL. */
#include <windows.h>
#include <GL/gl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define WGL_CONTEXT_MAJOR_VERSION_ARB 0x2091
#define WGL_CONTEXT_MINOR_VERSION_ARB 0x2092
#define WGL_CONTEXT_FLAGS_ARB 0x2094
#define WGL_CONTEXT_PROFILE_MASK_ARB 0x9126
#define WGL_CONTEXT_CORE_PROFILE_BIT_ARB 0x00000001
#define GL_SHADING_LANGUAGE_VERSION 0x8B8C
#define GL_FRAMEBUFFER 0x8D40
#define GL_RENDERBUFFER 0x8D41
#define GL_COLOR_ATTACHMENT0 0x8CE0
#define GL_FRAMEBUFFER_COMPLETE 0x8CD5
#define GL_RGBA8 0x8058
#define GL_ARRAY_BUFFER 0x8892
#define GL_STATIC_DRAW 0x88E4
#define GL_VERTEX_SHADER 0x8B31
#define GL_FRAGMENT_SHADER 0x8B30
#define GL_COMPILE_STATUS 0x8B81
#define GL_LINK_STATUS 0x8B82
#define GL_MAJOR_VERSION 0x821B
#define GL_MINOR_VERSION 0x821C
#define GL_CONTEXT_PROFILE_MASK 0x9126

typedef char GLchar;
typedef ptrdiff_t GLsizeiptr;
typedef HGLRC(WINAPI *PFN_CREATECTX)(HDC, HGLRC, const int *);
typedef void(APIENTRY *PFN_GEN)(GLsizei, GLuint *);
typedef void(APIENTRY *PFN_BIND)(GLenum, GLuint);
typedef void(APIENTRY *PFN_RBSTORAGE)(GLenum, GLenum, GLsizei, GLsizei);
typedef void(APIENTRY *PFN_FBRB)(GLenum, GLenum, GLenum, GLuint);
typedef GLenum(APIENTRY *PFN_CHECKFB)(GLenum);
typedef GLuint(APIENTRY *PFN_CREATESHADER)(GLenum);
typedef void(APIENTRY *PFN_SHADERSOURCE)(GLuint, GLsizei, const GLchar *const *, const GLint *);
typedef void(APIENTRY *PFN_UINT)(GLuint);
typedef void(APIENTRY *PFN_GETIV)(GLuint, GLenum, GLint *);
typedef void(APIENTRY *PFN_GETLOG)(GLuint, GLsizei, GLsizei *, GLchar *);
typedef GLuint(APIENTRY *PFN_CREATEPROGRAM)(void);
typedef void(APIENTRY *PFN_ATTACH)(GLuint, GLuint);
typedef void(APIENTRY *PFN_GENVA)(GLsizei, GLuint *);
typedef void(APIENTRY *PFN_BINDVA)(GLuint);
typedef void(APIENTRY *PFN_BUFDATA)(GLenum, GLsizeiptr, const void *, GLenum);
typedef void(APIENTRY *PFN_VAP)(GLuint, GLint, GLenum, GLboolean, GLsizei, const void *);

static char g_vendor[160] = "-", g_renderer[160] = "-", g_version[160] = "-", g_glsl[160] = "-";
static int g_core43 = 0, g_major = 4, g_minor = 3;
static const char *g_stage = "start"; /* last stage entered, named by the fault handler */

static void copy_string(char *dst, size_t size, GLenum name) {
  const char *s = (const char *)glGetString(name);
  if (!s) s = "(null)";
  size_t i = 0;
  for (; s[i] && i + 1 < size; i++) dst[i] = (s[i] == '"') ? '\'' : s[i];
  dst[i] = 0;
}

static int finish(const char *failed_stage, const char *extra) {
  /* extra, when given, starts with a space */
  printf("NWGL vendor=\"%s\" renderer=\"%s\" version=\"%s\" glsl=\"%s\" core%d%d=%d%s%s%s result=%s\n",
         g_vendor, g_renderer, g_version, g_glsl, g_major, g_minor, g_core43,
         failed_stage ? " failed_stage=" : "", failed_stage ? failed_stage : "", extra ? extra : "",
         failed_stage ? "FAIL" : "PASS");
  fflush(stdout);
  return failed_stage ? 1 : 0;
}

static LONG WINAPI on_fault(EXCEPTION_POINTERS *info) {
  char module[MAX_PATH] = "?";
  HMODULE owner = NULL;
  if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                         (LPCSTR)info->ExceptionRecord->ExceptionAddress, &owner))
    GetModuleFileNameA(owner, module, sizeof(module));
  printf("NWGL stage=exception during=%s code=0x%08lx address=%p module=%s+0x%llx\n", g_stage,
         info->ExceptionRecord->ExceptionCode, info->ExceptionRecord->ExceptionAddress, module,
         (unsigned long long)((ULONG_PTR)info->ExceptionRecord->ExceptionAddress - (ULONG_PTR)owner));
  finish(g_stage, " exception=1");
  ExitProcess(2);
  return EXCEPTION_EXECUTE_HANDLER;
}

static PROC need(const char *name, int *missing) {
  PROC p = wglGetProcAddress(name);
  if (p == NULL || p == (PROC)1 || p == (PROC)2 || p == (PROC)3 || p == (PROC)-1) {
    printf("NWGL stage=proc missing=%s\n", name);
    (*missing)++;
    return NULL;
  }
  return p;
}

static GLuint compile(PFN_CREATESHADER createShader, PFN_SHADERSOURCE shaderSource, PFN_UINT compileShader,
                      PFN_GETIV getShaderiv, PFN_GETLOG getShaderInfoLog, GLenum type, const char *src) {
  GLuint s = createShader(type);
  GLint ok = 0;
  shaderSource(s, 1, &src, NULL);
  compileShader(s);
  getShaderiv(s, GL_COMPILE_STATUS, &ok);
  if (!ok) {
    char log[512] = {0};
    getShaderInfoLog(s, sizeof(log) - 1, NULL, log);
    for (char *c = log; *c; c++) if (*c == '\n' || *c == '\r') *c = ' ';
    printf("NWGL stage=shader type=0x%x ok=0 log=\"%s\"\n", type, log);
    return 0;
  }
  return s;
}

int main(int argc, char **argv) {
  SetUnhandledExceptionFilter(on_fault);
  setvbuf(stdout, NULL, _IONBF, 0);
  if (argc >= 3) { g_major = atoi(argv[1]); g_minor = atoi(argv[2]); }
  printf("NWGL stage=start arch=%s request=%d.%d core\n",
#if defined(_M_ARM64)
         "arm64",
#elif defined(_M_X64)
         "x64",
#else
         "x86",
#endif
         g_major, g_minor);

  /* 1. hidden window and legacy context */
  g_stage = "window";
  WNDCLASSA wc;
  ZeroMemory(&wc, sizeof(wc));
  wc.style = CS_OWNDC;
  wc.lpfnWndProc = DefWindowProcA;
  wc.hInstance = GetModuleHandleA(NULL);
  wc.lpszClassName = "NwglSmoke";
  RegisterClassA(&wc);
  HWND wnd = CreateWindowA("NwglSmoke", "nwgl", WS_OVERLAPPEDWINDOW, 0, 0, 64, 64, NULL, NULL, wc.hInstance, NULL);
  if (!wnd) { printf("NWGL stage=window error=%lu\n", GetLastError()); return finish("window", NULL); }
  HDC dc = GetDC(wnd);
  PIXELFORMATDESCRIPTOR pfd;
  ZeroMemory(&pfd, sizeof(pfd));
  pfd.nSize = sizeof(pfd);
  pfd.nVersion = 1;
  pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
  pfd.iPixelType = PFD_TYPE_RGBA;
  pfd.cColorBits = 32;
  pfd.cAlphaBits = 8;
  pfd.cDepthBits = 24;
  g_stage = "pixelformat";
  int format = ChoosePixelFormat(dc, &pfd);
  if (!format || !SetPixelFormat(dc, format, &pfd)) {
    printf("NWGL stage=pixelformat format=%d error=%lu\n", format, GetLastError());
    return finish("pixelformat", NULL);
  }
  DescribePixelFormat(dc, format, sizeof(pfd), &pfd);
  printf("NWGL stage=pixelformat format=%d flags=0x%lx generic=%d\n", format, pfd.dwFlags,
         (pfd.dwFlags & PFD_GENERIC_FORMAT) ? 1 : 0);
  g_stage = "legacy-context";
  HGLRC legacy = wglCreateContext(dc);
  if (!legacy || !wglMakeCurrent(dc, legacy)) {
    printf("NWGL stage=legacy-context error=%lu\n", GetLastError());
    return finish("legacy-context", NULL);
  }
  copy_string(g_vendor, sizeof(g_vendor), GL_VENDOR);
  copy_string(g_renderer, sizeof(g_renderer), GL_RENDERER);
  copy_string(g_version, sizeof(g_version), GL_VERSION);
  printf("NWGL stage=legacy-context vendor=\"%s\" renderer=\"%s\" version=\"%s\"\n", g_vendor, g_renderer, g_version);

  /* 2. 4.3 core context */
  g_stage = "core-context";
  PFN_CREATECTX createContextAttribs = (PFN_CREATECTX)wglGetProcAddress("wglCreateContextAttribsARB");
  if (!createContextAttribs) {
    printf("NWGL stage=core-context missing=wglCreateContextAttribsARB\n");
    return finish("core-context", NULL);
  }
  int attribs[] = {WGL_CONTEXT_MAJOR_VERSION_ARB, g_major, WGL_CONTEXT_MINOR_VERSION_ARB, g_minor,
                   WGL_CONTEXT_PROFILE_MASK_ARB, WGL_CONTEXT_CORE_PROFILE_BIT_ARB, 0};
  HGLRC core = createContextAttribs(dc, NULL, attribs);
  if (!core) {
    printf("NWGL stage=core-context error=0x%lx\n", GetLastError());
    return finish("core-context", NULL);
  }
  wglMakeCurrent(NULL, NULL);
  wglDeleteContext(legacy);
  if (!wglMakeCurrent(dc, core)) {
    printf("NWGL stage=core-current error=%lu\n", GetLastError());
    return finish("core-current", NULL);
  }
  g_core43 = 1;
  copy_string(g_vendor, sizeof(g_vendor), GL_VENDOR);
  copy_string(g_renderer, sizeof(g_renderer), GL_RENDERER);
  copy_string(g_version, sizeof(g_version), GL_VERSION);
  copy_string(g_glsl, sizeof(g_glsl), GL_SHADING_LANGUAGE_VERSION);
  GLint major = 0, minor = 0, profile = 0;
  glGetIntegerv(GL_MAJOR_VERSION, &major);
  glGetIntegerv(GL_MINOR_VERSION, &minor);
  glGetIntegerv(GL_CONTEXT_PROFILE_MASK, &profile);
  printf("NWGL stage=core-context version=\"%s\" glsl=\"%s\" GL_MAJOR=%d GL_MINOR=%d profile_mask=0x%x\n",
         g_version, g_glsl, major, minor, profile);

  /* 3. triangle into an FBO, read back */
  g_stage = "procs";
  int missing = 0;
  PFN_GEN genFramebuffers = (PFN_GEN)need("glGenFramebuffers", &missing);
  PFN_BIND bindFramebuffer = (PFN_BIND)need("glBindFramebuffer", &missing);
  PFN_GEN genRenderbuffers = (PFN_GEN)need("glGenRenderbuffers", &missing);
  PFN_BIND bindRenderbuffer = (PFN_BIND)need("glBindRenderbuffer", &missing);
  PFN_RBSTORAGE renderbufferStorage = (PFN_RBSTORAGE)need("glRenderbufferStorage", &missing);
  PFN_FBRB framebufferRenderbuffer = (PFN_FBRB)need("glFramebufferRenderbuffer", &missing);
  PFN_CHECKFB checkFramebufferStatus = (PFN_CHECKFB)need("glCheckFramebufferStatus", &missing);
  PFN_CREATESHADER createShader = (PFN_CREATESHADER)need("glCreateShader", &missing);
  PFN_SHADERSOURCE shaderSource = (PFN_SHADERSOURCE)need("glShaderSource", &missing);
  PFN_UINT compileShader = (PFN_UINT)need("glCompileShader", &missing);
  PFN_GETIV getShaderiv = (PFN_GETIV)need("glGetShaderiv", &missing);
  PFN_GETLOG getShaderInfoLog = (PFN_GETLOG)need("glGetShaderInfoLog", &missing);
  PFN_CREATEPROGRAM createProgram = (PFN_CREATEPROGRAM)need("glCreateProgram", &missing);
  PFN_ATTACH attachShader = (PFN_ATTACH)need("glAttachShader", &missing);
  PFN_UINT linkProgram = (PFN_UINT)need("glLinkProgram", &missing);
  PFN_GETIV getProgramiv = (PFN_GETIV)need("glGetProgramiv", &missing);
  PFN_GETLOG getProgramInfoLog = (PFN_GETLOG)need("glGetProgramInfoLog", &missing);
  PFN_UINT useProgram = (PFN_UINT)need("glUseProgram", &missing);
  PFN_GENVA genVertexArrays = (PFN_GENVA)need("glGenVertexArrays", &missing);
  PFN_BINDVA bindVertexArray = (PFN_BINDVA)need("glBindVertexArray", &missing);
  PFN_GEN genBuffers = (PFN_GEN)need("glGenBuffers", &missing);
  PFN_BIND bindBuffer = (PFN_BIND)need("glBindBuffer", &missing);
  PFN_BUFDATA bufferData = (PFN_BUFDATA)need("glBufferData", &missing);
  PFN_VAP vertexAttribPointer = (PFN_VAP)need("glVertexAttribPointer", &missing);
  PFN_UINT enableVertexAttribArray = (PFN_UINT)need("glEnableVertexAttribArray", &missing);
  if (missing) return finish("procs", NULL);

  g_stage = "fbo";
  GLuint fbo = 0, rb = 0;
  genFramebuffers(1, &fbo);
  bindFramebuffer(GL_FRAMEBUFFER, fbo);
  genRenderbuffers(1, &rb);
  bindRenderbuffer(GL_RENDERBUFFER, rb);
  renderbufferStorage(GL_RENDERBUFFER, GL_RGBA8, 64, 64);
  framebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, rb);
  GLenum status = checkFramebufferStatus(GL_FRAMEBUFFER);
  printf("NWGL stage=fbo status=0x%x\n", status);
  if (status != GL_FRAMEBUFFER_COMPLETE) return finish("fbo", NULL);

  static const char *vs =
      "#version 430 core\n"
      "layout(location = 0) in vec2 position;\n"
      "void main() { gl_Position = vec4(position, 0.0, 1.0); }\n";
  static const char *fs =
      "#version 430 core\n"
      "layout(location = 0) out vec4 color;\n"
      "void main() { color = vec4(0.0, 1.0, 0.0, 1.0); }\n";
  g_stage = "shader";
  GLuint v = compile(createShader, shaderSource, compileShader, getShaderiv, getShaderInfoLog, GL_VERTEX_SHADER, vs);
  GLuint f = compile(createShader, shaderSource, compileShader, getShaderiv, getShaderInfoLog, GL_FRAGMENT_SHADER, fs);
  if (!v || !f) return finish("shader", NULL);
  GLuint program = createProgram();
  attachShader(program, v);
  attachShader(program, f);
  linkProgram(program);
  GLint linked = 0;
  getProgramiv(program, GL_LINK_STATUS, &linked);
  if (!linked) {
    char log[512] = {0};
    getProgramInfoLog(program, sizeof(log) - 1, NULL, log);
    for (char *c = log; *c; c++) if (*c == '\n' || *c == '\r') *c = ' ';
    printf("NWGL stage=link ok=0 log=\"%s\"\n", log);
    return finish("link", NULL);
  }
  printf("NWGL stage=program ok=1\n");

  static const float vertices[] = {-0.5f, -0.5f, 0.5f, -0.5f, 0.0f, 0.5f};
  GLuint vao = 0, vbo = 0;
  genVertexArrays(1, &vao);
  bindVertexArray(vao);
  genBuffers(1, &vbo);
  bindBuffer(GL_ARRAY_BUFFER, vbo);
  bufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
  vertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), NULL);
  enableVertexAttribArray(0);

  g_stage = "draw";
  glViewport(0, 0, 64, 64);
  glClearColor(0.0f, 0.0f, 1.0f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
  useProgram(program);
  glDrawArrays(GL_TRIANGLES, 0, 3);
  glFinish();
  unsigned char centre[4] = {0}, corner[4] = {0};
  glReadPixels(32, 28, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, centre);
  glReadPixels(2, 2, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, corner);
  GLenum error = glGetError();
  char extra[160];
  snprintf(extra, sizeof(extra), " centre=%u,%u,%u,%u corner=%u,%u,%u,%u gl_error=0x%x", centre[0], centre[1],
           centre[2], centre[3], corner[0], corner[1], corner[2], corner[3], error);
  printf("NWGL stage=readpixels%s\n", extra);
  int ok = centre[0] <= 2 && centre[1] >= 253 && centre[2] <= 2 && corner[0] <= 2 && corner[1] <= 2 &&
           corner[2] >= 253 && error == GL_NO_ERROR;
  wglMakeCurrent(NULL, NULL);
  wglDeleteContext(core);
  ReleaseDC(wnd, dc);
  DestroyWindow(wnd);
  return finish(ok ? NULL : "readpixels", extra);
}
