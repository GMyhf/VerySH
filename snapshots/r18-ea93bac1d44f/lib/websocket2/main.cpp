#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <wincrypt.h>
using socket_length=int;
#else
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <openssl/sha.h>
#include <openssl/rand.h>
#include <cerrno>
#include <unistd.h>
using SOCKET=int;using socket_length=socklen_t;
constexpr int INVALID_SOCKET=-1,SOCKET_ERROR=-1,SD_BOTH=SHUT_RDWR;
constexpr int WSAEWOULDBLOCK=EWOULDBLOCK,WSAECONNRESET=ECONNRESET,WSAECONNABORTED=ECONNABORTED,WSAENETRESET=ENETRESET,WSAENOTCONN=ENOTCONN,WSAESHUTDOWN=EPIPE,WSAEINPROGRESS=EINPROGRESS;
inline int WSAGetLastError(){return errno;}
inline int closesocket(int fd){return ::close(fd);}
inline int WSACleanup(){return 0;}
#endif
#include "../support.h"
#include <algorithm>
#include <cctype>
#include <sstream>
using namespace support;
namespace {
const size_t limit=65536;
struct Socket {
    SOCKET socket;Mutex mutex;bool listener,client,alive,fragmenting;std::string input,fragment;
    Socket(SOCKET s,bool l=false,bool c=false):socket(s),listener(l),client(c),alive(true),fragmenting(false){}
    ~Socket(){if(socket!=INVALID_SOCKET)closesocket(socket);}
    void close(){alive=false;if(socket!=INVALID_SOCKET){shutdown(socket,SD_BOTH);closesocket(socket);socket=INVALID_SOCKET;}}
};
Handles<Socket> sockets;bool initialized=false;
struct ConnectionClosed:std::runtime_error {ConnectionClosed(const char* text):std::runtime_error(text){}};
void startup(){if(initialized)return;
#ifdef _WIN32
WSADATA data;if(WSAStartup(MAKEWORD(2,2),&data))throw std::runtime_error("WSAStartup failed");
#endif
initialized=true;}
void nonblocking(SOCKET s){
#ifdef _WIN32
u_long yes=1;if(ioctlsocket(s,FIONBIO,&yes))throw std::runtime_error("Cannot enable nonblocking socket");SetHandleInformation(reinterpret_cast<HANDLE>(s),HANDLE_FLAG_INHERIT,0);
#else
if(fcntl(s,F_SETFL,fcntl(s,F_GETFL,0)|O_NONBLOCK)<0||fcntl(s,F_SETFD,FD_CLOEXEC)<0)throw std::runtime_error("Cannot enable nonblocking socket");
#endif
}
struct Deadline {uint32_t start,budget;explicit Deadline(int ms):start((uint32_t)vsh::ticks()),budget(wait_time(ms)){}uint32_t left()const{uint32_t used=(uint32_t)vsh::ticks()-start;return used>=budget?0:budget-used;}};
bool ready(SOCKET socket,bool write,uint32_t ms){fd_set set;FD_ZERO(&set);FD_SET(socket,&set);timeval t;t.tv_sec=ms/1000;t.tv_usec=(ms%1000)*1000;int n=select((int)socket+1,write?NULL:&set,write?&set:NULL,NULL,&t);if(n==SOCKET_ERROR)throw std::runtime_error("Socket select failed");return n>0;}
bool receive_bytes(Socket& s,Deadline& d){
    if(!s.alive||!ready(s.socket,false,d.left()))return false;char buffer[8192];int n=recv(s.socket,buffer,sizeof(buffer),0);
    if(n==0){s.close();return false;}if(n==SOCKET_ERROR){int error=WSAGetLastError();if(error==WSAEWOULDBLOCK)return false;s.close();if(error==WSAECONNRESET||error==WSAECONNABORTED||error==WSAENETRESET||error==WSAENOTCONN)return false;throw std::runtime_error("Socket receive failed");}
    s.input.append(buffer,n);if(s.input.size()>limit+16384){s.close();throw std::runtime_error("WebSocket input buffer limit exceeded");}return true;
}
void send_bytes(Socket& s,const std::string& bytes,int timeout=3000){Deadline d(timeout);size_t at=0;while(at<bytes.size()){
    if(!s.alive||!ready(s.socket,true,d.left())){s.close();throw std::runtime_error("WebSocket send timed out or connection closed");}
    int n=send(s.socket,bytes.data()+at,(int)(bytes.size()-at),0);if(n==SOCKET_ERROR&&WSAGetLastError()==WSAEWOULDBLOCK){if(!d.left())throw std::runtime_error("WebSocket send timeout");continue;}
    if(n<=0){int error=WSAGetLastError();s.close();if(!n||error==WSAECONNRESET||error==WSAECONNABORTED||error==WSAENETRESET||error==WSAENOTCONN||error==WSAESHUTDOWN)throw ConnectionClosed("WebSocket peer closed");throw std::runtime_error("WebSocket send failed");}at+=n;
}}
std::string base64(const unsigned char* bytes,size_t n){static const char alphabet[]="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";std::string out;for(size_t i=0;i<n;i+=3){unsigned v=(unsigned)bytes[i]<<16;if(i+1<n)v|=(unsigned)bytes[i+1]<<8;if(i+2<n)v|=bytes[i+2];out+=alphabet[(v>>18)&63];out+=alphabet[(v>>12)&63];out+=i+1<n?alphabet[(v>>6)&63]:'=';out+=i+2<n?alphabet[v&63]:'=';}return out;}
#ifdef _WIN32
void random_bytes(unsigned char* bytes,size_t n){HCRYPTPROV provider=0;if(!CryptAcquireContextA(&provider,NULL,NULL,PROV_RSA_FULL,CRYPT_VERIFYCONTEXT))throw std::runtime_error("Cannot acquire random provider");BOOL ok=CryptGenRandom(provider,(uint32_t)n,bytes);CryptReleaseContext(provider,0);if(!ok)throw std::runtime_error("Cannot generate WebSocket mask");}
std::string accept_key(const std::string& key){std::string value=key+"258EAFA5-E914-47DA-95CA-C5AB0DC85B11";HCRYPTPROV provider=0;HCRYPTHASH hash=0;unsigned char bytes[20];DWORD length=20;
    if(!CryptAcquireContextA(&provider,NULL,NULL,PROV_RSA_FULL,CRYPT_VERIFYCONTEXT))throw std::runtime_error("Cannot acquire SHA-1 provider");
    bool ok=CryptCreateHash(provider,CALG_SHA1,0,0,&hash)&&CryptHashData(hash,reinterpret_cast<const BYTE*>(value.data()),(uint32_t)value.size(),0)&&CryptGetHashParam(hash,HP_HASHVAL,bytes,&length,0);
    if(hash)CryptDestroyHash(hash);CryptReleaseContext(provider,0);if(!ok)throw std::runtime_error("Cannot compute WebSocket handshake");return base64(bytes,20);
}
#else
void random_bytes(unsigned char* bytes,size_t n){if(RAND_bytes(bytes,(int)n)!=1)throw std::runtime_error("Cannot generate WebSocket mask");}
std::string accept_key(const std::string& key){auto value=key+"258EAFA5-E914-47DA-95CA-C5AB0DC85B11";unsigned char bytes[20];if(!SHA1((const unsigned char*)value.data(),value.size(),bytes))throw std::runtime_error("Cannot compute WebSocket handshake");return base64(bytes,20);}
#endif
std::string lower(std::string s){for(char& c:s)c=(char)std::tolower((unsigned char)c);return s;}
std::string trim(std::string s){size_t a=s.find_first_not_of(" \t\r"),b=s.find_last_not_of(" \t\r");return a==std::string::npos?"":s.substr(a,b-a+1);}
bool has_token(const std::string& text,const std::string& wanted){std::istringstream in(lower(text));std::string part;while(std::getline(in,part,','))if(trim(part)==wanted)return true;return false;}
std::map<std::string,std::string> headers(Socket& s,Deadline& d,std::string& first){
    size_t end;while((end=s.input.find("\r\n\r\n"))==std::string::npos){if(s.input.size()>8192||!receive_bytes(s,d))throw std::runtime_error("WebSocket HTTP handshake timed out or closed");}
    if(end>8192)throw std::runtime_error("WebSocket HTTP header exceeds 8 KiB");std::string raw=s.input.substr(0,end);s.input.erase(0,end+4);std::istringstream in(raw);std::getline(in,first);first=trim(first);std::string line;std::map<std::string,std::string> result;
    while(std::getline(in,line)){size_t colon=line.find(':');if(colon==std::string::npos)throw std::runtime_error("Malformed WebSocket HTTP header");std::string name=lower(trim(line.substr(0,colon)));if(result.count(name))throw std::runtime_error("Duplicate WebSocket HTTP header");result[name]=trim(line.substr(colon+1));}return result;
}
void validate_upgrade(const std::map<std::string,std::string>& h){auto u=h.find("upgrade"),c=h.find("connection");if(u==h.end()||lower(u->second)!="websocket"||c==h.end()||!has_token(c->second,"upgrade"))throw std::runtime_error("Missing WebSocket Upgrade headers");}
std::string utf8(const std::string& value,bool){
    // A single UTF-8 validator for both platforms; reject overlong forms,
    // surrogates and code points above U+10FFFF, without transcoding bytes.
    for(size_t i=0;i<value.size();){unsigned c=(unsigned char)value[i++];if(c<128)continue;int count=c>=0xc2&&c<=0xdf?1:c>=0xe0&&c<=0xef?2:c>=0xf0&&c<=0xf4?3:-1;if(count<0||i+count>value.size())throw std::runtime_error("Invalid WebSocket text encoding");unsigned code=c&((1u<<(6-count))-1);for(int n=0;n<count;++n){unsigned b=(unsigned char)value[i++];if((b&0xc0)!=0x80)throw std::runtime_error("Invalid WebSocket text encoding");code=(code<<6)|(b&63);}if((count==2&&code<0x800)||(count==3&&code<0x10000)||(code>=0xd800&&code<=0xdfff)||code>0x10ffff)throw std::runtime_error("Invalid WebSocket text encoding");}return value;
}
void frame(Socket& s,int opcode,const std::string& payload){std::string out;out+=(char)(0x80|opcode);size_t n=payload.size();unsigned char mask[4]={};out+=(char)((s.client?128:0)|(n<126?n:126));if(n>=126){out+=(char)(n>>8);out+=(char)n;}if(s.client){random_bytes(mask,4);out.append(reinterpret_cast<char*>(mask),4);}for(size_t i=0;i<n;++i)out+=(char)((unsigned char)payload[i]^(s.client?mask[i%4]:0));send_bytes(s,out);}
void protocol_error(Socket& s,const char* error){try{std::string status;status+=(char)3;status+=(char)0xea;frame(s,8,status);}catch(...){}s.close();throw std::runtime_error(error);}
bool message(Socket& s,std::string& output,Deadline& d){for(;;){
    while(s.input.size()<2)if(!receive_bytes(s,d))return false;
    const unsigned char* b=reinterpret_cast<const unsigned char*>(s.input.data());bool fin=(b[0]&128)!=0,masked=(b[1]&128)!=0;int opcode=b[0]&15;size_t n=b[1]&127,header=2;
    if((b[0]&112)||masked==s.client||(opcode!=0&&opcode!=1&&opcode!=8&&opcode!=9&&opcode!=10))protocol_error(s,"Unsupported or invalid WebSocket frame");
    if(n==126){while(s.input.size()<4)if(!receive_bytes(s,d))return false;b=reinterpret_cast<const unsigned char*>(s.input.data());n=((size_t)b[2]<<8)|b[3];header=4;if(n<126)protocol_error(s,"Noncanonical WebSocket length");}
    else if(n==127)protocol_error(s,"WebSocket message exceeds 64 KiB");
    if(n>limit||(opcode>=8&&(!fin||n>125)))protocol_error(s,"Invalid WebSocket control frame or size");if(masked)header+=4;
    while(s.input.size()<header+n)if(!receive_bytes(s,d))return false;
    b=reinterpret_cast<const unsigned char*>(s.input.data());std::string payload=s.input.substr(header,n);if(masked)for(size_t i=0;i<n;++i)payload[i]=(char)((unsigned char)payload[i]^b[header-4+i%4]);s.input.erase(0,header+n);
    if(opcode==8){if(n==1)protocol_error(s,"Invalid WebSocket close payload");if(n>2)utf8(payload.substr(2),false);frame(s,8,payload);s.close();return false;}
    if(opcode==9){frame(s,10,payload);continue;}if(opcode==10)continue;
    if(opcode==1){if(s.fragmenting)protocol_error(s,"Unexpected WebSocket text frame");s.fragment=payload;s.fragmenting=!fin;}
    else{if(!s.fragmenting)protocol_error(s,"Unexpected WebSocket continuation");s.fragment+=payload;s.fragmenting=!fin;}
    if(s.fragment.size()>limit)protocol_error(s,"WebSocket fragmented message exceeds 64 KiB");
    if(fin){output=utf8(s.fragment,false);s.fragment.clear();return true;}
}}
bool __cdecl listen_ws(void* a[],void* r){startup();int port=I(a,1);if(port<1||port>65535)throw std::runtime_error("Port must be 1..65535");addrinfo hints={};hints.ai_family=AF_INET;hints.ai_socktype=SOCK_STREAM;hints.ai_flags=AI_PASSIVE;addrinfo* address=NULL;std::string service=std::to_string(port);if(getaddrinfo(S(a,0).empty()?NULL:S(a,0).c_str(),service.c_str(),&hints,&address))throw std::runtime_error("Cannot resolve listen address");
    std::shared_ptr<Socket> s(new Socket(socket(AF_INET,SOCK_STREAM,IPPROTO_TCP),true));if(s->socket==INVALID_SOCKET){freeaddrinfo(address);throw std::runtime_error("Cannot create listen socket");}
#ifdef _WIN32
BOOL exclusive=TRUE;setsockopt(s->socket,SOL_SOCKET,SO_EXCLUSIVEADDRUSE,reinterpret_cast<const char*>(&exclusive),sizeof(exclusive));
#else
int reuse=1;setsockopt(s->socket,SOL_SOCKET,SO_REUSEADDR,&reuse,sizeof(reuse));
#endif
int error=bind(s->socket,address->ai_addr,(int)address->ai_addrlen);freeaddrinfo(address);if(error||listen(s->socket,8))throw std::runtime_error("Cannot bind/listen (port already in use?)");nonblocking(s->socket);return R(r,sockets.add(s));
}
bool __cdecl accept_ws(void* a[],void* r){auto listener=sockets.get(I(a,0));Lock lock(listener->mutex);if(!listener->listener||!listener->alive)throw std::runtime_error("Expected a live WebSocket listener");Deadline d(I(a,1));if(!ready(listener->socket,false,d.left()))return R(r,0);SOCKET raw=accept(listener->socket,NULL,NULL);if(raw==INVALID_SOCKET){if(WSAGetLastError()==WSAEWOULDBLOCK)return R(r,0);throw std::runtime_error("WebSocket accept failed");}std::shared_ptr<Socket> s(new Socket(raw));nonblocking(raw);std::string first;Deadline handshake(std::max(1000,I(a,1)));auto h=headers(*s,handshake,first);validate_upgrade(h);
    if(first.compare(0,4,"GET ")||first.size()<13||first.substr(first.size()-9)!=" HTTP/1.1"||h["sec-websocket-version"]!="13"||h["host"].empty())throw std::runtime_error("Invalid WebSocket request");std::string key=h["sec-websocket-key"];if(key.size()!=24||key.substr(22)!="=="||key.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/",0)<22)throw std::runtime_error("Invalid WebSocket key");
    send_bytes(*s,"HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: "+accept_key(key)+"\r\n\r\n");return R(r,sockets.add(s));
}
bool __cdecl connect_ws(void* a[],void* r){startup();std::string url=S(a,0);if(url.compare(0,5,"ws://"))throw std::runtime_error("WsConnect requires ws:// (TLS/wss is not implemented)");size_t slash=url.find('/',5);std::string authority=url.substr(5,slash==std::string::npos?slash:slash-5),path=slash==std::string::npos?"/":url.substr(slash);if(authority.empty()||authority.find_first_of("\r\n @#?")!=std::string::npos||path.find_first_of("\r\n #")!=std::string::npos)throw std::runtime_error("Invalid WebSocket URL");size_t colon=authority.find(':');std::string host=authority.substr(0,colon),port=colon==std::string::npos?"80":authority.substr(colon+1);if(port.empty()||port.find_first_not_of("0123456789")!=std::string::npos||std::atoi(port.c_str())<1||std::atoi(port.c_str())>65535)throw std::runtime_error("Invalid WebSocket port");
    Deadline d(I(a,1));addrinfo hints={};hints.ai_family=AF_INET;hints.ai_socktype=SOCK_STREAM;addrinfo* address=NULL;if(getaddrinfo(host.c_str(),port.c_str(),&hints,&address))throw std::runtime_error("Cannot resolve WebSocket host");std::shared_ptr<Socket> s(new Socket(socket(AF_INET,SOCK_STREAM,IPPROTO_TCP),false,true));if(s->socket==INVALID_SOCKET){freeaddrinfo(address);throw std::runtime_error("Cannot create client socket");}nonblocking(s->socket);int connected=connect(s->socket,address->ai_addr,(int)address->ai_addrlen);int error=WSAGetLastError();freeaddrinfo(address);
    if(connected&&error!=WSAEWOULDBLOCK&&error!=WSAEINPROGRESS)throw std::runtime_error("WebSocket connect failed");if(connected){if(!ready(s->socket,true,d.left()))throw std::runtime_error("WebSocket connect timeout");int status=0;socket_length length=sizeof(status);if(getsockopt(s->socket,SOL_SOCKET,SO_ERROR,reinterpret_cast<char*>(&status),&length)||status)throw std::runtime_error("WebSocket connection refused");}
    unsigned char nonce[16];random_bytes(nonce,16);std::string key=base64(nonce,16);send_bytes(*s,"GET "+path+" HTTP/1.1\r\nHost: "+authority+"\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Version: 13\r\nSec-WebSocket-Key: "+key+"\r\n\r\n");std::string first;auto h=headers(*s,d,first);validate_upgrade(h);if(first.compare(0,12,"HTTP/1.1 101")||h["sec-websocket-accept"]!=accept_key(key))throw std::runtime_error("Invalid WebSocket handshake response");return R(r,sockets.add(s));
}
bool __cdecl send_ws(void* a[],void* r){auto s=sockets.get(I(a,0));Lock lock(s->mutex);if(s->listener)throw std::runtime_error("Expected a WebSocket connection");if(!s->alive)return B(r,false);std::string text=utf8(S(a,1),true);if(text.size()>65535)throw std::runtime_error("WebSocket message exceeds 65535 UTF-8 bytes");try{frame(*s,1,text);}catch(const ConnectionClosed&){return B(r,false);}return B(r);}
bool __cdecl receive_ws(void* a[],void* r){auto s=sockets.get(I(a,0));Lock lock(s->mutex);if(s->listener)throw std::runtime_error("Cannot receive from a listener");Deadline d(I(a,2));if(!s->alive)return B(r,false);std::string value;try{if(!message(*s,value,d))return B(r,false);}catch(const ConnectionClosed&){return B(r,false);}*static_cast<std::string*>(a[1])=value;return B(r);}
bool __cdecl alive_ws(void* a[],void* r){auto s=sockets.get(I(a,0));Lock lock(s->mutex);return B(r,s->alive);}
bool __cdecl close_ws(void* a[],void* r){auto s=sockets.get(I(a,0));{Lock lock(s->mutex);if(s->alive&&!s->listener){try{frame(*s,8,std::string("\x03\xe8",2));}catch(...){}}s->close();}sockets.erase(I(a,0));return B(r);}
bool __cdecl cleanup(void*[],void* r){sockets.clear();if(initialized){WSACleanup();initialized=false;}return B(r);}
const PluginFunction entries[]={
    {"WsListen","isi",listen_ws,"WsListen(bindIPv4,port) creates a WebSocket listener. Empty address binds all interfaces; use 127.0.0.1 for local tests."},
    {"WsAccept","iii",accept_ws,"WsAccept(listener,timeoutMs) returns a connection or 0 on accept timeout. An accepted HTTP handshake has at least 1000 ms to complete."},
    {"WsConnect","isi",connect_ws,"WsConnect(wsUrl,timeoutMs) opens an RFC6455 text connection over IPv4. ws:// only, no TLS. DNS uses system resolution."},
    {"WsSend","bis",send_ws,"WsSend(connection,text) sends a UTF-8 String as UTF-8. Maximum 65535 UTF-8 bytes; send timeout 3000 ms."},
    {"WsReceive","biSi",receive_ws,"WsReceive(connection,String destination,timeoutMs) receives one complete text message. False on timeout/close preserves destination. 0 polls. Supports fragmentation and ping/pong."},
    {"WsAlive","bi",alive_ws,"WsAlive(connection) reports known connection state; call WsReceive to process remote close frames."},
    {"WsClose","bi",close_ws,"WsClose(handle) closes and releases a listener or connection. All remaining sockets close on unload."},
    {"Eeg","b",cleanup,"Internal library cleanup."}
};
}
extern "C" __declspec(dllexport) bool dllinit(Setfunc set){startup();RegisterFunctions(set,entries,sizeof(entries)/sizeof(entries[0]));return false;}
extern "C" __declspec(dllexport) void dlldoc(Setdoc set){
#include "../../.cache/library-docs/websocket2.inc"
}

extern "C" __declspec(dllexport) bool Eeg(void* a[],void* r){return cleanup(a,r);}
