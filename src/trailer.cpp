// Captures the trailer from the running game, one shot per process:  --trailer <dir> <shot> <w> <h> [preview]
// Everything on screen is the game itself; the autopilot used in play-tests does the driving.
#include "game.h"
struct Take{const char*name;int story,step,job;float skip,len;int cam;bool hud;const char*cap;};
// cam 0 game camera, 1 ahead looking back, 2 side tracking, 3 title ring view, 4 above the clouds, 5 dawn
static const Take T[]={
 {"moon",-1,0,-1,.6f,3.43f,4,false,"雲の上には、月がある。"},
 {"city",-1,0,-1,8.f,3.43f,3,false,"この街の雨は、三十年止んでいない。"},
 {"front",0,1,-1,3.5f,3.43f,1,false,"雨の日しか飛ばない、運び屋がいる。"},
 {"rush",0,1,-1,13.5f,3.43f,0,true,""},
 {"side",0,2,-1,4.f,1.715f,2,false,""},
 {"chase",1,2,-1,4.f,1.715f,0,true,""},
 {"race",2,0,-1,6.8f,3.43f,0,true,""},
 {"water",5,0,-1,8.f,1.715f,0,true,""},
 {"convoy",4,0,-1,14.f,3.43f,0,true,""},
 {"gunship",6,2,-1,25.f,3.43f,0,true,""},
 {"climb",7,3,-1,3.6f,1.715f,0,true,""},
 {"boss",9,1,-1,5.f,3.43f,0,true,""},
 {"dawn",9,3,-1,3.f,3.43f,5,false,"「届けて、ツバメ！」"},
 {"logo",-1,0,-1,20.f,3.43f,3,false,"*"}};
int runTrailer(const std::string&a,int W,int H){
  std::string dir=a.substr(0,a.find('|'));std::string rest=a.substr(a.find('|')+1);int id=0;float skip=-1;sscanf(rest.c_str(),"%d,%f",&id,&skip);bool pre=W<1000;Take t=T[id];if(skip>=0)t.skip=skip;const float dt=1/60.f;
  G.bot=true;sv=Save();sv.story=std::max(0,t.story);sv.jobs=9;sv.cleared=false;sv.money=12840;for(int&u:sv.up)u=std::min(5,1+std::max(0,t.story)/2);sv.shake=true;A.volM=0;A.volS=.9f;SetRandomSeed(11);G.init();G.newGame();G.mode=MD_FLY;G.tut=9;R.resize(W,H);RenderTexture2D rt=LoadRenderTexture(W,H);
  if(t.story>=0){Mission m=storyMission(t.story);G.p.pos=m.start;if(t.step>0&&m.st[t.step-1].type==ST_GO)G.p.pos=m.st[t.step-1].pos;for(int i=0;i<30&&city.sphere(G.p.pos,8).hit;i++)G.p.pos.y+=6;if(t.story==9&&t.step>=1)G.p.pos=v3(300,1080,-300);if(t.story==7)G.p.pos=v3(185,520,0);G.startMission(m);if(t.step>0)G.beginStep(t.step);bool h;V3 o=G.objective(h);if(h){V3 d=norm(o-G.p.pos);G.p.yaw=G.p.aimY=atan2f(d.x,d.z);}G.p.vel=G.p.fwd()*80;G.p.od=t.story==4||t.story==6?.96f:.3f;G.p.flow=t.cam==0?3.4f:0;G.camSnap=true;}
  if(t.cam==3)G.mode=MD_TITLE;if(t.cam==4){G.mode=MD_INTRO;G.introT=0;}if(t.cam==5)G.p.pos=v3(-760,1130,-1150);
  int fr=(int)(t.len*60+.5f),sk=(int)(t.skip*60);std::vector<float> au;std::vector<short> pcm;FILE*ff=nullptr;std::string base=dir+"/"+TextFormat("%02d_",id)+t.name;std::string ffm=P(".toolchain/ff/ffmpeg.exe");
  if(!pre){std::string c="\"\""+ffm+"\" -v error -y -f rawvideo -pix_fmt rgba -s "+std::to_string(W)+"x"+std::to_string(H)+" -r 60 -i - -vf vflip -c:v libx264 -preset veryfast -crf 12 -pix_fmt yuv420p \""+base+".mp4\"\"";ff=_popen(c.c_str(),"wb");if(!ff)return 1;}
  if(t.cam==3)G.real=t.skip;
  for(int i=-sk;i<fr;i++){
    if(t.cam==4&&i<-90)continue;if(t.cam==5)G.stepT=1;
    Input in=G.mode==MD_FLY?G.botInput():Input();if(t.cam==5){in=Input();in.thr=.6f;V3 d=norm(v3(330,1190,140)-G.p.pos);in.yaw=wrapPi(atan2f(d.x,d.z)-G.p.aimY)*.1f;in.pitch=-G.p.aimP*.1f;G.fp.dawn=std::max(G.fp.dawn,.55f+.12f*std::max(0,i)/60.f);}
    if(G.dlg.size()&&(t.cam||pre==false)&&t.cam!=0)G.dlg.clear();G.update(in,dt);if(G.mode==MD_FAIL)G.retry();
    if(i==0&&*t.cap=='*')A.play(S_THUNDER,1,.85f);if(i==4&&*t.cap=='*')A.play(S_EXPL_BIG,.8f,.7f);
    au.assign(1600,0);A.mix(au.data(),800);
    if(t.cam==1||t.cam==2){V3 f=G.p.fwd(),r=norm(cross(v3(0,1,0),f));float u=(i+sk)*dt;V3 off=t.cam==1?f*(11.5f-.5f*sinf(u*.5f))+r*(3.6f*sinf(u*.45f+.6f))+v3(0,1.1f,0):r*7.6f+f*(2.5f-1.6f*sinf(u*.8f))+v3(0,.7f,0);V3 c=G.p.pos+off;Hit h=city.sphere(c,1);if(h.hit)c+=h.n*h.t;G.cam.pos=c;G.cam.fwd=norm(G.p.pos+f*(t.cam==1?-2.f:1.5f)+v3(0,.7f,0)-c);G.cam.up=v3(0,1,0);G.cam.fov=t.cam==1?52:58;G.p.fwd();}
    if(i<-40)continue;
    G.hudOff=!t.hud;G.toastT=t.hud&&G.toast=="オーバードライブ"?G.toastT:0;G.areaT=0;G.draw();R.render(G.cam,G.fp,G.time,dt,W,H,rt.id);
    if(i<0)continue;BeginTextureMode(rt);Mode md=G.mode;if(t.hud)uiDraw(W,H);else uiCaption(W,H,t.cap,(i+.5f)*dt,t.len);EndTextureMode();G.mode=md;
    if(pre){if(i%30==15){Image im=LoadImageFromTexture(rt.texture);ImageFlipVertical(&im);ExportImage(im,TextFormat("%s_%03d.png",base.c_str(),i));UnloadImage(im);}}
    else{Image im=LoadImageFromTexture(rt.texture);fwrite(im.data,1,(size_t)W*H*4,ff);UnloadImage(im);for(float v:au)pcm.push_back((short)(clampf(v,-1,1)*32767));}
  }
  if(ff)_pclose(ff);if(!pre){FILE*w=fopen((base+".pcm").c_str(),"wb");fwrite(pcm.data(),2,pcm.size(),w);fclose(w);}return 0;}
