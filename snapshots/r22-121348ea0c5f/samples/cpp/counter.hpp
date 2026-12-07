#pragma once
struct Point { double X; double Y; };
inline double LengthSquared(Point p){return p.X*p.X+p.Y*p.Y;}
inline void Scale(float* Data,int Count){for(int i=0;i<Count;++i)Data[i]*=2;}
inline int Apply(int Value,int (*Callback)(int)){return Callback(Value);}
enum Color { Blue=1,Orange=2 };
inline long long AddLong(long long a,long long b){return a+b;}
class Counter {
    int value;
public:
    Counter(int initial):value(initial){}
    int Add(int n){value+=n;return value;}
    int Get()const{return value;}
};
