#pragma once
#include "common.h"
#include "city.h"
enum MeshId{M_PLAYER,M_PLAYER2,M_PLAYER3,M_SEDAN,M_SPORT,M_VAN,M_TAXI,M_POLICE,M_DRONE,M_GUNSHIP,M_MISSILE,M_CRATE,M_TRUCK,M_TURRET,M_DEBRIS,
 M_KOI,M_RING,M_CHEVRON,M_BEAM,M_SHARD,M_QUAD,M_SPHERE,M_COUNT};
struct MVert{V3 p,n;float m;};
struct MeshInst{float m[12];float c[4];float p[4];};
struct CamState{V3 pos,fwd,up;float fov;};
struct Particle{V3 p,v;float size,grow,life,max;V3 col;float a;int kind;float drag,grav,stretch;};
struct RVert{V3 p;V4 c;V2 t;};
struct FrameParams{float rain=1,dawn=0,flash=0,boost=0,speed=0,damage=0,overdrive=0,exposure=1.35f,fade=1,blur=.42f,headlight=1,fog=.00125f;V3 carPos{},carFwd{0,0,1},camVel{};float traffic=0;bool traffOn=true;};
struct Renderer{
  int W=0,H=0; // internal resolution
  float scale=1; int quality=2; bool envOn=true; double gpuMs=0;
  bool init(); void resize(int w,int h); void rebuildCity();
  void mesh(int id,const Frame&f,V3 scale,V3 col,V4 par={0,0,0,0}); void holo(int id,const Frame&f,V3 scale,V3 col,float a,V4 par);
  void light(V3 p,float r,V3 c,bool spot=false); void particle(const Particle&p){if(parts.size()<6000)parts.push_back(p);}
  void ribbon(const std::vector<V3>&pts,float w,V3 col,float a,bool taper=true); void beam(V3 a,V3 b,float w,V3 col,float al);
  void update(float dt); // particles
  void render(const CamState&c,const FrameParams&fp,float time,float dt,int outW,int outH,GLuint outFbo=0);
  void clearScene(); bool project(V3 p,V2&out)const; // to normalised screen coords
  void uploadLanes();
  std::vector<Particle> parts;
private:
  struct Batch{std::vector<MeshInst> i[M_COUNT];}; Batch opaque,hol; std::vector<RVert> rib; struct Lt{V4 p,c;};std::vector<Lt> lights;
  GLuint prog(const char*vs,const char*fs,const char*inc,const char*def="");
  GLuint pCity,pCityEnv,pMesh,pHolo,pVol,pLight,pPart,pRib,pRain,pDots,pTaa,pDown,pUp,pFinal;
  GLuint tAds,tSign,tFac,tVol,tNoise,tDepth=0,tG[3]={0,0,0},tFog=0,tHdr=0,tHist[2]={0,0},tBloom[7]={0},tEnv,envDepth;int bw[7],bh[7];
  GLuint fG=0,fFog=0,fHdr=0,fHist[2]={0,0},fBloom[7]={0},fEnv; GLuint vaoCity,vboCity,vaoMesh,vboMesh,vboInst,vaoPart,vboPart,vaoRib,vboRib,vaoEmpty,vaoDots,vboDots,uboF,uboL,qry[4];
  int laneCount=0,maxDots=0; int mFirst[M_COUNT],mCount[M_COUNT]; std::vector<MVert> verts; void buildMeshes(); int fi=0,hist=0; bool first=true; Matrix prevVPm; float VPnj[16]; V3 prevCar{}; V3 lastCam{}; int envFace=0;
  void drawCity(GLuint p,const Matrix&vp,V3 eye,float maxBig,float maxDet,bool bigOnly);
  void drawBatch(Batch&b,GLuint p,const Matrix&vp);
};
extern Renderer R;
// traffic lanes shared by CPU (near cars) and GPU (far dots)
struct Lane{float axis,fixed,y,dir,seed,speed,spacing,length;};
extern std::vector<Lane> lanes; void buildLanes();
