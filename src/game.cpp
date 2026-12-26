#include "game.h"
Game G;Save sv;
const char*kUpName[U_COUNT]={"エンジン","ブースター","グリップ","装甲","機関砲","ミサイル"};
const char*kUpDesc[U_COUNT]={"最高速度と加速が上がる","ブーストの出力と持続時間が伸びる","旋回が鋭くなり、ドリフトの伸びが増す","シールドと車体の耐久力が上がる","機関砲の威力と連射速度が上がる","同時ロック数と再装填速度が上がる"};
const V3 kPaint[8]={{.085f,.09f,.105f},{.55f,.05f,.04f},{.75f,.76f,.78f},{.03f,.12f,.35f},{.65f,.42f,.05f},{.20f,.04f,.34f},{.03f,.30f,.27f},{.75f,.18f,.38f}};
const char*kPaintName[8]={"墨鉄","紅椿","白磁","群青","山吹","葡萄","青磁","桜"};
const char*kCarName[3]={"TSUBAME-01","HAYATE GT","IWAO MK-II"};const char*kCarDesc[3]={"素直で扱いやすい万能機。最初の相棒。","最速の軽量機。装甲は薄い。","重装甲の突撃機。ぶつかり合いに強い。"};const int kCarCost[3]={0,9000,12000};
static float carArmor(){return (sv.car==1?.75f:sv.car==2?1.5f:1.f)*(1+.22f*sv.up[U_ARMOR]);}
static const char*savePath(){static std::string s;s=P("save.txt");return s.c_str();}
void Save::load(){FILE*f=fopen(savePath(),"r");if(!f)return;char k[64];while(fscanf(f,"%63s",k)==1){std::string s=k;auto I=[&](int&v){fscanf(f,"%d",&v);};auto F=[&](float&v){fscanf(f,"%f",&v);};auto B=[&](bool&v){int i=0;fscanf(f,"%d",&i);v=i;};
  if(s=="money")I(money);else if(s=="story")I(story);else if(s=="jobs")I(jobs);else if(s=="car")I(car);else if(s=="color")I(color);else if(s=="up")for(int&u:up)I(u);else if(s=="owned")for(bool&o:owned)B(o);else if(s=="shards"){unsigned long long v=0;fscanf(f,"%llu",&v);shards=v;}else if(s=="best")I(bestFlow);else if(s=="kills")I(kills);else if(s=="time")F(playTime);else if(s=="cleared")B(cleared);else if(s=="rank")for(char&c:rank){int i=0;fscanf(f,"%d",&i);c=(char)i;}
  else if(s=="volM")F(volM);else if(s=="volS")F(volS);else if(s=="sens")F(sens);else if(s=="invY")B(invY);else if(s=="shake")B(shake);else if(s=="winMode")I(winMode);else if(s=="quality")I(quality);else if(s=="resScale")I(resScale);else if(s=="winW")I(winW);else if(s=="winH")I(winH);else if(s=="sunny")B(sunny);}fclose(f);
  story=std::clamp(story,0,10);car=std::clamp(car,0,2);color=std::clamp(color,0,7);quality=std::clamp(quality,0,2);winMode=std::clamp(winMode,0,1);resScale=std::clamp(resScale,0,4);for(int&u:up)u=std::clamp(u,0,5);winW=std::clamp(winW,640,7680);winH=std::clamp(winH,360,4320);sens=clampf(sens,.2f,3);volM=sat(volM);volS=sat(volS);owned[0]=true;if(!owned[car])car=0;}
void Save::save(){if(G.bot)return;std::string t=std::string(savePath())+".tmp";FILE*f=fopen(t.c_str(),"w");if(!f)return;fprintf(f,"money %d\nstory %d\njobs %d\ncar %d\ncolor %d\nup",money,story,jobs,car,color);for(int u:up)fprintf(f," %d",u);fprintf(f,"\nowned %d %d %d\nshards %llu\nbest %d\nkills %d\ntime %.1f\ncleared %d\nrank",owned[0],owned[1],owned[2],(unsigned long long)shards,bestFlow,kills,playTime,cleared);for(char c:rank)fprintf(f," %d",c);
  fprintf(f,"\nvolM %.2f\nvolS %.2f\nsens %.2f\ninvY %d\nshake %d\nwinMode %d\nquality %d\nresScale %d\nwinW %d\nwinH %d\nsunny %d\n",volM,volS,sens,invY,shake,winMode,quality,resScale,winW,winH,sunny);fclose(f);remove(savePath());rename(t.c_str(),savePath());}
// ---------------------------------------------------------------- helpers
void Game::pop(const std::string&s,V3 c,int tier){pops.push_back({s,1.6f+tier*.3f,c,tier});if(pops.size()>4)pops.erase(pops.begin());}
void Game::say(int w,const std::string&s){dlg.push_back({w,s});if(dlg.size()==1){dlgT=0;dlgChars=0;A.play(S_RADIO,.5f);}}
bool Game::clear(V3 a,V3 b,float r)const{V3 d=b-a;float L=len(d);if(L<1)return true;d=d*(1/L);if(city.ray(a,d,L).hit)return false;if(r<=0)return true;V3 s=norm(cross(d,v3(0,1,0)))*r,u=v3(0,r,0);return !city.ray(a+s,d,L).hit&&!city.ray(a-s,d,L).hit&&!city.ray(a+u,d,L).hit&&!city.ray(a-u,d,L).hit;}
V3 Game::safeSpot(V3 a,float r){for(int t=0;t<60;t++){float an=rng.r(0,2*PI);V3 q=a+v3(cosf(an)*r,rng.r(-20,50),sinf(an)*r);q.y=clampf(q.y,25,760);if(!city.sphere(q,7).hit)return q;}return a+v3(0,60,0);}
std::vector<V3> Game::safeRoute(std::vector<V3> p){static const float da[]={0,14,-14,24,-24,36,-34,50,70};for(size_t i=0;i+1<p.size();i++){if(clear(p[i],p[i+1],5))continue;bool ok=false;for(float d:da){V3 q=p[i+1];q.y=std::max(18.f,q.y+d);if(clear(p[i],q,5)&&!city.sphere(q,6).hit){p[i+1]=q;ok=true;break;}}
    if(!ok)for(float d:da){V3 a=p[i],b=p[i+1];a.y=std::max(18.f,a.y+d);b.y=a.y;if((i==0||clear(p[i-1],a,5))&&clear(a,b,5)){p[i]=a;p[i+1]=b;break;}}}return p;}
void Game::sparks(V3 q,V3 n,int c,V3 col,float sp){for(int i=0;i<c;i++){Particle a{};a.p=q;a.v=n*rng.r(.2f,1)*sp+v3(rng.r(-1,1),rng.r(-1,1),rng.r(-1,1))*sp*.6f;a.life=a.max=rng.r(.2f,.7f);a.size=.05f;a.col=col*rng.r(2,6);a.a=1;a.kind=2;a.drag=1.5f;a.grav=14;a.stretch=.02f;R.particle(a);}}
void Game::explode(V3 q,float s,bool snd){
  for(int i=0;i<10+s*3;i++){Particle a{};a.p=q+v3(rng.r(-1,1),rng.r(-1,1),rng.r(-1,1))*s*.4f;a.v=v3(rng.r(-1,1),rng.r(-.4f,1.2f),rng.r(-1,1))*s*3.2f;a.life=a.max=rng.r(.35f,.9f);a.size=s*rng.r(.35f,.8f);a.grow=s*1.1f;a.col=mix(v3(5,1.5f,.3f),v3(4,.5f,.1f),rng.f());a.a=.85f;a.kind=1;a.drag=3;R.particle(a);}
  for(int i=0;i<6+s*2;i++){Particle a{};a.p=q+v3(rng.r(-1,1),rng.r(-1,1),rng.r(-1,1))*s*.5f;a.v=v3(rng.r(-1,1),rng.r(0,1.5f),rng.r(-1,1))*s*1.4f;a.life=a.max=rng.r(1,2.6f);a.size=s*.7f;a.grow=s*.9f;a.col=v3(.035f,.035f,.04f)*rng.r(.6f,1.6f);a.a=.7f;a.kind=1;a.drag=1.2f;R.particle(a);}
  Particle w{};w.p=q;w.life=w.max=.45f;w.size=s*.6f;w.grow=s*11;w.col=v3(2.5f,1.2f,.5f);w.a=1;w.kind=3;R.particle(w);w.kind=0;w.life=w.max=.14f;w.size=s*1.7f;w.grow=0;w.col=v3(3.4f,1.9f,1);R.particle(w);
  sparks(q,v3(0,.4f,0),(int)(12+s*5),v3(1,.55f,.2f),s*7);float d=len(q-p.pos);shake=std::max(shake,sat(1-d/(s*22))*std::min(1.f,s*.16f));if(snd)A.at(s>7?S_EXPL_BIG:S_EXPL,q,1,rng.r(.85f,1.1f),s>7?220:110);}
void Game::addFlow(float a,const char*n,int tier){int l0=p.lvl();p.flow=std::min(9.99f,p.flow+a*.85f/(1+.17f*(l0-1)));p.flowT=4.5f+.2f*l0;p.boost=std::min(1.f,p.boost+a*.22f);if(p.odT<=0)p.od=std::min(1.f,p.od+a*.075f);int gain=(int)(4*(tier+1)*p.lvl());sv.money+=gain;if(n){static const V3 c[4]={{.45f,.95f,1},{1,.75f,.25f},{1,.35f,.75f},{1,.95f,.6f}};pop(std::string(n)+TextFormat("  +¥%d",gain),c[std::min(tier,3)],tier);}
  int l1=p.lvl();if(l1>l0){A.play(S_FLOWUP,.55f,1+.06f*l1);maxFlow=std::max(maxFlow,l1);if(l1>sv.bestFlow)sv.bestFlow=l1;}}
void Game::breakFlow(){if(p.lvl()>=3){A.play(S_FLOWBREAK,.6f);pop("フロー中断",v3(.8f,.3f,.3f),0);}p.flow=std::max(0.f,p.flow*.35f-.5f);}
void Game::addHeat(float h){float o=heat;heat=clampf(heat+h,0,5);if(o<=0&&heat>0){toast="手配";toastSub="警察に追われている。報酬は増えるが、捕まるな";toastT=3;A.play(S_WARN,.6f);}heatT=0;}
Enemy&Game::spawn(int ty,V3 q,bool mis){Enemy e{};e.id=nextId++;e.type=ty;e.pos=q;e.mission=mis;float lv=(float)sv.story;static const float H[]={34,120,120,4200,1250,170,2300,15500,1e9,1e9};e.hp=e.maxhp=H[ty]*(ty<=E_GANG?1+.07f*lv:1);e.fireT=rng.r(1.4f,3);e.mslT=rng.r(6,11);e.off=v3(rng.r(-1,1),rng.r(-.4f,.7f),rng.r(-1,1));V3 d=norm(p.pos-q);e.yaw=atan2f(d.x,d.z);e.vel=d*30;e.t=rng.r(0,10);en.push_back(e);return en.back();}
void Game::hurt(float d,V3 from){if(p.inv>0||p.dead>0||p.odT>0||mode!=MD_FLY)return;d/=carArmor();p.shieldT=0;p.hitT=1;dmgTaken+=d;shake=std::max(shake,.35f);if(p.shield>0){p.shield-=d*1.0f;A.play(S_SHIELD,.5f);if(p.shield<0){p.hull+=p.shield*.6f;p.shield=0;}}else{p.hull-=d*.62f;A.play(S_HIT,.7f);}
  if(p.hull<=0){p.hull=0;p.dead=.01f;explode(p.pos,6);A.play(S_FAIL,.8f);slow=.25f;for(int i=0;i<9;i++)debris.push_back({p.pos,p.vel*.6f+v3(rng.r(-20,20),rng.r(-5,25),rng.r(-20,20)),norm(v3(rng.r(-1,1),rng.r(-1,1),rng.r(-1,1))),0,rng.r(4,14),3,M_DEBRIS,kPaint[sv.color],v3(1,1,1)});}}
static float hitR(int t){static const float r[]={3.0f,3.8f,3.8f,13,8,5,36,40,3,3};return r[t];}
void Game::hurtEnemy(Enemy&e,float d){if(!e.alive||e.type>=E_RACER)return;if(e.type==E_BOSS){float o=e.hp/e.maxhp,n=(e.hp-d)/e.maxhp;for(float q:{.66f,.33f})if(o>q&&n<=q){bossHp=q;p.hull=p.shield=1;p.boost=1;p.od=1;explode(e.pos+v3(0,10,0),8);flash=.4f;hint="装甲を破った！　機体が修復された";hintT=3;if(q>.5f)say(2,"馬鹿な……ただの運び屋が、ここまで昇るか。");else say(0,"効いてる！ あと少し、ツバメ！");}}e.hp-=d;e.hit=1;hitMark=1;if(e.type==E_COP&&heat<1&&!act)addHeat(1.2f);if(e.hp<=0){e.alive=false;sv.kills++;hitMark=2;if(p.dead<=0)p.hull=std::min(1.f,p.hull+(e.type==E_DRONE?.07f:.15f));float s=e.type==E_BOSS?26:e.type==E_GUNSHIP?13:e.type==E_FURNACE?22:e.type==E_TRUCK?8:4.2f;explode(e.pos,s);
    if(e.type==E_BOSS||e.type==E_FURNACE||e.type==E_GUNSHIP){for(int i=0;i<7;i++)explode(e.pos+v3(rng.r(-1,1),rng.r(-1,1),rng.r(-1,1))*hitR(e.type)*.8f,7,false);flash=std::max(flash,.5f);slow=.3f;}
    for(int i=0;i<(e.type==E_DRONE?3:6);i++)debris.push_back({e.pos,e.vel*.7f+v3(rng.r(-18,18),rng.r(-5,18),rng.r(-18,18)),norm(v3(rng.r(-1,1),rng.r(-1,1),rng.r(-1,1))),0,rng.r(4,14),2.6f,M_DEBRIS,e.col,v3(1,1,1)*(s*.25f)});
    addFlow(e.type==E_DRONE?.7f:1.1f,e.type==E_DRONE?"撃墜":e.type==E_COP?"パトカー撃墜":e.type==E_TRUCK?"輸送車 破壊":e.type==E_FURNACE?"降雨炉 停止":e.type==E_TURRET?"砲台 破壊":"撃墜",e.type==E_DRONE?1:2);if((e.type==E_COP||e.type==E_DRONE)&&!act)addHeat(.35f);}}
// ---------------------------------------------------------------- setup
void Game::init(){p.pos=v3(city.lineX[20],110,city.lineZ[19]+40);cam.fov=62;}
void Game::refreshMarks(){marks.clear();if(sv.story<10&&sv.jobs>=kStoryNeed[sv.story]){Marker m;m.kind=0;m.m=storyMission(sv.story);m.pos=m.m.start;for(int i=0;i<20&&city.sphere(m.pos,8).hit;i++)m.pos.y+=9;m.m.start=m.pos;marks.push_back(m);}
  int k0=sv.jobs%5;for(int i=0;i<5;i++){Marker m;m.kind=1;m.m=sideJob((k0+i)%5,hash32(sv.jobs*31+i*7+sv.story*101+GetRandomValue(0,1<<20)));m.pos=m.m.start;marks.push_back(m);}
  static const int gi[3][2]={{22,20},{8,23},{25,9}};for(auto&g:gi){Marker m;m.kind=2;m.pos=v3((city.lineX[g[0]]+city.lineX[g[0]+1])/2,95,city.lineZ[g[1]]);for(int i=0;i<20&&city.sphere(m.pos,8).hit;i++)m.pos.y+=9;m.m.title="ガレージ";m.m.start=m.pos;marks.push_back(m);}
  sel=0;if(!marks.empty()&&marks[0].kind!=0){float b=1e9;for(int i=0;i<(int)marks.size();i++)if(marks[i].kind==1&&len(marks[i].pos-p.pos)<b){b=len(marks[i].pos-p.pos);sel=i;}}navT=0;}
void Game::nextSel(){if(marks.empty())return;sel=(sel+1)%marks.size();navT=0;A.play(S_UI,.5f);}
void Game::newGame(){en.clear();shots.clear();debris.clear();heat=0;act=false;dlg.clear();p=Player();p.pos=v3((city.lineX[19]+city.lineX[20])/2-70,96,city.lineZ[19]);for(int i=0;i<30&&city.sphere(p.pos,9).hit;i++)p.pos.y+=6;p.yaw=p.aimY=PI/2;p.vel=p.fwd()*40;crumbs.clear();camSnap=true;area="";areaId=-1;refreshMarks();
  // face the first marker's street
  if(sv.story==0&&!marks.empty()){marks[0].pos=marks[0].m.start=p.pos+v3(260,0,0);if(city.sphere(marks[0].pos,8).hit)marks[0].pos.y=marks[0].m.start.y+=12;}}
void Game::setMusic(){if(mode==MD_TRAILER||mode==MD_ENDING)return;if(mode==MD_TITLE){A.music("title");return;}const char*m=nullptr;if(act&&step<(int)cur.st.size()&&!cur.st[step].music.empty()){m=cur.st[step].music.c_str();if(cur.st[step].type==ST_TALK)m=nullptr;}if(!m)m=heat>=1?"chase":((sv.jobs+sv.story)&1)?"cruise2":"cruise1";A.music(m);}
// ---------------------------------------------------------------- missions
void Game::startMission(const Mission&m){cur=m;act=true;misT=0;maxFlow=p.lvl();crashes=0;dmgTaken=0;cargo=1;p.hull=1;p.shield=1;marks.clear();en.erase(std::remove_if(en.begin(),en.end(),[](Enemy&e){return e.mission||e.type>=E_RACER;}),en.end());toast=(m.story>=0?m.sub+"　":std::string())+m.title;toastSub="依頼人："+m.client+(m.story>=0?"":TextFormat("　報酬 ¥%d",m.pay));toastT=4;A.play(S_PICK,.8f);beginStep(0);}
void Game::beginStep(int i,bool retry){if(i>=(int)cur.st.size()){complete();return;}step=i;stepT=0;Step&s=cur.st[i];limit=s.time;collected=0;wave=0;navT=0;nav.clear();dlg.clear();if(!retry)for(auto&l:s.dlg)say(l.who,l.s);else if(!s.dlg.empty())say(s.dlg.back().who,s.dlg.back().s);
  en.erase(std::remove_if(en.begin(),en.end(),[](Enemy&e){return e.mission||e.type==E_RACER;}),en.end());
  if(s.heat>=0){heat=s.heat;heatT=0;copT=s.heat>0?1.2f:0;if(s.heat==0)en.erase(std::remove_if(en.begin(),en.end(),[](Enemy&e){return !e.mission&&e.type<=E_COP;}),en.end());}else if(s.type!=ST_ESCAPE&&s.type!=ST_GO)heat=0;
  auto settle=[&](V3&q){for(int k=0;k<24&&city.sphere(q,9).hit;k++)q.y+=8;};if(s.type==ST_GO)settle(s.pos);for(auto&q:s.pts)settle(q);
  if(s.type==ST_GO&&s.time>0&&!retry&&cur.kind==0)limit+=0;
  if(s.type==ST_KILL){if(s.kind==E_FURNACE){for(int k=0;k<4;k++){float a=k*PI/2+PI/4;V3 q=v3(cosf(a)*250,560,sinf(a)*250);Enemy&e=spawn(E_FURNACE,q,true);e.name="降雨炉";for(int t=-1;t<=1;t+=2){V3 r=v3(-sinf(a),0,cosf(a));spawn(E_TURRET,q+r*(t*20.f)+v3(0,53,0),false).mission=false;}}}
    else if(s.kind==E_BOSS){Enemy&e=spawn(E_BOSS,v3(-330,1120,120),true);if(!retry)bossHp=1;e.hp=e.maxhp*bossHp;e.name="天蓋守護機『雷公』";}else if(s.kind==E_GUNSHIP){Enemy&e=spawn(E_GUNSHIP,safeSpot(p.pos+v3(0,60,0),260),true);e.name="制圧艇『夕立』";spawn(E_ALLY,safeSpot(p.pos,60),true).name="カグラ";for(int k=0;k<3;k++)spawn(E_DRONE,safeSpot(p.pos,240),true);}
    else for(int k=0;k<std::min(s.n,4);k++){Enemy&e=spawn(s.kind,safeSpot(p.pos+p.fwd()*160.f,120),true);if(k==0&&s.kind==E_GANG){e.hp=e.maxhp=e.hp*3;e.name="賞金首";e.col=v3(.6f,.05f,.1f);}}wave=std::min(s.n,4);}
  if(s.type==ST_RACE){route.clear();route.push_back(p.pos);for(auto&q:s.pts)route.push_back(q);if(!(cur.story==2)){auto r=safeRoute(route);for(size_t k=1;k<r.size();k++){s.pts[k-1]=r[k];}route=r;route[0]=p.pos;}
    else{std::vector<V3> r;for(size_t k=0;k+1<route.size();k++){r.push_back(route[k]);if(k>0){V3 a=route[k],b=route[k+1];float aa=atan2f(a.z,a.x),ab=atan2f(b.z,b.x);if(ab<aa-.01f)ab+=2*PI;for(int q=1;q<4;q++){float t=q/4.f;float an=mix(aa,ab,t);r.push_back(v3(cosf(an)*RING_R,mix(a.y,b.y,smooth(0,1,t)),sinf(an)*RING_R));}}}r.push_back(route.back());route=r;}
    routeS.assign(1,0);for(size_t k=1;k<route.size();k++)routeS.push_back(routeS.back()+len(route[k]-route[k-1]));countdown=3.99f;static const V3 rc[4]={{.8f,.8f,.85f},{.1f,.4f,.8f},{.8f,.5f,.05f},{.15f,.6f,.2f}};static const char*rn[4]={"カグラ","ナギ","ゴウ","リツ"};
    V3 d=norm(route[1]-p.pos);p.yaw=p.aimY=atan2f(d.x,d.z);p.pitch=p.aimP=0;p.vel=v3(0,0,0);for(int k=0;k<s.n;k++){V3 sd=norm(cross(v3(0,1,0),d));Enemy&e=spawn(E_RACER,p.pos+sd*(((k&1)?-1.f:1.f)*(7+k*3.f))+d*(k*4.f),true);e.lane=((k&1)?-1.f:1.f)*(5+k*2.f);e.col=rc[k];e.name=rn[k];e.vel=v3(0,0,0);e.yaw=p.yaw;e.s=k*4.f;}raceN=s.n+1;}
  if(s.type==ST_CONVOY){auto r=safeRoute(s.pts);r.push_back(r[0]);route=r;routeS.assign(1,0);for(size_t k=1;k<route.size();k++)routeS.push_back(routeS.back()+len(route[k]-route[k-1]));for(int k=0;k<s.n;k++){Enemy&e=spawn(E_TRUCK,route[0],true);e.s=200-k*55.f;e.name="黒い傘";e.col=v3(.05f,.05f,.06f);}for(int k=0;k<3;k++)spawn(k<2?E_DRONE:E_COP,route[0]+v3(rng.r(-20,20),25,rng.r(-20,20)),false);}
  if(s.n>0&&(s.type==ST_ALT_||s.type==ST_GO)&&std::none_of(en.begin(),en.end(),[](Enemy&e){return e.type==E_TURRET;})){for(int k=0;k<s.n;k++){float a=k*1.9f;float y=250+k*88.f;float rr=y<330?100:y<640?78:58;V3 q=v3(cosf(a)*rr,y,sinf(a)*rr);for(int t=0;t<8;t++){if(!city.sphere(q,4).hit)break;q+=v3(cosf(a),0,sinf(a))*6.f;}spawn(E_TURRET,q,false);}}
  if(s.type==ST_DAWN){dawnTarget=1;A.play(S_WIN,1);shake=.6f;flash=1;explode(v3(0,1515,0),20);}
  setMusic();}
void Game::complete(){act=false;letter=0;int st=cur.story;float par=0;for(auto&s:cur.st)par+=s.time>0?s.time:45;float sc=0;sc+=sat(1.35f-misT/par)*40;sc+=std::min(maxFlow,10)*4.5f;sc+=sat(1-dmgTaken*.45f)*20;sc-=std::min(crashes,8)*2;char rk=sc>72?'S':sc>54?'A':sc>36?'B':'C';float hm=1+.15f*std::floor(heat);int bonus=(int)(cur.pay*(.06f*maxFlow+(rk=='S'?.5f:rk=='A'?.25f:0)+(hm-1)));
  res={cur.title,cur.pay,bonus,rk,misT,maxFlow,st>=0};sv.money+=cur.pay+bonus;resT=0;if(st>=0){if(sv.story==st)sv.story=st+1;auto v=[](char c){return c=='S'?4:c=='A'?3:c=='B'?2:c=='C'?1:0;};if(v(rk)>v(sv.rank[st]))sv.rank[st]=rk;}else sv.jobs++;
  p.hull=std::min(1.f,p.hull+.5f);p.shield=1;heat=0;en.erase(std::remove_if(en.begin(),en.end(),[](Enemy&e){return true;}),en.end());shots.clear();dlg.clear();A.play(S_WIN,.9f);sv.save();if(st==9){mode=MD_ENDING;endT=0;sv.cleared=true;sv.sunny=true;sv.save();A.music("ending",.5f,false);return;}mode=MD_RESULT;}
void Game::fail(const std::string&w){if(mode!=MD_FLY)return;failMsg=w;mode=MD_FAIL;resT=0;A.play(S_FAIL,.8f);}
void Game::retry(){V3 at=p.pos;if(p.dead>0||city.sphere(at,4).hit)respawn();p.hull=1;p.shield=1;p.dead=0;p.inv=2;p.boost=1;cargo=1;shots.clear();heat=0;slow=1;en.erase(std::remove_if(en.begin(),en.end(),[](Enemy&e){return e.type!=E_ALLY;}),en.end());
  // restart a delivery leg from where it began
  int i=step;if(i>0&&cur.st[i-1].type==ST_GO)p.pos=cur.st[i-1].pos;else if(i==0)p.pos=cur.start;for(int k=0;k<20&&city.sphere(p.pos,7).hit;k++)p.pos.y+=6;p.vel=p.fwd()*50;camSnap=true;crumbs.clear();mode=MD_FLY;beginStep(i,true);}
void Game::abandon(){act=false;letter=0;p.dead=0;if(p.hull<=0)respawn();p.hull=1;p.shield=1;p.inv=2;heat=0;en.clear();shots.clear();dlg.clear();slow=1;mode=MD_FLY;refreshMarks();setMusic();}
void Game::respawn(){int i,j;city.nearestStreetX(p.pos.x,&i);city.nearestStreetZ(p.pos.z,&j);V3 q=v3(city.lineX[i],clampf(p.pos.y,60,700),city.lineZ[j]);if(city.blocked(q.x,q.z)){V3 d=norm(v3(q.x+.1f,0,q.z));q=d*380.f;q.y=clampf(p.pos.y,60,1100);}for(int k=0;k<60&&city.sphere(q,8).hit;k++)q.y+=6;p.pos=q;p.vel=p.fwd()*40;p.pitch=p.aimP=0;p.hull=1;p.shield=1;p.inv=2.5f;p.dead=0;camSnap=true;crumbs.clear();en.erase(std::remove_if(en.begin(),en.end(),[](Enemy&e){return !e.mission;}),en.end());heat=0;}
V3 Game::objective(bool&has)const{has=true;if(act&&step<(int)cur.st.size()){const Step&s=cur.st[step];switch(s.type){case ST_GO:return s.pos;case ST_ALT_:return s.pos;case ST_KILL:case ST_CONVOY:{float b=1e9;V3 q{};has=false;for(auto&e:en)if(e.mission&&e.alive&&e.type<E_RACER){float d=len(e.pos-p.pos);if(d<b){b=d;q=e.pos;has=true;}}return q;}
      case ST_RACE:if(collected<(int)s.pts.size())return s.pts[collected];break;case ST_COLLECT:{float b=1e9;V3 q{};has=false;for(size_t i=0;i<s.pts.size();i++)if(!(collected>>i&1)){float d=len(s.pts[i]-p.pos);if(d<b){b=d;q=s.pts[i];has=true;}}return q;}default:break;}has=false;return {};}
  if(!act&&sel<(int)marks.size())return marks[sel].pos;has=false;return {};}
void Game::missionTick(const Input&in,float dt){
  if(!act){for(int i=0;i<(int)marks.size();i++){float d=len(marks[i].pos-p.pos);if(d<130&&i!=sel&&marks[i].kind!=2&&hintT<=0){hint="[E]  「"+marks[i].m.title+"」を受ける";hintT=.1f;}
      if((d<32&&i==sel)||(d<130&&in.use)){if(marks[i].kind==2){if(heat>0){hint="手配中はガレージに入れない";hintT=1;break;}mode=MD_GARAGE;A.play(S_UIOK,.7f);p.vel=p.vel*.1f;marks[i].pos=marks[i].pos;sel=(i==sel)?0:sel;p.hull=1;p.boost=1;return;}Mission m=marks[i].m;startMission(m);return;}}return;}
  if(step>=(int)cur.st.size())return;Step&s=cur.st[step];misT+=dt;stepT+=dt;
  if(countdown>0){float o=countdown;countdown-=dt;if((int)o!=(int)countdown&&countdown>.0f)A.play(countdown<1?S_GO:S_COUNT3,.8f);if(countdown<=1&&o>1)A.play(S_GO,.8f);p.vel=v3(0,0,0);return;}
  bool timed=s.time>0&&s.type!=ST_SURVIVE;if(timed){float o=limit;limit-=dt;if(limit<10&&(int)o!=(int)limit)A.play(S_COUNT3,.35f,1.5f);if(limit<=0){fail(s.type==ST_CONVOY?"輸送隊に逃げられた":"時間切れ");return;}}
  if(s.fragile&&cargo<=0){fail("積荷が壊れた");return;}
  auto next=[&]{int i=step+1;if(s.type==ST_GO){A.play(S_DELIVER,.9f);p.hull=std::min(1.f,p.hull+.2f);p.boost=1;addFlow(.8f,s.n>0?"上昇":s.cargo?"配達完了":"受け取り完了",3);if(limit>0&&i<(int)cur.st.size()&&cur.st[i].type==ST_GO&&cur.st[i].time>0)cur.st[i].time+=std::min(limit*.35f,12.f);for(int k=0;k<40;k++){Particle a{};a.p=s.pos;float an=k*2*PI/40;a.v=v3(cosf(an)*50,rng.r(-6,20),sinf(an)*50);a.life=a.max=.9f;a.size=.7f;a.col=v3(.4f,2.5f,3);a.a=1;a.kind=0;a.drag=2;R.particle(a);}}beginStep(i);};
  int alive=0;for(auto&e:en)if(e.mission&&e.alive&&e.type<E_RACER&&(s.kind!=E_FURNACE||e.type==E_FURNACE))alive++;
  switch(s.type){
  case ST_GO:if(len(p.pos-s.pos)<s.rad)next();break;
  case ST_KILL:if(s.kind<=E_GANG&&wave<s.n&&alive<=(s.n>5?3:2)&&stepT>2){spawn(s.kind,safeSpot(p.pos+p.fwd()*200.f,140),true);wave++;}else if(alive==0&&stepT>1.5f){addFlow(1,"制圧完了",3);next();}break;
  case ST_CONVOY:collected=s.n-alive;if(alive==0)next();break;
  case ST_ESCAPE:if(heat<=0&&stepT>2){addFlow(1,"逃走成功",3);next();}break;
  case ST_ALT_:if(p.pos.y>s.pos.y-12){next();}break;
  case ST_SURVIVE:if(p.pos.y<CLOUD_HI){stepT=std::max(0.f,stepT-dt);hint="雲の上に留まれ";hintT=.3f;}if(stepT>s.time&&dlg.empty())next();break;
  case ST_TALK:if(dlg.empty()&&stepT>.5f)next();break;
  case ST_COLLECT:{int n=(int)s.pts.size();for(int i=0;i<n;i++)if(!(collected>>i&1)&&len(p.pos-s.pts[i])<s.rad){collected|=1<<i;A.play(S_SHARD,.9f);limit+=8;addFlow(.6f,s.low?"記憶装置 回収":"月光の輪",1);p.boost=std::min(1.f,p.boost+.3f);navT=0;}if(collected==(1<<n)-1){next();break;}
      if(s.low&&p.pos.y>55){wave++;if(wave==1){hint="高度が高すぎる！ 水面へ降りろ";hintT=1.5f;A.play(S_WARN,.5f);}if(wave>150){wave=20;addHeat(1.3f);}}else wave=0;break;}
  case ST_RACE:{V3 g=s.pts[collected];V3 pv=collected?s.pts[collected-1]:route[0];V3 nd=norm(collected+1<(int)s.pts.size()?s.pts[collected+1]-pv:g-pv);float d=len(p.pos-g);bool pass=d<27,miss=!pass&&dot(p.pos-g,nd)>0&&d<75;if(pass||miss){collected++;navT=0;if(pass){A.play(S_GATE,.7f,1+.02f*collected);p.boost=std::min(1.f,p.boost+.18f);addFlow(.28f,nullptr);}else{hint="ゲートを外した！";hintT=1;p.vel=p.vel*.7f;}
        if(collected>=(int)s.pts.size()){collected--;if(racePos==1){addFlow(2,"一位でゴール",3);next();}else fail(TextFormat("%d 位でゴール。一位以外は敗北",racePos));return;}}
      float prog=0;{float bd=1e9;for(size_t k=1;k<route.size();k++)if(len(route[k]-s.pts[collected])<1){prog=routeS[k]-len(p.pos-s.pts[collected]);bd=0;break;}(void)bd;}
      racePos=1;for(auto&e:en)if(e.type==E_RACER&&e.s>prog)racePos++;for(auto&e:en)if(e.type==E_RACER){e.losT=prog;}break;}
  case ST_DAWN:if(stepT>4.5f)next();break;}
}
// ---------------------------------------------------------------- player flight
void Game::physics(const Input&in,float dt){
  auto&q=p;if(q.dead>0){q.dead+=dt;q.vel=damp(q.vel,v3(0,-30,0),1,dt);if(q.dead>1.6f){if(act){fail("大破");q.dead=1;}else{int l=std::min(500,sv.money/10);sv.money-=l;toast="大破";toastSub=TextFormat("修理費 ¥%d",l);toastT=3;slow=1;respawn();}}return;}
  q.aimY=wrapPi(q.aimY+in.yaw);q.aimP=clampf(q.aimP+in.pitch,-1.25f,1.25f);
  bool od=q.odT>0;float speed=q.spd();
  // drift state
  bool wantDrift=in.drift&&speed>32&&countdown<=0;if(wantDrift&&!q.drifting){q.drifting=true;q.driftC=0;}
  if(!wantDrift&&q.drifting){q.drifting=false;if(q.driftC>.45f){float k=std::min(q.driftC,2.6f);int tier=k>1.9f?3:k>1.1f?2:1;q.burst=.35f+.3f*tier;q.vel=q.fwd()*(speed+14+15*tier+sv.up[U_GRIP]*2.f);q.boost=std::min(1.f,q.boost+.12f*tier);A.play(S_DRIFTGO,.8f,.85f+.12f*tier);fovK=1;addFlow(.35f*tier,tier==3?"完璧なドリフト":tier==2?"ドリフト強":"ドリフト",tier-1);}q.driftC=0;}
  float yawd=wrapPi(q.aimY-q.yaw),pd=q.aimP-q.pitch;float turn=q.drifting?7.5f:4.6f+sv.up[U_GRIP]*.35f;q.yaw=wrapPi(q.yaw+yawd*(1-expf(-turn*dt)));q.pitch+=pd*(1-expf(-turn*dt));
  // speed target
  bool wantB=in.boost&&(q.boost>.02f||od)&&countdown<=0;if(wantB&&!q.boosting){if(q.boost>.12f||od){q.boosting=true;A.play(S_BOOST,.8f);fovK=std::max(fovK,.8f);}}if(!wantB)q.boosting=false;
  float top=topSpeed();float tgt=in.thr<-.1f?mix(62,8,-in.thr):mix(62,top,std::max(0.f,in.thr));if(q.boosting)tgt=top+52+sv.up[U_BOOST]*7;if(od)tgt+=36;if(q.burst>0){q.burst-=dt;tgt+=40;}
  if(q.boosting&&!od)q.boost=std::max(0.f,q.boost-dt*(.27f-.025f*sv.up[U_BOOST]));else q.boost=std::min(1.f,q.boost+dt*.055f);
  q.thrust=damp(q.thrust,q.boosting||od?1:in.thr>0?.45f:.15f,6,dt);
  V3 f=q.fwd(),r=norm(cross(f,v3(0,1,0)));V3 want=f*tgt+r*(in.strafe*30.f)+v3(0,in.lift*34.f,0);
  float grip=q.drifting?.62f:3.3f+sv.up[U_GRIP]*.28f;float cs=len(q.vel);V3 nv=damp(q.vel,want,grip,dt);
  // preserve speed through turns, accelerate separately
  float acc=tgt>cs?(q.boosting?2.6f:1.25f+.12f*sv.up[U_ENGINE]):(in.thr<-.1f?2.4f:.8f);if(q.drifting)acc=.25f;float ns=mix(cs,len(want),1-expf(-acc*dt));if(len(nv)>.5f)nv=norm(nv)*ns;q.vel=nv;
  q.driftAng=len(q.vel)>5?acosf(clampf(dot(norm(q.vel),f),-1,1)):0;if(q.drifting&&q.driftAng>.17f){float o=q.driftC;q.driftC+=dt*(.55f+q.driftAng*1.3f);for(float th:{.45f,1.1f,1.9f})if(o<th&&q.driftC>=th)A.play(S_UI,.7f,.9f+th*.35f);}
  float rollT=clampf(-yawd*2.3f+in.strafe*.55f,-1.15f,1.15f);if(q.drifting)rollT*=1.25f;q.roll=damp(q.roll,rollT,7,dt);
  // world limits
  V3 np=q.pos+q.vel*dt;float lim=city.half-60;if(fabsf(np.x)>lim||fabsf(np.z)>lim){V3 c=v3(np.x>lim?-1:np.x<-lim?1:0,0,np.z>lim?-1:np.z<-lim?1:0);q.vel+=c*(120*dt);np.x=clampf(np.x,-lim,lim);np.z=clampf(np.z,-lim,lim);hint="この先は管轄外。街へ戻れ";hintT=.5f;}
  float ceil=act||sv.story>7?1750.f:780.f;if(np.y>ceil){np.y=ceil;if(q.vel.y>0)q.vel.y*=.2f;if(ceil<1000){hint="飛行制限高度。雲には近づけない";hintT=.5f;}}
  // collisions, a few sub steps
  int sub=1+(int)(len(q.vel)*dt/1.4f);q.pos+=v3(0,0,0);V3 d=(np-q.pos)*(1.f/sub);for(int i=0;i<sub;i++){q.pos+=d;for(int it=0;it<3;it++){Hit h=city.sphere(q.pos,1.75f);if(!h.hit)break;q.pos+=h.n*(h.t+.02f);float vn=dot(q.vel,h.n);if(vn<0){q.vel-=h.n*(vn*(vn<-30?1.35f:1.05f));d=q.vel*(dt/sub);float imp=-vn;
          if(imp>26&&q.crashT<=0){q.crashT=.5f;crashes++;shake=std::max(shake,sat(imp/90));A.play(S_CRASH,sat(imp/70),rng.r(.9f,1.1f));sparks(q.pos-h.n*1.5f,h.n,30,v3(1,.6f,.25f),20);breakFlow();hurt(imp*.0040f,q.pos);cargo-=.34f;q.vel=q.vel*(1-sat(imp/160)*.6f);
            // help the driver recover: turn the view along the wall
            V3 a=q.aim();float an=dot(a,h.n);if(an<-.1f){a=norm(a-h.n*(an*1.12f));float ny=atan2f(a.x,a.z);q.aimY+=wrapPi(ny-q.aimY)*.65f;q.aimP=mix(q.aimP,asinf(clampf(a.y,-1,1)),.6f);}}
          else if(speed>25){if(rng.c(.5f))sparks(q.pos-h.n*1.5f,h.n+norm(q.vel)*-.6f,3,v3(1,.7f,.3f),14);if(q.crashT<=0){A.play(S_SCRAPE,.35f,rng.r(.9f,1.2f));q.crashT=.12f;cargo-=.03f;}}}}}
  q.crashT-=dt;q.inv-=dt;q.hitT=damp(q.hitT,0,4,dt);
  // shield
  q.shieldT+=dt;if(q.shieldT>4&&q.shield<1){if(q.shield<.02f)A.play(S_SHIELD,.4f,1.4f);q.shield=std::min(1.f,q.shield+dt*.28f);}
  // flow decay
  if(q.flowT>0)q.flowT-=dt;else if(q.flow>0)q.flow=std::max(0.f,q.flow-dt*.8f);
  // overdrive
  if(in.od&&q.od>=1&&q.odT<=0){q.odT=6.5f;A.play(S_OD,1);toast="オーバードライブ";toastSub="無敵。前にあるものはすべて砕け";toastT=2;flash=.35f;fovK=1;}
  if(q.odT>0){q.odT-=dt;q.od=std::max(0.f,q.odT/6.5f);if(q.odT<=0){q.od=0;A.play(S_ODEND,.7f);q.inv=.8f;}}else if(q.od>=1&&odReady<=0){odReady=1;A.play(S_UPGRADE,.6f);hint="[F]  オーバードライブ発動可能";hintT=4;}if(q.od<1)odReady=0;
  // skim and gap bonuses
  float sp2=q.spd();if(sp2>62){V3 vd=norm(q.vel),s2=norm(cross(vd,v3(0,1,0)));Hit l=city.ray(q.pos,s2*-1.f,15),rr=city.ray(q.pos,s2,15),dn=city.ray(q.pos,v3(0,-1,0),7);bool gap=l.hit&&rr.hit&&l.t+rr.t<24;bool skim=(l.hit&&l.t<5.5f)||(rr.hit&&rr.t<5.5f)||(dn.hit&&dn.t<4.5f);static float skT=0,gapT=0;
    if(gap){if(gapT<=0){addFlow(.8f,"すり抜け",2);A.play(S_NEAR2,.8f);}gapT=1.2f;}else gapT-=dt;
    if(skim){skT+=dt;q.flowT=std::max(q.flowT,2.f);q.boost=std::min(1.f,q.boost+dt*.16f);if(skT>.75f){skT=0;addFlow(.3f,dn.hit&&dn.t<4.5f?"水面走り":"壁走り",0);A.play(S_NEAR,.4f,1.3f);}}else skT=std::max(0.f,skT-dt);
    if(q.pos.y<9){for(int i=0;i<3;i++){Particle a{};a.p=v3(q.pos.x+rng.r(-1.5f,1.5f),.6f,q.pos.z+rng.r(-1.5f,1.5f))-q.vel*(.01f*i);a.v=q.vel*.35f+v3(rng.r(-9,9),rng.r(6,15),rng.r(-9,9));a.life=a.max=rng.r(.4f,.8f);a.size=rng.r(.3f,.7f);a.grow=2.5f;a.col=v3(.20f,.28f,.32f);a.a=.30f;a.kind=1;a.grav=20;R.particle(a);}}}
  // breadcrumbs for pursuers
  if(crumbs.empty()||len(crumbs.back()-q.pos)>9){crumbs.push_back(q.pos);if(crumbs.size()>220){crumbs.erase(crumbs.begin());crumbBase++;}}
  // shards
  for(size_t i=0;i<city.shards.size();i++)if(!(sv.shards>>i&1)&&len(city.shards[i]-q.pos)<11){sv.shards|=1ull<<i;int n=__builtin_popcountll(sv.shards);sv.money+=300;A.play(S_SHARD,1);toast="記憶のかけら";toastSub=TextFormat("%d / %d　＋¥300",n,(int)city.shards.size());toastT=3;p.od=1;sparks(q.pos,v3(0,1,0),40,v3(.4f,1,.9f),22);sv.save();}
}
// ---------------------------------------------------------------- traffic
static int carMesh(int h){int m=h&15;return m<6?M_SEDAN:m<10?M_SPORT:m<13?M_VAN:M_TAXI;}
void Game::traffic_(float dt){
  traffic+=dt;fp.traffic=traffic;for(auto it=gone.begin();it!=gone.end();){it->second-=dt;if(it->second<=0)it=gone.erase(it);else ++it;}for(auto it=nearCd.begin();it!=nearCd.end();){it->second-=dt;if(it->second<=0)it=nearCd.erase(it);else ++it;}
  cars.clear();if(!fp.traffOn)return;V3 c=mode==MD_FLY||mode==MD_RESULT||mode==MD_FAIL||mode==MD_PAUSE||mode==MD_MAP?p.pos:cam.pos;const float RR=470;
  static const V3 cc[8]={{.30f,.31f,.34f},{.05f,.05f,.06f},{.45f,.05f,.05f},{.08f,.12f,.25f},{.4f,.4f,.42f},{.12f,.2f,.18f},{.3f,.18f,.05f},{.2f,.2f,.22f}};
  if(c.y<900)for(int li=0;li<(int)lanes.size();li++){Lane&l=lanes[li];float lat=l.axis<.5f?c.z:c.x,al=l.axis<.5f?c.x:c.z;bool nearC=c.x*c.x+c.z*c.z<900*900;if(fabsf(l.fixed-lat)>RR+(nearC&&fabsf(l.fixed)<330?330:0)||fabsf(l.y-c.y)>400)continue;int n=(int)floorf(l.length/l.spacing);float base=al+l.length*.5f-l.dir*l.speed*traffic;int k0=(int)floorf((base-RR)/l.spacing)-1,k1=(int)floorf((base+RR)/l.spacing)+1;
    for(int kk=k0;kk<=k1;kk++){int k=((kk%n)+n)%n;float r=k*.61803399f+l.seed*.137f;r-=floorf(r);float s=fmodf((k+r*.7f)*l.spacing+l.dir*l.speed*traffic,l.length);if(s<0)s+=l.length;s-=l.length*.5f;if(fabsf(s-al)>RR)continue;V3 q=l.axis<.5f?v3(s,l.y,l.fixed):v3(l.fixed,l.y,s);V3 d=l.axis<.5f?v3(l.dir,0,0):v3(0,0,l.dir);
      float rr=q.x*q.x+q.z*q.z;if(rr<330*330){float sg=l.fixed>=0?1.f:-1.f;if(l.axis<.5f){q.z=sg*sqrtf(330*330-q.x*q.x);d=norm(v3(l.dir,0,-l.dir*q.x/q.z));}else{q.x=sg*sqrtf(330*330-q.z*q.z);d=norm(v3(-l.dir*q.z/q.x,0,l.dir));}}
      V3 dd=q-c;if(dot(dd,dd)>RR*RR)continue;int id=li*4096+k;if(!gone.empty()&&gone.count(id))continue;int h=hash32(id);cars.push_back({q,d,id,carMesh(h),cc[(h>>5)&7],l.speed});}}
  // ring road
  for(int dr=-1;dr<=1;dr+=2)for(int ln=0;ln<2;ln++){float rad=RING_R+dr*(3.5f+ln*5.5f);int n=110;float w=dr*(ln?24.f:30.f)/rad;for(int k=0;k<n;k++){float a=k*2*PI/n+w*traffic+ln*.02f+sinf(k*7.3f)*.02f;V3 q=v3(cosf(a)*rad,RING_Y+2.0f,sinf(a)*rad);V3 dd=q-c;if(dot(dd,dd)>900*900)continue;int id=(1<<24)+(dr+1)*1024+ln*512+k;if(gone.count(id))continue;int h=hash32(id);cars.push_back({q,v3(-sinf(a)*dr,0,cosf(a)*dr),id,carMesh(h),cc[(h>>5)&7],30});}}
  if(mode!=MD_FLY||p.dead>0)return;
  V3 pv=p.vel;float ps=len(pv);V3 pd=ps>1?pv*(1/ps):p.fwd();
  for(auto&k:cars){V3 d=k.pos-p.pos;float dd=dot(d,d);if(dd>45*45)continue;V3 rel=pv-k.dir*k.spd;float hl=k.mesh==M_VAN?2.8f:2.5f;V3 sd=cross(v3(0,1,0),k.dir);float lx=fabsf(dot(d,sd)),ly=fabsf(d.y),lz=fabsf(dot(d,k.dir));
    if(lx<2.1f&&ly<1.75f&&lz<hl+2.0f&&p.crashT<=0){ // collision
      gone[k.id]=40;V3 kick=rel*.7f+v3(rng.r(-8,8),rng.r(2,14),rng.r(-8,8));debris.push_back({k.pos,k.dir*k.spd+kick,norm(v3(rng.r(-1,1),rng.r(-1,1),rng.r(-1,1))),0,rng.r(3,9),2.4f,k.mesh,k.col,v3(1,1,1)});
      if(p.odT>0){explode(k.pos,4.5f);addFlow(.5f,"粉砕",2);}else{A.play(S_CRASH,.9f);A.at(S_HORN,k.pos,.6f);sparks((k.pos+p.pos)*.5f,v3(0,1,0),40,v3(1,.6f,.3f),20);shake=std::max(shake,.7f);p.crashT=.5f;crashes++;float vr=len(rel);p.vel=p.vel*.62f+k.dir*(k.spd*.2f)-norm(d)*8.f;breakFlow();hurt(.0022f*vr,k.pos);cargo-=.34f;if(sv.story>0&&!act)addHeat(.25f);}
      continue;}
    float al=dot(d,pd);float lat=sqrtf(std::max(0.f,dd-al*al));if(ps>55&&len(rel)>38&&al<2&&al>-ps*dt*2-8&&lat<9.5f&&!nearCd.count(k.id)){nearCd[k.id]=4;bool cl=lat<5.2f;bool on=dot(k.dir,pd)<-.3f;addFlow((cl?.55f:.3f)*(on?1.35f:1),cl?(on?"対向 紙一重":"紙一重"):(on?"対向ニアミス":"ニアミス"),cl?1:0);A.at(cl?S_NEAR2:S_NEAR,k.pos,.9f,rng.r(.9f,1.15f),40);combo++;}}
}
// ---------------------------------------------------------------- weapons
void Game::combat(const Input&in,float dt){
  p.gunT-=dt;if(p.msl<2+sv.up[U_MISSILE]+2){p.mslT+=dt;if(p.mslT>3.6f-.4f*sv.up[U_MISSILE]){p.mslT=0;p.msl++;}}hitMark=damp(hitMark,0,6,dt);
  V3 a=p.aim(),eye=cam.pos;target=-1;float best=.982f;for(int i=0;i<(int)en.size();i++){auto&e=en[i];if(!e.alive||e.type>=E_RACER)continue;V3 d=e.pos-eye;float L=len(d);if(L>700)continue;float bonus=hitR(e.type)/L;float c=dot(norm(d),a)+bonus*.05f;if(c>best&&clear(p.pos,e.pos-norm(e.pos-p.pos)*(hitR(e.type)+2),0)){best=c;target=i;}}
  if(p.dead>0)return;
  if(in.fire&&p.gunT<=0&&countdown<=0){p.gunT=.105f-.007f*sv.up[U_WEAPON];p.gunSide*=-1;Frame f=makeFrame(p.pos,p.fwd(),v3(0,1,0),p.roll);V3 m=toWorld(f,v3(.95f*p.gunSide,-.1f,2.4f));V3 to;const float VS=620;if(target>=0){auto&e=en[target];float t=len(e.pos-m)/VS;to=e.pos+(e.vel)*t;}else{Hit h=city.ray(eye,a,900);to=eye+a*std::max(h.t,60.f);}V3 d=norm(to-m+v3(rng.r(-1,1),rng.r(-1,1),rng.r(-1,1))*.35f);Shot s{};s.pos=m;s.vel=d*VS;s.life=1.3f;s.dmg=11+2.6f*sv.up[U_WEAPON];s.mine=true;s.col=v3(1.2f,3.2f,4);shots.push_back(s);A.play(S_SHOT,.32f,rng.r(.95f,1.08f),p.gunSide*-.15f);R.light(m,30,v3(.5f,1.6f,2));Particle q{};q.p=m;q.life=q.max=.05f;q.size=.8f;q.col=v3(2,5,6);q.a=1;R.particle(q);}
  // missiles: hold to paint, release to launch
  if(in.missile&&p.msl>0){p.lockT-=dt;int mx=std::min(p.msl,2+sv.up[U_MISSILE]);if(p.lockT<=0&&(int)p.locks.size()<mx){int bi=-1;float bs=.90f;for(auto&e:en){if(!e.alive||e.type>=E_RACER)continue;V3 d=e.pos-eye;float L=len(d);if(L>650)continue;float c=dot(d*(1/L),a);int cnt=(int)std::count(p.locks.begin(),p.locks.end(),e.id);if(cnt&&e.type<=E_GANG)continue;c-=cnt*.02f;if(c>bs&&clear(p.pos,e.pos-norm(e.pos-p.pos)*(hitR(e.type)+2),0)){bs=c;bi=e.id;}}if(bi>=0){p.locks.push_back(bi);p.lockT=.16f;A.play(S_LOCK,.6f,1+.08f*p.locks.size());}}}
  else if(!p.locks.empty()){int k=0;for(int id:p.locks){if(p.msl<=0)break;p.msl--;Shot s{};Frame f=makeFrame(p.pos,p.fwd(),v3(0,1,0),p.roll);s.pos=toWorld(f,v3((k&1)?.9f:-.9f,-.3f,0));s.vel=p.vel+f.r*((k&1)?26.f:-26.f)+f.u*(14.f+k*3)+f.f*30.f;s.life=5;s.dmg=85+16*sv.up[U_WEAPON];s.mine=true;s.missile=true;s.target=id;s.col=v3(3,1.4f,.5f);s.turn=2;shots.push_back(s);k++;}p.locks.clear();A.play(S_MISSILE,.8f);}
}
void Game::shots_(float dt){
  for(auto&s:shots){s.life-=dt;if(s.life<=0){s.alive=false;if(s.missile)explode(s.pos,2.5f);continue;}
    if(s.missile){s.turn+=dt*9;V3 tp;bool ok=false;if(s.mine){for(auto&e:en)if(e.id==s.target&&e.alive){tp=e.pos+e.vel*.12f;ok=true;}}else if(p.dead<=0){ok=true;tp=p.pos;if(p.drifting&&p.driftAng>.25f)s.turn=std::min(s.turn,.7f);if(p.boosting)s.turn=std::min(s.turn,3.2f);}
      float ts=s.mine?270:165+std::min(40.f,sv.story*3.f);if(ok){V3 d=norm(tp-s.pos);s.vel=damp(s.vel,d*ts,std::min(s.turn,s.mine?9.f:2.6f),dt);}else s.vel=norm(s.vel)*ts;s.trail.push_back(s.pos);if(s.trail.size()>26)s.trail.erase(s.trail.begin());if(rng.c(.7f)){Particle a{};a.p=s.pos;a.v=s.vel*.1f;a.life=a.max=.8f;a.size=.35f;a.grow=1.6f;a.col=v3(.12f,.12f,.13f);a.a=.4f;a.kind=1;R.particle(a);}}
    V3 np=s.pos+s.vel*dt;float L=len(s.vel)*dt;V3 d=s.vel*(1/std::max(1e-3f,len(s.vel)));
    auto seg=[&](V3 c,float r){V3 q=c-s.pos;float t=clampf(dot(q,d),0,L);return len(q-d*t)<r;};
    if(s.mine){for(auto&e:en)if(e.alive&&e.type<E_RACER&&seg(e.pos,hitR(e.type)*(s.missile?1.2f:1))){hurtEnemy(e,s.dmg);s.alive=false;if(s.missile)explode(s.pos,3.4f);else sparks(s.pos,d*-1.f,6,v3(1,.8f,.4f),16);if(e.alive)A.at(S_HIT,s.pos,.4f,rng.r(1.1f,1.5f));break;}
      if(s.alive&&!s.missile)for(auto&k:cars){V3 q=k.pos-s.pos;if(dot(q,q)>3600)continue;if(seg(k.pos,2.2f)){gone[k.id]=40;debris.push_back({k.pos,k.dir*k.spd+v3(0,8,0),norm(v3(1,.3f,rng.r(-1,1))),0,5,2,k.mesh,k.col,v3(1,1,1)});explode(k.pos,3.5f);s.alive=false;if(sv.story>0)addHeat(.5f);break;}}}
    else if(p.dead<=0&&seg(p.pos,s.missile?3.4f:2.2f)){hurt(s.dmg,s.pos);s.alive=false;if(s.missile){explode(s.pos,3);p.vel+=norm(s.vel)*18.f;}sparks(p.pos,d*-1.f,10,v3(1,.5f,.3f),14);}
    if(s.alive){Hit h=city.ray(s.pos,d,L);if(h.hit&&(!s.missile||s.life<4.6f)){s.alive=false;if(s.missile)explode(h.p,3);else{sparks(h.p,h.n,5,s.mine?v3(.5f,.9f,1):v3(1,.4f,.3f),10);}}}s.pos=np;}
  shots.erase(std::remove_if(shots.begin(),shots.end(),[](Shot&s){return !s.alive;}),shots.end());
  for(auto&d:debris){d.life-=dt;d.vel.y-=22*dt;d.pos+=d.vel*dt;d.ang+=d.spin*dt;Hit h=city.sphere(d.pos,1);if(h.hit){d.pos+=h.n*h.t;float vn=dot(d.vel,h.n);if(vn<0)d.vel=(d.vel-h.n*(vn*1.4f))*.7f;}if(rng.c(.5f)){Particle a{};a.p=d.pos;a.v=d.vel*.2f;a.life=a.max=.7f;a.size=.5f;a.grow=1.5f;a.col=rng.c(.4f)?v3(1.5f,.45f,.08f):v3(.03f,.03f,.035f);a.a=.6f;a.kind=a.col.x>1?0:1;R.particle(a);}if(d.life<=0&&d.mesh!=M_DEBRIS)explode(d.pos,4);}
  debris.erase(std::remove_if(debris.begin(),debris.end(),[](Debris&d){return d.life<=0;}),debris.end());
}
// ---------------------------------------------------------------- enemies
void Game::enemies(float dt){
  int cops=0;bool seen=false;float nearest=1e9;for(auto&e:en)if(e.alive&&!e.mission&&e.type<=E_COP)cops++;
  if(heat>0&&p.dead<=0){copT-=dt;bool esc=act&&step<(int)cur.st.size()&&cur.st[step].type==ST_ESCAPE;int mx=1+(int)(heat*1.1f);if(copT<=0&&cops<mx&&(!esc||wave<3+(int)(heat*1.6f))&&p.pos.y<CLOUD_LO){wave+=esc;copT=rng.r(2.2f,5.f);V3 q=safeSpot(p.pos-norm(p.vel+v3(0,0,.1f))*230.f,90);spawn(heat<1.8f?(rng.c(.75f)?E_DRONE:E_COP):(rng.c(.4f)?E_DRONE:E_COP),q,false);A.play(S_WARN,.35f);}}
  auto fireBolt=[&](Enemy&e,V3 from,float spd,float dmg,float err,V3 col){float t=len(p.pos-from)/spd;V3 to=p.pos+p.vel*(t*rng.r(.75f,1.05f))+v3(rng.r(-1,1),rng.r(-1,1),rng.r(-1,1))*err;Shot s{};s.pos=from;s.vel=norm(to-from)*spd;s.life=2.4f;s.dmg=dmg;s.mine=false;s.col=col;shots.push_back(s);A.at(S_ESHOT,from,.6f,rng.r(.9f,1.1f),60);(void)e;};
  auto fireMsl=[&](V3 from,V3 v){Shot s{};s.pos=from;s.vel=v;s.life=6;s.dmg=.20f;s.mine=false;s.missile=true;s.col=v3(4,.4f,.2f);shots.push_back(s);A.at(S_MISSILE,from,.8f,1,90);A.play(S_WARN,.5f,1.3f);hint="ミサイル接近！　ドリフトで振り切れ";hintT=2;};
  float lvl=(float)sv.story,errK=clampf(9-lvl*.5f,4,9);
  for(size_t ei=0;ei<en.size();ei++){Enemy&e=en[ei];if(!e.alive)continue;e.t+=dt;e.hit=damp(e.hit,0,9,dt);V3 to=p.pos-e.pos;float D=len(to);
    e.losT-=dt;if(e.type!=E_RACER&&e.losT<=0){e.losT=.22f;e.los=D<900&&!city.ray(e.pos+norm(to)*(hitR(e.type)*.0f+2),norm(to),std::max(0.f,D-4)).hit;if(e.type==E_FURNACE||e.type==E_TURRET||e.type==E_BOSS)e.los=D<750;}
    if(e.type<=E_GANG||e.type==E_ALLY){
      bool drone=e.type==E_DRONE;V3 goal;float sp;float ps=p.spd();
      if(e.type==E_ALLY){V3 r=norm(cross(p.fwd(),v3(0,1,0)));goal=p.pos+r*(16.f+4*sinf(e.t))+v3(0,4,0)-p.fwd()*8.f;sp=ps+clampf((len(goal-e.pos)-6)*1.2f,-10,70);if(e.fireT<=0){Enemy*b=nullptr;float bd=260;for(auto&o:en)if(o.alive&&o.type<E_RACER){float d2=len(o.pos-e.pos);if(d2<bd&&clear(e.pos,o.pos,0)){bd=d2;b=&o;}}if(b){Shot s{};s.pos=e.pos;s.vel=norm(b->pos+b->vel*(bd/520)-e.pos)*520.f;s.life=1;s.dmg=7;s.mine=true;s.col=v3(4,1,3);shots.push_back(s);}e.fireT=.22f;}e.fireT-=dt;}
      else{ // pursuit: direct when visible, otherwise follow the player's own trail
        if(e.los||crumbs.size()<3){float R0=drone?34:26;V3 o=v3(sinf(e.t*.7f+e.off.x*6),.25f+.4f*sinf(e.t*.9f+e.off.z*5),cosf(e.t*.6f+e.off.y*6))*R0;goal=p.pos+p.vel*.35f+o-(e.type==E_COP&&fmodf(e.t,11)<3?o*.85f:v3(0,0,0));e.crumb=-1;}
        else{int n=(int)crumbs.size();int c=e.crumb-crumbBase;if(e.crumb<0||c<0||c>=n){float b=1e9;c=n-1;for(int k=0;k<n;k++){float d2=len(crumbs[k]-e.pos);if(d2<b){b=d2;c=k;}}}if(len(crumbs[c]-e.pos)<16&&c<n-1)c=std::min(n-1,c+2);e.crumb=c+crumbBase;goal=crumbs[c];}
        float cap=(drone?88:e.type==E_COP?112:104)+lvl*1.6f;sp=clampf(ps+(D-55)*.45f,34,cap);if(D>420&&e.mission)sp=cap*1.5f;if(!e.mission&&D>900){e.alive=false;continue;}}
      V3 dir=norm(goal-e.pos);float vs=len(e.vel);if(vs>4){V3 vd=e.vel*(1/vs);Hit h=city.ray(e.pos,vd,std::max(18.f,vs*.55f));if(h.hit)dir=norm(dir+h.n*1.6f+v3(0,.35f,0));}
      for(auto&o:en)if(&o!=&e&&o.alive){V3 s=e.pos-o.pos;float l=len(s);if(l<9&&l>.1f)dir=dir+s*(.5f/l);}
      e.vel=damp(e.vel,norm(dir)*sp,drone?2.6f:2.0f,dt);e.pos+=e.vel*dt;Hit h=city.sphere(e.pos,2.2f);if(h.hit){e.pos+=h.n*h.t;float vn=dot(e.vel,h.n);if(vn<0)e.vel-=h.n*(vn*1.3f);}
      V3 look=drone&&e.los?norm(to):norm(e.vel);float ty=atan2f(look.x,look.z);float dy=wrapPi(ty-e.yaw);e.yaw=wrapPi(e.yaw+dy*(1-expf(-6*dt)));e.pitch=damp(e.pitch,asinf(clampf(look.y,-1,1)),5,dt);e.roll=damp(e.roll,clampf(-dy*2.5f,-1,1),5,dt);
      if(e.type!=E_ALLY){if(e.los&&D<230&&p.dead<=0&&stepT>1.f){e.fireT-=dt;if(e.fireT<=0){if(e.burst<=0)e.burst=drone?3:4;e.burst-=1;fireBolt(e,e.pos+norm(to)*3.f,drone?230:270,.075f,errK,v3(4,.6f,.3f));e.fireT=e.burst>0?.13f:rng.r(1.5f,3.1f)-std::min(.6f,lvl*.06f);}}
        if(e.type!=E_DRONE&&e.los&&D<300&&(heat>=2.5f||e.type==E_GANG||lvl>=4)){e.mslT-=dt;if(e.mslT<=0){e.mslT=rng.r(10,16);fireMsl(e.pos,e.vel+v3(0,14,0));}}
        if(!drone&&D<5&&p.crashT<=0&&p.dead<=0){p.crashT=.6f;shake=.5f;A.play(S_CRASH,.7f);sparks((e.pos+p.pos)*.5f,v3(0,1,0),24,v3(1,.7f,.3f),18);if(p.odT>0)hurtEnemy(e,999);else{hurt(.13f,e.pos);hurtEnemy(e,20);V3 n=norm(e.pos-p.pos);e.vel+=n*30.f;p.vel-=n*10.f;}}else if(drone&&D<4){if(p.odT>0||p.spd()>90){hurtEnemy(e,999);if(p.odT<=0)hurt(.06f,e.pos);}}
        if(e.type<=E_COP&&!e.mission){if(D<330&&e.los)seen=true;nearest=std::min(nearest,D);}}
      if(!drone){e.trail.push_back(e.pos-norm(e.vel)*2.4f);if(e.trail.size()>16)e.trail.erase(e.trail.begin());}
    }else if(e.type==E_GUNSHIP){V3 goal=p.pos+v3(sinf(e.t*.28f)*95,34+12*sinf(e.t*.5f),cosf(e.t*.28f)*95)+p.vel*.6f;V3 d=goal-e.pos;float sp=clampf(len(d)*.9f,0,p.spd()+45);e.vel=damp(e.vel,norm(d)*sp,1.3f,dt);Hit h=city.ray(e.pos,norm(e.vel),60);if(h.hit)e.vel+=(h.n*60.f+v3(0,40,0))*dt*2.f;e.pos+=e.vel*dt;h=city.sphere(e.pos,9);if(h.hit){e.pos+=h.n*(h.t*.5f);e.vel+=h.n*20.f*dt;}float ty=atan2f(to.x,to.z);e.yaw=wrapPi(e.yaw+wrapPi(ty-e.yaw)*(1-expf(-2*dt)));e.pitch=damp(e.pitch,-.12f,2,dt);
      if(p.dead<=0&&D<420&&e.los){e.fireT-=dt;if(e.fireT<=0){if(e.burst<=0)e.burst=10;e.burst--;Frame f=makeFrame(e.pos,dirYP(e.yaw,e.pitch),v3(0,1,0));fireBolt(e,toWorld(f,v3((((int)e.burst)&1)?3.f:-3.f,-1.7f,9)),260,.075f,6,v3(4,.9f,.2f));e.fireT=e.burst>0?.09f:rng.r(1.6f,2.6f);}e.mslT-=dt;if(e.mslT<=0){e.mslT=rng.r(7,10);for(int k=-1;k<=1;k+=2)fireMsl(e.pos,v3(k*30.f,26,0)+e.vel);}}
    }else if(e.type==E_TRUCK){e.s+=dt*(46+lvl);float L=routeS.empty()?1:routeS.back();float s=fmodf(e.s+L,L);size_t k=1;while(k+1<routeS.size()&&routeS[k]<s)k++;float t=(s-routeS[k-1])/std::max(1.f,routeS[k]-routeS[k-1]);V3 q=mix(route[k-1],route[k],t);V3 d=norm(route[k]-route[k-1]);e.vel=damp(e.vel,d*46.f,2,dt);e.pos=damp(e.pos,q,len(e.pos-q)>150?50:5,dt);float ty=atan2f(d.x,d.z);e.yaw=wrapPi(e.yaw+wrapPi(ty-e.yaw)*(1-expf(-3*dt)));e.pitch=0;
      if(e.los&&D<260){e.fireT-=dt;if(e.fireT<=0){fireBolt(e,e.pos+v3(0,4,0),240,.06f,errK,v3(4,.6f,.3f));e.fireT=rng.r(.7f,1.6f);}}
    }else if(e.type==E_TURRET){e.vel=v3(0,0,0);float ty=atan2f(to.x,to.z);e.yaw=wrapPi(e.yaw+wrapPi(ty-e.yaw)*(1-expf(-3*dt)));e.los=D<360&&clear(e.pos+norm(to)*7.f+v3(0,2,0),p.pos,0);if(e.los&&p.dead<=0){e.fireT-=dt;if(e.fireT<=0){if(e.burst<=0)e.burst=4;e.burst--;fireBolt(e,e.pos+v3(0,1.6f,0)+norm(to)*4.f,250,.07f,8,v3(4,.5f,.3f));e.fireT=e.burst>0?.15f:rng.r(1.8f,3.4f);}}
    }else if(e.type==E_FURNACE){e.vel=v3(0,0,0);if(rng.c(.3f)&&D<600){Particle a{};a.p=e.pos+v3(rng.r(-18,18),52,rng.r(-18,18));a.v=v3(rng.r(-2,2),rng.r(10,22),rng.r(-2,2));a.life=a.max=2.5f;a.size=5;a.grow=5;a.col=e.hp<e.maxhp*.5f?v3(.25f,.10f,.05f):v3(.06f,.10f,.11f);a.a=.35f;a.kind=1;R.particle(a);}
    }else if(e.type==E_BOSS){float ph=e.hp/e.maxhp;float w=.10f+(1-ph)*.05f;float a=e.t*w;float rr=360+40*sinf(e.t*.21f);V3 goal=v3(cosf(a)*rr,1105+35*sinf(e.t*.33f),sinf(a)*rr);V3 o=e.pos;e.pos=damp(e.pos,goal,1.2f,dt);e.vel=(e.pos-o)*(1/std::max(dt,1e-3f));V3 fd=v3(-sinf(a),0,cosf(a));float ty=atan2f(fd.x,fd.z);e.yaw=wrapPi(e.yaw+wrapPi(ty-e.yaw)*(1-expf(-1.5f*dt)));e.pitch=0;e.roll=.12f;
      if(p.dead<=0&&D<900){Frame f=makeFrame(e.pos,dirYP(e.yaw,0),v3(0,1,0));e.fireT-=dt;if(e.fireT<=0){int pat=((int)(e.t/7))%3;if(pat==0){if(e.burst<=0)e.burst=22;e.burst--;fireBolt(e,toWorld(f,v3((((int)e.burst)%4-1.5f)*12,-8,20)),280,.045f,8,v3(4,.8f,.2f));e.fireT=e.burst>0?.08f:1.4f;}
          else if(pat==1){V3 d=norm(p.pos+p.vel*.8f-e.pos);V3 r=norm(cross(d,v3(0,1,0))),u=cross(r,d);for(int k=0;k<18;k++){float an=k*2*PI/18+e.t;V3 v=norm(d+(r*cosf(an)+u*sinf(an))*.16f);Shot s{};s.pos=e.pos+d*30.f;s.vel=v*190.f;s.life=4;s.dmg=.055f;s.col=v3(1.2f,1.2f,4.5f);shots.push_back(s);}A.at(S_ESHOT,e.pos,1,.5f,200);e.fireT=1.5f-.5f*(1-ph);}
          else{for(int k=0;k<(ph<.5f?4:3);k++)fireMsl(e.pos+v3(0,14,0),v3(rng.r(-50,50),55,rng.r(-50,50)));e.fireT=4.4f;}}
        e.mslT-=dt;if(e.mslT<=0){e.mslT=ph<.5f?7.f:10.f;bolt.clear();V3 q=p.pos+p.vel*1.1f;for(int k=0;k<=14;k++){float t=k/14.f;bolt.push_back(mix(e.pos,q,t)+v3(rng.r(-1,1),rng.r(-1,1),rng.r(-1,1))*(30*sinf(t*PI)));}boltL=.35f;flash=.6f;A.at(S_THUNDER,e.pos,1,1.2f,400);if(len(q-(p.pos+p.vel*.0f))<62&&!p.drifting&&!p.boosting)hurt(.15f,e.pos);if(cops<4&&en.size()<9)for(int k=0;k<2;k++)spawn(E_DRONE,e.pos+f.r*(k?30.f:-30.f),false);}}
      if(D<34&&p.crashT<=0){V3 n=norm(p.pos-e.pos);p.pos=e.pos+n*35.f;p.vel=n*60.f;p.crashT=.6f;hurt(.2f,e.pos);A.play(S_CRASH,1);}
    }else if(e.type==E_RACER&&!route.empty()){float dt2=countdown>0?0:dt;float prog=e.losT;float diff=e.s-prog;float base=(cur.story==2?97:69+lvl*1.5f-fabsf(e.lane)*.35f)+3*sinf(e.t*.4f+e.lane);float k=clampf(1-diff/900.f,.72f,1.22f);float cs=len(e.vel);float sp=damp(cs,base*k,.8f,dt2);if(e.lane<0&&(int)(e.t/9)%2)sp*=1.002f;e.s+=sp*dt2;float s=std::min(e.s,routeS.back());size_t i=1;while(i+1<routeS.size()&&routeS[i]<s)i++;float seg=std::max(1.f,routeS[i]-routeS[i-1]),t=sat((s-routeS[i-1])/seg);
      V3 a=route[i-1],b=route[i];V3 d0=norm(b-a);V3 q=mix(a,b,t);if(i+1<route.size()&&seg*(1-t)<45){V3 d1=norm(route[i+1]-b);float w=(1-seg*(1-t)/45)*.5f;V3 q2=b+d1*(-seg*(1-t));q=mix(q,mix(q,q2,.5f)+(b-q)*.0f,w);d0=norm(mix(d0,d1,w));}else if(i>1&&seg*t<45){V3 d1=norm(route[i-1]-route[i-2]);d0=norm(mix(d0,d1,(1-seg*t/45)*.5f));}
      V3 sd=norm(cross(d0,v3(0,1,0)));q+=sd*e.lane+v3(0,2*sinf(e.t*1.1f+e.lane),0);if(dt2>0){V3 np=damp(e.pos,q,6,dt);e.vel=norm(np-e.pos+d0*.01f)*sp;e.pos=np;}V3 lk=dt2>0?norm(e.vel):d0;float ty=atan2f(lk.x,lk.z),dy=wrapPi(ty-e.yaw);e.yaw=wrapPi(e.yaw+dy*(1-expf(-7*dt)));e.pitch=damp(e.pitch,asinf(clampf(lk.y,-1,1)),5,dt);e.roll=damp(e.roll,clampf(-dy*4,-1.2f,1.2f),5,dt);if(dt2>0){e.trail.push_back(e.pos-d0*2.4f);if(e.trail.size()>22)e.trail.erase(e.trail.begin());}
      if(len(e.pos-p.pos)<9&&countdown<=0&&!nearCd.count(-e.id)){nearCd[-e.id]=3;addFlow(.6f,"競り合い",1);}}
  }
  en.erase(std::remove_if(en.begin(),en.end(),[](Enemy&e){return !e.alive;}),en.end());
  A.siren=damp(A.siren,heat>0&&nearest<600?sat(1.2f-nearest/420):0,3,dt);
  // losing the police
  if(heat>0){if(seen)heatT=std::max(0.f,heatT-dt*2);else heatT+=dt;if(heatT>3.2f){heat=std::max(0.f,heat-dt*.62f);if(heat<=0){en.erase(std::remove_if(en.begin(),en.end(),[](Enemy&e){return !e.mission&&e.type<=E_COP;}),en.end());heatT=0;if(!act){addFlow(1,"逃走成功",3);sv.money+=200;}}}}
}
// ---------------------------------------------------------------- camera & ambience
void Game::camera(float dt){
  V3 a=p.aim(),f=p.fwd();float sp=p.spd();fovK=damp(fovK,0,2.2f,dt);float k=sat((sp-50)/130);camBack=damp(camBack,p.boosting||p.odT>0?1:0,3.5f,dt);
  float ds=7.3f+1.1f*k+1.5f*camBack;V3 look=norm(mix(a,f,.30f));V3 up=v3(0,1,0);V3 base=look*-ds+up*(2.15f-.30f*k);static V3 lv{};V3 ac=(p.vel-lv)*(1/std::max(dt,1e-3f));lv=p.vel;if(len(ac)>260)ac=norm(ac)*260.f;base-=ac*.0075f;
  if(camSnap){camPosS=base;camFwdS=look;camSnap=false;}
  camPosS=damp(camPosS,base,p.drifting?5.f:9.f,dt);camFwdS=norm(damp(camFwdS,look,16,dt));
  V3 c=p.pos+camPosS;V3 d=camPosS;float L=len(d);V3 dn=d*(1/std::max(L,.01f));Hit h=city.ray(p.pos+v3(0,.6f,0),dn,L+1.0f);if(h.hit)c=p.pos+v3(0,.6f,0)+dn*std::max(1.5f,h.t-1.0f);Hit s=city.sphere(c,.8f);if(s.hit)c+=s.n*s.t;
  shake=damp(shake,0,3.2f,dt);float sh=(sv.shake?1.f:0.f)*(shake*shake*.9f+(p.boosting?.018f:0)+(p.odT>0?.03f:0)+k*.004f);V3 n=v3(sinf(real*71.3f)+sinf(real*43.7f),sinf(real*63.1f+2)+sinf(real*39.3f),sinf(real*57.9f+4))*sh*.5f;
  cam.pos=c+n;cam.fwd=norm(camFwdS+n*.02f);V3 r=norm(cross(cam.fwd,v3(0,1,0)));float tilt=p.roll*.16f;cam.up=norm(v3(0,1,0)+r*tilt);cam.fov=damp(cam.fov,60+13*k+13*camBack+9*fovK,7,dt);}
void Game::ambience(float dt){
  bool sun=(mode==MD_ENDING)||(sv.sunny&&!(act&&cur.story>=0)&&mode!=MD_TRAILER&&mode!=MD_INTRO)||(act&&step<(int)cur.st.size()&&cur.st[step].type==ST_DAWN);dawnTarget=sun?1.f:0.f;fp.dawn+=clampf(dawnTarget-fp.dawn,-dt*.4f,dt*(mode==MD_ENDING||act?.10f:.4f));if(!sun&&fp.dawn<.002f)fp.dawn=0;fp.rain=1-sat(fp.dawn*2.2f);
  flash=damp(flash,0,5,dt);boltL-=dt;boltT-=dt;if(boltT<=0&&fp.dawn<.1f){boltT=rng.r(9,24);if(cam.pos.y<CLOUD_LO){flash=rng.r(.35f,.8f);float a=rng.r(0,2*PI);V3 q=cam.pos+v3(cosf(a),0,sinf(a))*rng.r(900,2200);if(rng.c(.45f))q=v3(rng.r(-20,20),0,rng.r(-20,20));float yb=q.x*q.x+q.z*q.z<900?1290.f:rng.r(250,450);bolt.clear();V3 e=v3(q.x+rng.r(-150,150),CLOUD_LO+20,q.z+rng.r(-150,150));if(yb>CLOUD_LO){yb=720;}q.y=yb;for(int k=0;k<=16;k++){float t=k/16.f;bolt.push_back(mix(e,q,t)+v3(rng.r(-1,1),rng.r(-1,1),rng.r(-1,1))*(26*sinf(t*PI)));}boltL=.3f;A.play(rng.c(.5f)?S_THUNDER:S_THUNDER2,.7f,rng.r(.8f,1.1f),rng.r(-.6f,.6f));}}
  fp.flash=flash*(boltL>0?.6f+.4f*sinf(real*90):1);fp.boost=damp(fp.boost,mode==MD_FLY||mode==MD_TRAILER?sat(camBack*.8f+fovK*.5f):0,6,dt);fp.speed=sat(p.spd()/200);fp.overdrive=damp(fp.overdrive,p.odT>0?1:0,6,dt);fp.damage=damp(fp.damage,mode==MD_FLY?sat(p.hitT*.38f+(p.hull<.3f?.35f+.15f*sinf(real*6):0)):0,8,dt);
  fp.carPos=p.pos;fp.carFwd=p.fwd();fp.exposure=mix(1.42f,1.0f,fp.dawn);fp.headlight=p.dead>0?0:mix(1.f,.0f,fp.dawn);
  int d=city.district(p.pos.x,p.pos.z);if(mode==MD_FLY&&d!=areaId){areaId=d;area=kDistrictName[d];areaT=3.5f;}areaT-=dt;}
// ---------------------------------------------------------------- frame
void Game::update(const Input&in0,float rdt){
  rdt=std::min(rdt,1/20.f);real+=rdt;Input in=in0;float want=1;if(mode==MD_FLY)want=p.odT>0?.62f:1;if(mode==MD_RESULT||mode==MD_FAIL)want=.12f;if(mode==MD_PAUSE||mode==MD_MAP||mode==MD_SETTINGS)want=0;if(mode==MD_GARAGE)want=0;slow=damp(slow,want,want<.01f?20:4,rdt);if(want==0&&slow<.02f)slow=0;dt=rdt*slow;time+=dt;
  if(mode==MD_RESULT||mode==MD_FAIL)in=Input();R.clearScene();traffic_(dt);
  bool sim=mode==MD_FLY||mode==MD_RESULT||mode==MD_FAIL;
  if(sim){float pdt=dt*(p.odT>0?1.45f:1);physics(in,pdt);if(mode==MD_FLY){sv.playTime+=rdt;combat(in,dt);enemies(dt);missionTick(in,dt);}shots_(dt);camera(rdt);}
  else if(mode==MD_ENDING){endT+=rdt;Input b=botInput();b.boost=false;b.thr=.35f;p.odT=0;physics(b,dt);camera(rdt);float a=endT*.12f;float w=smooth(4,9,endT);V3 q=p.pos+v3(cosf(a)*17,4+3*sinf(endT*.2f),sinf(a)*17);if(city.sphere(q,1).hit)w=0;cam.pos=mix(cam.pos,q,w*.0f);}
  if(mode==MD_RESULT){float a=resT*.35f+p.yaw+2.4f;V3 q=p.pos+v3(sinf(a)*8.5f,2.2f,cosf(a)*8.5f);float w=smooth(0,.9f,resT);cam.pos=mix(cam.pos,q,w);if(city.ray(p.pos,norm(cam.pos-p.pos),len(cam.pos-p.pos)).hit)cam.pos=p.pos+norm(cam.pos-p.pos)*3.2f+v3(0,1,0);cam.fwd=norm(mix(cam.fwd,norm(p.pos+v3(0,.6f,0)-cam.pos),w));cam.fov=mix(cam.fov,50,w);}
  resT+=rdt;R.update(dt);
  if(mode==MD_TITLE){float t=real*.045f+1.1f;float r0=RING_R+30*sinf(t*2);cam.pos=v3(cosf(t)*r0,RING_Y+34+14*sinf(t*3),sinf(t)*r0);float t2=t+.12f;cam.fwd=norm(v3(cosf(t2)*r0*.97f,RING_Y+24,sinf(t2)*r0*.97f)-cam.pos);cam.up=v3(0,1,0);cam.fov=58;p.pos=cam.pos+norm(v3(-sinf(t),-.10f,cosf(t)))*17.f+v3(cosf(t),0,sinf(t))*-7.f+v3(0,-3.2f+.3f*sinf(real),0);p.yaw=atan2f(-sinf(t),cosf(t));p.roll=.18f+.03f*sinf(real*.8f);p.pitch=0;p.vel=v3(-sinf(t),0,cosf(t))*70.f;p.thrust=.5f;}
  if(mode==MD_INTRO){introT+=rdt;float k=introT;V3 e=p.pos-p.fwd()*10.f+v3(0,2.6f,0);p.vel=p.fwd()*0.f;float u=smooth(0,13.5f,k);V3 s=p.pos+v3(-260,1060,-190);V3 q=mix(s,e,u);q.x=mix(s.x,e.x,smooth(3,12.5f,k));q.z=mix(s.z,e.z,smooth(3,12.5f,k));q.y=mix(1130.f,e.y,smooth(4.2f,13.6f,k));cam.pos=q;V3 f0=norm(v3(-.42f,.12f,.75f)),f1=norm(v3(.3f,-1.1f,.35f));V3 f=mix(f0,f1,smooth(2.5f,6.5f,k));f=mix(f,p.fwd(),smooth(9.5f,13.4f,k));cam.fwd=norm(f);cam.up=v3(0,1,0);cam.fov=mix(56.f,62.f,u);if(k>14.2f){mode=MD_FLY;camSnap=true;p.vel=p.fwd()*45.f;setMusic();toast="雨天決行";toastSub="光の柱へ飛べ";toastT=4;}}
  if(mode==MD_GARAGE){float a=real*.35f;V3 q=p.pos;cam.pos=q+v3(cosf(a)*7.4f,1.9f+.5f*sinf(real*.3f),sinf(a)*7.4f);cam.fwd=norm(q-cam.pos+v3(0,.15f,0));V3 rr=norm(cross(cam.fwd,v3(0,1,0)));cam.pos-=rr*2.3f;cam.up=v3(0,1,0);cam.fov=46;p.roll=damp(p.roll,0,4,rdt);p.pitch=damp(p.pitch,0,4,rdt);}
  ambience(mode==MD_PAUSE?0:rdt);static V3 lc=cam.pos;V3 cv=rdt>1e-4f?(cam.pos-lc)*(1/rdt)*slow:v3(0,0,0);if(len(cv)>400)cv=v3(0,0,0);fp.camVel=damp(fp.camVel,cv,14,rdt);lc=cam.pos;
  // trails
  if(sim||mode==MD_ENDING||mode==MD_TITLE||mode==MD_TRAILER){Frame f=makeFrame(p.pos,p.fwd(),v3(0,1,0),p.roll);auto push=[&](std::vector<V3>&t,V3 q){t.push_back(q);while(t.size()>26)t.erase(t.begin());};if(dt>0){push(tl,toWorld(f,v3(.95f,.12f,-2.5f)));push(tr,toWorld(f,v3(-.95f,.12f,-2.5f)));}}
  // nav line
  navT-=rdt;bool has;V3 o=objective(has);if(navT<=0){navT=.8f;nav.clear();bool wantNav=has&&(!act||cur.st[step].type==ST_GO||cur.st[step].type==ST_COLLECT)&&o.y<CLOUD_LO&&p.pos.y<CLOUD_LO;if(wantNav&&len(o-p.pos)>140){if(clear(p.pos,o,4))nav={p.pos,o};else{auto r=city.path(p.pos,o,clampf((p.pos.y+o.y)*.5f,45,230));r.insert(r.begin(),p.pos);r[r.size()-2].y=mix(r[r.size()-2].y,o.y,.7f);nav=safeRoute(r);}}}
  // dialogue
  if(!dlg.empty()&&mode==MD_FLY){dlgT+=rdt;int n=0;const char*c=dlg[0].s.c_str();int cp=0,l=0;while(c[l]){int b;GetCodepointNext(c+l,&b);l+=b;cp++;}n=std::min(cp,(int)(dlgT*26));if(n!=dlgChars){if(n%2==0)A.play(S_BLIP,.22f,dlg[0].who==1?1.25f:dlg[0].who==2?.62f:dlg[0].who==3?.78f:dlg[0].who==4?1.7f:1.05f);dlgChars=n;}if(dlgT>cp/26.f+1.7f+cp*.028f){dlg.erase(dlg.begin());dlgT=0;dlgChars=0;if(!dlg.empty())A.play(S_RADIO,.35f);}}
  for(auto&q:pops)q.t-=rdt;pops.erase(std::remove_if(pops.begin(),pops.end(),[](Popup&q){return q.t<=0;}),pops.end());toastT-=rdt;hintT-=rdt;letter=damp(letter,mode==MD_INTRO||mode==MD_ENDING?1.f:0.f,4,rdt);
  // first-flight tutorial hints
  if(mode==MD_FLY&&sv.story==0&&hintT<=0){static float tt=0;tt+=rdt;static const char*h[]={"マウスで向きを決める。クルマは見た方向へ飛ぶ","[W] 加速　[S] 減速　[Shift] ブースト","クルマの近くを抜けるとフローが上がり、ブーストが溜まる","[Space] を押しながら曲がるとドリフト。離すと急加速","壁や水面のスレスレを飛んでもブーストが溜まる"};if(tut<5&&tt>(tut==0?.8f:6.5f)){tt=0;hint=h[tut++];hintT=5.6f;}}
  // engine audio
  A.speed=p.spd();A.thr=p.thrust;A.boost=camBack;A.drift=p.drifting?sat(p.driftAng*2):0;A.rain=cam.pos.y>CLOUD_LO?0:fp.rain;A.wind=sat(p.spd()/190);A.slow=(mode==MD_FLY?slow:1);A.lis=cam.pos;A.lisR=norm(cross(cam.fwd,cam.up));A.duck=dlg.empty()?0:.35f;A.muffle=mode==MD_PAUSE||mode==MD_MAP||mode==MD_GARAGE||mode==MD_SETTINGS?1:0;if(mode!=MD_FLY&&mode!=MD_RESULT&&mode!=MD_FAIL&&mode!=MD_ENDING&&mode!=MD_TRAILER){A.speed=0;A.thr=0;A.drift=0;A.boost=0;A.wind=.1f;}
  static float mt=0;mt-=rdt;if(mt<0){mt=1;if(mode==MD_FLY)setMusic();}
}
// ---------------------------------------------------------------- submission to the renderer
static V3 canalP(float t,float y){float o=900+260*sinf(t*.0016f)+90*sinf(t*.0043f);return v3((t+o)*.70710678f,y,(o-t)*.70710678f);}
void Game::draw(){
  float t=time;V3 up=v3(0,1,0);
  // hero car
  if(p.dead<=0||mode!=MD_FLY){Frame f=makeFrame(p.pos,p.fwd(),up,p.roll);R.mesh(M_PLAYER+sv.car,f,v3(1,1,1),kPaint[sv.color],{p.thrust,0,p.hitT*.07f,1});float th=p.thrust;V3 tc=mix(v3(.10f,.95f,1.15f),v3(2.0f,.8f,.12f),fp.overdrive);
    for(int s=-1;s<=1;s+=2){V3 e=toWorld(f,v3(s*.74f,-.42f,-2.85f)),b=e-f.f*(1.6f+5.5f*th+.4f*sinf(real*70+s))-p.vel*.004f;std::vector<V3> fl={b,mix(b,e,.5f),e};R.ribbon(fl,.24f+.10f*th,tc*(1.5f+1.2f*th),.7f);std::vector<V3> f2={mix(b,e,.45f),e};R.ribbon(f2,.17f,v3(3,3.4f,3.6f),.8f);Particle g{};g.p=e;g.size=1.0f+1.1f*th;g.life=g.max=.001f;R.light(e-f.f*1.5f,16+16*th,tc*(1.2f+2.5f*th));
      if(dt>0&&th>.6f&&rng.c(.6f)){Particle a{};a.p=e-f.f*1.5f;a.v=p.vel*.55f-f.f*20.f+v3(rng.r(-3,3),rng.r(-3,3),rng.r(-3,3));a.life=a.max=.35f;a.size=.25f;a.grow=1.2f;a.col=tc*.8f;a.a=.35f;a.kind=0;R.particle(a);}}
    R.light(p.pos+f.f*3.f,190,v3(3.0f,3.4f,4.0f)*(fp.headlight*2.2f),true);R.light(p.pos-f.f*4.f+f.u*.4f,13,v3(1.5f,.08f,.08f));
    if(p.spd()>50){float k=sat((p.spd()-50)/90)*(p.boosting||p.odT>0?1.f:.45f);R.ribbon(tl,.035f,v3(2.0f,.07f,.09f),k*.45f);R.ribbon(tr,.035f,v3(2.0f,.07f,.09f),k*.45f);}
    if(p.drifting&&p.driftC>.1f){V3 c=p.driftC>1.9f?v3(2.2f,.5f,3):p.driftC>1.1f?v3(3,1.3f,.2f):v3(.3f,1.6f,3);for(int s=-1;s<=1;s+=2)if(dt>0){sparks(toWorld(f,v3(s*1.0f,-.5f,-2.2f)),norm(p.vel)*-1.f,2,c*.5f,16);}R.light(p.pos-f.u,14,c);}
    if(p.odT>0)R.holo(M_SPHERE,f,v3(2.3f,1.5f,4.0f),v3(1.6f,.55f,.08f),.55f,{0,0,1,6});else if(p.hitT>.15f&&p.shield>0)R.holo(M_SPHERE,f,v3(2.3f,1.5f,4.0f),v3(.2f,.9f,1.4f),p.hitT,{0,0,1,6});}
  // traffic (frustum culled)
  V3 cf=norm(cam.fwd);for(auto&c:cars){V3 d=c.pos-cam.pos;float z=dot(d,cf);if(z<-8)continue;float l2=dot(d,d);if(l2>3600&&z*z<l2*.16f)continue;Frame f=makeFrame(c.pos+v3(0,.25f*sinf(t*1.3f+c.id),0),c.dir,up,.04f*sinf(t*.9f+c.id*3));R.mesh(c.mesh,f,v3(1,1,1),c.mesh==M_TAXI?v3(.75f,.42f,.03f):c.col,{.35f,0,0,0});}
  // enemies
  for(auto&e:en){Frame f=makeFrame(e.pos,dirYP(e.yaw,e.pitch),up,e.roll);float h=e.hit*.5f;switch(e.type){
    case E_DRONE:R.mesh(M_DRONE,f,v3(1.5f,1.5f,1.5f),v3(.12f,.13f,.16f),{.6f,0,h,0});R.light(e.pos,14,v3(1.6f,.1f,.1f));break;
    case E_COP:{R.mesh(M_POLICE,f,v3(1.12f,1.12f,1.12f),v3(.05f,.055f,.07f),{.8f,0,h,0});bool b=fmodf(t*2.2f+.8f,1)>.5f;R.light(e.pos+v3(0,2,0),46,b?v3(4,.1f,.2f):v3(.2f,.6f,5));break;}
    case E_GANG:R.mesh(M_SPORT,f,v3(1.15f,1.1f,1.15f),len(e.col)<.45f?v3(.35f,.03f,.12f):e.col,{.9f,0,h,0});R.light(e.pos,16,v3(2,.2f,.9f));break;
    case E_GUNSHIP:R.mesh(M_GUNSHIP,f,v3(3.6f,3.6f,3.6f),v3(.09f,.10f,.12f),{.35f,0,h*.08f,0});R.light(e.pos-v3(0,8,0),60,v3(3,.3f,.2f));break;
    case E_BOSS:{R.mesh(M_GUNSHIP,f,v3(13,12,14),v3(.10f,.11f,.14f),{.10f,0,h*.025f,0});for(int k=0;k<3;k++){Frame g=f;float a=t*(.5f+.3f*k);g.r=f.r*cosf(a)+f.u*sinf(a);g.u=f.u*cosf(a)-f.r*sinf(a);R.holo(M_RING,g,v3(40+k*5.f,40+k*5.f,30),v3(.10f,.20f,.75f),.5f,{0,0,0,2});}R.light(e.pos-v3(0,20,0),160,v3(1,1.6f,4));break;}
    case E_TRUCK:R.mesh(M_TRUCK,f,v3(1.35f,1.35f,1.35f),v3(.06f,.065f,.08f),{.8f,0,h*.5f,0});R.light(e.pos-f.f*8.f,30,v3(3,.3f,.2f));break;
    case E_TURRET:R.mesh(M_TURRET,f,v3(1.5f,1.5f,1.5f),v3(.12f,.13f,.15f),{0,0,h,0});break;
    case E_FURNACE:R.holo(M_SPHERE,makeFrame(e.pos,v3(0,0,1),up),v3(36,64,36),e.hp<e.maxhp*.5f?v3(1.4f,.35f,.12f):v3(.1f,.9f,.75f),.35f+e.hit*.6f,{0,0,.6f,6});break;
    case E_RACER:case E_ALLY:R.mesh(e.name=="カグラ"?M_PLAYER2:M_SPORT,f,v3(1,1,1),e.name=="カグラ"?v3(.8f,.8f,.84f):e.col,{.9f,0,0,0});R.light(e.pos-f.f*3.f,16,v3(1.6f,.3f,1.2f));break;}
    if(!e.trail.empty()){V3 c=e.type==E_COP?v3(.5f,.8f,3):e.type==E_GANG?v3(3,.3f,1):v3(2.6f,.4f,1.8f);R.ribbon(e.trail,.26f,c,.6f);}}
  for(auto&s:shots){if(s.missile){R.mesh(M_MISSILE,makeFrame(s.pos,s.vel,up),v3(1.5f,1.5f,1.5f),v3(.6f,.6f,.62f),{1,0,0,0});R.ribbon(s.trail,.22f,s.col,.9f);R.light(s.pos,18,s.col*.6f);}else{V3 d=norm(s.vel);R.beam(s.pos-d*(s.mine?9.f:6.f),s.pos,s.mine?.13f:.30f,s.col,1);if(!s.mine)R.light(s.pos,9,s.col*.5f);}}
  for(auto&d:debris){V3 f=norm(v3(sinf(d.ang)*d.ax.x+cosf(d.ang),d.ax.y*sinf(d.ang),d.ax.z*sinf(d.ang)+.3f));R.mesh(d.mesh,makeFrame(d.pos,f,norm(v3(d.ax.x*.4f,1,cosf(d.ang)))),d.sc,d.col,{0,0,d.mesh==M_DEBRIS?.15f:0,0});}
  if(boltL>0&&bolt.size()>2){R.ribbon(bolt,3.2f,v3(3,4,6),sat(boltL*6),false);}
  // holographic koi
  for(int i=0;i<7;i++){float sp=11+i%3*2,len_=5200;float s=fmodf(i*760.f+t*sp+400,len_)-len_*.5f;float y=74+26*sinf(i*2.1f)+10*sinf(t*.13f+i);auto P=[&](float q){V3 a=canalP(q,y+9*sinf(q*.012f+i));a.x+=18*sinf(q*.01f+i*2);return a;};V3 a=P(s),b=P(s+6);float sz=i%3==0?46:30;R.holo(M_KOI,makeFrame(a,b-a,up,.12f*sinf(t*.5f+i)),v3(sz,sz,sz),i%3==1?v3(1,.72f,.18f):v3(1,.26f,.05f),1,{i*1.7f,0,0,1});}
  for(int i=0;i<3;i++){float a=t*.035f+i*2.094f;float y=230+i*110;float rr=400;V3 q=v3(cosf(a)*rr,y+16*sinf(t*.1f+i),sinf(a)*rr);R.holo(M_KOI,makeFrame(q,v3(-sinf(a),.05f*cosf(t*.1f+i),cosf(a)),up,-.25f),v3(78,78,78),i==1?v3(1,.72f,.2f):v3(1,.25f,.05f),1,{i*2.3f,0,0,1});}
  // koi drifting between the towers, a fixed one for roughly every other crossing
  {int ci,cj;city.nearestStreetX(cam.pos.x,&ci);city.nearestStreetZ(cam.pos.z,&cj);for(int i=std::max(1,ci-6);i<=std::min(City::N-1,ci+6);i++)for(int j=std::max(1,cj-6);j<=std::min(City::N-1,cj+6);j++){uint32_t h=hash32(i*73856093u^j*19349663u);if(h%5>1)continue;bool ax=h>>8&1;float sp=7+(h>>10)%5,sd=(h>>9&1)?1.f:-1.f,s=sinf(t*sp*.006f+(h>>12)%63*.1f);float along=s*150,y=95+(h>>16)%110+7*sinf(t*.3f+(h>>5)%7);float w=((h>>20)%3-1.f)*9;V3 q=ax?v3(city.lineX[i]+along,y,city.lineZ[j]+w):v3(city.lineX[i]+w,y,city.lineZ[j]+along);if(city.blocked(q.x,q.z)||len(q-cam.pos)>1100||dot(q-cam.pos,cam.fwd)<-40)continue;float dir=cosf(t*sp*.006f+(h>>12)%63*.1f)>0?1.f:-1.f;(void)sd;float sz=13+(h>>22)%9;R.holo(M_KOI,makeFrame(q,ax?v3(dir,.06f*sinf(t*.4f+i),0):v3(0,.06f*sinf(t*.4f+i),dir),up,.12f*sinf(t*.6f+j)),v3(sz,sz,sz),(h>>24)%3==0?v3(1,.72f,.18f):v3(1,.28f,.06f),1,{(h>>7)%17*.7f,0,0,1});}}
  // floating billboards
  for(size_t i=0;i<city.pads.size();i+=19){V3 q=city.pads[i];q.y=170+(i%5)*38;if(len(q-cam.pos)>1500)continue;bool ax=(i/19)&1;Frame f=makeFrame(q,ax?v3(1,0,0):v3(0,0,1),up);float s=13+(i%4)*3;R.holo(M_QUAD,f,v3(s,s,1),v3(1,1,1),.8f,{(float)(hash32((uint32_t)i)%32),0,0,4});}
  // shards
  for(size_t i=0;i<city.shards.size();i++)if(!(sv.shards>>i&1)){V3 q=city.shards[i];if(len(q-cam.pos)>1400)continue;R.holo(M_SHARD,makeFrame(q+v3(0,.8f*sinf(t*2+i),0),v3(sinf(t*1.5f),0,cosf(t*1.5f)),up),v3(2.2f,2.2f,2.2f),v3(.25f,1.3f,1.0f),1,{0,0,0,2});if(len(q-cam.pos)<300)R.light(q,40,v3(.3f,1.6f,1.2f));}
  if(mode==MD_TITLE||mode==MD_ENDING||mode==MD_TRAILER||mode==MD_GARAGE||mode==MD_INTRO)return;
  auto beacon=[&](V3 q,V3 c,float r){R.holo(M_BEAM,makeFrame(q-v3(0,q.y,0),v3(0,0,1),up),v3(r*.55f,std::max(300.f,q.y+320),r*.55f),c,.55f,{0,0,0,3});float s=1+.06f*sinf(t*4);V3 d=norm(v3(cam.pos.x-q.x,0.001f,cam.pos.z-q.z));R.holo(M_RING,makeFrame(q,d,up),v3(r*s,r*s,r),c,1,{0,0,0,5});R.holo(M_RING,makeFrame(q,d,up),v3(r*.72f,r*.72f,r),c,.5f,{0,0,0,2});R.light(q,r*3,c*2.f);};
  if(!act)for(int i=0;i<(int)marks.size();i++){V3 c=marks[i].kind==0?v3(1.5f,.75f,.12f):marks[i].kind==1?v3(.15f,1.1f,1.4f):v3(.3f,1.3f,.35f);if(i!=sel)c=c*.35f;beacon(marks[i].pos,c,i==sel?18:11);}
  else if(step<(int)cur.st.size()){Step&s=cur.st[step];if(s.type==ST_GO)beacon(s.pos,v3(1.5f,.75f,.12f),s.rad*.8f);if(s.type==ST_COLLECT)for(size_t i=0;i<s.pts.size();i++)if(!(collected>>i&1)){beacon(s.pts[i],s.low?v3(.2f,1.3f,1.1f):v3(.5f,.8f,1.6f),s.rad*.65f);R.holo(M_SHARD,makeFrame(s.pts[i],v3(sinf(t),0,cosf(t)),up),v3(4,4,4),v3(.4f,1.6f,1.4f),1,{0,0,0,2});}
    if(s.type==ST_RACE)for(int k=0;k<5;k++){int i=collected+k;if(i>=(int)s.pts.size())break;V3 a=i?s.pts[i-1]:route[0],b=s.pts[i],n=i+1<(int)s.pts.size()?s.pts[i+1]:b+(b-a);V3 d=norm(norm(b-a)+norm(n-b));V3 c=k==0?v3(1.7f,.8f,.1f):v3(.15f,.8f,1.2f)*(1-k*.18f);R.holo(M_RING,makeFrame(b,d,up),v3(24,24,24),c,1,{0,0,0,5});if(k<2){R.light(b,70,c);R.holo(M_RING,makeFrame(b,d,up),v3(20,20,20),c,.4f,{0,0,0,2});}}}
  // navigation chevrons hovering along the route
  if(nav.size()>1){float gap=34,acc=gap*(1-fmodf(real*1.1f,1)),run=0;V3 c=act?v3(1.5f,.7f,.1f):marks.size()&&marks[sel].kind==0?v3(1.5f,.7f,.1f):v3(.15f,1.0f,1.3f);for(size_t i=0;i+1<nav.size()&&run<430;i++){V3 a=nav[i],b=nav[i+1];float L=len(b-a);if(L<1)continue;V3 d=(b-a)*(1/L);while(acc<L&&run+acc<430){float q=run+acc;if(q>30)R.holo(M_CHEVRON,makeFrame(a+d*acc-v3(0,3.0f,0),d,up),v3(2.6f,2.6f,2.6f),c,sat((q-30)/40)*sat((430-q)/160)*.8f,{0,0,0,2});acc+=gap;}run+=L;acc-=L;}}
}
// ---------------------------------------------------------------- autopilot (used by automated play-tests, the trailer and the ending)
Input Game::botInput(){
  Input in;bool has;V3 o=objective(has);if(mode!=MD_FLY)has=false;static V3 wander{};static float wt=0;wt-=dt;V3 pos=p.pos;bool fight=false;
  if(!has){if(wt<=0||len(wander-pos)<60){wt=12;int i,j;city.nearestStreetX(pos.x,&i);city.nearestStreetZ(pos.z,&j);bool ax=rng.c(.5f);V3 f=p.fwd();int k=3;if(ax)i=std::clamp(i+(f.x>0?k:-k),2,City::N-2);else j=std::clamp(j+(f.z>0?k:-k),2,City::N-2);wander=v3(city.lineX[i],pos.y>900?rng.r(1010,1080):clampf(pos.y+rng.r(-60,30),60,200),city.lineZ[j]);}o=wander;}
  int stT=act&&step<(int)cur.st.size()?cur.st[step].type:-1;fight=has&&(stT==ST_KILL||stT==ST_CONVOY);
  static std::vector<V3> path;static float pt=0;static V3 po{};pt-=std::max(dt,1e-3f);V3 tgt=o;bool direct=clear(pos,o,3.5f)||pos.y>CLOUD_LO-40;
  if(stT==ST_ALT_&&!direct){V3 h=v3(pos.x,0,pos.z);float r=len(h);V3 d=norm(h);tgt=(norm(d+v3(-d.z,0,d.x)*.35f)*std::max(r,150.f));if(r<150)tgt=d*190.f;tgt.y=pos.y+160;}
  else if(!direct){if(pt<=0||path.empty()||len(po-o)>80){pt=2.5f;po=o;float al=clampf((pos.y+o.y)*.5f,45,o.y>400?o.y:240);path=safeRoute([&]{auto r=city.path(pos,o,al);r.insert(r.begin(),pos);return r;}());}while(path.size()>1&&len(path[0]-pos)<30)path.erase(path.begin());size_t k=0;for(size_t i=0;i<std::min<size_t>(path.size(),4);i++)if(clear(pos,path[i],3))k=i;tgt=path[k];float d=len(tgt-pos);if(d<55&&k+1<path.size()){V3 n=path[k+1];tgt=mix(tgt,n,sat((55-d)/70));}}
  // boss: attack runs. Fly straight out after a close pass, then turn back in (orbiting it never brings the guns to bear)
  static bool away=false;static float awT=0;if(fight&&cur.story==9){float L=len(o-pos);awT+=dt;if(!away&&L<75){away=true;awT=0;}else if(away&&(L>240||awT>3.5f))away=false;if(away){V3 f=p.fwd();tgt=pos+norm(v3(f.x,0,f.z))*250.f;tgt.y=o.y;}else tgt=o;}
  else if(fight&&len(o-pos)<420&&clear(pos,o,2)){V3 off=norm(cross(o-pos,v3(0,1,0)))*(len(o-pos)<(cur.story==9?230.f:70.f)?(cur.story==9?260.f:40.f):0.f);tgt=o+off;}
  V3 want=norm(tgt-pos);float sp=std::max(40.f,p.spd());
  // probe candidate headings and take the best open one
  float bs=-1e9;V3 bd=want;V3 r=norm(cross(want,v3(0,1,0))),u=cross(r,want);static const float A1[]={0,.18f,-.18f,.4f,-.4f,.75f,-.75f,1.2f,-1.2f},A2[]={0,.25f,-.25f,.6f,-.5f};float look=std::min(sp*1.15f,170.f);for(float a:A1)for(float b:A2){V3 d=norm(want+r*tanf(a)+u*tanf(b));if(pos.y<14&&d.y<0)continue;Hit h=city.ray(pos,d,look);float s=-fabsf(a)*.8f-fabsf(b)*.9f;V3 s2=norm(cross(d,v3(0,1,0)))*3.2f;Hit h1=city.ray(pos+s2,d,look),h2=city.ray(pos-s2,d,look);float t=std::min(h.t,std::min(h1.t,h2.t));s+=(t/look)*2.4f;if(s>bs){bs=s;bd=d;}}
  for(auto&c:cars){V3 d=c.pos-pos;if(dot(d,d)<110*110){V3 rv=p.vel-c.dir*c.spd;float tt=dot(d,rv)/std::max(1.f,dot(rv,rv));if(tt>0&&tt<1.1f){V3 m=d-rv*tt;float l=len(m);if(l<5.5f){V3 n=l>.1f?m*(-1/l):v3(0,1,0);n.y+=.25f;bd=norm(bd+n*(.16f*(1.4f-tt)));}}}}
  float ty=atan2f(bd.x,bd.z),tp=asinf(clampf(bd.y,-1,1));float dy=wrapPi(ty-p.aimY),dp=tp-p.aimP;float mxr=3.6f*std::max(dt,1e-4f);in.yaw=clampf(dy*.22f,-mxr,mxr);in.pitch=clampf(dp*.22f,-mxr,mxr);
  float ang=acosf(clampf(dot(p.fwd(),bd),-1,1));Hit ah=city.ray(pos,norm(p.vel+v3(0,0,.01f)),sp*1.0f);in.thr=ang>.7f?-.5f:ang>.35f||ah.hit?.1f:1;if(ah.hit&&ah.t<sp*.45f)in.thr=-1;in.boost=ang<.16f&&!ah.hit&&p.boost>.25f&&len(tgt-pos)>120&&!fight;in.drift=ang>.75f&&sp>70&&!ah.hit;
  if(stT==ST_ESCAPE)in.boost=!ah.hit&&ang<.3f;
  // shooting: snap aim gently onto the target when it is in front
  if(target>=0||fight||heat>0){int bi=-1;float b=.88f;for(int i=0;i<(int)en.size();i++){auto&e=en[i];if(!e.alive||e.type>=E_RACER)continue;V3 d=e.pos-cam.pos;float L=len(d);if(L>420)continue;float c=dot(d*(1/L),p.aim());if(c>b){b=c;bi=i;}}if(bi>=0&&(fight||heat>0)){V3 d=norm(en[bi].pos-cam.pos);if(!ah.hit||ah.t>70){in.yaw=clampf(wrapPi(atan2f(d.x,d.z)-p.aimY)*.2f,-mxr,mxr);in.pitch=clampf((asinf(d.y)-p.aimP)*.2f,-mxr,mxr);}in.fire=target>=0;in.missile=fmodf(real,1.6f)<1.1f;}}
  if(p.od>=1&&(en.size()>1||fight))in.od=true;
  // stuck?  climb out
  static V3 last{};static float st=0,esc=0;st+=dt;if(st>2.5f){if(len(last-pos)<22&&countdown<=0&&dt>0)esc=1.6f;last=pos;st=0;}if(esc>0){esc-=dt;in.thr=-1;in.lift=1;in.yaw=mxr*.7f;in.pitch=clampf(.3f-p.aimP,-mxr,mxr);botStuck+=dt;}
  return in;}
