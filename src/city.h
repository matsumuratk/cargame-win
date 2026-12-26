#pragma once
#include "common.h"
// instance layout must match city.vert
struct BoxInst{V3 pos;float yaw;V3 half;float taper;uint32_t style;uint32_t color;uint32_t seed;uint32_t shape;};
enum Style{ST_APT=0,ST_GLASS=1,ST_INDUST=2,ST_KOWLOON=3,ST_TRIM=4,ST_NEON=5,ST_AD=6,ST_SIGN=7,ST_ROAD=8,ST_BEACON=9,ST_GROUND=10,ST_LAMP=11};
struct Chunk{V3 lo,hi;int first,bigB,bigC,detB,detC;}; // boxes then cylinders, big then detail
enum District{D_CORE=0,D_KABUKI,D_KOWLOON,D_PORT,D_SUNKEN,D_COUNT};
extern const char*kDistrictName[D_COUNT];
struct Hit{bool hit;float t;V3 p,n;};
struct City{
  static const int N=34; // blocks per side
  float lineX[N+1],lineZ[N+1],widthX[N+1],widthZ[N+1]; // street centre lines + widths
  float half; // world half size
  std::vector<BoxInst> inst; std::vector<Chunk> chunks; int treeCount=0;
  std::vector<uint8_t> vol; // light volume RGBA8 (rgbm-ish)
  static const int VX=192,VY=48,VZ=192; V3 volMin,volSize;
  std::vector<V3> pads; // delivery points
  std::vector<V3> shards;
  void generate(uint32_t seed);
  int district(float x,float z)const;
  float canalDist(float x,float z)const; // distance to canal centre line
  bool blocked(float x,float z)const{return x*x+z*z<330*330;}
  Hit sphere(V3 p,float r)const;               // deepest penetration, n = push direction, t = depth
  Hit ray(V3 o,V3 d,float maxT)const;
  float nearestStreetX(float x,int*i=nullptr)const; float nearestStreetZ(float z,int*i=nullptr)const;
  std::vector<V3> path(V3 a,V3 b,float alt)const; // street-following path
private:
  std::vector<BoxInst> big,det; std::unordered_map<int,std::vector<int>> grid; std::vector<BoxInst> col;
  struct Light{V3 p,c;}; std::vector<Light> lights;
  void add(V3 p,V3 h,int style,uint32_t col,uint32_t seed,float yaw=0,float taper=1,int shape=0,bool detail=false,bool collide=true);
  void glow(V3 p,uint32_t c,float power); void building(Rng&r,float x,float z,float w,float d,float h,int dist);
  void facade(Rng&r,float x,float z,float w,float d,float y0,float h,int dist); void landmarks(Rng&r); void roads(Rng&r); void bakeLight(); void finish();
};
extern City city;
const float RING_R=1500,RING_Y=150,TOWER_H=1500,CLOUD_LO=830,CLOUD_HI=960;
