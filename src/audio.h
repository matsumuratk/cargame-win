#pragma once
#include "common.h"
enum Sfx{S_SHOT,S_ESHOT,S_HIT,S_EXPL,S_EXPL_BIG,S_MISSILE,S_LOCK,S_LOCKED,S_WARN,S_NEAR,S_NEAR2,S_BOOST,S_DRIFTGO,S_CRASH,S_SCRAPE,S_FLOWUP,S_FLOWBREAK,S_CASH,S_PICK,S_DELIVER,S_GATE,S_COUNT3,S_GO,S_UI,S_UIOK,S_UIBAD,S_RADIO,S_BLIP,S_THUNDER,S_THUNDER2,S_OD,S_ODEND,S_SHARD,S_FAIL,S_WIN,S_SHIELD,S_UPGRADE,S_HORN,S_SPLASH,S_CLOUD,SFX_COUNT};
extern const char*kSfxName[SFX_COUNT];
struct Audio{
  float volM=.7f,volS=.9f; bool ok=false;
  // continuous state driven by the game
  float speed=0,thr=0,boost=0,drift=0,siren=0,rain=1,wind=0,slow=1,duck=0,muffle=0; V3 lis{},lisR{1,0,0};
  void init(bool device); void play(int id,float vol=1,float pitch=1,float pan=0); void at(int id,V3 p,float vol=1,float pitch=1,float ref=60);
  void music(const char*name,float fade=1.5f,bool loop=true); void mix(float*out,int frames); void close(); std::string cur; float mix_slow()const{return .45f+.55f*clampf(slow,0,1);} static float mixf(float a,float b,float t){return a+(b-a)*t;}
};
extern Audio A;
