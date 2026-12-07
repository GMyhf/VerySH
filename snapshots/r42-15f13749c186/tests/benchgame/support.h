#pragma once
// Benchmark-only primitive bindings. No benchmark kernel lives in this file.
#include <algorithm>
#include <chrono>
#include <cmath>
#include <climits>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <regex>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif
namespace Bench {
using std::string;
inline void binary_output(){
#ifdef _WIN32
    _setmode(_fileno(stdout),_O_BINARY);_setmode(_fileno(stdin),_O_BINARY);
#endif
}
inline string slice(const string& s,int start,int count){if(start<0||count<0)throw std::runtime_error("negative slice");return s.substr(std::min((size_t)start,s.size()),count);}
inline int byte_at(const string& s,int i){return (unsigned char)s.at(i);}
inline string upper(string s){for(char& c:s)if(c>='a'&&c<='z')c-=32;return s;}
inline string lower(string s){for(char& c:s)if(c>='A'&&c<='Z')c+=32;return s;}
inline string fixed(double n,int precision){std::ostringstream out;out<<std::fixed<<std::setprecision(precision)<<n;return out.str();}
inline string next_line(){string s;std::getline(std::cin,s);return s;}
inline bool line_eof(){return !std::cin;}
inline string read_all(){return string(std::istreambuf_iterator<char>(std::cin),{});}
inline int re_count(const string& pattern,const string& text){std::regex r(pattern);return (int)std::distance(std::sregex_iterator(text.begin(),text.end(),r),std::sregex_iterator());}
inline string re_sub(const string& pattern,const string& replacement,const string& text){return std::regex_replace(text,std::regex(pattern),replacement);}
// Decimal arbitrary precision is deliberately shared by the C++ driver and
// VerySh binding. Python/Node use their built-in integers, a reported library
// difference. Multiplication accepts a small Int; extraction returns an Int.
struct Big {
    int sign=1;std::vector<int> digits;
    Big(string s){if(!s.empty()&&s[0]=='-'){sign=-1;s.erase(0,1);}for(auto i=s.rbegin();i!=s.rend();++i){if(*i<'0'||*i>'9')throw std::runtime_error("invalid decimal");digits.push_back(*i-'0');}trim();}
    void trim(){while(!digits.empty()&&!digits.back())digits.pop_back();if(digits.empty())sign=1;}
    string str()const{if(digits.empty())return "0";string s=sign<0?"-":"";for(auto i=digits.rbegin();i!=digits.rend();++i)s+=(char)('0'+*i);return s;}
};
inline int abs_cmp(const Big& a,const Big& b){if(a.digits.size()!=b.digits.size())return a.digits.size()<b.digits.size()?-1:1;for(size_t i=a.digits.size();i-->0;)if(a.digits[i]!=b.digits[i])return a.digits[i]<b.digits[i]?-1:1;return 0;}
inline Big mul(Big a,int b){if(b<0){a.sign=-a.sign;}long long factor=b<0?-(long long)b:b,carry=0;for(int& digit:a.digits){long long n=digit*factor+carry;digit=(int)(n%10);carry=n/10;}while(carry){a.digits.push_back((int)(carry%10));carry/=10;}a.trim();return a;}
inline Big add(Big a,Big b){if(a.sign==b.sign){a.digits.resize(std::max(a.digits.size(),b.digits.size()));int carry=0;for(size_t i=0;i<a.digits.size();++i){int n=a.digits[i]+(i<b.digits.size()?b.digits[i]:0)+carry;a.digits[i]=n%10;carry=n/10;}if(carry)a.digits.push_back(carry);}else{if(abs_cmp(a,b)<0)std::swap(a,b);int borrow=0;for(size_t i=0;i<a.digits.size();++i){int n=a.digits[i]-(i<b.digits.size()?b.digits[i]:0)-borrow;borrow=n<0;a.digits[i]=n+(borrow?10:0);}}a.trim();return a;}
inline string big_mul(const string& a,int b){return mul(Big(a),b).str();}
inline string big_add(const string& a,const string& b){return add(Big(a),Big(b)).str();}
inline int big_cmp(const string& a,const string& b){Big x(a),y(b);return x.sign!=y.sign?x.sign:x.sign*abs_cmp(x,y);}
inline int big_div(const string& a,const string& b){Big x(a),y(b);if(y.digits.empty())throw std::runtime_error("big division by zero");int sign=x.sign*y.sign;x.sign=y.sign=1;long long low=0,high=1;while(abs_cmp(mul(y,(int)high),x)<=0){low=high;high*=2;if(high>INT_MAX){high=INT_MAX;break;}}if(abs_cmp(mul(y,(int)high),x)<=0)throw std::runtime_error("quotient exceeds Int");while(high-low>1){int mid=(int)((low+high)/2);if(abs_cmp(mul(y,mid),x)<=0)low=mid;else high=mid;}if(sign<0&&abs_cmp(mul(y,(int)low),x))return -(int)low-1;return sign*(int)low;}
template<class T>using List=std::shared_ptr<std::vector<T>>;
using Map=std::shared_ptr<std::unordered_map<string,int>>;
template<class T>inline List<T> list(std::initializer_list<T> values){return std::make_shared<std::vector<T>>(values);}
template<class T>inline List<T> filled(int size,T value){return std::make_shared<std::vector<T>>(size,value);}
inline List<string> keys(const Map& m){auto result=std::make_shared<std::vector<string>>();for(const auto& pair:*m)result->push_back(pair.first);return result;}
inline Map map(){return std::make_shared<std::unordered_map<string,int>>();}
template<class T>inline T get(const List<T>& v,int i){return v->at(i);}
inline int get(const Map& m,const string& key){return m->at(key);}
template<class T,class U>inline void set(const List<T>& v,int i,U value){v->at(i)=(T)value;}
inline void set(const Map& m,const string& key,int value){(*m)[key]=value;}
template<class T,class U>inline void push(const List<T>& v,U value){v->push_back((T)value);}
inline bool has(const Map& m,const string& key){return m->find(key)!=m->end();}
template<class T>inline int length(const List<T>& v){return (int)v->size();}
inline int length(const string& s){return (int)s.size();}
inline int length(const Map& m){return (int)m->size();}
inline double clock(){return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count();}
inline void report(double started){std::cout.flush();std::cerr<<"{\"body_ms\":"<<std::setprecision(14)<<clock()-started<<"}\n";}
}
