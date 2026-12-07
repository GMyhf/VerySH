#ifndef VERYSH_EASYX_BRIDGE_H
#define VERYSH_EASYX_BRIDGE_H
#include "../../include/plugin.h"
#include "standard_streams.h"
#include <graphics.h>
#include <algorithm>
#include <climits>
#include <cstdint>
#include <map>
#include <memory>
#include <stdexcept>
#include <vector>
#include <cstring>

namespace VeryShEasyX {
enum Kind {Image,Points,LineStyle,FillStyle,Font,Rect,Message,MouseMessage,Region,Buffer};
struct Object {
    Kind kind;
    std::shared_ptr<IMAGE> image;
    std::vector<POINT> points;
    std::unique_ptr<LINESTYLE> line;
    std::unique_ptr<FILLSTYLE> fill;
    LOGFONT font;
    RECT rect;
    ExMessage message;
    MOUSEMSG mouse;
    HRGN region;
    std::vector<DWORD> data;
    bool image_buffer;
    unsigned long long screen_generation;
    explicit Object(Kind k):kind(k),region(NULL),image_buffer(false),screen_generation(0){std::memset(&font,0,sizeof(font));std::memset(&rect,0,sizeof(rect));std::memset(&message,0,sizeof(message));std::memset(&mouse,0,sizeof(mouse));}
    ~Object(){if(region)DeleteObject(region);}
};
static std::map<int,std::shared_ptr<Object> > objects;
static int next_id=1;
static bool graph_open=false;
static unsigned long long screen_generation=0;
static std::map<IMAGE*,std::shared_ptr<IMAGE> > pattern_owners;
inline Object& object(int id,Kind kind){auto f=objects.find(id);if(f==objects.end()||f->second->kind!=kind)throw std::runtime_error("Invalid or released EasyX object handle");return *f->second;}
inline int keep(std::shared_ptr<Object> o){if(next_id==INT_MAX)throw std::runtime_error("EasyX handle space exhausted");int id=next_id++;objects[id]=std::move(o);return id;}
inline std::shared_ptr<Object> make(Kind k){return std::make_shared<Object>(k);}
inline void dimensions(int w,int h,bool allow_empty=false){if(w<0||h<0||(!allow_empty&&(!w||!h))||(unsigned long long)w*h>(unsigned)INT_MAX/sizeof(DWORD))throw std::runtime_error("Graphics dimensions exceed the 32-bit pixel buffer address space");}
inline IMAGE* image(int id,bool screen=true){if(id==0&&screen)return NULL;return object(id,Image).image.get();}
inline void require_device(){if(!GetWorkingImage()&&!graph_open)throw std::runtime_error("No EasyX graphics window or working image");}
inline HWND open_window(int w,int h,int flags){dimensions(w,h);StandardStreams streams;HWND handle=initgraph(w,h,flags);if(!handle)throw std::runtime_error("Cannot open official EasyX window");graph_open=true;++screen_generation;if(!streams.restore())throw std::runtime_error("Cannot restore inherited console channels after initgraph");return handle;}
inline void close_window(){
    // SDK-owned objects must die while the SDK drawing context is still alive.
    // A second shutdown must not call back into a context already closed by SDK.
    if(graph_open)SetWorkingImage(NULL);
    pattern_owners.clear();objects.clear();
    if(graph_open){StandardStreams streams;closegraph();graph_open=false;++screen_generation;if(!streams.restore())throw std::runtime_error("Cannot restore inherited console channels after closegraph");}
}
inline int create_image(int w,int h){dimensions(w,h,true);auto o=make(Image);o->image=std::make_shared<IMAGE>(w,h);return keep(o);}
inline int working_image(){IMAGE* current=GetWorkingImage();if(!current)return 0;for(const auto& item:objects)if(item.second->kind==Image&&item.second->image.get()==current)return item.first;throw std::runtime_error("Working IMAGE is not owned by this plugin");}
inline void release(int id){
    auto it=objects.find(id);if(it==objects.end())throw std::runtime_error("Invalid or released EasyX object handle");
    if(it->second->kind==Image){IMAGE* p=it->second->image.get();if(GetWorkingImage()==p)SetWorkingImage(NULL);pattern_owners.erase(p);}
    objects.erase(it);
}
inline void shutdown(){close_window();}
inline int new_points(int count){if(count<0||(size_t)count>std::vector<POINT>().max_size())throw std::runtime_error("Invalid point count");auto o=make(Points);o->points.resize(count);return keep(o);}
inline POINT& point(int id,int index){auto& v=object(id,Points).points;if(index<0||(size_t)index>=v.size())throw std::runtime_error("Point index out of range");return v[index];}
inline const POINT* points(int id,int count,int minimum=2,bool bezier=false){auto& v=object(id,Points).points;if(count<minimum||(size_t)count>v.size()||(bezier&&(count-1)%3))throw std::runtime_error("Invalid point count for drawing operation");return &v[0];}
inline int point_count(int id){return (int)object(id,Points).points.size();}
inline void old_polygon(int id,bool fill){auto& v=object(id,Points).points;points(id,(int)v.size(),3);std::vector<int> xy;xy.reserve(v.size()*2);for(const POINT& p:v){xy.push_back(p.x);xy.push_back(p.y);}if(fill)fillpoly((int)v.size(),&xy[0]);else drawpoly((int)v.size(),&xy[0]);}
inline int new_rect(int l,int t,int r,int b){auto o=make(Rect);o->rect={l,t,r,b};return keep(o);}
inline int new_line(){auto o=make(LineStyle);o->line.reset(new LINESTYLE);getlinestyle(o->line.get());return keep(o);}
inline int new_fill(){auto o=make(FillStyle);o->fill.reset(new FILLSTYLE);getfillstyle(o->fill.get());return keep(o);}
inline int new_font(){auto o=make(Font);gettextstyle(&o->font);return keep(o);}
inline int new_message(bool mouse=false){return keep(make(mouse?MouseMessage:Message));}
inline int new_region(HRGN r){if(!r)throw std::runtime_error("Cannot create GDI region");auto o=make(Region);o->region=r;return keep(o);}
inline HRGN region(int id){return id==0?NULL:object(id,Region).region;}
inline const char* resource_id(int id){if(id<0||id>65535)throw std::runtime_error("Resource identifier exceeds Win32's 16-bit identifier format");return MAKEINTRESOURCEA(id);}
inline int new_buffer(int count){if(count<0||(size_t)count>std::vector<DWORD>().max_size())throw std::runtime_error("Invalid buffer count");auto o=make(Buffer);o->data.resize(count);return keep(o);}
inline int image_buffer(int id){auto o=make(Buffer);o->image_buffer=true;if(id)o->image=object(id,Image).image;else if(!graph_open)throw std::runtime_error("No EasyX screen buffer");o->screen_generation=screen_generation;return keep(o);}
inline size_t buffer_size(Object& b){
    if(!b.image_buffer)return b.data.size();
    if(!b.image&&(!graph_open||b.screen_generation!=screen_generation))throw std::runtime_error("Screen image buffer is no longer available");
    int w=0,h=0;
    if(b.image){w=b.image->getwidth();h=b.image->getheight();}
    else {
        // getwidth/getheight describe the selected working IMAGE, not necessarily
        // the screen. Derive screen-buffer bounds from its actual backing bitmap.
        HDC dc=GetImageHDC(NULL);BITMAP bitmap={};
        if(!dc||GetObjectA(GetCurrentObject(dc,OBJ_BITMAP),sizeof(bitmap),&bitmap)!=sizeof(bitmap))throw std::runtime_error("Cannot determine screen bitmap bounds");
        w=bitmap.bmWidth;h=bitmap.bmHeight;
    }
    dimensions(w,h,true);return (size_t)w*h;
}
inline DWORD* buffer_data(Object& b){if(!b.image_buffer)return b.data.empty()?NULL:&b.data[0];return GetImageBuffer(b.image.get());}
inline DWORD& buffer_at(int id,int index){Object& b=object(id,Buffer);if(index<0||(size_t)index>=buffer_size(b))throw std::runtime_error("Buffer index out of range");DWORD* data=buffer_data(b);if(!data)throw std::runtime_error("Image buffer is unavailable");return data[index];}
inline void line_pattern(int style,int buffer,int count){
    Object& o=object(style,LineStyle);Object& b=object(buffer,Buffer);
    if(count<0||(size_t)count>buffer_size(b))throw std::runtime_error("Invalid custom line pattern count");
    LINESTYLE value;value.style=o.line->style;value.thickness=o.line->thickness;
    if(count){value.puserstyle=new DWORD[count];value.userstylecount=count;std::copy(buffer_data(b),buffer_data(b)+count,value.puserstyle);}
    *o.line=value;
}
inline int line_buffer(int style){const LINESTYLE& s=*object(style,LineStyle).line;int id=new_buffer((int)s.userstylecount);if(s.userstylecount)std::copy(s.puserstyle,s.puserstyle+s.userstylecount,object(id,Buffer).data.begin());return id;}
inline void fill_pattern(int style,int hatch,int id){
    IMAGE* owner=GetWorkingImage();std::shared_ptr<IMAGE> pattern;if(id)pattern=object(id,Image).image;
    setfillstyle(style,hatch,pattern.get());
    if(pattern)pattern_owners[owner]=pattern;else pattern_owners.erase(owner);
}
inline int fill_image(int style){const FILLSTYLE& s=*object(style,FillStyle).fill;if(!s.ppattern)return 0;auto o=make(Image);o->image=std::make_shared<IMAGE>(*s.ppattern);return keep(o);}
inline void fill_bitmap(int buffer){Object& b=object(buffer,Buffer);if(buffer_size(b)<8)throw std::runtime_error("8x8 fill pattern needs eight bytes");BYTE pattern[8];for(int i=0;i<8;++i)pattern[i]=(BYTE)buffer_at(buffer,i);setfillstyle(pattern);pattern_owners.erase(GetWorkingImage());}
inline int field(int id,const std::string& name){
    auto it=objects.find(id);if(it==objects.end())throw std::runtime_error("Invalid or released EasyX object handle");Object& o=*it->second;
    if(o.kind==Rect){if(name=="left")return o.rect.left;if(name=="top")return o.rect.top;if(name=="right")return o.rect.right;if(name=="bottom")return o.rect.bottom;}
    if(o.kind==LineStyle){if(name=="style")return o.line->style;if(name=="thickness")return o.line->thickness;if(name=="count")return o.line->userstylecount;}
    if(o.kind==FillStyle){if(name=="style")return o.fill->style;if(name=="hatch")return o.fill->hatch;}
    if(o.kind==Image){if(name=="width")return o.image->getwidth();if(name=="height")return o.image->getheight();}
    if(o.kind==Font){
#define FONT_READ(key,member) if(name==key)return o.font.member
        FONT_READ("height",lfHeight);FONT_READ("width",lfWidth);FONT_READ("escapement",lfEscapement);FONT_READ("orientation",lfOrientation);FONT_READ("weight",lfWeight);
        FONT_READ("italic",lfItalic);FONT_READ("underline",lfUnderline);FONT_READ("strikeout",lfStrikeOut);FONT_READ("charset",lfCharSet);FONT_READ("outprecision",lfOutPrecision);FONT_READ("clipprecision",lfClipPrecision);FONT_READ("quality",lfQuality);FONT_READ("pitchandfamily",lfPitchAndFamily);
#undef FONT_READ
    }
    if(o.kind==Message){const ExMessage& m=o.message;
#define MSG_READ(key,member) if(name==key)return (int)m.member
        MSG_READ("message",message);MSG_READ("x",x);MSG_READ("y",y);MSG_READ("wheel",wheel);MSG_READ("ctrl",ctrl);MSG_READ("shift",shift);MSG_READ("lbutton",lbutton);MSG_READ("mbutton",mbutton);MSG_READ("rbutton",rbutton);MSG_READ("vkcode",vkcode);MSG_READ("scancode",scancode);MSG_READ("extended",extended);MSG_READ("prevdown",prevdown);MSG_READ("ch",ch);MSG_READ("wParam",wParam);MSG_READ("lParam",lParam);
#undef MSG_READ
    }
    if(o.kind==MouseMessage){const MOUSEMSG& m=o.mouse;
#define MOUSE_READ(key,member) if(name==key)return (int)m.member
        MOUSE_READ("message",uMsg);MOUSE_READ("x",x);MOUSE_READ("y",y);MOUSE_READ("wheel",wheel);MOUSE_READ("ctrl",mkCtrl);MOUSE_READ("shift",mkShift);MOUSE_READ("lbutton",mkLButton);MOUSE_READ("mbutton",mkMButton);MOUSE_READ("rbutton",mkRButton);
#undef MOUSE_READ
    }
    throw std::runtime_error("Unknown field for this EasyX object: "+name);
}
inline void set_field(int id,const std::string& name,int value){
    auto it=objects.find(id);if(it==objects.end())throw std::runtime_error("Invalid or released EasyX object handle");Object& o=*it->second;
    if(o.kind==Rect){if(name=="left"){o.rect.left=value;return;}if(name=="top"){o.rect.top=value;return;}if(name=="right"){o.rect.right=value;return;}if(name=="bottom"){o.rect.bottom=value;return;}}
    if(o.kind==LineStyle){if(name=="style"){o.line->style=value;return;}if(name=="thickness"){if(value<0)throw std::runtime_error("Negative line thickness");o.line->thickness=value;return;}}
    if(o.kind==FillStyle){if(name=="style"){o.fill->style=value;return;}if(name=="hatch"){o.fill->hatch=value;return;}}
    if(o.kind==Font){
#define FONT_WRITE(key,member) if(name==key){o.font.member=value;return;}
        FONT_WRITE("height",lfHeight);FONT_WRITE("width",lfWidth);FONT_WRITE("escapement",lfEscapement);FONT_WRITE("orientation",lfOrientation);FONT_WRITE("weight",lfWeight);
        FONT_WRITE("italic",lfItalic);FONT_WRITE("underline",lfUnderline);FONT_WRITE("strikeout",lfStrikeOut);FONT_WRITE("charset",lfCharSet);FONT_WRITE("outprecision",lfOutPrecision);FONT_WRITE("clipprecision",lfClipPrecision);FONT_WRITE("quality",lfQuality);FONT_WRITE("pitchandfamily",lfPitchAndFamily);
#undef FONT_WRITE
    }
    throw std::runtime_error("Unknown or read-only EasyX object field: "+name);
}
inline std::string face(int id){return object(id,Font).font.lfFaceName;}
inline void set_face(int id,const std::string& face){if(face.size()>=LF_FACESIZE)throw std::runtime_error("Font face exceeds LOGFONT capacity");std::strcpy(object(id,Font).font.lfFaceName,face.c_str());}
inline int next_message(int filter){auto o=make(Message);o->message=getmessage((BYTE)filter);return keep(o);}
inline int mouse_message(){auto o=make(MouseMessage);o->mouse=GetMouseMsg();return keep(o);}
inline bool peek(int id,int filter,bool remove){ExMessage message={};bool found=peekmessage(&message,(BYTE)filter,remove);if(found)object(id,Message).message=message;else object(id,Message);return found;}
inline bool peek_mouse(int id,bool remove){MOUSEMSG m={};bool found=PeekMouseMsg(&m,remove);if(found)object(id,MouseMessage).mouse=m;else object(id,MouseMessage);return found;}
inline void legacy_fill(const std::string& name){
    if(name=="BDIAGONAL_FILL"){setfillstyle(BDIAGONAL_FILL);return;}
    if(name=="CROSS_FILL"){setfillstyle(CROSS_FILL);return;}
    if(name=="DIAGCROSS_FILL"){setfillstyle(DIAGCROSS_FILL);return;}
    if(name=="DOT_FILL"){setfillstyle(DOT_FILL);return;}
    if(name=="FDIAGONAL_FILL"){setfillstyle(FDIAGONAL_FILL);return;}
    if(name=="HORIZONTAL_FILL"){setfillstyle(HORIZONTAL_FILL);return;}
    if(name=="VERTICAL_FILL"){setfillstyle(VERTICAL_FILL);return;}
    if(name=="BDIAGONAL2_FILL"){setfillstyle(BDIAGONAL2_FILL);return;}
    if(name=="CROSS2_FILL"){setfillstyle(CROSS2_FILL);return;}
    if(name=="DIAGCROSS2_FILL"){setfillstyle(DIAGCROSS2_FILL);return;}
    if(name=="DOT2_FILL"){setfillstyle(DOT2_FILL);return;}
    if(name=="FDIAGONAL2_FILL"){setfillstyle(FDIAGONAL2_FILL);return;}
    if(name=="HORIZONTAL2_FILL"){setfillstyle(HORIZONTAL2_FILL);return;}
    if(name=="VERTICAL2_FILL"){setfillstyle(VERTICAL2_FILL);return;}
    if(name=="BDIAGONAL3_FILL"){setfillstyle(BDIAGONAL3_FILL);return;}
    if(name=="CROSS3_FILL"){setfillstyle(CROSS3_FILL);return;}
    if(name=="DIAGCROSS3_FILL"){setfillstyle(DIAGCROSS3_FILL);return;}
    if(name=="DOT3_FILL"){setfillstyle(DOT3_FILL);return;}
    if(name=="FDIAGONAL3_FILL"){setfillstyle(FDIAGONAL3_FILL);return;}
    if(name=="HORIZONTAL3_FILL"){setfillstyle(HORIZONTAL3_FILL);return;}
    if(name=="VERTICAL3_FILL"){setfillstyle(VERTICAL3_FILL);return;}
    if(name=="INTERLEAVE_FILL"){setfillstyle(INTERLEAVE_FILL);return;}
    if(name=="NULL_FILL"){setfillstyle(NULL_FILL);return;}
    if(name=="EMPTY_FILL"){setfillstyle(EMPTY_FILL);return;}
    if(name=="SOLID_FILL"){setfillstyle(SOLID_FILL);return;}
    throw std::runtime_error("Unknown legacy fill pattern: "+name);
}
inline bool input(std::string& value,int capacity,const std::string& prompt,const std::string& title,const std::string& initial,int w,int h,bool only_ok){
    if(capacity<1||capacity==INT_MAX)throw std::runtime_error("InputBox capacity must fit the 32-bit string buffer");
    std::vector<char> text((size_t)capacity+1,0);bool ok=InputBox(&text[0],capacity,prompt.c_str(),title.c_str(),initial.c_str(),w,h,only_ok);
    if(ok)value=&text[0];return ok;
}
}
#endif
