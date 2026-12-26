#include "game.h"
const int kStoryNeed[10]={0,0,1,1,2,3,3,4,5,5};
static V3 canalPt(float t,float y){float o=900+260*sinf(t*.0016f)+90*sinf(t*.0043f);return v3((t+o)*.70710678f,y,(o-t)*.70710678f);}
static V3 street(int i,int j,float y){return v3(city.lineX[i],y,city.lineZ[j]);}
static V3 mid(int i,int j,float y){return v3((city.lineX[i]+city.lineX[i+1])/2,y,city.lineZ[j]);}
static Step go(const char*g,V3 p,float time,std::vector<Line> d={},float rad=26){Step s;s.type=ST_GO;s.goal=g;s.pos=p;s.time=time;s.rad=rad;s.dlg=d;return s;}
static Step kill(const char*g,int kind,int n,std::vector<Line> d={}){Step s;s.type=ST_KILL;s.goal=g;s.kind=kind;s.n=n;s.dlg=d;return s;}
static Step esc(const char*g,float heat,std::vector<Line> d={}){Step s;s.type=ST_ESCAPE;s.goal=g;s.heat=heat;s.dlg=d;return s;}
static Step talk(std::vector<Line> d){Step s;s.type=ST_TALK;s.dlg=d;s.goal="通信中";return s;}
enum{MEI,KAG,KUR,DOC,SYS};
Mission storyMission(int i){
  Mission m;m.story=i;m.kind=0;m.client="メイ";
  switch(i){
  case 0:{m.title="雨天決行";m.sub="第一話";m.pay=600;m.start=mid(20,19,90);
    Step a=go("荷物を受け取れ",mid(23,20,110),0,{{MEI,"聞こえる、ツバメ？ 配車係のメイ。今夜から私があんたの目になる。"},{MEI,"光の柱が見える？ 最初の荷物はあそこ。矢印どおりに飛べばいい。"}});m.st.push_back(a);
    Step b=go("時間内に届けろ",mid(27,24,130),80,{{MEI,"荷物は確保。ここからは時計との勝負。"},{MEI,"クルマの脇をギリギリで抜けて。フローが溜まれば、もっと速く飛べる。"}});b.cargo=true;m.st.push_back(b);
    Step c=go("次の客へ急げ",mid(24,28,75),75,{{MEI,"いい腕。もう一件いける？"},{MEI,"曲がり角はドリフトで。離した瞬間に加速する。"}});c.cargo=true;m.st.push_back(c);
    Step d=esc("警察を振り切れ",1.6f,{{SYS,"警告：天蓋公社 保安局のスキャンを検知"},{MEI,"まずい、公社の警察だ！ 視界から消えて。ビルの陰か、水面スレスレ！"}});d.music="chase";m.st.push_back(d);
    m.st.push_back(talk({{MEI,"……撒いたね。初日にしては上出来。"},{MEI,"この街の雨、三十年止んでないんだって。雨の日しか飛ばない運び屋なら、一生食いっぱぐれないよ。"}}));break;}
  case 1:{m.title="青い回転灯";m.sub="第二話";m.pay=1000;m.start=mid(24,22,110);
    m.st.push_back(go("老人の荷物を受け取れ",mid(29,18,95),0,{{MEI,"依頼人は朝霧って爺さん。元・気象学者だってさ。"},{DOC,"ありがとう。それは種だ。決して、公社に渡さないでくれ。"}}));
    Step k=kill("保安ドローンを撃墜",E_DRONE,7,{{SYS,"保安局：積荷を検査する。停止せよ"},{MEI,"検査で済むわけない！ 左クリックで機関砲、右クリック長押しでミサイルをロック！"}});k.music="chase";k.cargo=true;m.st.push_back(k);
    Step d=esc("増援を振り切れ",2.4f,{{KUR,"保安長のクロガネだ。その荷を置いて去れ、運び屋。"},{MEI,"大物のお出ましね。逃げるよ！"}});d.music="chase";d.cargo=true;m.st.push_back(d);
    Step e=go("種を隠れ家に届けろ",mid(26,31,60),70,{{MEI,"今のうち！ 隠れ家のビーコンを出した。"}});e.cargo=true;m.st.push_back(e);
    m.st.push_back(talk({{DOC,"これは『晴れの種』。雨を降らせる炉を止める、たった一つの鍵だ。"},{MEI,"雨を……止める？"}}));break;}
  case 2:{m.title="環状零号線";m.sub="第三話";m.pay=1500;m.start=v3(RING_R,RING_Y+20,0);m.client="カグラ";
    Step r;r.type=ST_RACE;r.goal="カグラに勝て";r.n=1;r.music="race";for(int k=1;k<=16;k++){float a=k*2*PI/16;float rr=RING_R+(k%4==2?-0.f:0);r.pts.push_back(v3(cosf(a)*rr,RING_Y+(k%4==1?16:k%4==2?26:k%4==3?-16:18),sinf(a)*rr));}
    r.dlg={{KAG,"あんたが噂のツバメ？ 環状線で一番速いのは、このカグラ。"},{KAG,"私に勝ったら、公社の裏道を全部教えてあげる。"}};m.st.push_back(r);
    m.st.push_back(talk({{KAG,"……負けた！ はは、最高！ 約束は守るよ。"},{KAG,"天蓋タワーの冷却炉、四つある。あれが雨の正体。覚えときな。"}}));break;}
  case 3:{m.title="九龍の心臓";m.sub="第四話";m.pay=1800;V3 k=v3(-1500,0,1300);int ix,iz;city.nearestStreetX(k.x,&ix);city.nearestStreetZ(k.z,&iz);m.start=mid(ix+5,iz-3,100);
    m.st.push_back(go("移植用の心臓を受け取れ",mid(ix+3,iz-1,85),0,{{MEI,"今夜の荷物は、人の心臓。九龍層の子どもが待ってる。"},{MEI,"ぶつけたら終わり。丁寧に、でも急いで。"}}));
    Step a=go("九龍層へ。絶対にぶつけるな",mid(ix,iz+1,60),75);a.fragile=a.cargo=true;m.st.push_back(a);
    Step b=go("診療所が移動した。奥へ",mid(ix-3,iz+3,48),65,{{MEI,"待って、診療所が手入れを受けて動いた。もっと奥！"}});b.fragile=b.cargo=true;m.st.push_back(b);
    Step c=go("手術船に届けろ",mid(ix-1,iz+6,40),65,{{MEI,"見えた、路地の底の船！ 最後まで気を抜かないで。"}});c.fragile=c.cargo=true;m.st.push_back(c);
    m.st.push_back(talk({{MEI,"……手術、成功だって。"},{MEI,"あの子、生まれてから一度も太陽を見たことがないんだ。あんたも、私もだけど。"}}));break;}
  case 4:{m.title="黒い傘";m.sub="第五話";m.pay=2400;m.start=mid(9,24,120);
    Step c;c.type=ST_CONVOY;c.goal="輸送車を三台とも破壊しろ";c.n=3;c.time=200;c.music="chase";c.pts={street(10,24,118),street(10,14,118),street(6,14,118),street(6,26,118),street(12,26,118),street(12,20,118),street(4,20,118)};
    c.dlg={{KAG,"公社の輸送隊、通称『黒い傘』。雨に混ぜる鎮静剤を運んでる。"},{MEI,"雨に、薬……？ この街がずっとおとなしかったのは、そういうこと？"},{KAG,"全部落とすよ、ツバメ！"}};m.st.push_back(c);
    Step d=esc("離脱しろ",3.0f,{{KUR,"雨は秩序だ。貴様は、それを壊そうとしている。"}});d.music="chase";m.st.push_back(d);
    m.st.push_back(talk({{DOC,"やはり混ぜていたか。私が設計した雨は、そんなもののためではなかった。"}}));break;}
  case 5:{m.title="水底の声";m.sub="第六話";m.pay=2600;m.start=v3(1100,40,-900);{int a,b;city.nearestStreetX(m.start.x,&a);city.nearestStreetZ(m.start.z,&b);m.start=mid(a,b,40);
    Step c;c.type=ST_COLLECT;c.goal="記憶装置を回収（高度55m以下）";c.time=150;c.low=true;c.rad=17;for(int k=0;k<6;k++){int x=a+((k*2)%7)-1,z=b-1-((k*3)%8);x=std::clamp(x,18,32);z=std::clamp(z,1,15);c.pts.push_back(mid(x,z,14+(k%3)*9));}
    c.dlg={{DOC,"昔の観測所が水の底にある。炉の設計図は、そこの記憶装置に残っているはずだ。"},{MEI,"上空はレーダーの網。高度五十五メートルより下を飛んで。水面が味方よ。"}};m.st.push_back(c);
    Step e=go("設計図を持ち帰れ",mid(a+3,b+4,70),80,{{SYS,"記録音声：『この雨は、三十日で止む予定だ』"},{DOC,"……私の声だ。三十年前の。"}});e.cargo=true;m.st.push_back(e);}
    m.st.push_back(talk({{DOC,"大気汚染を洗い流す、三十日の雨。止める日を決めたのは私で、止めさせなかったのが公社だ。"}}));break;}
  case 6:{m.title="裏切りの空";m.sub="第七話";m.pay=3200;m.start=mid(25,26,140);
    m.st.push_back(go("隠れ家へ向かえ",mid(26,31,80),0,{{MEI,"ツバメ、隠れ家と連絡がつかない。急いで。"}}));
    Step k=kill("待ち伏せを切り抜けろ",E_COP,8,{{KUR,"種の在り処は掴んだ。運び屋、貴様の配車係は実に優秀だな。"},{MEI,"違う……回線を抜かれた。ごめん、私のせいだ！"}});k.music="boss";m.st.push_back(k);
    Step g=kill("重武装艇『夕立』を撃墜",E_GUNSHIP,1,{{SYS,"大型機接近。機体識別：制圧艇『夕立』"},{KAG,"遅れてごめん！ 右は任せて、でかいのをやりな！"}});g.music="boss";m.st.push_back(g);
    m.st.push_back(talk({{MEI,"……まだ私の声、聞いてくれる？"},{KAG,"当たり前でしょ。で、次はどこを壊す？"},{DOC,"塔だ。雲の上へ行こう。"}}));break;}
  case 7:{m.title="雲の上へ";m.sub="第八話";m.pay=3600;m.start=v3(0,120,520);
    for(int k=0;k<5;k++){float an=PI*.5f+(k+1)*PI*.5f;Step g=go(TextFormat("塔の外壁を螺旋に昇れ　%d / 5",k+1),v3(cosf(an)*185,250+k*130.f,sinf(an)*185),0,{},30);g.n=8;g.music="boss";if(k==0){g.heat=0;g.dlg={{DOC,"塔の外壁に沿って昇るんだ。砲台がある、螺旋を描いてかわせ。"},{KUR,"飛行制限高度だ。落とせ。"}};}if(k==3)g.dlg={{MEI,"雲が近い……計器が真っ白だよ！"}};m.st.push_back(g);}
    Step a;a.type=ST_ALT_;a.goal="雲を突き抜けろ（目標 990m）";a.pos=v3(150,1000,150);a.music="boss";m.st.push_back(a);
    Step b;b.type=ST_SURVIVE;b.goal="雲の上を飛べ";b.time=15;b.music="clouds";b.dlg={{MEI,"……ねえ。計器、壊れてない？ 雨が、止んでる。"},{DOC,"あれが月だよ、メイ。"},{MEI,"きれい……。ずっと、ここにあったんだ。"},{DOC,"ツバメが低く飛べば雨、高く飛べば晴れ。昔の人は、そう言った。"}};m.st.push_back(b);
    Step c;c.type=ST_COLLECT;c.goal="月明かりの輪をくぐれ";c.rad=26;c.music="clouds";for(int k=0;k<8;k++){float an=.8f+k*.55f;float r=430+90*sinf(k*1.7f);c.pts.push_back(v3(cosf(an)*r,1030+28*sinf(k*1.3f),sinf(an)*r));}c.dlg={{MEI,"ねえ、少しだけ寄り道しよう。今夜くらい、いいよね。"}};m.st.push_back(c);
    m.st.push_back(talk({{DOC,"炉は塔の外周に四つ。止めれば、この空が街に届く。"},{MEI,"……やろう。みんなに、月を見せたい。"}}));
    break;}
  case 8:{m.title="天蓋崩し";m.sub="第九話";m.pay=5000;m.start=v3(0,300,-560);
    Step a=kill("降雨炉を四基とも破壊しろ",E_FURNACE,4,{{DOC,"炉は四つ。青緑に光る冷却塔を撃て。"},{KAG,"街中の運び屋が囮になってる。みんな、あんたに賭けたんだ！"},{MEI,"行って、ツバメ。雨天決行！"}});a.music="boss";a.heat=3;m.st.push_back(a);
    Step d=esc("崩れる塔から離れろ",3.5f,{{SYS,"降雨炉、全基停止。予備制御に移行"},{KUR,"まだだ。『雷公』を出せ。街ごと沈めてやる。"}});d.music="chase";m.st.push_back(d);
    m.st.push_back(talk({{DOC,"雲の上に最後の制御機がいる。種を届けられるのは、そこだけだ。"}}));break;}
  default:{m.title="夜明け";m.sub="最終話";m.pay=10000;m.start=v3(420,300,-420);
    Step a;a.type=ST_ALT_;a.goal="雲を突き抜けろ";a.pos=v3(430,1010,-430);a.heat=0;a.music="boss";a.dlg={{MEI,"これが最後の配達。宛先は……この街ぜんぶ。"}};m.st.push_back(a);
    Step b=kill("天蓋守護機『雷公』を落とせ",E_BOSS,1,{{KUR,"雨が止めば人は空を見上げる。見上げれば、支配されていると気づく。"},{KAG,"上等じゃない。気づかせてやろうよ！"}});b.music="boss";m.st.push_back(b);
    Step c=go("晴れの種を塔の頂へ",v3(0,1540,0),0,{{DOC,"今だ。塔の頂へ、種を！"},{MEI,"届けて、ツバメ！"}},45);c.cargo=true;c.music="clouds";m.st.push_back(c);
    Step d;d.type=ST_DAWN;d.goal="";d.music="ending";m.st.push_back(d);break;}
  }
  return m;}
Mission sideJob(int kind,uint32_t seed){
  Rng r(seed);Mission m;m.kind=kind+1;int hard=std::min(sv.story,9);
  auto pad=[&](V3 from,float lo,float hi){V3 b=city.pads[0];for(int t=0;t<300;t++){V3 q=city.pads[r.i(0,(int)city.pads.size()-1)];float d=len(q-from);if(d>lo&&d<hi&&!city.sphere(q,9).hit)return q;b=q;}return b;};
  m.start=pad(G.p.pos,350,1500);static const char*cl[]={"屋台の親父","匿名","記憶ブローカー","夜勤の看護師","銀座のママ","修理工ゲン","無線局JX","古書店主"};m.client=cl[r.i(0,7)];float sp=80+hard*2.f;
  auto dist=[&](V3 a,V3 b){return fabsf(a.x-b.x)+fabsf(a.z-b.z)+fabsf(a.y-b.y);};
  if(kind==0){static const char*it[]={"出来たてのラーメン","徹夜明けの原稿","手書きのラブレター","冷凍マグロ一本","違法コピーの夢","誕生日ケーキ"};static const char*tt[]={"速達：麺がのびる前に","速達：締切まであと少し","速達：読まれない手紙","速達：溶ける前に","速達：夢の続き","速達：ろうそくは八本"};int k=r.i(0,5);m.title=tt[k];V3 d=pad(m.start,1300,2600);float t=dist(m.start,d)/sp+12;Step s=go("届けろ",d,t,{{MEI,std::string("荷物は")+it[k]+"。"+(k==0?"のびたら終わりだからね。":k==5?"揺らさないで……って言いたいけど、急いで。":"待ってる人がいるよ。")}});s.goal=std::string(it[k])+"を届けろ";s.cargo=true;m.st={s};m.pay=500+(int)(dist(m.start,d)*.32f)+hard*70;}
  else if(kind==1){m.title="連続配達：夜食ラッシュ";V3 a=m.start;int n=4+hard/3;for(int i=0;i<n;i++){V3 d=pad(a,420,1000);Step s=go(TextFormat("連続配達 %d / %d",i+1,n),d,dist(a,d)/sp+9);if(i==0)s.dlg={{MEI,"注文が重なった！ 止まらず一気に回って。着くたびに時間が延びる。"}};s.cargo=true;m.st.push_back(s);a=d;}m.pay=900+n*140+hard*90;}
  else if(kind==2){static const char*nm[]={"赤錆のジロー","双頭のミズチ","無灯火のサギ","百舌のオギン"};int k=r.i(0,3);m.title=std::string("賞金首：")+nm[k];Step s=kill("賞金首と手下を撃墜",E_GANG,5+hard/2,{{MEI,std::string(nm[k])+"の一味を捕捉。配達を襲う連中よ、遠慮はいらない。"}});s.goal=std::string(nm[k])+"の一味を撃墜";s.music="chase";m.st={s};m.pay=1000+hard*170;}
  else if(kind==3){m.title="密輸：雨傘の下";V3 d=pad(m.start,1200,2400);Step s=go("警察を避けて密輸品を届けろ",d,dist(m.start,d)/sp+35,{{MEI,"中身は聞かないで。もう手配は回ってる。飛ばして！"}});s.heat=2+std::min(hard,6)*.25f;s.music="chase";s.cargo=true;m.st={s};m.pay=1100+hard*190;}
  else{m.title="路上レース：濡れた王冠";int i,j;city.nearestStreetX(m.start.x,&i);city.nearestStreetZ(m.start.z,&j);m.start=street(i,j,110);Step s;s.type=ST_RACE;s.goal="一位でゴールしろ";s.n=3;s.music="race";int dx=i<17?1:-1,dz=j<17?1:-1;float y=110;int n=12+hard/2;int run=0;bool ax=r.c(.5f);for(int k=0;k<n;k++){if(run<=0){ax=!ax;run=r.i(1,3);}int ni=i+(ax?dx:0),nj=j+(ax?0:dz);if(ni<2||ni>32){dx=-dx;ni=i+dx;}if(nj<2||nj>32){dz=-dz;nj=j+dz;}if(city.blocked(city.lineX[ni],city.lineZ[nj])){ni=i;nj=j;if(ax)dx=-dx;else dz=-dz;ni=i+(ax?dx:0);nj=j+(ax?0:dz);}i=ni;j=nj;run--;y=clampf(y+r.r(-45,45),45,230);s.pts.push_back(street(i,j,y));}
    s.dlg={{KAG,"いいところに来た。王冠を獲る気、ある？"}};m.st={s};m.pay=1200+hard*180;}
  return m;}
