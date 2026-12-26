#pragma once
#include "common.h"
#include "render.h"
#include "audio.h"
struct Input{float yaw=0,pitch=0,thr=0,strafe=0,lift=0;bool boost=false,drift=false,fire=false,missile=false,od=false,use=false,back=false;};
enum Up{U_ENGINE,U_BOOST,U_GRIP,U_ARMOR,U_WEAPON,U_MISSILE,U_COUNT};
extern const char*kUpName[U_COUNT];extern const char*kUpDesc[U_COUNT];
struct Save{int money=0,story=0,jobs=0,car=0,color=0;int up[U_COUNT]={0};bool owned[3]={true,false,false};uint64_t shards=0;int bestFlow=0,kills=0;float playTime=0;bool cleared=false;char rank[10]={0};
  float volM=.7f,volS=.9f,sens=1;bool invY=false,shake=true;int winMode=0,quality=2,resScale=0,winW=1600,winH=900;bool sunny=false;void load();void save();};
extern Save sv;
struct Player{V3 pos,vel;float yaw=0,pitch=0,roll=0,aimY=0,aimP=0;float boost=1,hull=1,shield=1,shieldT=0;bool boosting=false,drifting=false;float driftC=0,driftAng=0,burst=0;
  float flow=0,flowT=0;int flowMax=1;float od=0,odT=0;float gunT=0,gunSide=1,mslT=0;int msl=4;std::vector<int> locks;float lockT=0;float hitT=0,crashT=0,dead=0;float inv=0;float thrust=0;float spd()const{return len(vel);}V3 fwd()const{return dirYP(yaw,pitch);}V3 aim()const{return dirYP(aimY,aimP);}int lvl()const{return 1+(int)clampf(flow,0,9.99f);}};
enum EType{E_DRONE,E_COP,E_GANG,E_GUNSHIP,E_TRUCK,E_TURRET,E_FURNACE,E_BOSS,E_RACER,E_ALLY};
struct Enemy{int id,type;V3 pos,vel;float yaw=0,pitch=0,roll=0,hp,maxhp;float t=0,fireT=2,burst=0,mslT=6,hit=0;bool alive=true,mission=false;V3 off{};int crumb=-1;float s=0,lane=0;std::vector<V3> trail;int gate=0;float seen=0;std::string name;bool los=false;float losT=0;V3 col{.2f,.2f,.25f};};
struct Shot{V3 pos,vel;float life,dmg;bool mine;int target=-1;bool missile=false;V3 col;std::vector<V3> trail;bool alive=true;float turn=0;};
struct Debris{V3 pos,vel,ax;float ang,spin,life;int mesh;V3 col,sc;};
struct Popup{std::string s;float t;V3 col;int tier;};
struct Line{int who;std::string s;}; // 0 mei 1 kagura 2 kuro 3 doc 4 system
enum StepT{ST_GO,ST_KILL,ST_ESCAPE,ST_RACE,ST_SURVIVE,ST_ALT_,ST_COLLECT,ST_TALK,ST_CONVOY,ST_DAWN};
struct Step{int type;std::string goal;V3 pos{};float time=0,rad=26;int n=0,kind=0;std::vector<Line> dlg;std::vector<V3> pts;float heat=-1;bool fragile=false,low=false;std::string music;bool cargo=false;};
struct Mission{std::string title,sub;int story=-1,kind=0;int pay=0;V3 start{};std::vector<Step> st;std::string client;};
struct Marker{V3 pos;int kind;Mission m;}; // kind 0 story 1 job 2 garage
enum Mode{MD_TITLE,MD_INTRO,MD_FLY,MD_PAUSE,MD_GARAGE,MD_MAP,MD_RESULT,MD_FAIL,MD_SETTINGS,MD_ENDING,MD_TRAILER};
struct NearCar{V3 pos,dir;int id,mesh;V3 col;float spd;};
struct Game{
  Mode mode=MD_TITLE,prev=MD_TITLE;Player p;CamState cam{};FrameParams fp;float time=0,real=0,dt=0,slow=1,traffic=0;Rng rng{1234};
  std::vector<Enemy> en;std::vector<Shot> shots;std::vector<Debris> debris;std::vector<Popup> pops;std::vector<NearCar> cars;std::unordered_map<int,float> gone,nearCd;std::vector<V3> crumbs;int crumbBase=0;
  float heat=0,heatT=0,copT=0;std::vector<Marker> marks;int sel=0;std::vector<V3> nav;float navT=0;std::vector<Line> dlg;float dlgT=0;int dlgChars=0;
  bool act=false;Mission cur;int step=0;float stepT=0,limit=0,misT=0;int collected=0;float cargo=1;int maxFlow=0,crashes=0;float dmgTaken=0;int racePos=1,raceN=1;float countdown=0;std::vector<V3> route;std::vector<float> routeS;int wave=0;
  struct Res{std::string title;int pay,bonus;char rank;float t;int flow;bool story;}res;float resT=0;std::string failMsg;
  std::string toast,toastSub;float toastT=0;std::string hint;float hintT=0;std::string area;float areaT=0;int areaId=-1;int tut=0;
  float shake=0,fovK=0,flash=0,boltT=8;std::vector<V3> bolt;float boltL=0;float dawnTarget=0;std::vector<V3> tl,tr;float camBack=0;bool bot=false;float botStuck=0;int nextId=1;float odReady=0;float introT=0,endT=0;float letter=0;bool hudOff=false;int combo=0;float bossHp=1;
  V3 camPosS{},camFwdS{0,0,1};bool camSnap=true;float hitMark=0;int target=-1;
  void init();void newGame();void update(const Input&in,float dt);void draw();Input botInput();
  void startMission(const Mission&m);void beginStep(int i,bool retry=false);void complete();void fail(const std::string&why);void retry();void abandon();void refreshMarks();void nextSel();
  V3 objective(bool&has)const;void say(int who,const std::string&s);void addFlow(float a,const char*name,int tier=0);void breakFlow();void addHeat(float h);
  Enemy&spawn(int type,V3 pos,bool mission);void explode(V3 p,float size,bool snd=true);void hurt(float d,V3 from);void hurtEnemy(Enemy&e,float d);void sparks(V3 p,V3 n,int c,V3 col,float sp);
  void respawn();V3 safeSpot(V3 around,float r);bool clear(V3 a,V3 b,float r=2.5f)const;std::vector<V3> safeRoute(std::vector<V3> pts);void pop(const std::string&s,V3 col,int tier=0);void setMusic();
  float topSpeed()const{return (92+sv.up[U_ENGINE]*7+(sv.car==1?10:sv.car==2?-6:0))*(1+.018f*(p.lvl()-1));}
  void physics(const Input&in,float dt);void combat(const Input&in,float dt);void traffic_(float dt);void enemies(float dt);void shots_(float dt);void missionTick(const Input&in,float dt);void camera(float dt);void ambience(float dt);
};
extern Game G;
Mission storyMission(int i);Mission sideJob(int kind,uint32_t seed);
extern const int kStoryNeed[10];
inline int upCost(int u,int lv){static const int b[5]={600,1400,2800,5200,9000};return b[lv<5?lv:4];}
extern const V3 kPaint[8];extern const char*kPaintName[8];extern const char*kCarName[3];extern const char*kCarDesc[3];extern const int kCarCost[3];
// ui
void uiCaption(int W,int H,const char*s,float t,float len);void uiInit();void uiDraw(int W,int H);bool uiInput(bool&quit);void applyWindow();
