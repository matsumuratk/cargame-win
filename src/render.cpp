#include "render.h"
#include <cstdarg>
#include <ctime>
extern "C" void* glfwGetProcAddress(const char*);
#ifndef GL_ZERO_TO_ONE
#define GL_ZERO_TO_ONE 0x935F
#define GL_LOWER_LEFT_ 0x8CA1
#endif
typedef void(__stdcall*CC)(GLenum,GLenum);static CC clipCtl;
Renderer R; std::vector<Lane> lanes; std::string gRoot;
void logf(const char*f,...){static FILE*o=nullptr;if(!o)o=fopen(P("rainrunner.log").c_str(),"w");if(!o)return;va_list a;va_start(a,f);vfprintf(o,f,a);va_end(a);fputc('\n',o);fflush(o);}
static std::string slurp(const std::string&p){char*t=LoadFileText(p.c_str());std::string s=t?t:"";if(t)UnloadFileText(t);return s;}
GLuint Renderer::prog(const char*vs,const char*fs,const char*inc,const char*def){
  auto comp=[&](GLenum ty,const char*f)->GLuint{std::string s="#version 430 core\n";s+=def;s+="\n"+slurp(P("data/shaders/common.glsl"));std::string in=inc;if(in.find('v')!=std::string::npos)s+=slurp(P("data/shaders/vol.glsl"));if(ty==GL_FRAGMENT_SHADER&&in.find('s')!=std::string::npos)s+=slurp(P("data/shaders/sky.glsl"));s+="\n#line 1\n"+slurp(P(std::string("data/shaders/")+f));
    GLuint h=glCreateShader(ty);const char*c=s.c_str();glShaderSource(h,1,&c,0);glCompileShader(h);GLint ok;glGetShaderiv(h,GL_COMPILE_STATUS,&ok);if(!ok){char b[4096];glGetShaderInfoLog(h,4096,0,b);logf("SHADER %s: %s",f,b);}return h;};
  GLuint p=glCreateProgram();glAttachShader(p,comp(GL_VERTEX_SHADER,vs));glAttachShader(p,comp(GL_FRAGMENT_SHADER,fs));glLinkProgram(p);GLint ok;glGetProgramiv(p,GL_LINK_STATUS,&ok);if(!ok){char b[2048];glGetProgramInfoLog(p,2048,0,b);logf("LINK %s: %s",fs,b);}return p;}
static GLuint tex2(int w,int h,GLenum f,bool lin,int mips=1){GLuint t;glGenTextures(1,&t);glBindTexture(GL_TEXTURE_2D,t);glTexStorage2D(GL_TEXTURE_2D,mips,f,w,h);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,lin?GL_LINEAR:GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,lin?GL_LINEAR:GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);return t;}
static GLuint loadTex(const char*f,bool rep){Image im=LoadImage(P(f).c_str());ImageFormat(&im,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);if(!im.data){logf("missing %s",f);im=GenImageColor(4,4,GRAY);}int m=1+(int)floorf(log2f((float)std::max(im.width,im.height)));GLuint t;glGenTextures(1,&t);glBindTexture(GL_TEXTURE_2D,t);glTexStorage2D(GL_TEXTURE_2D,m,GL_RGBA8,im.width,im.height);glTexSubImage2D(GL_TEXTURE_2D,0,0,0,im.width,im.height,GL_RGBA,GL_UNSIGNED_BYTE,im.data);glGenerateMipmap(GL_TEXTURE_2D);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);GLenum w=rep?GL_REPEAT:GL_CLAMP_TO_EDGE;glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,w);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,w);glTexParameterf(GL_TEXTURE_2D,0x84FE,4.f);UnloadImage(im);return t;}
static GLuint fbo(std::initializer_list<GLuint> c,GLuint d=0){GLuint f;glGenFramebuffers(1,&f);glBindFramebuffer(GL_FRAMEBUFFER,f);GLenum bufs[4];int i=0;for(GLuint t:c){glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0+i,GL_TEXTURE_2D,t,0);bufs[i]=GL_COLOR_ATTACHMENT0+i;i++;}if(d)glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,d,0);glDrawBuffers(i,bufs);if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)logf("FBO incomplete");return f;}
struct FrameUB{float VP[16],inv[16],prev[16],nj[16];V4 cam,camF,camR,camU,volMin,volSize,res,env,fogc,camV,car,carF,fx,misc;};
bool Renderer::init(){
  logf("GL: %s | %s",(const char*)glGetString(GL_RENDERER),(const char*)glGetString(GL_VERSION));
  clipCtl=(CC)glfwGetProcAddress("glClipControl");if(!clipCtl){logf("glClipControl missing");return false;}
  pCity=prog("city.vert","city.frag","v");pCityEnv=prog("city.vert","city.frag","v","#define ENV");pMesh=prog("mesh.vert","mesh.frag","");pHolo=prog("holo.vert","holo.frag","");pVol=prog("fs.vert","volumetric.frag","vs");pLight=prog("fs.vert","light.frag","vs");pPart=prog("part.vert","part.frag","");pRib=prog("ribbon.vert","ribbon.frag","");pRain=prog("rain.vert","rain.frag","v");pDots=prog("dots.vert","dots.frag","");pTaa=prog("fs.vert","taa.frag","");pDown=prog("fs.vert","down.frag","");pUp=prog("fs.vert","up.frag","");pFinal=prog("fs.vert","final.frag","");
  tAds=loadTex("data/tex/ads.png",false);tSign=loadTex("data/tex/signs.png",false);tFac=loadTex("data/tex/facade.png",true);
  glGenBuffers(1,&uboF);glGenBuffers(1,&uboL);glGenVertexArrays(1,&vaoEmpty);
  // tiling fbm noise volume
  {const int N=64;std::vector<uint8_t> d(N*N*N);auto val=[&](int x,int y,int z,int p){return (hash32((x%p)+(y%p)*131+(z%p)*17161+p*7)&255)/255.f;};for(int z=0;z<N;z++)for(int y=0;y<N;y++)for(int x=0;x<N;x++){float s=0,a=.55f;for(int p=4;p<=32;p*=2,a*=.5f){float fx=x*(float)p/N,fy=y*(float)p/N,fz=z*(float)p/N;int ix=(int)fx,iy=(int)fy,iz=(int)fz;fx-=ix;fy-=iy;fz-=iz;fx=fx*fx*(3-2*fx);fy=fy*fy*(3-2*fy);fz=fz*fz*(3-2*fz);float v=0;for(int k=0;k<8;k++)v+=val(ix+(k&1),iy+((k>>1)&1),iz+(k>>2),p)*((k&1)?fx:1-fx)*((k&2)?fy:1-fy)*((k&4)?fz:1-fz);s+=v*a;}d[(z*N+y)*N+x]=(uint8_t)(sat((s-.22f)/.62f)*255);}
    glGenTextures(1,&tNoise);glBindTexture(GL_TEXTURE_3D,tNoise);glPixelStorei(GL_UNPACK_ALIGNMENT,1);glTexStorage3D(GL_TEXTURE_3D,1,GL_R8,N,N,N);glTexSubImage3D(GL_TEXTURE_3D,0,0,0,0,N,N,N,GL_RED,GL_UNSIGNED_BYTE,d.data());glTexParameteri(GL_TEXTURE_3D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_3D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glPixelStorei(GL_UNPACK_ALIGNMENT,4);}
  // meshes
  buildMeshes();glGenVertexArrays(1,&vaoMesh);glBindVertexArray(vaoMesh);glGenBuffers(1,&vboMesh);glBindBuffer(GL_ARRAY_BUFFER,vboMesh);glBufferData(GL_ARRAY_BUFFER,verts.size()*sizeof(MVert),verts.data(),GL_STATIC_DRAW);
  glVertexAttribPointer(0,3,GL_FLOAT,0,28,0);glVertexAttribPointer(1,3,GL_FLOAT,0,28,(void*)12);glVertexAttribPointer(2,1,GL_FLOAT,0,28,(void*)24);glGenBuffers(1,&vboInst);glBindBuffer(GL_ARRAY_BUFFER,vboInst);glBufferData(GL_ARRAY_BUFFER,80*8192,0,GL_STREAM_DRAW);
  for(int i=0;i<3;i++)glEnableVertexAttribArray(i);for(int i=0;i<5;i++){glEnableVertexAttribArray(3+i);glVertexAttribPointer(3+i,4,GL_FLOAT,0,80,(void*)(intptr_t)(i*16));glVertexAttribDivisor(3+i,1);}
  glGenVertexArrays(1,&vaoPart);glBindVertexArray(vaoPart);glGenBuffers(1,&vboPart);glBindBuffer(GL_ARRAY_BUFFER,vboPart);for(int i=0;i<3;i++){glEnableVertexAttribArray(i);glVertexAttribPointer(i,4,GL_FLOAT,0,48,(void*)(intptr_t)(i*16));glVertexAttribDivisor(i,1);}
  glGenVertexArrays(1,&vaoRib);glBindVertexArray(vaoRib);glGenBuffers(1,&vboRib);glBindBuffer(GL_ARRAY_BUFFER,vboRib);glEnableVertexAttribArray(0);glVertexAttribPointer(0,3,GL_FLOAT,0,sizeof(RVert),0);glEnableVertexAttribArray(1);glVertexAttribPointer(1,4,GL_FLOAT,0,sizeof(RVert),(void*)12);glEnableVertexAttribArray(2);glVertexAttribPointer(2,2,GL_FLOAT,0,sizeof(RVert),(void*)28);
  // environment cube
  glGenTextures(1,&tEnv);glBindTexture(GL_TEXTURE_CUBE_MAP,tEnv);glTexStorage2D(GL_TEXTURE_CUBE_MAP,7,GL_R11F_G11F_B10F,128,128);glTexParameteri(GL_TEXTURE_CUBE_MAP,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);glTexParameteri(GL_TEXTURE_CUBE_MAP,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);
  envDepth=tex2(128,128,GL_DEPTH_COMPONENT32F,false);glGenFramebuffers(1,&fEnv);glBindFramebuffer(GL_FRAMEBUFFER,fEnv);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,envDepth,0);
  glGenQueries(4,qry);for(int i=0;i<4;i++){glBeginQuery(GL_TIME_ELAPSED,qry[i]);glEndQuery(GL_TIME_ELAPSED);}
  glGenVertexArrays(1,&vaoCity);glGenBuffers(1,&vboCity);glGenVertexArrays(1,&vaoDots);glGenBuffers(1,&vboDots);tVol=0;return true;}
void Renderer::rebuildCity(){
  glBindVertexArray(vaoCity);glBindBuffer(GL_ARRAY_BUFFER,vboCity);glBufferData(GL_ARRAY_BUFFER,city.inst.size()*sizeof(BoxInst),city.inst.data(),GL_STATIC_DRAW);glEnableVertexAttribArray(0);glVertexAttribPointer(0,4,GL_FLOAT,0,48,0);glEnableVertexAttribArray(1);glVertexAttribPointer(1,4,GL_FLOAT,0,48,(void*)16);glEnableVertexAttribArray(2);glVertexAttribIPointer(2,4,GL_UNSIGNED_INT,48,(void*)32);for(int i=0;i<3;i++)glVertexAttribDivisor(i,1);
  if(tVol)glDeleteTextures(1,&tVol);glGenTextures(1,&tVol);glBindTexture(GL_TEXTURE_3D,tVol);glTexStorage3D(GL_TEXTURE_3D,1,GL_RGBA8,City::VX,City::VY,City::VZ);glTexSubImage3D(GL_TEXTURE_3D,0,0,0,0,City::VX,City::VY,City::VZ,GL_RGBA,GL_UNSIGNED_BYTE,city.vol.data());for(GLenum e:{GL_TEXTURE_MIN_FILTER,GL_TEXTURE_MAG_FILTER})glTexParameteri(GL_TEXTURE_3D,e,GL_LINEAR);for(GLenum e:{GL_TEXTURE_WRAP_S,GL_TEXTURE_WRAP_T,GL_TEXTURE_WRAP_R})glTexParameteri(GL_TEXTURE_3D,e,GL_CLAMP_TO_EDGE);
  uploadLanes();}
void Renderer::uploadLanes(){laneCount=(int)lanes.size();maxDots=0;for(auto&l:lanes)maxDots=std::max(maxDots,(int)(l.length/l.spacing));glBindVertexArray(vaoDots);glBindBuffer(GL_ARRAY_BUFFER,vboDots);glBufferData(GL_ARRAY_BUFFER,lanes.size()*sizeof(Lane),lanes.data(),GL_STATIC_DRAW);for(int i=0;i<2;i++){glEnableVertexAttribArray(i);glVertexAttribPointer(i,4,GL_FLOAT,0,32,(void*)(intptr_t)(i*16));glVertexAttribDivisor(i,1);}}
void Renderer::resize(int w,int h){
  w=std::max(320,w&~1);h=std::max(180,h&~1);if(w==W&&h==H)return;W=w;H=h;first=true;
  if(tDepth){glDeleteTextures(1,&tDepth);glDeleteTextures(3,tG);glDeleteTextures(1,&tFog);glDeleteTextures(1,&tHdr);glDeleteTextures(2,tHist);glDeleteTextures(7,tBloom);glDeleteFramebuffers(1,&fG);glDeleteFramebuffers(1,&fFog);glDeleteFramebuffers(1,&fHdr);glDeleteFramebuffers(2,fHist);glDeleteFramebuffers(7,fBloom);}
  tDepth=tex2(w,h,GL_DEPTH_COMPONENT32F,false);tG[0]=tex2(w,h,GL_RGBA8,false);tG[1]=tex2(w,h,GL_RGB10_A2,false);tG[2]=tex2(w,h,GL_R11F_G11F_B10F,false);fG=fbo({tG[0],tG[1],tG[2]},tDepth);
  tFog=tex2(w/3,h/3,GL_RGBA16F,true);fFog=fbo({tFog});tHdr=tex2(w,h,GL_R11F_G11F_B10F,true);fHdr=fbo({tHdr},tDepth);for(int i=0;i<2;i++){tHist[i]=tex2(w,h,GL_RGBA16F,true);fHist[i]=fbo({tHist[i]});glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);}
  int a=w/2,b=h/2;for(int i=0;i<7;i++){bw[i]=std::max(a,2);bh[i]=std::max(b,2);tBloom[i]=tex2(bw[i],bh[i],GL_R11F_G11F_B10F,true);fBloom[i]=fbo({tBloom[i]});a/=2;b/=2;}
  logf("internal %dx%d",w,h);}
static MeshInst inst(const Frame&f,V3 s,V4 c,V4 p){return {{f.r.x*s.x,f.u.x*s.y,f.f.x*s.z,f.p.x,f.r.y*s.x,f.u.y*s.y,f.f.y*s.z,f.p.y,f.r.z*s.x,f.u.z*s.y,f.f.z*s.z,f.p.z},{c.x,c.y,c.z,c.w},{p.x,p.y,p.z,p.w}};}
void Renderer::mesh(int id,const Frame&f,V3 s,V3 c,V4 p){opaque.i[id].push_back(inst(f,s,{c.x,c.y,c.z,1},p));}
void Renderer::holo(int id,const Frame&f,V3 s,V3 c,float a,V4 p){hol.i[id].push_back(inst(f,s,{c.x,c.y,c.z,a},p));}
void Renderer::light(V3 p,float r,V3 c,bool sp){lights.push_back({{p.x,p.y,p.z,r},{c.x,c.y,c.z,sp?1.f:0.f}});}
static V3 gEye;
void Renderer::ribbon(const std::vector<V3>&p,float w,V3 c,float a,bool taper){int n=(int)p.size();if(n<2)return;V3 ps{},pp{};float pa=0,pw=0;for(int i=0;i<n;i++){V3 d=norm(i+1<n?p[i+1]-p[i]:p[i]-p[i-1]);V3 s=norm(cross(d,p[i]-gEye));float t=(float)i/(n-1);float al=a*(taper?t*t:1),ww=w*(taper?.35f+.65f*t:1);if(i){V4 c0={c.x,c.y,c.z,pa},c1={c.x,c.y,c.z,al};RVert A{pp-ps*pw,c0,{-1,0}},B{pp+ps*pw,c0,{1,0}},C{p[i]+s*ww,c1,{1,1}},D{p[i]-s*ww,c1,{-1,1}};for(auto&v:{A,B,C,A,C,D})rib.push_back(v);}ps=s;pp=p[i];pa=al;pw=ww;}}
void Renderer::beam(V3 a,V3 b,float w,V3 c,float al){std::vector<V3> p={a,b};ribbon(p,w,c,al,false);}
void Renderer::update(float dt){for(size_t i=0;i<parts.size();){auto&p=parts[i];p.life-=dt;if(p.life<=0){p=parts.back();parts.pop_back();continue;}p.v=p.v*expf(-p.drag*dt);p.v.y-=p.grav*dt;p.p+=p.v*dt;p.size+=p.grow*dt;i++;}}
void Renderer::clearScene(){for(auto&v:opaque.i)v.clear();for(auto&v:hol.i)v.clear();rib.clear();lights.clear();}
static Matrix fromRows(V4 a,V4 b,V4 c,V4 d){Matrix m;m.m0=a.x;m.m4=a.y;m.m8=a.z;m.m12=a.w;m.m1=b.x;m.m5=b.y;m.m9=b.z;m.m13=b.w;m.m2=c.x;m.m6=c.y;m.m10=c.z;m.m14=c.w;m.m3=d.x;m.m7=d.y;m.m11=d.z;m.m15=d.w;return m;}
static Matrix viewM(V3 p,V3 r,V3 u,V3 f){return fromRows({r.x,r.y,r.z,-dot(r,p)},{u.x,u.y,u.z,-dot(u,p)},{-f.x,-f.y,-f.z,dot(f,p)},{0,0,0,1});}
static Matrix projM(float fov,float asp,float jx,float jy){float t=1/tanf(fov*.5f);return fromRows({t/asp,0,jx,0},{0,t,jy,0},{0,0,0,.5f},{0,0,-1,0});}
static void toArr(const Matrix&m,float*o){float16 f=MatrixToFloatV(m);memcpy(o,f.v,64);}
static void fs(GLuint f,int w,int h){glBindFramebuffer(GL_FRAMEBUFFER,f);glViewport(0,0,w,h);}
static void bindT(int u,GLenum t,GLuint x){glActiveTexture(GL_TEXTURE0+u);glBindTexture(t,x);}
void Renderer::drawCity(GLuint p,const Matrix&vp,V3 eye,float maxBig,float maxDet,bool bigOnly){
  glUseProgram(p);float m[16];toArr(vp,m);glUniformMatrix4fv(glGetUniformLocation(p,"uVP"),1,0,m);glBindVertexArray(vaoCity);
  V4 pl[5];V4 r0={vp.m0,vp.m4,vp.m8,vp.m12},r1={vp.m1,vp.m5,vp.m9,vp.m13},r3={vp.m3,vp.m7,vp.m11,vp.m15};auto ad=[](V4 a,V4 b,float s){return V4{a.x+b.x*s,a.y+b.y*s,a.z+b.z*s,a.w+b.w*s};};pl[0]=ad(r3,r0,1);pl[1]=ad(r3,r0,-1);pl[2]=ad(r3,r1,1);pl[3]=ad(r3,r1,-1);pl[4]=r3;
  static std::vector<std::pair<float,int>> ord;ord.clear();for(int i=0;i<(int)city.chunks.size();i++){auto&c=city.chunks[i];bool in=true;for(auto&q:pl){V3 v=v3(q.x>0?c.hi.x:c.lo.x,q.y>0?c.hi.y:c.lo.y,q.z>0?c.hi.z:c.lo.z);if(q.x*v.x+q.y*v.y+q.z*v.z+q.w<0){in=false;break;}}if(!in)continue;V3 d=v3(std::max({c.lo.x-eye.x,0.f,eye.x-c.hi.x}),0,std::max({c.lo.z-eye.z,0.f,eye.z-c.hi.z}));float dd=len(d);if(dd>maxBig)continue;ord.push_back({dd,i});}
  std::sort(ord.begin(),ord.end());
  for(int pass=0;pass<(bigOnly?1:2);pass++)for(auto&o:ord){auto&c=city.chunks[o.second];if(pass&&o.first>maxDet)break;int f=c.first+(pass?c.bigB+c.bigC:0),b=pass?c.detB:c.bigB,y=pass?c.detC:c.bigC;if(b)glDrawArraysInstancedBaseInstance(GL_TRIANGLES,0,36,b,f);if(y)glDrawArraysInstancedBaseInstance(GL_TRIANGLES,0,180,y,f+b);}}
void Renderer::drawBatch(Batch&b,GLuint p,const Matrix&vp){static std::vector<MeshInst> all;all.clear();int off[M_COUNT];for(int i=0;i<M_COUNT;i++){off[i]=(int)all.size();all.insert(all.end(),b.i[i].begin(),b.i[i].end());}if(all.empty())return;
  glUseProgram(p);float m[16];toArr(vp,m);glUniformMatrix4fv(glGetUniformLocation(p,"uVP"),1,0,m);glBindVertexArray(vaoMesh);glBindBuffer(GL_ARRAY_BUFFER,vboInst);glBufferData(GL_ARRAY_BUFFER,all.size()*80,all.data(),GL_STREAM_DRAW);for(int i=0;i<M_COUNT;i++)if(!b.i[i].empty())glDrawArraysInstancedBaseInstance(GL_TRIANGLES,mFirst[i],mCount[i],(int)b.i[i].size(),off[i]);}
static Matrix gLastVP;
bool Renderer::project(V3 p,V2&o)const{const Matrix&m=gLastVP;float w=m.m3*p.x+m.m7*p.y+m.m11*p.z+m.m15;float x=m.m0*p.x+m.m4*p.y+m.m8*p.z+m.m12,y=m.m1*p.x+m.m5*p.y+m.m9*p.z+m.m13;float aw=fabsf(w)<1e-3f?1e-3f:fabsf(w);o={x/aw*.5f+.5f,.5f-y/aw*.5f};return w>0;}
void Renderer::render(const CamState&c,const FrameParams&fp,float time,float dt,int outW,int outH,GLuint outFbo){
  GLint pend=0;(void)pend;int q=fi&3;GLuint64 ns=0;glGetQueryObjectui64v(qry[q],GL_QUERY_RESULT,&ns);gpuMs=gpuMs*.9+ns*1e-6*.1;glBeginQuery(GL_TIME_ELAPSED,qry[q]);
  V3 f=norm(c.fwd),r=norm(cross(f,c.up)),u=cross(r,f);gEye=c.pos;float asp=(float)outW/outH;static const float hx[8]={.5f,.25f,.75f,.125f,.625f,.375f,.875f,.0625f},hy[8]={.333f,.667f,.111f,.444f,.778f,.222f,.556f,.889f};float jx=(hx[fi&7]-.5f)*2/W,jy=(hy[fi&7]-.5f)*2/H;
  // keep big world coordinates precise enough: world is +-3.5km so floats are fine
  Matrix V=viewM(c.pos,r,u,f);Matrix VP=MatrixMultiply(V,projM(c.fov*DEG2RAD,asp,jx,jy)),NJ=MatrixMultiply(V,projM(c.fov*DEG2RAD,asp,0,0));gLastVP=NJ;if(first||len(c.pos-lastCam)>200){prevVPm=NJ;}
  // analytic inverse through scaled matrix for robustness
  Matrix inv=MatrixInvert(VP);
  V3 fogA=mix(v3(.0125f,.034f,.042f),v3(.26f,.17f,.15f),fp.dawn);
  FrameUB ub;toArr(VP,ub.VP);toArr(inv,ub.inv);toArr(prevVPm,ub.prev);toArr(NJ,ub.nj);ub.cam={c.pos.x,c.pos.y,c.pos.z,time};ub.camF={f.x,f.y,f.z,0};ub.camR={r.x,r.y,r.z,0};ub.camU={u.x,u.y,u.z,0};ub.volMin={city.volMin.x,city.volMin.y,city.volMin.z,0};ub.volSize={city.volSize.x,city.volSize.y,city.volSize.z,0};ub.res={(float)W,(float)H,1.f/W,1.f/H};ub.env={fp.rain,fp.dawn,fp.flash,(float)(fi%64)};ub.fogc={fogA.x,fogA.y,fogA.z,fp.fog};ub.camV={fp.camVel.x,fp.camVel.y,fp.camVel.z,0};ub.car={fp.carPos.x,fp.carPos.y,fp.carPos.z,fp.headlight};ub.carF={fp.carFwd.x,fp.carFwd.y,fp.carFwd.z,fp.overdrive};ub.fx={fp.boost,fp.speed,fp.damage,fp.exposure};
  int nl=std::min((int)lights.size(),24);if((int)lights.size()>24){std::partial_sort(lights.begin(),lights.begin()+24,lights.end(),[&](const Lt&a,const Lt&b){auto k=[&](const Lt&l){return len(v3(l.p.x,l.p.y,l.p.z)-c.pos)/(l.p.w*(.3f+l.c.x+l.c.y+l.c.z));};return k(a)<k(b);});}
  ub.misc={(float)nl,CLOUD_LO,CLOUD_HI,4};glBindBuffer(GL_UNIFORM_BUFFER,uboF);glBufferData(GL_UNIFORM_BUFFER,sizeof ub,&ub,GL_STREAM_DRAW);glBindBufferBase(GL_UNIFORM_BUFFER,0,uboF);
  {Lt buf[48]={};memcpy(buf,lights.data(),sizeof(Lt)*nl);glBindBuffer(GL_UNIFORM_BUFFER,uboL);glBufferData(GL_UNIFORM_BUFFER,sizeof buf,buf,GL_STREAM_DRAW);glBindBufferBase(GL_UNIFORM_BUFFER,1,uboL);}
  clipCtl(0x8CA1,0x935F);glDisable(GL_BLEND);glDisable(GL_SCISSOR_TEST);glClearDepth(0);glDepthFunc(GL_GREATER);glDepthMask(1);glEnable(GL_DEPTH_TEST);glEnable(GL_CULL_FACE);glCullFace(GL_BACK);glFrontFace(GL_CCW);glColorMask(1,1,1,1);
  bindT(0,GL_TEXTURE_2D,tAds);bindT(1,GL_TEXTURE_2D,tSign);bindT(2,GL_TEXTURE_2D,tFac);bindT(8,GL_TEXTURE_3D,tVol);bindT(9,GL_TEXTURE_3D,tNoise);
  // --- environment cube, one face per frame
  if(envOn&&c.pos.y<CLOUD_LO){static const V3 F[6]={{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}},U[6]={{0,-1,0},{0,-1,0},{0,0,1},{0,0,-1},{0,-1,0},{0,-1,0}};int reps=first?6:1;for(int k=0;k<reps;k++){int e=envFace;glBindFramebuffer(GL_FRAMEBUFFER,fEnv);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_CUBE_MAP_POSITIVE_X+e,tEnv,0);GLenum db=GL_COLOR_ATTACHMENT0;glDrawBuffers(1,&db);glViewport(0,0,128,128);glClearColor(fogA.x*.8f,fogA.y*.8f,fogA.z*.8f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
      V3 ep=fp.carPos;V3 rr=cross(F[e],U[e]);Matrix ev=MatrixMultiply(viewM(ep,rr,U[e],F[e]),projM(PI/2,1,0,0));glUseProgram(pCityEnv);glUniform3f(glGetUniformLocation(pCityEnv,"uEnvPos"),ep.x,ep.y,ep.z);drawCity(pCityEnv,ev,ep,1100,0,true);envFace=(envFace+1)%6;if(envFace==0||first){glBindTexture(GL_TEXTURE_CUBE_MAP,tEnv);glActiveTexture(GL_TEXTURE5);glBindTexture(GL_TEXTURE_CUBE_MAP,tEnv);glGenerateMipmap(GL_TEXTURE_CUBE_MAP);}}
    bindT(0,GL_TEXTURE_2D,tAds);bindT(8,GL_TEXTURE_3D,tVol);bindT(9,GL_TEXTURE_3D,tNoise);}
  // --- G-buffer
  fs(fG,W,H);glClearColor(0,0,0,0);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);glDisable(GL_CULL_FACE);drawBatch(opaque,pMesh,VP);glEnable(GL_CULL_FACE);drawCity(pCity,VP,c.pos,9000,quality>=2?1100:quality==1?800:500,false);
  glDisable(GL_CULL_FACE);glDisable(GL_DEPTH_TEST);glDepthMask(0);glBindVertexArray(vaoEmpty);
  // --- fog
  fs(fFog,W/3,H/3);glUseProgram(pVol);bindT(0,GL_TEXTURE_2D,tDepth);glDrawArrays(GL_TRIANGLES,0,3);
  // --- lighting
  glBindFramebuffer(GL_FRAMEBUFFER,fHdr);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,0,0);fs(fHdr,W,H);glUseProgram(pLight);bindT(1,GL_TEXTURE_2D,tG[0]);bindT(2,GL_TEXTURE_2D,tG[1]);bindT(3,GL_TEXTURE_2D,tG[2]);bindT(4,GL_TEXTURE_2D,tFog);bindT(5,GL_TEXTURE_CUBE_MAP,tEnv);bindT(6,GL_TEXTURE_2D,tHist[hist]);glUniform1i(glGetUniformLocation(pLight,"uSSR"),quality>=1&&!first);glDrawArrays(GL_TRIANGLES,0,3);
  // --- transparents (depth tested against a read-only attachment)
  glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,tDepth,0);glEnable(GL_DEPTH_TEST);glEnable(GL_BLEND);glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
  if(fp.traffOn&&laneCount){glUseProgram(pDots);glUniform1f(glGetUniformLocation(pDots,"uTraffic"),fp.traffic);glBindVertexArray(vaoDots);glDrawArraysInstanced(GL_TRIANGLES,0,maxDots*6,laneCount);}
  bindT(0,GL_TEXTURE_2D,tAds);drawBatch(hol,pHolo,VP);
  if(!rib.empty()){glUseProgram(pRib);glBindVertexArray(vaoRib);glBindBuffer(GL_ARRAY_BUFFER,vboRib);glBufferData(GL_ARRAY_BUFFER,rib.size()*sizeof(RVert),rib.data(),GL_STREAM_DRAW);glDrawArrays(GL_TRIANGLES,0,(int)rib.size());}
  if(!parts.empty()){static std::vector<V4> b;b.clear();for(auto&p:parts){float t=p.life/p.max;float a=p.a*(p.kind==1?std::min(1.f,(1-t)*6)*t:t);b.push_back({p.p.x,p.p.y,p.p.z,p.size});b.push_back({p.col.x,p.col.y,p.col.z,a});V3 s=p.v*p.stretch;b.push_back({s.x,s.y,s.z,(float)p.kind});}glUseProgram(pPart);bindT(0,GL_TEXTURE_2D,tDepth);glBindVertexArray(vaoPart);glBindBuffer(GL_ARRAY_BUFFER,vboPart);glBufferData(GL_ARRAY_BUFFER,b.size()*16,b.data(),GL_STREAM_DRAW);glDrawArraysInstanced(GL_TRIANGLES,0,6,(int)parts.size());}
  if(fp.rain>.01f&&c.pos.y<CLOUD_LO+30){glUseProgram(pRain);glBindVertexArray(vaoEmpty);glDrawArrays(GL_TRIANGLES,0,6*(quality>=2?9000:6000));}
  glDisable(GL_BLEND);glDisable(GL_DEPTH_TEST);glBindVertexArray(vaoEmpty);
  // --- TAA
  int nh=hist^1;fs(fHist[nh],W,H);glUseProgram(pTaa);bindT(0,GL_TEXTURE_2D,tHdr);bindT(1,GL_TEXTURE_2D,tHist[hist]);bindT(2,GL_TEXTURE_2D,tDepth);bindT(3,GL_TEXTURE_2D,tG[1]);{V2 a,b;Matrix cur=gLastVP;project(fp.carPos,a);gLastVP=prevVPm;project(prevCar,b);gLastVP=cur;V2 d={b.x-a.x,-(b.y-a.y)};if(fabsf(d.x)>.2f||fabsf(d.y)>.2f)d={0,0};glUniform2f(glGetUniformLocation(pTaa,"uCarMove"),d.x,d.y);}glDrawArrays(GL_TRIANGLES,0,3);hist=nh;
  // --- bloom
  glUseProgram(pDown);for(int i=0;i<7;i++){fs(fBloom[i],bw[i],bh[i]);bindT(0,GL_TEXTURE_2D,i?tBloom[i-1]:tHist[hist]);glUniform2f(glGetUniformLocation(pDown,"px"),1.f/(i?bw[i-1]:W),1.f/(i?bh[i-1]:H));glUniform1f(glGetUniformLocation(pDown,"first"),i==0);glDrawArrays(GL_TRIANGLES,0,3);}
  glUseProgram(pUp);glEnable(GL_BLEND);glBlendFunc(GL_ONE,GL_ONE);for(int i=6;i>0;i--){fs(fBloom[i-1],bw[i-1],bh[i-1]);bindT(0,GL_TEXTURE_2D,tBloom[i]);glUniform2f(glGetUniformLocation(pUp,"px"),1.f/bw[i],1.f/bh[i]);glDrawArrays(GL_TRIANGLES,0,3);}glDisable(GL_BLEND);
  // --- output
  fs(outFbo,outW,outH);glUseProgram(pFinal);bindT(0,GL_TEXTURE_2D,tHist[hist]);bindT(1,GL_TEXTURE_2D,tBloom[0]);bindT(2,GL_TEXTURE_2D,tDepth);bindT(3,GL_TEXTURE_2D,tG[1]);glUniform1f(glGetUniformLocation(pFinal,"uFade"),fp.fade);glUniform1f(glGetUniformLocation(pFinal,"uBlur"),fp.blur*clampf((1/60.f)/std::max(dt,.004f),.3f,2.f));glUniform2f(glGetUniformLocation(pFinal,"uOut"),(float)outW,(float)outH);glDrawArrays(GL_TRIANGLES,0,3);
  glEndQuery(GL_TIME_ELAPSED);
  prevVPm=NJ;prevCar=fp.carPos;lastCam=c.pos;first=false;fi++;
  // hand a clean state back to raylib
  clipCtl(0x8CA1,0x935E);glActiveTexture(GL_TEXTURE0);
  for(int i=9;i>=0;i--){glActiveTexture(GL_TEXTURE0+i);glBindTexture(GL_TEXTURE_2D,0);}glUseProgram(0);glBindVertexArray(0);glBindBuffer(GL_ARRAY_BUFFER,0);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glDepthFunc(GL_LEQUAL);glClearDepth(1);glDepthMask(1);}
void buildLanes(){
  lanes.clear();Rng r(99);const float ys[6]={38,72,118,186,262,352};float L=city.half*2+400;
  for(int ax=0;ax<2;ax++)for(int i=0;i<=City::N;i++){float c=ax?city.lineX[i]:city.lineZ[i],w=ax?city.widthX[i]:city.widthZ[i];for(int k=0;k<6;k++)for(int d=-1;d<=1;d+=2){if(k==5&&fabsf(c)>1400)continue;if(k==0&&r.c(.4f))continue;float y=ys[k]+(ax?13:0);float off=w>60?17:8.5f;float sp=r.r(.8f,1.2f);lanes.push_back({(float)ax,c+(ax?-d:d)*off,y,(float)d,r.r(0,100),(26+k*5)*sp,r.r(w>60?62:85,w>60?95:170),L});
      if(w>60)lanes.push_back({(float)ax,c+(ax?-d:d)*(off+9),y+3,(float)d,r.r(0,100),(32+k*5)*sp,r.r(70,110),L});}}
  logf("lanes %d",(int)lanes.size());}
void gpuFinish(){glFinish();}
