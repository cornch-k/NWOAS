# glinfo.ps1: create a WGL context on a hidden window and print the OpenGL strings (which ICD/layer answers, which version)
$src = @'
using System; using System.Runtime.InteropServices;
public static class GLI {
  [StructLayout(LayoutKind.Sequential)] public struct PFD { public ushort nSize, nVersion; public uint dwFlags; public byte iPixelType, cColorBits, r,rs,g,gs,b,bs,a,as_, acc,ar,ag,ab,aa, cDepthBits, cStencilBits, cAux, iLayerType, bRes; public uint m1,m2,m3; }
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern IntPtr CreateWindowExW(uint ex, string cls, string name, uint style, int x, int y, int w, int h, IntPtr p, IntPtr m, IntPtr i, IntPtr l);
  [DllImport("user32.dll")] public static extern IntPtr GetDC(IntPtr h);
  [DllImport("gdi32.dll")] public static extern int ChoosePixelFormat(IntPtr dc, ref PFD p);
  [DllImport("gdi32.dll")] public static extern bool SetPixelFormat(IntPtr dc, int f, ref PFD p);
  [DllImport("opengl32.dll")] public static extern IntPtr wglCreateContext(IntPtr dc);
  [DllImport("opengl32.dll")] public static extern bool wglMakeCurrent(IntPtr dc, IntPtr rc);
  [DllImport("opengl32.dll")] public static extern IntPtr glGetString(uint n);
  [DllImport("opengl32.dll")] public static extern void glGetIntegerv(uint n, int[] v);
  public static string S(uint n){ IntPtr p=glGetString(n); return p==IntPtr.Zero ? "(null)" : Marshal.PtrToStringAnsi(p); }
  public static void Run(){
    IntPtr w=CreateWindowExW(0,"STATIC","nwgl",0,0,0,64,64,IntPtr.Zero,IntPtr.Zero,IntPtr.Zero,IntPtr.Zero); IntPtr dc=GetDC(w);
    PFD p=new PFD(); p.nSize=40; p.nVersion=1; p.dwFlags=0x25; p.cColorBits=32; p.cDepthBits=24;
    int f=ChoosePixelFormat(dc, ref p); bool ok=SetPixelFormat(dc,f,ref p); IntPtr rc=wglCreateContext(dc); bool mc=wglMakeCurrent(dc,rc);
    Console.WriteLine("NWGL pf="+f+" set="+ok+" rc="+(rc!=IntPtr.Zero)+" current="+mc+" err="+Marshal.GetLastWin32Error());
    Console.WriteLine("NWGL VENDOR "+S(0x1F00)); Console.WriteLine("NWGL RENDERER "+S(0x1F01)); Console.WriteLine("NWGL VERSION "+S(0x1F02)); Console.WriteLine("NWGL GLSL "+S(0x8B8C));
    int[] v=new int[1]; glGetIntegerv(0x0D33, v); Console.WriteLine("NWGL MAX_TEXTURE_SIZE "+v[0]);
    string e=S(0x1F03); Console.WriteLine("NWGL EXT_COUNT "+e.Split(' ').Length+" draw_params="+e.Contains("GL_ARB_shader_draw_parameters")+" clip_control="+e.Contains("GL_ARB_clip_control")+" compute="+e.Contains("GL_ARB_compute_shader")+" ssbo="+e.Contains("GL_ARB_shader_storage_buffer_object"));
  } }
'@
Add-Type -TypeDefinition $src
[GLI]::Run()
Get-Process -Id $PID | % { $_.Modules } | ? { $_.ModuleName -match 'opengl|d3d12|mesa|gallium|AppleAgx|dxil' } | % { 'NWGL MODULE ' + $_.FileName }
