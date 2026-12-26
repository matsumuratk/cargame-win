in vec3 vW; in vec3 vN; in vec3 vL; flat in int vM; flat in vec4 vC; flat in vec4 vP; out vec4 o; layout(binding=0) uniform sampler2D uAds;
// kind in vP.w : 1 koi, 2 solid glow marker, 3 beam column, 4 billboard, 5 checkpoint gate, 6 shield
void main(){vec3 N=normalize(vN);vec3 V=normalize(vW-cam.xyz);float d=length(vW-cam.xyz);float fr=pow(1.-abs(dot(N,V)),1.6);vec3 c=vC.rgb;float a=0.;vec3 e;int k=int(vP.w+.5);
 float scan=.78+.22*sin(vW.y*2.4-TIME*7.);scan=mix(scan,.9,smoothstep(150.,600.,d));
 if(k==1){float fin=float(vM==9);vec2 q=vec2(atan(vL.x,vL.y)*3.2,vL.z*13.);q.x*=2.6;float row=floor(q.y);vec2 f=vec2(fract(q.x+.5*mod(row,2.))-.5,fract(q.y));float sc=smoothstep(.52,.40,length(f*vec2(1.,.8)));float edge=smoothstep(.34,.48,length(f*vec2(1.,.8)))*(1.-smoothstep(.15,.6,fwidth(vL.z*13.)));
   float pat=smoothstep(.48,.60,n2(vL.xz*vec2(7.,4.)+vP.x)+.12*n2(vL.xz*21.));vec3 body=mix(c,vec3(1.,.80,.62),pat*.45);
   e=body*(.16+1.05*fr+edge*.55+.10*sc);if(fin>.5){float ray=.5+.5*sin(vL.z*95.+vL.y*60.);e=c*(.18+.55*ray*ray+.25*fr);}
   if(vM==5)e=vec3(3.);float cut=step(.985,h11(floor(vW.y*.5)+floor(TIME*8.)));e*=scan*(1.-.7*cut);e*=.95;a=.30*(1.-fin*.6);}
 else if(k==2){e=c*(1.6+1.2*fr);a=.15;}
 else if(k==3){float h=vL.y;e=c*(.10+.5*fr)*smoothstep(1.,.0,h)*(.8+.2*sin(vW.y*.35-TIME*5.));}
 else if(k==4){vec2 q=vL.xy*.5+.5;int i=int(vP.x);vec2 cl=vec2(i%8,i/8);float g=step(.96,h11(floor(TIME*8.)+vP.x));q.x+=g*.05*(h11(floor(q.y*30.))-.5);vec3 t=texture(uAds,(cl+vec2(clamp(q.x,.01,.99),1.-clamp(q.y,.01,.99)))/vec2(8,4)).rgb;t*=t;float ed=smoothstep(0.,.06,min(min(q.x,1.-q.x),min(q.y,1.-q.y)));e=t*1.5*ed*(.75+.25*sin(vW.y*5.-TIME*4.))*(.65+.35*fr*0.+.35);a=0.;}
 else if(k==5){e=c*(2.2+1.5*sin(TIME*6.+atan(vL.y,vL.x)*6.));a=.2;}
 else {float bd=pow(.5+.5*sin(vL.z*16.-TIME*9.),12.);float rim=pow(1.-abs(dot(N,V)),3.2);e=c*(rim*2.2+.015+.22*bd*fr+.12*vP.z*(fr+.3));}
 float fogT=k==1||k==4?exp(-d*fogc.w*.75):exp(-d*.0003);e*=fogT;a*=fogT; if(k!=1&&k!=4)e*=smoothstep(2.,14.,d);
 if(cam.y>misc.y&&vW.y<misc.z){float k2=smoothstep(misc.y-10.,misc.z,vW.y);e*=k2;a*=k2;}
 o=vec4(e*vC.a,a*vC.a);}
