layout(binding=9) uniform sampler3D uNoise;
float cloudN(vec3 p){return texture(uNoise,p).r;}
vec3 stars(vec3 d){vec3 a=abs(d);vec2 uv=a.y>a.x&&a.y>a.z?d.xz/a.y:(a.x>a.z?d.zy/a.x:d.xy/a.z);uv=uv*150.;vec2 i=floor(uv),f=fract(uv)-.5;float r=h21(i+d.y*0.);vec2 o=(vec2(h21(i+7.),h21(i+13.))-.5)*.7;float s=step(.93,r)*smoothstep(.10,.0,length(f-o))*(.4+3.*pow(h21(i+3.),6.));
 float b=exp(-pow(dot(d,normalize(vec3(.8,.35,-.5)))*3.,2.));float mw=b*(.35+.65*n2(uv*.05))*n2(uv*.11);return s*vec3(.85,.93,1.)+mw*vec3(.05,.07,.13);}
// sky colour as seen from above (or without) the cloud layer
vec3 skyTop(vec3 d){
 vec3 night=mix(vec3(.012,.025,.055),vec3(.002,.005,.016),smoothstep(-.05,.6,d.y));
 float m=dot(d,MOON);float r=.0052;vec3 c=night;c+=stars(d)*(1.-DAWN)*smoothstep(-.02,.15,d.y);
 float ang=sqrt(max(0.,2.*(1.-m)));float R=.085;if(ang<R){vec3 t=normalize(cross(vec3(0,1,0),MOON)),b=cross(MOON,t);vec2 q=vec2(dot(d,t),dot(d,b))/R;float z=sqrt(max(0.,1.-dot(q,q)));vec2 sp=q*(1.+.25*(1.-z));
   float cr=.55+.45*n2(sp*3.1+4.);cr*=.75+.25*n2(sp*9.);cr*=.86+.14*n2(sp*31.);cr*=1.-.45*smoothstep(.5,.62,n2(sp*2.1+9.));float edge=smoothstep(1.,.965,length(q));c=mix(c,vec3(.92,.97,1.08)*cr*1.05*(.5+.5*z),edge*(1.-DAWN*.85));}
 c+=vec3(.35,.5,.8)*(exp(-ang*6.)*.07+exp(-ang*20.)*.18)*(1.-DAWN);
 if(DAWN>0.){float s=max(dot(d,SUN),0.);vec3 dc=mix(vec3(1.05,.46,.20),vec3(.13,.27,.55),smoothstep(-.03,.42,d.y));dc=mix(dc,vec3(1.25,.72,.36),pow(s,6.)*.7);dc+=vec3(9.,5.,2.4)*smoothstep(.9993,.9997,s)+vec3(1.,.5,.2)*pow(s,120.)*1.2;c=mix(c,dc,DAWN);}
 return c;}
// underside of the rain ceiling as seen from the city
vec3 skyUnder(vec3 d,vec3 o){float t=(misc.y-o.y)/max(d.y,.03);vec2 p=(o.xz+d.xz*t);float n=cloudN(vec3(p*.00023,TIME*.004))*.6+cloudN(vec3(p*.0009,TIME*.01))*.4;float r=length(p);
 vec3 glow=mix(vec3(.030,.072,.085),vec3(.075,.045,.075),smoothstep(.3,.75,cloudN(vec3(p*.00012,.3))));glow=mix(glow,vec3(.02,.05,.06),smoothstep(1500.,6000.,r));vec3 c=glow*(.25+n*1.1);
 c+=FLASH*vec3(.6,.75,1.)*(.2+n)*exp(-abs(n-.5)*3.);
 return mix(fogc.rgb,c,smoothstep(.0,.35,d.y));}
