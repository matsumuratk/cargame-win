#include "render.h"
static std::vector<MVert>*O;
static void tri(V3 a,V3 b,V3 c,float m){V3 n=norm(cross(b-a,c-a));O->push_back({a,n,m});O->push_back({b,n,m});O->push_back({c,n,m});}
static void quad(V3 a,V3 b,V3 c,V3 d,float m){V3 n=norm(cross(c-a,d-b));for(V3 q:{a,b,c,a,c,d})O->push_back({q,n,m});}
static void quadO(V3 a,V3 b,V3 c,V3 d,float m,V3 out){if(dot(cross(c-a,d-b),out)<0)quad(d,c,b,a,m);else quad(a,b,c,d,m);}
static void box(V3 c,V3 h,float m,float yaw=0,float pitch=0){V3 X=v3(cosf(yaw),0,-sinf(yaw)),Z=v3(sinf(yaw)*cosf(pitch),sinf(pitch),cosf(yaw)*cosf(pitch)),Y=cross(Z,X);X=X*h.x;Y=Y*h.y;Z=Z*h.z;
  V3 ax[3]={X,Y,Z};for(int a=0;a<3;a++)for(int s=-1;s<=1;s+=2){V3 n=ax[a]*(float)s,u=ax[(a+1)%3],v=ax[(a+2)%3];quadO(c+n-u-v,c+n+u-v,c+n+u+v,c+n-u+v,m,n);}}
static void prism(V3 c,V3 dir,float r0,float r1,float l,int n,float mSide,float mEnd0,float mEnd1,float rot=0,V2 sq={1,1}){dir=norm(dir);V3 u=fabsf(dir.y)>.9f?v3(1,0,0):v3(0,1,0);V3 x=norm(cross(u,dir)),y=cross(dir,x);
  for(int i=0;i<n;i++){float a=(i+rot)*2*PI/n,b=(i+1+rot)*2*PI/n;V3 A=x*(cosf(a)*sq.x)+y*(sinf(a)*sq.y),B=x*(cosf(b)*sq.x)+y*(sinf(b)*sq.y);V3 p0=c-dir*l,p1=c+dir*l;quadO(p0+A*r0,p0+B*r0,p1+B*r1,p1+A*r1,mSide,A+B);if(mEnd0>=0)quadO(p0,p0+A*r0,p0+(A+B)*(.5f*r0),p0+B*r0,mEnd0,dir*-1.f),tri(p0+A*r0,p0+B*r0,p0+(A+B)*(.5f*r0),mEnd0);if(mEnd1>=0)quadO(p1,p1+A*r1,p1+(A+B)*(.5f*r1),p1+B*r1,mEnd1,dir);}}
struct St{float z;V2 p[7];};
static void loft(const St*s,int n,std::function<float(int,int)> mat,V3 sc=v3(1,1,1),V3 of=v3(0,0,0),float cap0=1,float cap1=1){
  auto P=[&](int i,int k,int side){return v3(s[i].p[k].x*side*sc.x,s[i].p[k].y*sc.y,s[i].z*sc.z)+of;};
  for(int i=0;i+1<n;i++)for(int k=0;k<6;k++)for(int sd=-1;sd<=1;sd+=2){V3 a=P(i,k,sd),b=P(i,k+1,sd),c=P(i+1,k+1,sd),d=P(i+1,k,sd);V3 mid=(a+b+c+d)*.25f;V3 axis=v3(of.x,(s[i].p[0].y+s[i].p[6].y)*.5f*sc.y+of.y,mid.z);quadO(a,b,c,d,mat(i,k),mid-axis);}
  for(int e=0;e<2;e++){int i=e?n-1:0;for(int k=0;k<6;k++)for(int sd=-1;sd<=1;sd+=2){V3 c=v3(of.x,(s[i].p[0].y+s[i].p[6].y)*.5f*sc.y+of.y,s[i].z*sc.z+of.z);V3 a=P(i,k,sd),b=P(i,k+1,sd);V3 n=v3(0,0,e?1:-1);if(dot(cross(a-c,b-c),n)<0)std::swap(a,b);tri(c,a,b,e?cap1:cap0);}}
}
static void stripOn(V3 a,V3 b,V3 side,float w,float m,V3 up){for(int s=-1;s<=1;s+=2){V3 m2=v3((float)s,1,1);quadO((a-side*w)*m2,(a+side*w)*m2,(b+side*w)*m2,(b-side*w)*m2,m,up);}}
static void hero(int v){
  float L=v==1?1.08f:v==2?1.12f:1,WD=v==1?.94f:v==2?1.14f:1,HT=v==1?.86f:v==2?1.16f:1;
  St s[]={
  {-2.50f,{{0,-.26f},{.74f,-.26f},{1.10f,-.04f},{1.24f,.16f},{1.02f,.34f},{.56f,.42f},{0,.44f}}},
  {-2.32f,{{0,-.34f},{.84f,-.34f},{1.20f,-.08f},{1.32f,.19f},{1.06f,.42f},{.62f,.53f},{0,.55f}}},
  {-1.35f,{{0,-.40f},{.90f,-.40f},{1.24f,-.12f},{1.33f,.20f},{1.02f,.48f},{.64f,.70f},{0,.75f}}},
  {-.45f,{{0,-.41f},{.90f,-.41f},{1.17f,-.12f},{1.24f,.17f},{.98f,.46f},{.60f,.86f},{0,.92f}}},
  {.30f,{{0,-.41f},{.88f,-.41f},{1.13f,-.13f},{1.20f,.13f},{.95f,.42f},{.55f,.82f},{0,.88f}}},
  {1.30f,{{0,-.38f},{.84f,-.38f},{1.12f,-.13f},{1.18f,.07f},{.88f,.27f},{.50f,.37f},{0,.40f}}},
  {2.15f,{{0,-.33f},{.72f,-.33f},{1.00f,-.16f},{1.04f,-.03f},{.74f,.09f},{.40f,.14f},{0,.16f}}},
  {2.78f,{{0,-.28f},{.44f,-.28f},{.66f,-.20f},{.70f,-.14f},{.50f,-.08f},{.28f,-.06f},{0,-.055f}}}};
  V3 sc=v3(WD,HT,L);
  loft(s,8,[&](int i,int k)->float{if(k<=1)return 1;if(k==4&&(i==2||i==3||i==4))return 2;if(k==5&&(i==4||i==3))return i==4?2:0;return 0;},sc);
  // panel relief on the rear deck: two recessed vents + centre spine
  for(int sd=-1;sd<=1;sd+=2){for(int i=0;i<5;i++)box(v3(sd*.40f*WD,(.60f+.035f*i)*HT,(-2.02f+i*.17f)*L),v3(.20f*WD,.018f,.055f),1,0,.35f);box(v3(sd*.70f*WD,.555f*HT,-1.72f*L),v3(.03f,.05f,.5f*L),1,0,.17f);}
  box(v3(0,.70f*HT,-1.55f*L),v3(.10f,.035f,.62f*L),1,0,.2f);
  // orange accents
  auto pt=[&](int i,int k){return v3(s[i].p[k].x*WD,s[i].p[k].y*HT,s[i].z*L);};
  auto on=[&](int i,int k,float t){return mix(pt(i,k),pt(i,k+1),t);};
  for(int i=1;i<3;i++){V3 a=on(i,3,.72f),b=on(i+1,3,.72f);V3 nn=norm(cross(b-a,pt(i,4)-pt(i,3)));if(nn.y<0)nn=nn*-1.f;stripOn(a+nn*.012f,b+nn*.012f,norm(pt(i,4)-pt(i,3)),.055f,6,v3(.2f,1,0));}
  {V3 a=on(5,4,.45f),b=on(6,4,.45f);stripOn(a+v3(0,.012f,0),b+v3(0,.012f,0),norm(pt(5,5)-pt(5,4)),.06f,6,v3(0,1,0));}
  // light bar + corner lamps
  box(v3(0,.17f*HT,-2.515f*L),v3(1.02f*WD,.022f,.02f),3);for(int sd=-1;sd<=1;sd+=2){box(v3(sd*.90f*WD,.115f*HT,-2.50f*L),v3(.22f*WD,.040f,.03f),3,sd*.10f);box(v3(sd*.90f*WD,.20f*HT,-2.49f*L),v3(.30f*WD,.012f,.04f),1);
    box(v3(sd*.62f*WD,-.09f*HT,2.60f*L),v3(.18f,.022f,.05f),5,sd*.35f);box(v3(sd*.86f*WD,.0f,2.25f*L),v3(.12f,.016f,.05f),5,sd*.6f);
    // thruster pods
    V3 c=v3(sd*.74f*WD,-.42f,-2.12f*L);float r=v==2?.40f:.33f;prism(c,v3(0,0,1),r,r*.82f,.72f,8,0,-1,1,.5f,{1.25f,.8f});prism(c-v3(0,0,.70f),v3(0,0,1),r*1.02f,r*1.1f,.07f,8,1,-1,-1,.5f,{1.25f,.8f});prism(c-v3(0,0,.62f),v3(0,0,1),r*.80f,r*.80f,.06f,8,1,4,-1,.5f,{1.25f,.8f});
    box(c+v3(0,.31f,.1f),v3(.16f,.10f,.5f),1);box(c+v3(sd*.44f,0,.1f),v3(.012f,.03f,.35f),4);
    // hover pads, mirrors, side intake, fins
    box(v3(sd*.72f*WD,-.44f,1.25f*L),v3(.24f,.05f,.42f),1);box(v3(sd*.72f*WD,-.495f,1.25f*L),v3(.17f,.01f,.34f),4);
    box(v3(sd*1.12f*WD,.50f*HT,.62f*L),v3(.13f,.05f,.09f),0,sd*-.2f);box(v3(sd*1.22f*WD,.02f,-.9f*L),v3(.05f,.09f,.42f),1);
    if(v!=1)box(v3(sd*1.10f*WD,.56f*HT,-2.25f*L),v3(.025f,.17f,.26f),0,0,-.25f);}
  if(v==1){box(v3(0,.74f,-2.45f*L),v3(1.15f,.025f,.17f),0);for(int sd=-1;sd<=1;sd+=2)box(v3(sd*.7f,.58f,-2.42f*L),v3(.025f,.16f,.12f),1);}
  if(v==2){for(int sd=-1;sd<=1;sd+=2)prism(v3(sd*1.45f,.0f,.2f),v3(0,0,1),.13f,.10f,.8f,6,1,3,5);}
  box(v3(0,-.36f*HT,-2.35f*L),v3(.42f,.05f,.10f),1);box(v3(0,-.30f*HT,-2.47f*L),v3(.10f,.02f,.02f),3);
}
static void civ(int type){ // 0 sedan 1 sport 2 van 3 taxi 4 police 5 truck
  float h=type==1?.72f:type==2?1.35f:type==5?1.75f:1.f,l=type==1?1.02f:type==2?1.12f:type==5?1.9f:1.f,w=type==5?1.15f:.92f;
  St s[]={{-2.35f,{{0,-.28f},{.8f,-.28f},{1.0f,-.1f},{1.05f,.15f},{.95f,.42f},{.7f,.5f},{0,.52f}}},{-1.5f,{{0,-.38f},{.9f,-.38f},{1.12f,-.12f},{1.15f,.18f},{1.0f,.5f},{.74f,type>=2&&type!=3&&type!=4?1.02f:.62f},{0,type==2||type==5?1.06f:.66f}}},{-.7f,{{0,-.4f},{.9f,-.4f},{1.14f,-.12f},{1.16f,.18f},{1.0f,.5f},{.70f,1.0f},{0,1.05f}}},{.4f,{{0,-.4f},{.9f,-.4f},{1.12f,-.12f},{1.14f,.16f},{.98f,.48f},{.66f,.98f},{0,1.02f}}},{1.2f,{{0,-.38f},{.85f,-.38f},{1.08f,-.12f},{1.1f,.12f},{.92f,.38f},{.6f,.47f},{0,.5f}}},{2.3f,{{0,-.28f},{.7f,-.28f},{.92f,-.12f},{.95f,.02f},{.8f,.18f},{.5f,.24f},{0,.26f}}}};
  V3 sc=v3(w,h,l);loft(s,6,[&](int i,int k)->float{if(k<=1)return 1;if(type==5&&i<3)return 0;if(k==4&&i>=1&&i<=3)return 2;if(k==5&&(i==3||(i==1&&type!=2)))return 2;return 0;},sc);
  for(int sd=-1;sd<=1;sd+=2){box(v3(sd*.72f*w,.2f*h,-2.37f*l),v3(.24f,.055f,.03f),3);box(v3(sd*.62f*w,.05f*h,2.3f*l),v3(.2f,.05f,.04f),5);box(v3(sd*.75f,-.42f,1.3f*l),v3(.24f,.06f,.4f),1);box(v3(sd*.75f,-.42f,-1.4f*l),v3(.26f,.08f,.5f),1);box(v3(sd*.75f,-.5f,-1.4f*l),v3(.18f,.01f,.4f),4);box(v3(sd*.75f,-.49f,1.3f*l),v3(.16f,.01f,.3f),4);}
  if(type==3){box(v3(0,1.16f,-.1f),v3(.34f,.09f,.12f),9);box(v3(0,.3f,-2.36f),v3(.5f,.02f,.02f),3);}
  if(type==4){for(int sd=-1;sd<=1;sd+=2){box(v3(sd*.33f,1.11f,-.15f),v3(.29f,.06f,.12f),sd>0?7:8);box(v3(sd*.75f,.44f,1.6f),v3(.08f,.03f,.1f),sd>0?7:8);prism(v3(sd*1.05f,-.25f,-1.9f),v3(0,0,1),.24f,.2f,.6f,8,1,4,1);prism(v3(sd*.95f,-.15f,2.0f),v3(0,0,1),.05f,.05f,.5f,6,1,1,1);}box(v3(0,.2f,-2.38f),v3(.7f,.02f,.02f),3);}
  if(type==5){box(v3(0,1.0f,-1.6f*l),v3(1.35f,1.05f,2.2f),6);for(int i=0;i<4;i++)box(v3(0,1.0f,(-1.6f+(i-1.5f)*.52f)*l),v3(1.4f,1.1f,.05f),1);for(int sd=-1;sd<=1;sd+=2){box(v3(sd*1.38f,1.9f,-1.6f*l),v3(.03f,.04f,2.1f),9);prism(v3(sd*1.3f,-.3f,-3.9f),v3(0,0,1),.4f,.34f,.8f,8,1,4,1);}}
}
void Renderer::buildMeshes(){
  verts.clear();O=&verts;auto B=[&](int id,std::function<void()> f){mFirst[id]=(int)verts.size();f();mCount[id]=(int)verts.size()-mFirst[id];};
  B(M_PLAYER,[]{hero(0);});B(M_PLAYER2,[]{hero(1);});B(M_PLAYER3,[]{hero(2);});B(M_SEDAN,[]{civ(0);});B(M_SPORT,[]{civ(1);});B(M_VAN,[]{civ(2);});B(M_TAXI,[]{civ(3);});B(M_POLICE,[]{civ(4);});B(M_TRUCK,[]{civ(5);});
  B(M_DRONE,[]{prism(v3(0,0,0),v3(0,1,0),.75f,.5f,.28f,8,0,1,1);prism(v3(0,-.35f,.1f),v3(0,0,1),.22f,.22f,.35f,8,1,1,3);for(int i=0;i<4;i++){float a=i*PI/2+PI/4;V3 d=v3(cosf(a),0,sinf(a));box(d*1.0f,v3(.09f,.06f,.5f),1,PI/2-a);prism(d*1.6f,v3(0,1,0),.5f,.5f,.07f,10,1,4,1);}box(v3(0,.1f,.7f),v3(.3f,.05f,.05f),3);prism(v3(.35f,-.35f,.5f),v3(0,0,1),.05f,.05f,.5f,6,1,1,1);prism(v3(-.35f,-.35f,.5f),v3(0,0,1),.05f,.05f,.5f,6,1,1,1);});
  B(M_GUNSHIP,[]{St s[]={{-3.f,{{0,-.3f},{.3f,-.3f},{.5f,-.1f},{.55f,.1f},{.45f,.35f},{.2f,.5f},{0,.5f}}},{-1.8f,{{0,-.6f},{.6f,-.6f},{.95f,-.2f},{1.f,.15f},{.8f,.5f},{.4f,.75f},{0,.8f}}},{.2f,{{0,-.7f},{.7f,-.7f},{1.05f,-.25f},{1.1f,.15f},{.85f,.55f},{.45f,.85f},{0,.9f}}},{1.6f,{{0,-.6f},{.6f,-.6f},{.9f,-.25f},{.95f,.05f},{.7f,.35f},{.35f,.5f},{0,.55f}}},{3.f,{{0,-.35f},{.25f,-.35f},{.4f,-.25f},{.42f,-.15f},{.3f,-.05f},{.15f,0},{0,0}}}};
    loft(s,5,[](int i,int k)->float{return k<=1?1:(k>=4&&i==2)?2:0;});for(int sd=-1;sd<=1;sd+=2){box(v3(sd*1.7f,.1f,-.3f),v3(.9f,.09f,.7f),0,0,0);for(int q=0;q<2;q++){V3 c=v3(sd*2.6f,.1f,-1.3f+q*2.2f);prism(c,v3(0,1,0),.75f,.62f,.26f,12,0,4,1);prism(c+v3(0,.28f,0),v3(0,1,0),.5f,.5f,.03f,12,1,-1,3);}
      prism(v3(sd*.85f,-.5f,1.7f),v3(0,0,1),.12f,.09f,.9f,8,1,1,3);prism(v3(sd*.55f,.1f,-3.1f),v3(0,0,1),.36f,.3f,.35f,8,1,4,1);box(v3(sd*.98f,.13f,0),v3(.03f,.03f,1.6f),3);box(v3(sd*1.7f,.2f,.4f),v3(.85f,.02f,.03f),sd>0?7:8);box(v3(sd*.35f,1.0f,-2.4f),v3(.04f,.4f,.4f),0,0,-.4f);}
    prism(v3(0,-.8f,.6f),v3(0,1,0),.4f,.5f,.15f,10,1,3,1);box(v3(0,-.05f,3.0f),v3(.22f,.03f,.05f),3);});
  B(M_MISSILE,[]{prism(v3(0,0,0),v3(0,0,1),.13f,.13f,.6f,8,0,4,3);prism(v3(0,0,.75f),v3(0,0,1),.13f,.02f,.16f,8,3,-1,3);for(int i=0;i<4;i++){float a=i*PI/2;box(v3(cosf(a)*.2f,sinf(a)*.2f,-.45f),v3(fabsf(cosf(a))*.14f+.012f,fabsf(sinf(a))*.14f+.012f,.14f),1);}});
  B(M_CRATE,[]{box(v3(0,0,0),v3(.9f,.7f,.9f),0);for(int i=-1;i<=1;i+=2){box(v3(i*.6f,0,0),v3(.08f,.74f,.94f),6);box(v3(0,i*.45f,0),v3(.94f,.04f,.94f),9);}});
  B(M_TURRET,[]{prism(v3(0,-1,0),v3(0,1,0),2.2f,1.7f,1,10,0,1,1);box(v3(0,.7f,0),v3(1.2f,.7f,1.3f),0);for(int s=-1;s<=1;s+=2)prism(v3(s*.6f,.75f,2.2f),v3(0,0,1),.18f,.13f,1.4f,8,1,1,3);box(v3(0,1.1f,1.32f),v3(.5f,.1f,.04f),3);prism(v3(0,-.1f,0),v3(0,1,0),1.8f,1.8f,.07f,10,3,-1,-1);});
  B(M_DEBRIS,[]{prism(v3(0,0,0),v3(.3f,1,.2f),.6f,.25f,.3f,5,1,0,1);});
  B(M_KOI,[]{const int N=26,M=16;auto rad=[](float z,float&a,float&b,float&cy){float t=(z+1)/2;float k=powf(sinf(PI*powf(t*.93f+.035f,1.45f)),.75f);a=.155f*k+.008f;b=.205f*k+.012f;cy=-.01f*k;};
    std::vector<V3> g((N+1)*(M+1));for(int i=0;i<=N;i++){float z=-1+2.f*i/N,a,b,cy;rad(z,a,b,cy);for(int j=0;j<=M;j++){float t=j*2*PI/M;g[i*(M+1)+j]=v3(sinf(t)*a,cosf(t)*b+cy,z);}}
    auto nn=[&](int i,int j){V3 p=g[i*(M+1)+j];V3 dz=g[std::min(i+1,N)*(M+1)+j]-g[std::max(i-1,0)*(M+1)+j],dt=g[i*(M+1)+(j+1)%M]-g[i*(M+1)+(j+M-1)%M];V3 n=norm(cross(dz,dt));if(n.x*p.x+n.y*p.y<0)n=n*-1.f;return n;};
    for(int i=0;i<N;i++)for(int j=0;j<M;j++){int q[6][2]={{i,j},{i+1,j},{i+1,j+1},{i,j},{i+1,j+1},{i,j+1}};for(auto&k:q)O->push_back({g[k[0]*(M+1)+k[1]],nn(k[0],k[1]%M),0});}
    auto fan=[](V3 root,V3 along,float rl,V3 d0,V3 d1,float len,int n){for(int i=0;i<n;i++){float a=(float)i/n,b=(float)(i+1)/n;V3 r0=root+along*(rl*a),r1=root+along*(rl*b);auto pr=[&](float q){return len*(.72f+.28f*cosf((q-.12f)*5.2f))*(1.f-.25f*q);};float la=pr(a),lb=pr(b);V3 m0=norm(mix(d0,d1,a)),m1=norm(mix(d0,d1,b));V3 e0=r0+m0*la,e1=r1+m1*lb;float w0=sinf(a*22)*.018f,w1=sinf(b*22)*.018f;V3 c0=mix(r0,e0,.5f)+v3(w0,0,0),c1=mix(r1,e1,.5f)+v3(w1,0,0);e0.x+=w0*2.5f;e1.x+=w1*2.5f;quad(r0,r1,c1,c0,9);quad(c0,c1,e1,e0,9);}};
    fan(v3(0,.02f,-.93f),v3(0,0,-1),.05f,v3(0,1.f,-.75f),v3(0,.05f,-1),.62f,30);fan(v3(0,.02f,-.93f),v3(0,0,-1),.05f,v3(0,-1.f,-.75f),v3(0,-.05f,-1),.56f,30);
    fan(v3(0,.185f,.28f),v3(0,-.10f,-1),.72f,v3(0,1,-.35f),v3(0,.7f,-1),.20f,30);fan(v3(0,-.13f,-.42f),v3(0,.05f,-1),.2f,v3(0,-1,-.5f),v3(0,-.5f,-1),.22f,8);
    for(int s=-1;s<=1;s+=2){fan(v3(s*.125f,-.09f,.52f),v3(0,-.02f,-1),.10f,v3(s*1.f,-.35f,-.1f),v3(s*.35f,-.45f,-1),.38f,24);fan(v3(s*.09f,-.15f,-.02f),v3(0,0,-1),.08f,v3(s*.9f,-.6f,-.2f),v3(s*.3f,-.5f,-1),.22f,8);box(v3(s*.088f,.055f,.82f),v3(.008f,.018f,.018f),5);prism(v3(s*.05f,-.07f,1.0f),v3(s*.7f,-.6f,.5f),.008f,.003f,.07f,5,9,9,9);}});
  B(M_RING,[]{const int N=48;for(int i=0;i<N;i++){float a=i*2*PI/N,b=(i+1)*2*PI/N;for(int k=0;k<6;k++){float t=k*2*PI/6,u=(k+1)*2*PI/6;auto p=[](float a,float t){float r=1+.035f*cosf(t);return v3(cosf(a)*r,sinf(a)*r,.035f*sinf(t));};quad(p(a,t),p(b,t),p(b,u),p(a,u),0);}}});
  B(M_CHEVRON,[]{for(int s=-1;s<=1;s+=2){V3 a=v3(0,0,1),b=v3(0,0,.35f),c=v3(s*1.f,0,-.65f),d=v3(s*1.f,0,0);quad(a,b,c,d,0);}});
  B(M_BEAM,[]{const int N=24;for(int i=0;i<N;i++){float a=i*2*PI/N,b=(i+1)*2*PI/N;V3 A=v3(cosf(a),0,sinf(a)),C=v3(cosf(b),0,sinf(b)),U=v3(0,1,0);for(auto&q:{std::pair<V3,V3>{A,A},{C,C},{C+U,C},{A,A},{C+U,C},{A+U,A}})O->push_back({q.first,q.second,0});}});
  B(M_SHARD,[]{V3 t=v3(0,1.5f,0),b=v3(0,-1.5f,0);for(int i=0;i<4;i++){float a=i*PI/2,c=(i+1)*PI/2;V3 p=v3(cosf(a)*.7f,0,sinf(a)*.7f),q=v3(cosf(c)*.7f,0,sinf(c)*.7f);tri(t,q,p,0);tri(b,p,q,0);}});
  B(M_QUAD,[]{V3 a[6]={v3(-1,-1,0),v3(1,-1,0),v3(1,1,0),v3(-1,-1,0),v3(1,1,0),v3(-1,1,0)};for(V3 p:a)O->push_back({p,v3(0,0,1),0});});
  B(M_SPHERE,[]{const int N=16,M=24;for(int i=0;i<N;i++)for(int j=0;j<M;j++){auto p=[&](int i,int j){float t=i*PI/N,f=j*2*PI/M;return v3(sinf(t)*cosf(f),cosf(t),sinf(t)*sinf(f));};int q[6][2]={{i,j},{i+1,j},{i+1,j+1},{i,j},{i+1,j+1},{i,j+1}};for(auto&k:q){V3 v=p(k[0],k[1]);O->push_back({v,v,0});}}});
}
