#include "../support.h"
#include <GL/gl.h>
#include <GL/glu.h>
#include <fstream>
using namespace support;
namespace {
HWND window=NULL;HDC dc=NULL;HGLRC context=NULL;DWORD owner=0;bool alive=false,drawing=false;int width=0,height=0;const char* class_name="VerySh.OpenGL3D.v1";
bool keys[256]={};
void check(){if(!context||GetCurrentThreadId()!=owner)throw std::runtime_error("OpenGL calls require the thread that created the window");}
void color(int rgb){glColor3ub((GLubyte)(rgb>>16),(GLubyte)(rgb>>8),(GLubyte)rgb);}
LRESULT CALLBACK procedure(HWND h,UINT m,WPARAM w,LPARAM l){if(m==WM_CLOSE){alive=false;return 0;}if((m==WM_KEYDOWN||m==WM_KEYUP)&&w<256){keys[w]=m==WM_KEYDOWN;return 0;}if(m==WM_KILLFOCUS){std::fill(keys,keys+256,false);return 0;}if(m==WM_SIZE&&context){width=LOWORD(l);height=HIWORD(l);return 0;}return DefWindowProcA(h,m,w,l);}
void close_window(){if(owner&&owner!=GetCurrentThreadId())throw std::runtime_error("Close OpenGL on its owning thread");if(context){wglMakeCurrent(NULL,NULL);wglDeleteContext(context);context=NULL;}if(dc&&window){ReleaseDC(window,dc);dc=NULL;}if(window){DestroyWindow(window);window=NULL;}UnregisterClassA(class_name,GetModuleHandleA(NULL));alive=false;drawing=false;owner=0;}
// The first ShowWindow may honor a hidden console STARTUPINFO; the second
// explicitly shows the game window while leaving that console hidden.
bool __cdecl open_window(void* a[],void* r){if(window)throw std::runtime_error("Only one OpenGL window is supported");int w=I(a,0),h=I(a,1);if(w<64||h<64||w>4096||h>4096)throw std::runtime_error("OpenGL dimensions must be 64..4096");owner=GetCurrentThreadId();
    try{WNDCLASSA klass={};klass.style=CS_OWNDC;klass.lpfnWndProc=procedure;klass.hInstance=GetModuleHandleA(NULL);klass.lpszClassName=class_name;klass.hCursor=LoadCursor(NULL,IDC_ARROW);if(!RegisterClassA(&klass)&&GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)throw std::runtime_error("Cannot register OpenGL window");
        RECT rect={0,0,w,h};AdjustWindowRect(&rect,WS_OVERLAPPEDWINDOW,FALSE);window=CreateWindowA(class_name,S(a,2).c_str(),WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,rect.right-rect.left,rect.bottom-rect.top,NULL,NULL,klass.hInstance,NULL);if(!window)throw std::runtime_error("Cannot create OpenGL window");dc=GetDC(window);if(!dc)throw std::runtime_error("Cannot get OpenGL device context");
        PIXELFORMATDESCRIPTOR pixel={};pixel.nSize=sizeof(pixel);pixel.nVersion=1;pixel.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;pixel.iPixelType=PFD_TYPE_RGBA;pixel.cColorBits=24;pixel.cDepthBits=24;pixel.iLayerType=PFD_MAIN_PLANE;int format=ChoosePixelFormat(dc,&pixel);if(!format||!SetPixelFormat(dc,format,&pixel))throw std::runtime_error("Cannot select OpenGL pixel format");context=wglCreateContext(dc);if(!context||!wglMakeCurrent(dc,context))throw std::runtime_error("Cannot create OpenGL context");width=w;height=h;alive=true;ShowWindow(window,SW_SHOW);ShowWindow(window,SW_SHOW);UpdateWindow(window);glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LEQUAL);return B(r);
    }catch(...){close_window();throw;}}
bool __cdecl poll(void*[],void* r){check();MSG message;while(PeekMessageA(&message,NULL,0,0,PM_REMOVE)){TranslateMessage(&message);DispatchMessageA(&message);}return B(r,alive);}
bool __cdecl begin(void* a[],void* r){check();int rgb=I(a,0);glViewport(0,0,width,height);glClearColor(((rgb>>16)&255)/255.0f,((rgb>>8)&255)/255.0f,(rgb&255)/255.0f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);glMatrixMode(GL_PROJECTION);glLoadIdentity();gluPerspective(48.0,(double)width/(height?height:1),0.1,5000.0);glMatrixMode(GL_MODELVIEW);glLoadIdentity();drawing=true;return B(r);}
bool __cdecl camera(void* a[],void* r){check();gluLookAt(D(a,0),D(a,1),D(a,2),D(a,3),D(a,4),D(a,5),0,1,0);return B(r);}
bool __cdecl box(void* a[],void* r){check();if(!drawing)throw std::runtime_error("GLBeginFrame must precede drawing");double x=D(a,0),y=D(a,1),z=D(a,2),w=D(a,3)/2,h=D(a,4)/2,d=D(a,5)/2;if(w<0||h<0||d<0)throw std::runtime_error("Box dimensions must be nonnegative");int rgb=I(a,6);glPushMatrix();glTranslated(x,y,z);
    const int faces[6][4][3]={{{-1,-1,1},{1,-1,1},{1,1,1},{-1,1,1}},{{1,-1,-1},{-1,-1,-1},{-1,1,-1},{1,1,-1}},{{-1,-1,-1},{-1,-1,1},{-1,1,1},{-1,1,-1}},{{1,-1,1},{1,-1,-1},{1,1,-1},{1,1,1}},{{-1,1,1},{1,1,1},{1,1,-1},{-1,1,-1}},{{-1,-1,-1},{1,-1,-1},{1,-1,1},{-1,-1,1}}};
    for(int f=0;f<6;++f){double shade=f==4?1.0:f<2?0.85:0.65;int shaded=((int)(((rgb>>16)&255)*shade)<<16)|((int)(((rgb>>8)&255)*shade)<<8)|(int)((rgb&255)*shade);color(shaded);glBegin(GL_QUADS);for(int v=0;v<4;++v)glVertex3d(faces[f][v][0]*w,faces[f][v][1]*h,faces[f][v][2]*d);glEnd();}glPopMatrix();return B(r);}
bool __cdecl present(void*[],void* r){check();if(!SwapBuffers(dc))throw std::runtime_error("OpenGL buffer swap failed");drawing=false;return B(r,alive);}
bool __cdecl key(void* a[],void* r){check();int vk=I(a,0);if(vk<0||vk>=256)throw std::runtime_error("Virtual key must be 0..255");return B(r,keys[vk]);}
bool __cdecl title(void* a[],void* r){check();SetWindowTextA(window,S(a,0).c_str());return B(r);}
bool __cdecl pixel(void* a[],void* r){check();if(!drawing)throw std::runtime_error("Read pixels before GLPresent");int x=I(a,0),y=I(a,1);if(x<0||y<0||x>=width||y>=height)throw std::runtime_error("Pixel outside OpenGL window");unsigned char rgb[3]={};glReadBuffer(GL_BACK);glPixelStorei(GL_PACK_ALIGNMENT,1);glReadPixels(x,height-y-1,1,1,GL_RGB,GL_UNSIGNED_BYTE,rgb);if(glGetError()!=GL_NO_ERROR)throw std::runtime_error("OpenGL readback failed");return R(r,((int)rgb[0]<<16)|((int)rgb[1]<<8)|rgb[2]);}
bool __cdecl save(void* a[],void* r){check();if(!drawing)throw std::runtime_error("Save pixels before GLPresent");if(width<1||height<1||width>4096||height>4096)throw std::runtime_error("Capture dimensions must be 1..4096");size_t stride=((size_t)width*3+3)&~size_t(3);std::vector<unsigned char> data(stride*height);glReadBuffer(GL_BACK);glPixelStorei(GL_PACK_ALIGNMENT,4);glReadPixels(0,0,width,height,GL_RGB,GL_UNSIGNED_BYTE,&data[0]);if(glGetError()!=GL_NO_ERROR)throw std::runtime_error("OpenGL readback failed");for(int y=0;y<height;++y)for(int x=0;x<width;++x)std::swap(data[y*stride+x*3],data[y*stride+x*3+2]);BITMAPFILEHEADER file={};BITMAPINFOHEADER info={};file.bfType=0x4d42;file.bfOffBits=sizeof(file)+sizeof(info);file.bfSize=file.bfOffBits+(DWORD)data.size();info.biSize=sizeof(info);info.biWidth=width;info.biHeight=height;info.biPlanes=1;info.biBitCount=24;info.biSizeImage=(DWORD)data.size();std::ofstream out(S(a,0).c_str(),std::ios::binary);out.write(reinterpret_cast<char*>(&file),sizeof(file));out.write(reinterpret_cast<char*>(&info),sizeof(info));out.write(reinterpret_cast<char*>(&data[0]),data.size());if(!out)throw std::runtime_error("Cannot save OpenGL BMP");return B(r);}
bool __cdecl close(void*[],void* r){close_window();return B(r);}
const PluginFunction entries[]={
    {"GLOpen","biis",open_window,"GLOpen(width,height,title) creates one depth-buffered OpenGL window on the calling thread."},
    {"GLPoll","b",poll,"GLPoll() processes window events and returns False after the user closes the window."},
    {"GLBeginFrame","bi",begin,"GLBeginFrame(0xRRGGBB-as-decimal) clears color/depth and sets perspective projection."},
    {"GLCamera","bdddddd",camera,"GLCamera(x,y,z,targetX,targetY,targetZ) sets a camera with +Y up; call after GLBeginFrame."},
    {"GLBox","bddddddi",box,"GLBox(x,y,z,width,height,depth,rgb) draws a shaded, depth-tested box centered at the position."},
    {"GLPresent","b",present,"GLPresent() swaps the completed frame."},
    {"GLKey","bi",key,"GLKey(virtualKey) tests a held key only while this window is foreground."},
    {"GLTitle","bs",title,"GLTitle(text) updates the window title, useful for scores and status."},
    {"GLPixel","iii",pixel,"GLPixel(x,y) returns an RGB pixel using top-left screen coordinates; read before GLPresent."},
    {"GLSave","bs",save,"GLSave(path) saves the frame before GLPresent to a 24-bit BMP."},
    {"GLClose","b",close,"GLClose() releases the window and context; repeated calls are safe."},
    {"Eeg","b",close,"Internal cleanup."}
};
}
extern "C" __declspec(dllexport) bool dllinit(Setfunc set){RegisterFunctions(set,entries,sizeof(entries)/sizeof(entries[0]));return false;}
extern "C" __declspec(dllexport) void dlldoc(Setdoc set){RegisterDocuments(set,entries,sizeof(entries)/sizeof(entries[0]));set("opengl3d","Small fixed-function OpenGL 1.1/GLU renderer using system opengl32 and glu32. Coordinates: +Y up; RGB colors use decimal 0xRRGGBB values. Window, input, drawing and cleanup all belong to the creation thread. Intended for compact 3D demos without a shader/toolchain dependency.");
#include "../../.cache/library-docs/opengl3d.inc"
}

extern "C" __declspec(dllexport) bool Eeg(void* a[],void* r){return close(a,r);}
