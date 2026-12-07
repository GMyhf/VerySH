#include "bridge.h"
using namespace VeryShEasyX;
#define I(n) (*static_cast<int*>(a[n]))
#define D(n) (*static_cast<double*>(a[n]))
#define S(n) (*static_cast<std::string*>(a[n]))
#define C(n) ((char)*static_cast<signed char*>(a[n]))
#define B(n) (*static_cast<bool*>(a[n]))
#define DR(n) (*static_cast<double*>(a[n]))
#define RI(...) do{*static_cast<int*>(r)=(int)(__VA_ARGS__);}while(0)
#define RL(...) do{*static_cast<long long*>(r)=(long long)(__VA_ARGS__);}while(0)
#define RD(...) do{*static_cast<double*>(r)=(double)(__VA_ARGS__);}while(0)
#define RS(...) do{*static_cast<std::string*>(r)=(__VA_ARGS__);}while(0)
#define RB(...) do{*static_cast<bool*>(r)=(__VA_ARGS__);}while(0)
#define RB_FALSE (*static_cast<bool*>(r)=false)
#define V(...) do{__VA_ARGS__;RB_FALSE;}while(0)
#define DO(...) do{__VA_ARGS__;}while(0)
#define X(name,signature,code,documentation,official) static bool __cdecl wrap_##name(void* a[],void* r){code;return false;}
#include "bindings.inc"
#undef X

// Preserve the original six exported symbols and their result conventions.
extern "C" {
__declspec(dllexport) bool Eig(void* a[],void* r){open_window(I(0),I(1),EX_SHOWCONSOLE);RB(true);return false;}
__declspec(dllexport) bool Eeg(void*[],void* r){shutdown();RB(true);return false;}
__declspec(dllexport) bool Epp(void* a[],void* r){putpixel(I(0),I(1),I(2));RB(true);return false;}
__declspec(dllexport) bool Ecc(void* a[],void* r){setbkcolor(I(0));RB(true);return false;}
__declspec(dllexport) bool Ecg(void*[],void* r){cleardevice();RB(true);return false;}
__declspec(dllexport) bool Emrc(void* a[],void* r){RI(RGB(I(0),I(1),I(2)));return false;}
}
static const PluginFunction entries[]={
#define X(name,signature,code,documentation,official) {#name,signature,wrap_##name,documentation},
#include "bindings.inc"
#undef X
    {"initg","bii",Eig,"initg(width,height): original alias for initgraph with EX_SHOWCONSOLE; returns True."},
    {"closeg","b",Eeg,"closeg(): close graphics and release all managed EasyX objects; original alias, returns True."},
    {"colorpoint","biii",Epp,"colorpoint(x,y,color): original putpixel alias; returns True."},
    {"clearcolor","bi",Ecc,"clearcolor(color): original setbkcolor alias; returns True."},
    {"clearg","b",Ecg,"clearg(): original cleardevice alias; returns True."},
    {"makergbcolor","iiii",Emrc,"makergbcolor(red,green,blue): original RGB alias."}
};
extern "C" __declspec(dllexport) bool dllinit(Setfunc set){RegisterFunctions(set,entries,sizeof(entries)/sizeof(entries[0]));return false;}
extern "C" __declspec(dllexport) void dlldoc(Setdoc set){
#include "../../.cache/library-docs/teasyx.inc"
}
extern "C" __declspec(dllexport) void dllconstants(Setconstant set){
#define K(name) set(#name,(int)(name))
    K(BLACK);K(BLUE);K(GREEN);K(CYAN);K(RED);K(MAGENTA);K(BROWN);K(LIGHTGRAY);K(DARKGRAY);K(LIGHTBLUE);K(LIGHTGREEN);K(LIGHTCYAN);K(LIGHTRED);K(LIGHTMAGENTA);K(YELLOW);K(WHITE);
    K(EX_SHOWCONSOLE);K(EX_NOCLOSE);K(EX_NOMINIMIZE);K(EX_DBLCLKS);K(EX_MOUSE);K(EX_KEY);K(EX_CHAR);K(EX_WINDOW);
    K(SHOWCONSOLE);K(NOCLOSE);K(NOMINIMIZE);K(EW_SHOWCONSOLE);K(EW_NOCLOSE);K(EW_NOMINIMIZE);K(EW_DBLCLKS);K(EM_MOUSE);K(EM_KEY);K(EM_CHAR);K(EM_WINDOW);
    K(PS_SOLID);K(PS_DASH);K(PS_DOT);K(PS_DASHDOT);K(PS_DASHDOTDOT);K(PS_NULL);K(PS_INSIDEFRAME);K(PS_USERSTYLE);K(PS_GEOMETRIC);K(PS_ENDCAP_ROUND);K(PS_ENDCAP_SQUARE);K(PS_ENDCAP_FLAT);K(PS_JOIN_ROUND);K(PS_JOIN_BEVEL);K(PS_JOIN_MITER);
    K(BS_SOLID);K(BS_NULL);K(BS_HOLLOW);K(BS_HATCHED);K(BS_PATTERN);K(BS_DIBPATTERN);K(HS_HORIZONTAL);K(HS_VERTICAL);K(HS_FDIAGONAL);K(HS_BDIAGONAL);K(HS_CROSS);K(HS_DIAGCROSS);K(NULL_FILL);K(EMPTY_FILL);K(SOLID_FILL);
    K(TRANSPARENT);K(OPAQUE);K(ALTERNATE);K(WINDING);K(FLOODFILLBORDER);K(FLOODFILLSURFACE);
    K(SRCCOPY);K(SRCPAINT);K(SRCAND);K(SRCINVERT);K(SRCERASE);K(NOTSRCCOPY);K(NOTSRCERASE);K(MERGECOPY);K(MERGEPAINT);K(PATCOPY);K(PATPAINT);K(PATINVERT);K(DSTINVERT);K(BLACKNESS);K(WHITENESS);
    K(R2_BLACK);K(R2_WHITE);K(R2_COPYPEN);K(R2_XORPEN);K(R2_NOT);K(R2_NOP);K(R2_MASKPEN);K(R2_MERGEPEN);K(R2_NOTCOPYPEN);
    K(R2_NOTMERGEPEN);K(R2_MASKNOTPEN);K(R2_MASKPENNOT);K(R2_NOTMASKPEN);K(R2_MERGENOTPEN);K(R2_MERGEPENNOT);K(R2_NOTXORPEN);K(NULLREGION);K(SIMPLEREGION);K(COMPLEXREGION);
    K(RGN_AND);K(RGN_OR);K(RGN_XOR);K(RGN_DIFF);K(RGN_COPY);
    K(DT_LEFT);K(DT_CENTER);K(DT_RIGHT);K(DT_TOP);K(DT_VCENTER);K(DT_BOTTOM);K(DT_WORDBREAK);K(DT_SINGLELINE);K(DT_CALCRECT);K(DT_NOPREFIX);K(DT_END_ELLIPSIS);K(FW_NORMAL);K(FW_BOLD);K(DEFAULT_CHARSET);K(GB2312_CHARSET);K(ANTIALIASED_QUALITY);K(CLEARTYPE_QUALITY);
    K(WM_MOUSEMOVE);K(WM_MOUSEWHEEL);K(WM_LBUTTONDOWN);K(WM_LBUTTONUP);K(WM_LBUTTONDBLCLK);K(WM_RBUTTONDOWN);K(WM_RBUTTONUP);K(WM_RBUTTONDBLCLK);K(WM_MBUTTONDOWN);K(WM_MBUTTONUP);K(WM_MBUTTONDBLCLK);K(WM_KEYDOWN);K(WM_KEYUP);K(WM_CHAR);K(WM_ACTIVATE);K(WM_MOVE);K(WM_SIZE);K(VK_ESCAPE);K(VK_RETURN);K(VK_SPACE);K(VK_LEFT);K(VK_RIGHT);K(VK_UP);K(VK_DOWN);
#undef K
}
