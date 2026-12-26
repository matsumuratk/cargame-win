#pragma once
#include "raylib.h"
#include "raymath.h"
#include "external/glad.h"
#include <vector>
#include <string>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <algorithm>
#include <functional>
#include <unordered_map>
typedef Vector3 V3; typedef Vector2 V2; typedef Vector4 V4;
inline V3 v3(float x,float y,float z){return {x,y,z};}
inline float dot(V3 a,V3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline V3 cross(V3 a,V3 b){return Vector3CrossProduct(a,b);}
inline float len(V3 a){return sqrtf(dot(a,a));}
inline V3 norm(V3 a){float l=len(a);return l>1e-6f?a*(1.f/l):v3(0,0,1);}
inline float clampf(float x,float a,float b){return x<a?a:x>b?b:x;}
inline float sat(float x){return clampf(x,0,1);}
inline float mix(float a,float b,float t){return a+(b-a)*t;}
inline V3 mix(V3 a,V3 b,float t){return a+(b-a)*t;}
inline float smooth(float a,float b,float x){x=sat((x-a)/(b-a));return x*x*(3-2*x);}
inline float damp(float a,float b,float k,float dt){return mix(a,b,1-expf(-k*dt));}
inline V3 damp(V3 a,V3 b,float k,float dt){return mix(a,b,1-expf(-k*dt));}
inline float wrapPi(float a){while(a>PI)a-=2*PI;while(a<-PI)a+=2*PI;return a;}
inline V3 dirYP(float yaw,float pitch){return v3(sinf(yaw)*cosf(pitch),sinf(pitch),cosf(yaw)*cosf(pitch));}
inline uint32_t hash32(uint32_t x){x^=x>>16;x*=0x7feb352d;x^=x>>15;x*=0x846ca68b;x^=x>>16;return x;}
struct Rng{uint32_t s;Rng(uint32_t a=1):s(hash32(a*2654435761u+77)){}
 uint32_t u(){s=s*1664525u+1013904223u;return hash32(s);} float f(){return (u()>>8)*(1.f/16777216.f);}
 float r(float a,float b){return a+(b-a)*f();} int i(int a,int b){return a+(int)(u()%(uint32_t)(b-a+1));} bool c(float p){return f()<p;}};
inline uint32_t rgba(int r,int g,int b,int a=255){return (uint32_t)r|(uint32_t)g<<8|(uint32_t)b<<16|(uint32_t)a<<24;}
inline V3 rgbf(uint32_t c){return v3((c&255)/255.f,((c>>8)&255)/255.f,((c>>16)&255)/255.f);}
// orthonormal frame -> matrix (columns right, up, forward, position)
struct Frame{V3 r,u,f,p;};
inline Frame makeFrame(V3 p,V3 f,V3 up,float roll=0){Frame m;m.f=norm(f);m.r=norm(cross(up,m.f));m.u=cross(m.f,m.r);
 if(roll){float c=cosf(roll),s=sinf(roll);V3 r=m.r*c+m.u*s;m.u=m.u*c-m.r*s;m.r=r;}m.p=p;return m;}
inline V3 toWorld(const Frame&m,V3 l){return m.p+m.r*l.x+m.u*l.y+m.f*l.z;}
inline V3 toLocal(const Frame&m,V3 w){V3 d=w-m.p;return v3(dot(d,m.r),dot(d,m.u),dot(d,m.f));}
extern std::string gRoot; // exe directory
inline std::string P(const std::string&s){return gRoot+s;}
void logf(const char*fmt,...);
