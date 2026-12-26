#include "audio.h"
#define STB_VORBIS_HEADER_ONLY
#include "external/stb_vorbis.c"
#include <mutex>
Audio A;
const char*kSfxName[SFX_COUNT]={"shot","eshot","hit","expl","expl_big","missile","lock","locked","warn","near","near2","boost","driftgo","crash","scrape","flowup","flowbreak","cash","pick","deliver","gate","count3","go","ui","uiok","uibad","radio","blip","thunder","thunder2","od","odend","shard","fail","win","shield","upgrade","horn","splash","cloud"};
struct Buf{std::vector<float> d;};static Buf bank[SFX_COUNT];enum{L_RAIN,L_ENG,L_TURB,L_BOOST,L_WIND,L_DRIFT,L_SIREN,L_N};static Buf loops[L_N];static double lpos[L_N];static float lv[L_N],lp[L_N]={1,1,1,1,1,1,1};
struct Voice{int id=-1;double pos=0;float v=0,p=1,l=0,r=0;};static Voice vo[40];static std::mutex mx;
struct Song{stb_vorbis*v=nullptr;std::string n;float vol=0,target=0,rate=1;bool loop=true;float buf[2048*2];int have=0,at=0;};static Song song[2];static int curS=0;static AudioStream st;static float lpL=0,lpR=0,limG=1,duckS=0,muf=0;
static void loadW(const std::string&n,Buf&b){Wave w=LoadWave(P("data/audio/"+n+".wav").c_str());if(!w.data){logf("sfx missing %s",n.c_str());b.d={0,0};return;}WaveFormat(&w,48000,32,1);b.d.assign((float*)w.data,(float*)w.data+w.frameCount);UnloadWave(w);}
static void cb(void*o,unsigned n){A.mix((float*)o,n);}
void Audio::init(bool dev){for(int i=0;i<SFX_COUNT;i++)loadW(kSfxName[i],bank[i]);const char*ln[]={"rain","engine","turbine","boost","wind","drift","siren"};for(int i=0;i<L_N;i++)loadW(std::string("loop_")+ln[i],loops[i]);
  if(dev){InitAudioDevice();if(IsAudioDeviceReady()){SetAudioStreamBufferSizeDefault(1024);st=LoadAudioStream(48000,32,2);SetAudioStreamCallback(st,cb);PlayAudioStream(st);ok=true;}else logf("no audio device");}}
void Audio::close(){if(ok){UnloadAudioStream(st);CloseAudioDevice();ok=false;}}
void Audio::play(int id,float v,float p,float pan){std::lock_guard<std::mutex> g(mx);int b=0;double far_=-1;for(int i=0;i<40;i++){if(vo[i].id<0){b=i;break;}double k=vo[i].pos/bank[vo[i].id].d.size();if(k>far_){far_=k;b=i;}}pan=clampf(pan,-1,1);vo[b]={id,0,v,p,sqrtf(.5f*(1-pan)),sqrtf(.5f*(1+pan))};}
void Audio::at(int id,V3 p,float v,float pi,float ref){V3 d=p-lis;float L=len(d);float a=ref/(ref+L);a*=a*1.6f;if(a>1)a=1;if(a<.004f)return;play(id,v*a,pi,L>2?dot(d,lisR)/L*.8f:0);}
void Audio::music(const char*n,float,bool lp){if(cur==n)return;cur=n;std::lock_guard<std::mutex> g(mx);int k=curS^1;if(song[k].v)stb_vorbis_close(song[k].v);int e;std::string f=P(std::string("data/music/")+n+".ogg");song[k].v=stb_vorbis_open_filename(f.c_str(),&e,nullptr);if(!song[k].v)logf("music missing %s",n);song[k].n=n;song[k].vol=0;song[k].target=1;song[k].loop=lp;song[k].have=song[k].at=0;if(song[k].v)song[k].rate=stb_vorbis_get_info(song[k].v).sample_rate/48000.f;song[curS].target=0;curS=k;}
void Audio::mix(float*o,int n){std::lock_guard<std::mutex> g(mx);memset(o,0,n*8);
  float s=clampf(speed/190,0,1.2f),dt=n/48000.f;float tv[L_N]={.30f*rain,(.10f+.16f*thr+.08f*s)*(speed>1?1:0),(.02f+.075f*s*s)*(speed>1?1:0),.42f*boost,.05f+.36f*wind*wind,.22f*drift,.17f*siren},tp[L_N]={1,.62f+s*.95f+boost*.25f,.45f+s*1.05f,.8f+.3f*s,.7f+.7f*wind,.8f+.4f*drift,1};
  for(int i=0;i<L_N;i++){float v0=lv[i],k=1-expf(-dt*(i==L_ENG||i==L_TURB?12:7)),v1=v0+(tv[i]*volS-v0)*k,p1=lp[i]+(tp[i]*mix_slow()-lp[i])*k;auto&d=loops[i].d;double N=(double)d.size();double q=lpos[i],stp=p1;for(int f=0;f<n;f++){float v=v0+(v1-v0)*f/n;int a=(int)q;float x=d[a]+(d[(a+1)%(int)N]-d[a])*(float)(q-a);double q2=q+N*.37;if(q2>=N)q2-=N;float y=i==L_ENG||i==L_SIREN?x:d[(int)q2];o[f*2]+=x*v;o[f*2+1]+=y*v;q+=stp;if(q>=N)q-=N;}lpos[i]=q;lv[i]=v1;lp[i]=p1;}
  for(auto&v:vo)if(v.id>=0){auto&d=bank[v.id].d;double rate=v.p*(v.id==S_UI||v.id==S_UIOK?1:mix_slow());for(int f=0;f<n;f++){int a=(int)v.pos;if(a+1>=(int)d.size()){v.id=-1;break;}float x=(d[a]+(d[a+1]-d[a])*(float)(v.pos-a))*v.v*volS*.85f;o[f*2]+=x*v.l;o[f*2+1]+=x*v.r;v.pos+=rate;}}
  muf+=(muffle-muf)*(1-expf(-dt*6));duckS+=(duck-duckS)*(1-expf(-dt*5));
  static std::vector<float> m;m.assign(n*2,0);for(int k=0;k<2;k++){Song&q=song[k];if(!q.v)continue;for(int f=0;f<n;f++){q.vol+=(q.target-q.vol)*(q.target>0?.00003f:.00005f);if(q.at>=q.have){q.have=stb_vorbis_get_samples_float_interleaved(q.v,2,q.buf,2048*2);q.at=0;if(q.have==0){if(q.loop){stb_vorbis_seek_start(q.v);q.have=stb_vorbis_get_samples_float_interleaved(q.v,2,q.buf,2048*2);}if(q.have==0)break;}}m[f*2]+=q.buf[q.at*2]*q.vol;m[f*2+1]+=q.buf[q.at*2+1]*q.vol;q.at++;}if(q.target==0&&q.vol<.002f){stb_vorbis_close(q.v);q.v=nullptr;}}
  float cut=mixf(.95f,.045f,std::max(muf,(1-mix_slow())*.85f)),mv=volM*.62f*(1-duckS*.5f);for(int f=0;f<n;f++){lpL+=(m[f*2]-lpL)*cut;lpR+=(m[f*2+1]-lpR)*cut;o[f*2]+=lpL*mv;o[f*2+1]+=lpR*mv;
    float pk=std::max(fabsf(o[f*2]),fabsf(o[f*2+1]))*limG;if(pk>.89f)limG*=.89f/pk;else limG+=(1-limG)*.00004f;o[f*2]=clampf(o[f*2]*limG,-1,1);o[f*2+1]=clampf(o[f*2+1]*limG,-1,1);}}
