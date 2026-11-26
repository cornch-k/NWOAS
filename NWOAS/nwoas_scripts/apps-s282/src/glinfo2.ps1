# glinfo2.ps1: WGL context on a real top-level window (WinForms), GL strings, highest core profile, extensions Blender needs
Add-Type -AssemblyName System.Windows.Forms
$src = @'
using System; using System.Runtime.InteropServices;
public static class GLJ {
  [StructLayout(LayoutKind.Sequential)] public struct PFD { public ushort nSize, nVersion; public uint dwFlags; public byte iPixelType, cColorBits, r,rs,g,gs,b,bs,a,as_, acc,ar,ag,ab,aa, cDepthBits, cStencilBits, cAux, iLayerType, bRes; public uint m1,m2,m3; }
  [DllImport("user32.dll")] public static extern IntPtr GetDC(IntPtr h);
  [DllImport("gdi32.dll", SetLastError=true)] public static extern int ChoosePixelFormat(IntPtr dc, ref PFD p);
  [DllImport("gdi32.dll", SetLastError=true)] public static extern int DescribePixelFormat(IntPtr dc, int f, uint n, ref PFD p);
  [DllImport("gdi32.dll", SetLastError=true)] public static extern bool SetPixelFormat(IntPtr dc, int f, ref PFD p);
  [DllImport("opengl32.dll", SetLastError=true)] public static extern IntPtr wglCreateContext(IntPtr dc);
  [DllImport("opengl32.dll", SetLastError=true)] public static extern bool wglMakeCurrent(IntPtr dc, IntPtr rc);
  [DllImport("opengl32.dll", SetLastError=true)] public static extern bool wglDeleteContext(IntPtr rc);
  [DllImport("opengl32.dll", CharSet=CharSet.Ansi)] public static extern IntPtr wglGetProcAddress(string n);
  [DllImport("opengl32.dll")] public static extern IntPtr glGetString(uint n);
  [DllImport("opengl32.dll")] public static extern void glGetIntegerv(uint n, int[] v);
  [DllImport("opengl32.dll")] public static extern uint glGetError();
  public delegate IntPtr CCA(IntPtr dc, IntPtr share, int[] attribs);
  public delegate IntPtr GSI(uint name, uint index);
  public static string S(uint n){ IntPtr p=glGetString(n); return p==IntPtr.Zero ? "(null)" : Marshal.PtrToStringAnsi(p); }
  public static void Run(IntPtr hwnd){
    IntPtr dc=GetDC(hwnd); PFD p=new PFD(); p.nSize=40; p.nVersion=1; p.dwFlags=0x25; p.cColorBits=32; p.cDepthBits=24; p.cStencilBits=8;
    int f=ChoosePixelFormat(dc, ref p); PFD d=new PFD(); d.nSize=40; DescribePixelFormat(dc,f,40,ref d);
    bool ok=SetPixelFormat(dc,f,ref p); int e1=Marshal.GetLastWin32Error();
    IntPtr rc=wglCreateContext(dc); int e2=Marshal.GetLastWin32Error(); bool mc=wglMakeCurrent(dc,rc); int e3=Marshal.GetLastWin32Error();
    Console.WriteLine("NWGL pf="+f+" flags=0x"+d.dwFlags.ToString("x")+" generic="+((d.dwFlags&0x40)!=0)+" set="+ok+"/"+e1+" rc="+(rc!=IntPtr.Zero)+"/"+e2+" current="+mc+"/"+e3);
    if(!mc) return;
    Console.WriteLine("NWGL VENDOR "+S(0x1F00)); Console.WriteLine("NWGL RENDERER "+S(0x1F01)); Console.WriteLine("NWGL VERSION "+S(0x1F02)); Console.WriteLine("NWGL GLSL "+S(0x8B8C));
    IntPtr pa=wglGetProcAddress("wglCreateContextAttribsARB"); Console.WriteLine("NWGL attribs_arb="+(pa!=IntPtr.Zero));
    if(pa==IntPtr.Zero) return; CCA cca=(CCA)Marshal.GetDelegateForFunctionPointer(pa, typeof(CCA));
    int[][] vs={new[]{4,6},new[]{4,5},new[]{4,4},new[]{4,3},new[]{4,2},new[]{4,1},new[]{3,3}};
    foreach(int[] v in vs){ IntPtr c=cca(dc,IntPtr.Zero,new int[]{0x2091,v[0],0x2092,v[1],0x9126,1,0}); Console.WriteLine("NWGL core "+v[0]+"."+v[1]+" "+(c!=IntPtr.Zero));
      if(c!=IntPtr.Zero){ wglMakeCurrent(dc,c); Console.WriteLine("NWGL CORE VERSION "+S(0x1F02)+" | GLSL "+S(0x8B8C));
        int[] n=new int[1]; glGetIntegerv(0x821D,n); GSI gsi=(GSI)Marshal.GetDelegateForFunctionPointer(wglGetProcAddress("glGetStringi"), typeof(GSI));
        string all=" "; for(uint i=0;i<(uint)n[0];i++) all+=Marshal.PtrToStringAnsi(gsi(0x1F03,i))+" ";
        Console.WriteLine("NWGL CORE EXT_COUNT "+n[0]);
        foreach(string x in new[]{"GL_ARB_shader_draw_parameters","GL_ARB_clip_control","GL_ARB_compute_shader","GL_ARB_shader_storage_buffer_object","GL_ARB_texture_view","GL_ARB_copy_image","GL_ARB_multi_draw_indirect","GL_ARB_texture_cube_map_array","GL_ARB_shader_image_load_store","GL_ARB_buffer_storage","GL_ARB_direct_state_access","GL_ARB_multi_bind","GL_ARB_polygon_offset_clamp","GL_ARB_texture_filter_anisotropic","GL_EXT_texture_filter_anisotropic","GL_ARB_gpu_shader5","GL_KHR_debug","GL_ARB_stencil_texturing","GL_ARB_shader_viewport_layer_array","GL_ARB_explicit_uniform_location","GL_EXT_texture_compression_s3tc"})
          Console.WriteLine("NWGL EXT "+x+" "+all.Contains(" "+x+" "));
        int[] m=new int[1]; glGetIntegerv(0x0D33,m); Console.WriteLine("NWGL MAX_TEXTURE_SIZE "+m[0]); glGetIntegerv(0x8869,m); Console.WriteLine("NWGL MAX_VERTEX_ATTRIBS "+m[0]); glGetIntegerv(0x90DD,m); Console.WriteLine("NWGL MAX_SSBO_BINDINGS "+m[0]);
        break; } }
  } }
'@
Add-Type -TypeDefinition $src
$f = New-Object System.Windows.Forms.Form; $f.Text='nwgl'; $f.Width=320; $f.Height=240; $f.ShowInTaskbar=$false; $f.Show()
[GLJ]::Run($f.Handle)
$f.Close()
