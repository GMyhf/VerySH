#ifndef VERYSH_LEX_H
#define VERYSH_LEX_H
#include <algorithm>
#include <cctype>
#include <string>
#include <vector>

// Whitespace token spans belong to their source line. Quoted strings continue
// to be read character by character by the language parser, including $ escapes.
struct N_SourceLine {
    std::string text;
    mutable std::vector<std::pair<size_t,size_t> > spans;
    mutable bool ready;
    explicit N_SourceLine(const std::string& s=""):text(s),ready(false){}
    void tokenize() const {
        if(ready)return;
        size_t p=0;
        while(p<text.size()){
            while(p<text.size()&&std::isspace((unsigned char)text[p]))++p;
            size_t start=p;
            while(p<text.size()&&!std::isspace((unsigned char)text[p]))++p;
            if(start<p)spans.push_back(std::make_pair(start,p));
        }
        ready=true;
    }
};
class N_Cursor {
    const N_SourceLine& line;
    size_t position;
    bool good;
public:
    explicit N_Cursor(const N_SourceLine& source,size_t start=0):line(source),position(start),good(true){}
    N_Cursor& operator>>(std::string& token){
        line.tokenize();
        const auto it=std::lower_bound(line.spans.begin(),line.spans.end(),position,
            [](const std::pair<size_t,size_t>& span,size_t p){return span.second<=p;});
        if(it==line.spans.end()){good=false;return *this;}
        size_t start=std::max(position,it->first);
        token.assign(line.text,start,it->second-start);position=it->second;return *this;
    }
    N_Cursor& get(char& c){
        if(position==line.text.size())good=false;
        else c=line.text[position++];
        return *this;
    }
    explicit operator bool() const{return good;}
    bool operator!()const{return !good;}
    size_t tellg()const{return position;}
};
#endif
