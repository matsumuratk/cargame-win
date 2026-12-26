#include "city.h"
#include <thread>
#undef RED
#undef GREEN
#undef VIOLET
#undef WHITE
#undef ORANGE
#undef PINK
City city;
const char*kDistrictName[D_COUNT]={"天蓋コア","電脳歌舞伎","九龍層","鉄錆港","水没旧市街"};
static const uint32_t PINK=rgba(255,40,150),CYAN=rgba(30,220,255),AMBER=rgba(255,150,40),RED=rgba(255,40,40),GREEN=rgba(60,255,130),VIOLET=rgba(150,70,255),WHITE=rgba(200,225,255),ORANGE=rgba(255,95,25),TEAL=rgba(20,255,210);
static uint32_t neonFor(Rng&r,int d){
  static const uint32_t t[D_COUNT][6]={{CYAN,CYAN,WHITE,WHITE,AMBER,VIOLET},{PINK,PINK,CYAN,VIOLET,AMBER,RED},{GREEN,AMBER,RED,PINK,TEAL,AMBER},{ORANGE,AMBER,ORANGE,RED,AMBER,WHITE},{TEAL,CYAN,TEAL,VIOLET,GREEN,CYAN}};
  return t[d][r.i(0,5)];}
void City::add(V3 p,V3 h,int style,uint32_t c,uint32_t seed,float yaw,float taper,int shape,bool detail,bool collide){
  BoxInst b{p,yaw,h,taper,(uint32_t)style,c,seed,(uint32_t)shape}; (detail?det:big).push_back(b);
  if(collide)col.push_back(b);}
void City::glow(V3 p,uint32_t c,float pw){lights.push_back({p,rgbf(c)*pw});}
float City::canalDist(float x,float z)const{ // sinuous canal running roughly NW-SE outside of the core
  float t=(x-z)*0.70710678f,o=(x+z)*0.70710678f; return fabsf(o-(900+260*sinf(t*0.0016f)+90*sinf(t*0.0043f)));}
int City::district(float x,float z)const{
  float r=sqrtf(x*x+z*z); r+=80*sinf(x*0.004f)+80*cosf(z*0.005f); if(r<850)return D_CORE;
  float a=atan2f(z,x)+0.12f*sinf(r*0.004f); if(a<0)a+=2*PI; int q=(int)(a/(PI/2)); return 1+(q&3);}
float City::nearestStreetX(float x,int*o)const{int b=0;for(int i=1;i<=N;i++)if(fabsf(lineX[i]-x)<fabsf(lineX[b]-x))b=i;if(o)*o=b;return lineX[b];}
float City::nearestStreetZ(float z,int*o)const{int b=0;for(int i=1;i<=N;i++)if(fabsf(lineZ[i]-z)<fabsf(lineZ[b]-z))b=i;if(o)*o=b;return lineZ[b];}

void City::facade(Rng&r,float x,float z,float w,float d,float y0,float h,int dist){
  // signs, billboards, strips, ledges, pipes on each of the four faces
  float dens[D_COUNT]={0.5f,1.7f,1.5f,0.45f,0.6f}; float k=dens[dist];
  for(int f=0;f<4;f++){
    float nx=f==0?1:f==1?-1:0,nz=f==2?1:f==3?-1:0; float fw=f<2?d:w; V3 c=v3(x+nx*w,0,z+nz*d); V3 tan=v3(fabsf(nz),0,fabsf(nx)); float yaw=0;
    // vertical protruding signs
    int ns=r.c(k*0.62f)?r.i(1,dist==D_KABUKI?4:2):0;
    for(int i=0;i<ns;i++){float sh=r.r(9,dist==D_CORE?34:24);if(sh*2>h*0.85f)sh=h*0.4f;if(sh<5)continue;float sw=sh/8.f;float y=y0+r.r(sh+6,std::max(sh+7,std::min(h-sh,dist==D_KABUKI?230.f:190.f)));
      if(y+sh>y0+h)continue; float t=r.r(-0.85f,0.85f)*(fw-1); V3 p=c+tan*t+v3(nx,0,nz)*(sw+1.4f);p.y=y; uint32_t cc=neonFor(r,dist);
      V3 hs=f<2?v3(sw,sh,0.35f):v3(0.35f,sh,sw); add(p,hs,ST_SIGN,cc,r.u(),yaw,1,0,false,true); glow(p+v3(nx,0,nz)*8,cc,sh*0.16f);}
    // flat billboards
    if(r.c(k*0.34f)&&h>50){float s=r.r(0.35f,0.8f)*fw;s=clampf(s,6,26);float y=y0+r.r(0.25f,0.85f)*std::min(h,260.f);if(y+s<y0+h&&y-s>y0){V3 p=c+tan*(r.r(-1,1)*(fw-s)*0.9f)+v3(nx,0,nz)*0.6f;p.y=y;
      uint32_t sd=r.u(); add(p,f<2?v3(0.6f,s,s):v3(s,s,0.6f),ST_AD,rgba(255,255,255),sd); uint32_t cc=neonFor(r,dist);glow(p+v3(nx,0,nz)*12,cc,s*0.22f);
      add(p-v3(0,s+0.7f,0),f<2?v3(1.0f,0.35f,s+0.5f):v3(s+0.5f,0.35f,1.0f),ST_NEON,cc,sd,0,1,0,true,false);}}
    // vertical neon edge strips
    if(r.c(0.16f*k+0.12f)&&h>60){uint32_t cc=neonFor(r,dist);float a=r.r(0.15f,0.5f),l=r.r(0.3f,1.f-a);V3 p=c+tan*((r.c(.5)?1:-1)*(fw-0.5f))+v3(nx,0,nz)*0.25f;p.y=y0+h*(a+l*0.5f);
      add(p,v3(0.35f,h*l*0.5f,0.35f),ST_NEON,cc,r.u(),0,1,0,false,false);for(float yy=a;yy<a+l;yy+=0.12f)glow(v3(p.x+nx*6,y0+h*yy,p.z+nz*6),cc,1.6f);}
    // pipes and AC units
    if(dist!=D_CORE){int np=r.i(1,dist==D_KOWLOON?5:3);for(int i=0;i<np;i++){float l=r.r(0.3f,0.95f)*h*0.5f;V3 p=c+tan*(r.r(-0.95f,0.95f)*fw)+v3(nx,0,nz)*0.5f;p.y=y0+l+r.r(0,h-2*l);add(p,v3(0.45f,l,0.45f),ST_TRIM,rgba(80,78,76),r.u(),0,1,1,true,false);}
      int na=r.i(4,dist==D_KOWLOON?22:9);for(int i=0;i<na;i++){V3 p=c+tan*(r.r(-0.95f,0.95f)*(fw-1))+v3(nx,0,nz)*0.7f;p.y=y0+3+floorf(r.r(0,std::min(h-6,200.f))/3.6f)*3.6f;add(p,v3(0.9f,0.65f,0.9f),ST_TRIM,rgba(120,122,125),r.u(),0,1,0,true,false);}}
    // balconies / horizontal ledges
    if(r.c(dist==D_KOWLOON?0.7f:0.3f)){float st=3.6f*r.i(2,dist==D_KOWLOON?3:8);float ww=fw*r.r(0.3f,1.f);float off=r.r(-1,1)*(fw-ww);int n=0;for(float y=y0+st;y<y0+h-4&&n<26;y+=st,n++){V3 p=c+tan*off+v3(nx,0,nz)*0.8f;p.y=y;add(p,f<2?v3(1.1f,0.18f,ww):v3(ww,0.18f,1.1f),ST_TRIM,rgba(70,72,76),r.u(),0,1,0,true,false);}}
  }
}
void City::building(Rng&r,float x,float z,float w,float d,float h,int dist){
  uint32_t seed=r.u(); int type; float q=r.f();
  uint32_t base[D_COUNT]={rgba(52,60,74),rgba(58,52,66),rgba(74,68,60),rgba(74,62,54),rgba(54,68,68)}; uint32_t bc=base[dist];
  int fac=dist==D_CORE?(r.c(.6)?ST_GLASS:ST_APT):dist==D_PORT?(r.c(.55)?ST_INDUST:ST_APT):dist==D_KOWLOON?ST_KOWLOON:(r.c(.25)?ST_GLASS:ST_APT);
  if(dist==D_KOWLOON&&q<.8)type=4; else if(dist==D_PORT&&q<.55)type=5; else if(q<.45)type=0; else if(q<.62)type=1; else if(q<.80)type=2; else type=3;
  if(h<45&&type!=5)type=type==4?4:0;
  if(type==0||type==1){ // setback tower / ribbed slab
    int n=h>140?r.i(2,4):r.i(1,2); float y=0,cw=w,cd=d,rem=h;
    for(int i=0;i<n;i++){float hh=i==n-1?rem:rem*r.r(0.35f,0.6f);add(v3(x,y+hh/2,z),v3(cw,hh/2,cd),fac,bc,seed+i);
      if(i==0||r.c(.6))facade(r,x,z,cw,cd,y,hh,dist);
      add(v3(x,y+hh+0.6f,z),v3(cw+0.9f,0.9f,cd+0.9f),ST_TRIM,rgba(60,62,68),seed);
      if(r.c(dist==D_CORE?.5f:.28f)){uint32_t cc=neonFor(r,dist);add(v3(x,y+hh-0.9f,z),v3(cw+0.5f,0.28f,cd+0.5f),ST_NEON,cc,seed,0,1,0,false,false);for(int s=0;s<4;s++)glow(v3(x+(s==0?cw+5:s==1?-cw-5:0),y+hh,z+(s==2?cd+5:s==3?-cd-5:0)),cc,3);}
      if(type==1&&i<2){int rb=(int)(cw/5);for(int s=-1;s<=1;s+=2)for(int j=-rb;j<=rb;j++){add(v3(x+j*5.f,y+hh/2,z+s*(cd+0.7f)),v3(0.5f,hh/2,0.9f),ST_TRIM,rgba(66,68,76),seed,0,1,0,true,false);}}
      y+=hh;rem-=hh;cw*=r.r(0.6f,0.85f);cd*=r.r(0.6f,0.85f);}
    h=y;w=cw;d=cd;
  }else if(type==2){float rad=std::min(w,d);add(v3(x,h/2,z),v3(rad,h/2,rad),fac,bc,seed,0,1,1);add(v3(x,h+1,z),v3(rad+2,1.2f,rad+2),ST_TRIM,rgba(60,62,68),seed,0,1,1);
    int rings=r.i(1,4);for(int i=0;i<rings;i++){float y=h*r.r(.25f,.98f);uint32_t cc=neonFor(r,dist);add(v3(x,y,z),v3(rad+0.6f,0.35f,rad+0.6f),ST_NEON,cc,seed,0,1,1,false,false);for(int a=0;a<4;a++)glow(v3(x+cosf(a*PI/2)*(rad+6),y,z+sinf(a*PI/2)*(rad+6)),cc,3);}
    if(rad<d*0.8f||rad<w*0.8f){add(v3(x,h*0.2f,z),v3(w,h*0.2f,d),ST_APT,bc,seed+9);facade(r,x,z,w,d,0,h*0.4f,dist);} w=d=rad*0.6f;
  }else if(type==3){float tp=r.r(0.45f,0.8f);add(v3(x,h/2,z),v3(w,h/2,d),fac,bc,seed,0,tp);add(v3(x,h*0.09f,z),v3(w+0.8f,h*0.09f,d+0.8f),ST_APT,bc,seed+3);facade(r,x,z,w+0.8f,d+0.8f,0,h*0.18f,dist);w*=tp;d*=tp;
  }else if(type==4){ // kowloon stack
    int n=r.i(4,7);float top=0;for(int i=0;i<n;i++){float ww=w*r.r(.35f,.62f),dd=d*r.r(.35f,.62f),hh=h*r.r(.45f,1.f);float px=x+r.r(-1,1)*(w-ww),pz=z+r.r(-1,1)*(d-dd);
      add(v3(px,hh/2,pz),v3(ww,hh/2,dd),ST_KOWLOON,bc,seed+i);if(i<4)facade(r,px,pz,ww,dd,0,hh,dist);
      for(int j=0;j<3;j++){float s=r.r(2,5);add(v3(px+r.r(-.7f,.7f)*ww,hh+s*0.6f,pz+r.r(-.7f,.7f)*dd),v3(s,s*0.6f,s*0.8f),ST_KOWLOON,rgba(80,74,64),r.u());}
      top=std::max(top,hh);if(i==n-1){x=px;z=pz;w=ww;d=dd;h=hh;}}
  }else{ // industrial
    int n=r.i(2,4);for(int i=0;i<n;i++){float rr=std::min(w,d)*r.r(.25f,.45f);float hh=h*r.r(.3f,.7f);float px=x+r.r(-1,1)*(w-rr),pz=z+r.r(-1,1)*(d-rr);add(v3(px,hh/2,pz),v3(rr,hh/2,rr),ST_INDUST,bc,seed+i,0,1,1);
      add(v3(px,hh*.66f,pz),v3(rr+.4f,.3f,rr+.4f),ST_NEON,r.c(.5)?AMBER:ORANGE,seed,0,1,1,false,false);glow(v3(px,hh*.66f,pz+rr+5),ORANGE,4);}
    add(v3(x,h*.16f,z),v3(w,h*.16f,d),ST_INDUST,bc,seed);facade(r,x,z,w,d,0,h*.32f,dist);
    float px=x+w*.6f*(r.c(.5)?1:-1),pz=z+d*.6f*(r.c(.5)?1:-1);add(v3(px,h*.65f,pz),v3(5,h*.65f,5),ST_INDUST,rgba(90,60,50),seed,0,.6f,1);add(v3(px,h*1.3f,pz),v3(3.4f,1.5f,3.4f),ST_NEON,ORANGE,seed,0,1,1,false,false);glow(v3(px,h*1.32f+8,pz),ORANGE,34);
    x=px;z=pz;h*=1.3f;w=d=2;return;}
  // roof furniture
  int nr=r.i(1,4);for(int i=0;i<nr;i++){float s=r.r(1.5f,4.f);if(s>w*.6f)s=w*.5f;add(v3(x+r.r(-.6f,.6f)*w,h+s*.7f,z+r.r(-.6f,.6f)*d),v3(s,s*.7f,s*.8f),r.c(.3)?ST_INDUST:ST_TRIM,rgba(70,70,74),r.u(),0,1,r.c(.3)?1:0,h<120,h>=120);}
  if(h>110&&r.c(.7)){float a=r.r(8,h*.16f);add(v3(x,h+a,z),v3(.5f,a,.5f),ST_TRIM,rgba(50,50,55),seed,0,.3f);add(v3(x,h+a*2+.6f,z),v3(.9f,.9f,.9f),ST_BEACON,RED,r.u(),0,1,0,false,false);glow(v3(x,h+a*2+3,z),RED,3);}
  else if(r.c(.16f)&&w>8&&dist!=D_PORT){float s=std::min(w,16.f);uint32_t sd=r.u();add(v3(x,h+s+2,z),v3(s,s,.5f),ST_AD,rgba(255,255,255),sd);glow(v3(x,h+s,z+14),neonFor(r,dist),5);}
}
void City::roads(Rng&r){
  // elevated ring highway
  int n=150;float seg=2*PI*RING_R/n;for(int i=0;i<n;i++){float a=(i+.5f)*2*PI/n;V3 p=v3(cosf(a)*RING_R,RING_Y,sinf(a)*RING_R);float yaw=-a;
    add(p,v3(13,1.3f,seg/2+.6f),ST_ROAD,rgba(60,62,68),i,yaw);
    for(int s=-1;s<=1;s+=2){V3 q=p+v3(cosf(a),0,sinf(a))*(s*13.3f);q.y+=1.6f;add(q,v3(.35f,1.1f,seg/2+.6f),ST_TRIM,rgba(70,72,78),i,yaw);q.y+=1.25f;add(q,v3(.2f,.12f,seg/2+.6f),ST_NEON,s>0?AMBER:CYAN,i,yaw,1,0,false,false);if(i%2==0)glow(q,s>0?AMBER:CYAN,3);}
    if(i%3==0)add(v3(p.x,RING_Y/2,p.z),v3(3.2f,RING_Y/2,2.2f),ST_TRIM,rgba(58,60,66),i,yaw,1.4f);
    if(i%2==0){V3 q=p+v3(cosf(a),0,sinf(a))*-14.f;q.y+=6;add(q,v3(.2f,6,.2f),ST_TRIM,rgba(50,50,56),i,yaw,1,0,true,false);q.y+=6;add(q+v3(cosf(a),0,sinf(a))*2.f,v3(2,.15f,.3f),ST_LAMP,rgba(255,190,120),i,yaw,1,0,true,false);glow(q-v3(0,5,0),rgba(255,170,90),5);}}
  // skybridges across streets (kept between traffic layers)
  float lv[4]={92,158,228,312};
  for(int i=1;i<N;i++)for(int j=0;j<N;j++)for(int ax=0;ax<2;ax++){if(!r.c(.13f))continue;float cz=(lineZ[j]+lineZ[j+1])/2+r.r(-30,30),cx=lineX[i];float wd=widthX[i];if(ax){cz=lineZ[i];cx=(lineX[j]+lineX[j+1])/2+r.r(-30,30);wd=widthZ[i];}
    if(canalDist(cx,cz)<150||fabsf(sqrtf(cx*cx+cz*cz)-RING_R)<70||cx*cx+cz*cz<480*480)continue;int d=district(cx,cz);float y=lv[r.i(0,d==D_SUNKEN?0:d==D_CORE?3:1)];
    float hl=wd*.5f+14;V3 h=ax?v3(3.2f,2.6f,hl):v3(hl,2.6f,3.2f);
    // only if both ends are inside something
    V3 a=v3(cx,y,cz),t=ax?v3(0,0,1):v3(1,0,0);bool ok=true;for(int s=-1;s<=1;s+=2){V3 e=a+t*(s*hl);bool in=false;for(int k=(int)col.size()-1;k>=0&&!in;k--){auto&b=col[k];if(b.style>3)continue;if(fabsf(e.x-b.pos.x)<b.half.x&&fabsf(e.z-b.pos.z)<b.half.z&&b.pos.y+b.half.y>y+3)in=true;}ok&=in;}
    if(!ok)continue;add(a,h,ST_GLASS,rgba(70,76,86),r.u());uint32_t cc=neonFor(r,d);add(a-v3(0,2.8f,0),ax?v3(3.4f,.2f,hl):v3(hl,.2f,3.4f),ST_NEON,cc,r.u(),0,1,0,false,false);glow(a-v3(0,6,0),cc,7);}
}
void City::landmarks(Rng&r){
  // ---- Tengai tower: pierces the clouds
  uint32_t c=rgba(44,50,62);
  struct S{float y0,y1,r,t;}s[]={{0,70,120,.86f},{70,330,84,.86f},{330,640,62,.86f},{640,980,46,.8f},{980,1290,34,.7f}};
  for(auto&q:s){add(v3(0,(q.y0+q.y1)/2,0),v3(q.r,(q.y1-q.y0)/2,q.r),ST_GLASS,c,77+(int)q.y0,0,q.t,1);
    for(int i=0;i<8;i++){float a=i*PI/4+.39f;float rr=q.r*(1+q.t)/2;add(v3(cosf(a)*rr,(q.y0+q.y1)/2,sinf(a)*rr),v3(5,(q.y1-q.y0)/2,8),ST_TRIM,rgba(50,54,64),i,-a,.8f);
      add(v3(cosf(a)*(rr+5.3f),(q.y0+q.y1)/2,sinf(a)*(rr+5.3f)),v3(.3f,(q.y1-q.y0)*.45f,.6f),ST_NEON,i%2?CYAN:WHITE,i,-a,1,0,false,false);for(float y=q.y0;y<q.y1;y+=40)glow(v3(cosf(a)*(rr+20),y,sinf(a)*(rr+20)),CYAN,5);}
    float R=q.r*q.t+22;add(v3(0,q.y1,0),v3(R,4,R),ST_TRIM,rgba(60,66,78),1,0,1,1);add(v3(0,q.y1+4.5f,0),v3(R+.4f,.5f,R+.4f),ST_NEON,q.y1>900?RED:CYAN,2,0,1,1,false,false);
    for(int i=0;i<12;i++){float a=i*PI/6;add(v3(cosf(a)*R,q.y1+9,sinf(a)*R),v3(1,5,1),ST_TRIM,rgba(60,60,66),i);add(v3(cosf(a)*R,q.y1+15,sinf(a)*R),v3(1.3f,1.3f,1.3f),ST_BEACON,RED,i*77,0,1,0,false,false);}}
  add(v3(0,1290+105,0),v3(7,105,7),ST_TRIM,rgba(60,62,70),5,0,.2f,1);add(v3(0,1503,0),v3(3,3,3),ST_BEACON,RED,3,0,1,1,false,false);
  for(int i=0;i<6;i++){float a=i*PI/3;add(v3(cosf(a)*20,1330,sinf(a)*20),v3(1,40+i*5,1),ST_TRIM,rgba(50,52,60),i);add(v3(cosf(a)*20,1372+i*5,sinf(a)*20),v3(1.4f,1.4f,1.4f),ST_BEACON,RED,i*31,0,1,0,false,false);}
  // four rain furnaces connected by arms
  for(int i=0;i<4;i++){float a=i*PI/2+PI/4;V3 p=v3(cosf(a)*250,560,sinf(a)*250);add(p,v3(26,50,26),ST_INDUST,rgba(60,66,80),i,0,.8f,1);add(p+v3(0,-70,0),v3(16,22,16),ST_INDUST,rgba(56,60,72),i,0,1.4f,1);
    for(int k=-1;k<=1;k++){add(p+v3(0,k*30.f,0),v3(28.5f,1,28.5f),ST_NEON,TEAL,i,0,1,1,false,false);glow(p+v3(cosf(a),0,sinf(a))*34.f+v3(0,k*30.f,0),TEAL,16);}
    add(v3(cosf(a)*140,560,sinf(a)*140),v3(90,5,7),ST_TRIM,rgba(58,62,74),i,-a);add(v3(cosf(a)*140,566,sinf(a)*140),v3(90,.3f,7.4f),ST_NEON,CYAN,i,-a,1,0,false,false);}
  // ---- giant torii on the canal
  for(int k=0;k<3;k++){float t=(k-1)*1100.f+150;float o=900+260*sinf(t*0.0016f)+90*sinf(t*0.0043f);float x=(t+o)*.70710678f,z=(o-t)*.70710678f;float yaw=PI/4;float dt=2;float o2=900+260*sinf((t+dt)*0.0016f)+90*sinf((t+dt)*0.0043f);yaw+=atan2f(o2-o,dt);yaw=-yaw+PI/2; // span is across canal
    V3 ax=v3(cosf(yaw),0,-sinf(yaw));V3 p=v3(x,0,z);uint32_t rc=rgba(150,24,20);for(int q=-1;q<=1;q+=2){add(p+ax*(q*58.f)+v3(0,70,0),v3(6,70,6),ST_TRIM,rc,k,yaw,.85f,1);add(p+ax*(q*58.f)+v3(0,8,0),v3(9,8,9),ST_TRIM,rgba(40,40,44),k,yaw,1,1);
      add(p+ax*(q*58.f)+v3(0,70,0),v3(6.3f,.5f,6.3f),ST_NEON,RED,k,yaw,1,1,false,false);glow(p+ax*(q*46.f)+v3(0,70,0),RED,24);glow(p+ax*(q*46.f)+v3(0,120,0),RED,24);}
    add(p+v3(0,143,0),v3(86,6,8),ST_TRIM,rc,k,yaw);add(p+v3(0,151,0),v3(92,2.6f,10),ST_TRIM,rgba(36,34,38),k,yaw);add(p+v3(0,116,0),v3(68,4,5),ST_TRIM,rc,k,yaw);add(p+v3(0,130,0),v3(6,11,2),ST_SIGN,AMBER,k*3+5,yaw);
    add(p+v3(0,136.6f,0),v3(86,.4f,8.2f),ST_NEON,RED,k,yaw,1,0,false,false);add(p+v3(0,111.6f,0),v3(68,.4f,5.2f),ST_NEON,RED,k,yaw,1,0,false,false);glow(p+v3(0,105,0),RED,40);}
  // ---- giant ferris wheel in the entertainment district
  {float x=(lineX[23]+lineX[24])/2,z=(lineZ[24]+lineZ[25])/2;for(int i=0;i<48;i++){float a=i*2*PI/48;V3 p=v3(x+cosf(a)*120,150+sinf(a)*120,z);BoxInst b{p,0,v3(1.3f,8.2f,1.3f),1,ST_NEON,i%2?PINK:VIOLET,(uint32_t)i,2};b.taper=a; big.push_back(b); if(i%2==0){glow(p,i%4?PINK:VIOLET,10);add(p+v3(0,-5,5),v3(3,3,3),ST_AD,rgba(255,255,255),i);}
      if(i%4==0){BoxInst s{v3(x+cosf(a)*60,150+sinf(a)*60,z),0,v3(.6f,60,.6f),a+PI/2,ST_TRIM,rgba(80,80,90),(uint32_t)i,2};big.push_back(s);}}
    for(int q=-1;q<=1;q+=2)add(v3(x,75,z+q*14.f),v3(5,75,5),ST_TRIM,rgba(70,70,80),1,0,.5f);add(v3(x,150,z),v3(8,8,18),ST_TRIM,rgba(80,80,90),2);}
}
void City::generate(uint32_t seed){
  Rng r(seed); float pos=0; std::vector<float> wx,wz;
  for(int ax=0;ax<2;ax++){float*l=ax?lineZ:lineX,*w=ax?widthZ:widthX;float p=0;for(int i=0;i<=N;i++){l[i]=p;w[i]=(i%4==1)?78:r.r(40,52);p+=r.r(158,206);}float mid=l[N]/2;for(int i=0;i<=N;i++)l[i]-=mid;}
  (void)pos; half=std::max(lineX[N],lineZ[N])+200;
  for(int i=0;i<N;i++)for(int j=0;j<N;j++){
    float x0=lineX[i]+widthX[i]/2,x1=lineX[i+1]-widthX[i+1]/2,z0=lineZ[j]+widthZ[j]/2,z1=lineZ[j+1]-widthZ[j+1]/2; float cx=(x0+x1)/2,cz=(z0+z1)/2,rr=sqrtf(cx*cx+cz*cz);
    if(rr<400)continue; if(i==23&&j==24)continue; // tower plaza, ferris wheel
    int d=district(cx,cz); int nx=(x1-x0)>95||d==D_KOWLOON?2:r.i(1,2),nz=(z1-z0)>95||d==D_KOWLOON?2:r.i(1,2); if(d==D_CORE&&r.c(.5))nx=nz=1;
    add(v3(cx,1.f,cz),v3((x1-x0)/2,1.f,(z1-z0)/2),ST_GROUND,rgba(50,52,58),r.u());
    for(int a=0;a<nx;a++)for(int b=0;b<nz;b++){
      float w=(x1-x0)/nx,dd=(z1-z0)/nz,gap=d==D_KOWLOON?1.5f:r.r(3,9);float x=x0+w*(a+.5f),z=z0+dd*(b+.5f);
      float big=powf(r.f(),2.2f);float h; switch(d){case D_CORE:h=260+big*420+80*(1-rr/900);break;case D_KABUKI:h=90+big*330;break;case D_KOWLOON:h=80+big*150;break;case D_PORT:h=50+big*180;break;default:h=30+big*170;}
      if(r.c(.03f)&&d!=D_CORE)h=r.r(420,640);
      float cd=canalDist(x,z);if(cd<75+std::max(w,dd)*.5f){if(cd<62+std::max(w,dd)*.3f)continue;w*=.6f;dd*=.6f;h*=.6f;}
      float rd=fabsf(sqrtf(x*x+z*z)-RING_R);if(rd<24+std::max(w,dd)*.62f)h=std::min(h,r.r(60,RING_Y-26));
      if(h<20)continue; if(d==D_SUNKEN&&r.c(.18f))continue;
      building(r,x,z,w/2-gap,dd/2-gap,h,d);
      if(r.c(.35f)&&h>70)pads.push_back(v3(x+(a?1:-1)*(w/2+widthX[a?i+1:i]*.5f),clampf(h*r.r(.3f,.8f),45,330),z)); }
    // street lamps glow
    for(int k=0;k<4;k++)glow(v3(k<2?(k?x0-8:x1+8):cx+r.r(-40,40),12,k<2?cz+r.r(-40,40):(k==2?z0-8:z1+8)),d==D_PORT?ORANGE:d==D_KABUKI?PINK:d==D_KOWLOON?AMBER:d==D_SUNKEN?TEAL:rgba(150,190,255),7);}
  add(v3(0,-3,0),v3(half+5000,3,half+5000),ST_GROUND,rgba(10,14,18),1,0,1,0,false,false);
  landmarks(r);roads(r);
  // data shards in interesting places
  for(int k=0;k<40;k++){for(int t=0;t<200;t++){V3 p;if(k<8){float a=k*PI/4+.2f;p=v3(cosf(a)*RING_R,RING_Y-14,sinf(a)*RING_R);}else if(k<14){float tt=(k-11)*520.f;float o=900+260*sinf(tt*.0016f)+90*sinf(tt*.0043f);p=v3((tt+o)*.7071f,16,(o-tt)*.7071f);}else if(k==14)p=v3(0,1516,0);else if(k==15)p=v3(0,560,140);else{p=v3(r.r(-half,half)*.85f,r.r(20,300),r.r(-half,half)*.85f);}
      bool ok=true;for(auto&b:col)if(fabsf(p.x-b.pos.x)<b.half.x+5&&fabsf(p.y-b.pos.y)<b.half.y+5&&fabsf(p.z-b.pos.z)<b.half.z+5){ok=false;break;}if(!ok&&k<16)p.y+=20;if(ok||k<16){shards.push_back(p);break;}}}
  bakeLight();finish();
}
void City::bakeLight(){
  volSize=v3(half*2,960,half*2);volMin=v3(-half,0,-half);size_t n=(size_t)VX*VY*VZ;std::vector<V3> a(n,v3(0,0,0)),b(n);
  auto id=[&](int x,int y,int z){return (size_t)((z*VY+y)*VX+x);};
  for(auto&l:lights){V3 q=(l.p-volMin);float fx=q.x/volSize.x*VX-.5f,fy=q.y/volSize.y*VY-.5f,fz=q.z/volSize.z*VZ-.5f;int x=(int)floorf(fx),y=(int)floorf(fy),z=(int)floorf(fz);float dx=fx-x,dy=fy-y,dz=fz-z;
    for(int k=0;k<8;k++){int X=x+(k&1),Y=y+((k>>1)&1),Z=z+(k>>2);if(X<0||Y<0||Z<0||X>=VX||Y>=VY||Z>=VZ)continue;float w=((k&1)?dx:1-dx)*((k&2)?dy:1-dy)*((k&4)?dz:1-dz);a[id(X,Y,Z)]+=l.c*w;}}
  // wide + narrow kernel mix through repeated separable blur
  std::vector<V3> sum(n,v3(0,0,0));float gain[4]={.5f,.8f,1.4f,2.2f};
  for(int it=0;it<4;it++){
    for(int ax=0;ax<3;ax++){int st=ax==0?1:ax==1?VX:VX*VY;int lim=ax==0?VX:ax==1?VY:VZ;std::vector<std::thread> th;for(int t=0;t<8;t++)th.emplace_back([&,t]{for(int z=VZ*t/8;z<VZ*(t+1)/8;z++)for(int y=0;y<VY;y++)for(int x=0;x<VX;x++){int c=ax==0?x:ax==1?y:z;size_t i=id(x,y,z);V3 v=a[i]*.5f;if(c>0)v+=a[i-st]*.25f;if(c<lim-1)v+=a[i+st]*.25f;b[i]=v;}});for(auto&t:th)t.join();a.swap(b);}
    for(size_t i=0;i<n;i++)sum[i]+=a[i]*gain[it];}
  vol.resize(n*4);for(size_t i=0;i<n;i++){V3 c=sum[i]*.55f;float m=std::max(c.x,std::max(c.y,c.z));float M=clampf(sqrtf(m/8.f),1.f/255,1);float s=1.f/(8*M*M);if(m>8)s=1/m;vol[i*4]=(uint8_t)(sat(c.x*s)*255);vol[i*4+1]=(uint8_t)(sat(c.y*s)*255);vol[i*4+2]=(uint8_t)(sat(c.z*s)*255);vol[i*4+3]=(uint8_t)(M*255);}
  lights.clear();lights.shrink_to_fit();
}
static const float CELL=48;
static int cellKey(int x,int z){return (x+512)*1024+(z+512);}
void City::finish(){
  const int C=16;float cs=half*2/C;std::vector<std::vector<int>> B(C*C),D(C*C);
  auto cid=[&](V3 p){int x=(int)clampf((p.x+half)/cs,0,C-1),z=(int)clampf((p.z+half)/cs,0,C-1);return z*C+x;};
  for(int i=0;i<(int)big.size();i++)B[cid(big[i].pos)].push_back(i);for(int i=0;i<(int)det.size();i++)D[cid(det[i].pos)].push_back(i);
  for(int c=0;c<C*C;c++){Chunk k;k.lo=v3(1e9,1e9,1e9);k.hi=v3(-1e9,-1e9,-1e9);
    auto put=[&](std::vector<int>&v,std::vector<BoxInst>&s,bool cyl){int n=0;for(int i:v){auto&b=s[i];if((b.shape==1)!=cyl)continue;n++;float R=b.shape==2?b.half.y+2:std::max(b.half.x,b.half.z)*(b.yaw!=0?1.42f:1)*std::max(1.f,b.taper);float Ry=b.shape==2?b.half.y+2:b.half.y;k.lo=Vector3Min(k.lo,b.pos-v3(R,Ry,R));k.hi=Vector3Max(k.hi,b.pos+v3(R,Ry,R));inst.push_back(b);}return n;};
    // big occluders first so early-z rejects the rest
    std::sort(B[c].begin(),B[c].end(),[&](int a,int b){auto v=[&](int i){auto&h=big[i].half;return h.x*h.y*h.z;};return v(a)>v(b);});
    k.first=(int)inst.size();k.bigB=put(B[c],big,false);k.bigC=put(B[c],big,true);k.detB=put(D[c],det,false);k.detC=put(D[c],det,true);if((int)inst.size()>k.first)chunks.push_back(k);}
  for(int i=0;i<(int)col.size();i++){auto&b=col[i];float R=std::max(b.half.x,b.half.z)*(b.yaw!=0?1.42f:1)*std::max(1.f,b.taper)+6;float Rx=b.yaw!=0?R:b.half.x*std::max(1.f,b.taper)+6,Rz=b.yaw!=0?R:b.half.z*std::max(1.f,b.taper)+6;
    for(int x=(int)floorf((b.pos.x-Rx)/CELL);x<=(int)floorf((b.pos.x+Rx)/CELL);x++)for(int z=(int)floorf((b.pos.z-Rz)/CELL);z<=(int)floorf((b.pos.z+Rz)/CELL);z++)grid[cellKey(x,z)].push_back(i);}
  logf("city: %d big, %d detail, %d colliders, %d pads",(int)big.size(),(int)det.size(),(int)col.size(),(int)pads.size());
  big.clear();big.shrink_to_fit();det.clear();det.shrink_to_fit();
}
Hit City::sphere(V3 p,float rad)const{
  Hit h{false,0,p,v3(0,1,0)}; if(p.y<rad+.4f){h={true,rad+.4f-p.y,p,v3(0,1,0)};}
  auto it=grid.find(cellKey((int)floorf(p.x/CELL),(int)floorf(p.z/CELL)));if(it==grid.end())return h;
  for(int i:it->second){auto&b=col[i];V3 d=p-b.pos;if(fabsf(d.y)>b.half.y+rad)continue;float c=1,s=0;if(b.yaw!=0){c=cosf(b.yaw);s=sinf(b.yaw);} float lx=d.x*c-d.z*s,lz=d.x*s+d.z*c;
    float tt=mix(1,b.taper,sat((d.y+b.half.y)/(2*b.half.y)));V3 H=v3(b.half.x*tt,b.half.y,b.half.z*tt);V3 n;float dep;
    if(b.shape==1){float q=sqrtf(lx*lx+lz*lz);float pr=H.x+rad-q,py=H.y+rad-fabsf(d.y);if(pr<=0||py<=0)continue;if(pr<py){dep=pr;n=q>1e-3f?v3(lx/q,0,lz/q):v3(1,0,0);}else{dep=py;n=v3(0,d.y>0?1:-1,0);}}
    else{float px=H.x+rad-fabsf(lx),py=H.y+rad-fabsf(d.y),pz=H.z+rad-fabsf(lz);if(px<=0||py<=0||pz<=0)continue;if(px<py&&px<pz){dep=px;n=v3(lx>0?1:-1,0,0);}else if(pz<py){dep=pz;n=v3(0,0,lz>0?1:-1);}else{dep=py;n=v3(0,d.y>0?1:-1,0);}}
    if(dep>h.t){V3 w=v3(n.x*c+n.z*s,n.y,-n.x*s+n.z*c);h={true,dep,p,w};}}
  return h;}
Hit City::ray(V3 o,V3 d,float maxT)const{
  Hit h{false,maxT,o+d*maxT,v3(0,1,0)}; if(d.y<-1e-5f){float t=-o.y/d.y;if(t<h.t)h={true,t,o+d*t,v3(0,1,0)};}
  // walk grid cells
  int x=(int)floorf(o.x/CELL),z=(int)floorf(o.z/CELL);int sx=d.x>0?1:-1,sz=d.z>0?1:-1;float ix=fabsf(d.x)>1e-6f?1/fabsf(d.x):1e9f,iz=fabsf(d.z)>1e-6f?1/fabsf(d.z):1e9f;
  float tx=(sx>0?(x+1)*CELL-o.x:o.x-x*CELL)*ix,tz=(sz>0?(z+1)*CELL-o.z:o.z-z*CELL)*iz;float t0=0;
  for(int g=0;g<400&&t0<=h.t;g++){auto it=grid.find(cellKey(x,z));if(it!=grid.end())for(int i:it->second){auto&b=col[i];V3 q=o-b.pos;float c=1,s=0;if(b.yaw!=0){c=cosf(b.yaw);s=sinf(b.yaw);}float ox=q.x*c-q.z*s,oz=q.x*s+q.z*c,dx=d.x*c-d.z*s,dz=d.x*s+d.z*c;
      float tp=std::max(1.f,b.taper);if(b.taper<1)tp=(1+b.taper)*.5f;V3 H=v3(b.half.x*tp,b.half.y,b.half.z*tp);float lo=0,hi=h.t;int ax=-1;float O[3]={ox,q.y,oz},Dd[3]={dx,d.y,dz},Hh[3]={H.x,H.y,H.z};bool ok=true;
      for(int k=0;k<3&&ok;k++){if(fabsf(Dd[k])<1e-7f){if(fabsf(O[k])>Hh[k])ok=false;continue;}float a=(-Hh[k]-O[k])/Dd[k],e=(Hh[k]-O[k])/Dd[k];if(a>e)std::swap(a,e);if(a>lo){lo=a;ax=k;}if(e<hi)hi=e;if(lo>hi)ok=false;}
      if(ok&&ax>=0&&lo<h.t){V3 n=v3(ax==0?(dx>0?-1:1):0,ax==1?(d.y>0?-1:1):0,ax==2?(dz>0?-1:1):0);h={true,lo,o+d*lo,v3(n.x*c+n.z*s,n.y,-n.x*s+n.z*c)};}}
    if(tx<tz){t0=tx;tx+=CELL*ix;x+=sx;}else{t0=tz;tz+=CELL*iz;z+=sz;}}
  return h;}
std::vector<V3> City::path(V3 a,V3 b,float alt)const{
  // Dijkstra over the street intersections
  int ai,aj,bi,bj;nearestStreetX(a.x,&ai);nearestStreetZ(a.z,&aj);nearestStreetX(b.x,&bi);nearestStreetZ(b.z,&bj);int M=N+1;std::vector<float> D(M*M,1e9f);std::vector<int> pr(M*M,-1);std::vector<char> done(M*M,0);
  auto bad=[&](int i,int j){return blocked(lineX[i],lineZ[j]);}; std::vector<std::pair<float,int>> q;auto cmp=[](auto&x,auto&y){return x.first>y.first;};
  D[aj*M+ai]=0;q.push_back({0,aj*M+ai});
  while(!q.empty()){std::pop_heap(q.begin(),q.end(),cmp);auto c=q.back();q.pop_back();int u=c.second;if(done[u])continue;done[u]=1;if(u==bj*M+bi)break;int i=u%M,j=u/M;
    for(int k=0;k<4;k++){int x=i+(k==0)-(k==1),y=j+(k==2)-(k==3);if(x<0||y<0||x>=M||y>=M||bad(x,y))continue;float mx=(lineX[i]+lineX[x])/2,mz=(lineZ[j]+lineZ[y])/2;if(blocked(mx,mz))continue;float w=fabsf(lineX[i]-lineX[x])+fabsf(lineZ[j]-lineZ[y]);
      if(pr[u]>=0){int pi=pr[u]%M,pj=pr[u]/M;bool turn=(pi==i)!=(i==x);if(turn)w+=40;(void)pj;} float wd=k<2?widthZ[j]:widthX[i];w*=wd>60?.85f:1;int v=y*M+x;if(D[u]+w<D[v]){D[v]=D[u]+w;pr[v]=u;q.push_back({D[v],v});std::push_heap(q.begin(),q.end(),cmp);}}}
  std::vector<V3> p;int u=bj*M+bi;while(u>=0){p.push_back(v3(lineX[u%M],alt,lineZ[u/M]));u=pr[u];}std::reverse(p.begin(),p.end());
  // trim the ends so we never double back
  if(p.size()>1){V3 e=p[1]-p[0];if(dot(a-p[0],e)>0)p.erase(p.begin());}
  if(p.size()>1){V3 e=p[p.size()-2]-p.back();if(dot(b-p.back(),e)>0)p.pop_back();}
  p.push_back(b);return p;}
