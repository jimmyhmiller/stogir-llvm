#include <cstdio>
#include <vector>
#include <algorithm>
#include <memory>
struct Sh{virtual double area()const=0;virtual ~Sh(){}};
struct Sq:Sh{double s;Sq(double s):s(s){}double area()const override{return s*s;}};
struct Ci:Sh{double r;Ci(double r):r(r){}double area()const override{return 3.0*r*r;}};
template<class T>T sum(const std::vector<T>&v){T t{};for(auto&x:v)t+=x;return t;}
int main(){std::vector<std::unique_ptr<Sh>>v;for(int i=1;i<6;i++){if(i&1)v.emplace_back(new Sq(i));else v.emplace_back(new Ci(i));}
std::vector<double>a;for(auto&s:v)a.push_back(s->area());std::sort(a.begin(),a.end(),[](double x,double y){return x>y;});for(double x:a)printf("%.1f ",x);printf("= %.1f\n",sum(a));}
