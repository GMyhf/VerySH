#include "../cabi_support.h"
#include <GL/freeglut.h>
#include <map>
#include <cstdarg>
using cabi::Json;
namespace {
struct Callback{long long id=-1;VshHost host={};Callback()=default;Callback(long long n):id(n),host(cabi::current_host){}};
struct Window{int id;void* owner;Callback draw,key,mouse,resize;};
std::map<int,Window> windows;std::map<int,Callback> timers;int timer_id=1;DWORD owner=0;bool initialized=false;std::string pending;
void check(){if(!initialized||GetCurrentThreadId()!=owner)throw std::runtime_error("Graphics requires its owning thread and an initialized window");}
void event(const Callback& callback,Json args){if(callback.id<0)return;try{cabi::callback(callback.host,(uint64_t)callback.id,args);}catch(const std::exception& e){pending=e.what();}}
void draw(){auto w=windows.find(glutGetWindow());if(w!=windows.end())event(w->second.draw,Json::array());}
void key(unsigned char key,int x,int y){auto w=windows.find(glutGetWindow());if(w!=windows.end())event(w->second.key,Json::array({(int)key,x,y}));}
void mouse(int button,int state,int x,int y){auto w=windows.find(glutGetWindow());if(w!=windows.end())event(w->second.mouse,Json::array({button,state,x,y}));}
void resize(int x,int y){auto w=windows.find(glutGetWindow());if(w!=windows.end())event(w->second.resize,Json::array({x,y}));}
void closed(){windows.erase(glutGetWindow());}
void timer(int id){auto found=timers.find(id);if(found!=timers.end()){auto callback=found->second;timers.erase(found);event(callback,Json::array());}}
void error(const char* format,va_list ap){char text[2048];vsnprintf(text,sizeof(text),format,ap);throw std::runtime_error(text);}
void* proc(const char* name){check();void* p=(void*)wglGetProcAddress(name);if(!p||p==(void*)1||p==(void*)2||p==(void*)3||p==(void*)-1){static HMODULE gl=LoadLibraryA("opengl32.dll");p=(void*)GetProcAddress(gl,name);}if(!p)throw std::runtime_error(std::string("OpenGL function unavailable: ")+name);return p;}
template<class R,class...A> R gl(const char* name,A...args){return reinterpret_cast<R(APIENTRY*)(A...)>(proc(name))(args...);}
GLuint shader(GLenum kind,const std::string& source){GLuint id=gl<GLuint>("glCreateShader",kind);const char* p=source.c_str();gl<void>("glShaderSource",id,1,&p,(const GLint*)NULL);gl<void>("glCompileShader",id);int ok=0;gl<void>("glGetShaderiv",id,(GLenum)0x8B81,&ok);if(!ok){int n=0;gl<void>("glGetShaderiv",id,(GLenum)0x8B84,&n);std::vector<char> log(std::max(1,n));gl<void>("glGetShaderInfoLog",id,n,(int*)NULL,log.data());gl<void>("glDeleteShader",id);throw std::runtime_error(std::string("Shader compilation: ")+log.data());}return id;}
Json dispatch(const std::string& name,const Json& a){
 if(name=="Window"){if(!initialized){owner=GetCurrentThreadId();glutInitErrorFunc(error);int argc=1;char app[]="VerySh";char* argv[]={app,NULL};glutInit(&argc,argv);glutSetOption(GLUT_ACTION_ON_WINDOW_CLOSE,GLUT_ACTION_CONTINUE_EXECUTION);initialized=true;}check();glutInitDisplayMode(GLUT_RGBA|GLUT_DOUBLE|GLUT_DEPTH);glutInitWindowSize(a.at(1),a.at(2));glutInitContextVersion(a.at(3),a.at(4));glutInitContextProfile(GLUT_CORE_PROFILE);int id=glutCreateWindow(a.at(0).get_ref<const std::string&>().c_str());windows[id]=Window{id,cabi::current_host.context};glutDisplayFunc(draw);glutCloseFunc(closed);return id;}
 check();if(!pending.empty()){std::string e;pending.swap(e);throw std::runtime_error(e);}
 if(name=="Poll"){glutMainLoopEvent();if(!pending.empty()){std::string e;pending.swap(e);throw std::runtime_error(e);}return !windows.empty();}
 if(name=="Close"){int id=a.at(0);windows.erase(id);glutDestroyWindow(id);return true;}
 if(name=="UseWindow"){glutSetWindow(a.at(0));return true;}
 if(name=="OnDraw"||name=="OnKey"||name=="OnMouse"||name=="OnResize"){auto& w=windows.at(glutGetWindow());long long id=a.at(0).at("$function");if(name=="OnDraw")w.draw=id;else if(name=="OnKey"){w.key=id;glutKeyboardFunc(key);}else if(name=="OnMouse"){w.mouse=id;glutMouseFunc(mouse);}else{w.resize=id;glutReshapeFunc(resize);}return true;}
 if(name=="Timer"){int id=timer_id++;timers[id]=Callback(a.at(1).at("$function").get<long long>());glutTimerFunc(a.at(0),timer,id);return true;}
 if(name=="Redraw"){glutPostRedisplay();return true;}
 if(name=="Swap"){glutSwapBuffers();return true;}
 if(name=="Clear"){glClearColor(a.at(0),a.at(1),a.at(2),a.at(3));glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);return true;}
 if(name=="Viewport"){glViewport(a.at(0),a.at(1),a.at(2),a.at(3));return true;}
 if(name=="Program"){GLuint v=shader(0x8B31,a.at(0)),f=0,p=0;try{f=shader(0x8B30,a.at(1));p=gl<GLuint>("glCreateProgram");gl<void>("glAttachShader",p,v);gl<void>("glAttachShader",p,f);gl<void>("glLinkProgram",p);int ok;gl<void>("glGetProgramiv",p,(GLenum)0x8B82,&ok);if(!ok){int n;gl<void>("glGetProgramiv",p,(GLenum)0x8B84,&n);std::vector<char> log(std::max(1,n));gl<void>("glGetProgramInfoLog",p,n,(int*)NULL,log.data());throw std::runtime_error(std::string("Program link: ")+log.data());}}catch(...){if(p)gl<void>("glDeleteProgram",p);if(f)gl<void>("glDeleteShader",f);gl<void>("glDeleteShader",v);throw;}gl<void>("glDeleteShader",v);gl<void>("glDeleteShader",f);return p;}
 if(name=="UseProgram"){gl<void>("glUseProgram",a.at(0).get<GLuint>());return true;}
 if(name=="VertexArray"){GLuint id;gl<void>("glGenVertexArrays",1,&id);gl<void>("glBindVertexArray",id);return id;}
 if(name=="BindVertexArray"){gl<void>("glBindVertexArray",a.at(0).get<GLuint>());return true;}
 if(name=="Buffer"){std::vector<float> data=a.at(0).get<std::vector<float>>();GLuint id;gl<void>("glGenBuffers",1,&id);gl<void>("glBindBuffer",(GLenum)0x8892,id);gl<void>("glBufferData",(GLenum)0x8892,(ptrdiff_t)(data.size()*sizeof(float)),(const void*)data.data(),(GLenum)0x88E4);return id;}
 if(name=="BindBuffer"){gl<void>("glBindBuffer",(GLenum)0x8892,a.at(0).get<GLuint>());return true;}
 if(name=="Attribute"){gl<void>("glVertexAttribPointer",a.at(0).get<GLuint>(),a.at(1).get<int>(),(GLenum)GL_FLOAT,(GLboolean)GL_FALSE,a.at(2).get<int>(),(const void*)(uintptr_t)a.at(3).get<uint64_t>());gl<void>("glEnableVertexAttribArray",a.at(0).get<GLuint>());return true;}
 if(name=="Draw"){glDrawArrays(a.at(0),a.at(1),a.at(2));return true;}
 if(name=="Uniform"){int loc=gl<GLint>("glGetUniformLocation",a.at(0).get<GLuint>(),a.at(1).get_ref<const std::string&>().c_str());auto values=a.at(2).get<std::vector<float>>();if(values.size()==1)gl<void>("glUniform1f",loc,values[0]);else if(values.size()==3)gl<void>("glUniform3f",loc,values[0],values[1],values[2]);else if(values.size()==16)gl<void>("glUniformMatrix4fv",loc,1,(GLboolean)GL_FALSE,(const GLfloat*)values.data());else throw std::runtime_error("Uniform supports 1, 3 or 16 floats");return true;}
 if(name=="Texture"){int w=a.at(0),h=a.at(1);auto pixels=a.at(2).get<std::vector<unsigned char>>();if(w<=0||h<=0||w>16384||h>16384||pixels.size()!=(size_t)w*h*4)throw std::runtime_error("RGBA texture dimensions mismatch");GLuint id;glGenTextures(1,&id);glBindTexture(GL_TEXTURE_2D,id);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());return id;}
 if(name=="BindTexture"){glBindTexture(GL_TEXTURE_2D,a.at(0));return true;}
 if(name=="Delete"){GLuint id=a.at(1);std::string kind=a.at(0);if(kind=="Program")gl<void>("glDeleteProgram",id);else if(kind=="Buffer")gl<void>("glDeleteBuffers",1,&id);else if(kind=="VertexArray")gl<void>("glDeleteVertexArrays",1,&id);else if(kind=="Texture")glDeleteTextures(1,&id);else throw std::runtime_error("Unknown GL resource kind");return true;}
 throw std::runtime_error("Unknown graphics binding: "+name);
}
int invoke(const char* name,const VshValue* values,size_t count,VshValue* result,VshError* error){return cabi::invoke(dispatch,name,values,count,result,error);}
}
extern "C" __declspec(dllexport) const VshLibrary* vsh_library_init_v2(){++cabi::clients;static VshLibrary api={2,sizeof(void*)*8,"{\"module\":\"graphics\",\"api\":\"OpenGL 3.3 / freeglut 3.6\"}",invoke,cabi::release,cabi::set_host};return &api;}
extern "C" __declspec(dllexport) void vsh_library_close_v2(){std::lock_guard<std::recursive_mutex> lock(cabi::mutex);const bool last=--cabi::clients==0;for(auto it=timers.begin();it!=timers.end();)if(last||it->second.host.context==cabi::host.context)it=timers.erase(it);else ++it;std::vector<int> remove;for(const auto& w:windows)if(last||w.second.owner==cabi::host.context)remove.push_back(w.first);for(int id:remove){windows.erase(id);glutDestroyWindow(id);}if(last&&initialized){glutExit();initialized=false;owner=0;}}
