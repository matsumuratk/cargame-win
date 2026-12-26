layout(std140,binding=0) uniform Frame{
 mat4 VP; mat4 invVP; mat4 prevVP; mat4 VPnj;
 vec4 cam;      // xyz, time
 vec4 camF; vec4 camR; vec4 camU;
 vec4 volMin; vec4 volSize;
 vec4 res;      // w,h,1/w,1/h (internal)
 vec4 env;      // rain, dawn, flash, frame
 vec4 fogc;     // rgb, density
 vec4 camV;     // camera velocity, fov tan
 vec4 car;      // player pos, headlight power
 vec4 carF;     // player forward, overdrive
 vec4 fx;       // boost, speed01, damage, exposure
 vec4 misc;     // nLights, cloudLo, cloudHi, tower state(rain furnaces alive)
};
#define TIME cam.w
#define RAIN env.x
#define DAWN env.y
#define FLASH env.z
float h11(float n){return fract(sin(n*12.9898)*43758.5453);}
float h21(vec2 p){vec3 q=fract(vec3(p.xyx)*.1031);q+=dot(q,q.yzx+33.33);return fract((q.x+q.y)*q.z);}
vec3 h33(vec3 p){p=fract(p*vec3(.1031,.1030,.0973));p+=dot(p,p.yxz+33.33);return fract((p.xxy+p.yxx)*p.zyx);}
float n2(vec2 p){vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);return mix(mix(h21(i),h21(i+vec2(1,0)),f.x),mix(h21(i+vec2(0,1)),h21(i+vec2(1,1)),f.x),f.y);}
float ign(vec2 p){return fract(52.9829189*fract(dot(p,vec2(.06711056,.00583715))));}
const vec3 SUN=normalize(vec3(.55,.13,.62));
const vec3 MOON=normalize(vec3(-.42,.34,.70));
