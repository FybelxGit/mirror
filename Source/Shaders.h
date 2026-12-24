// Desktop OpenGL 3.2. One unit is the radius of a lens at rest.
#pragma once
namespace mi::glsl
{
static const char* head = R"GLSL(#version 150
uniform float uT,uSep,uRad,uPx,uOffK,uBurst;uniform vec2 uKick,uFlow,uWave,uThere,uHear,uRes;uniform mat3 uR;uniform sampler2D uD;
const float TAU=6.2831853;
float fall(float a,float b,float x){return 1.-smoothstep(a,b,x);}
float h1(uint n){n=(n<<13U)^n;n=n*(n*n*15731U+789221U)+1376312589U;return float(n&0x7fffffffU)/2147483647.;}
float h21(vec2 p){vec3 q=fract(vec3(p.xyx)*.1031);q+=dot(q,q.yzx+33.33);return fract((q.x+q.y)*q.z);}
float ns(vec2 x){vec2 i=floor(x),f=fract(x);f=f*f*(3.-2.*f);return mix(mix(h21(i),h21(i+vec2(1,0)),f.x),mix(h21(i+vec2(0,1)),h21(i+vec2(1,1)),f.x),f.y);}
float fb(vec2 p){return ns(p)*.55+ns(p*2.1+7.)*.28+ns(p*4.3+3.)*.17;}
float cx(int k){return k==0?-uSep:uSep;}
float R1(int k){return uRad*(1.+.012*uKick[k]);}
// r: tone difference, + where the mix has more; g,b: what sounds just now, mix and reference
vec4 dat(float f){return texture(uD,vec2(clamp(f,0.,1.)*(63./64.)+.5/64.,.5));}
float more(int k,float f){float d=dat(f).r;return clamp(k==0?d:-d,0.,9.);}
float now(int k,float f){vec4 q=dat(f);return (k==0?q.g:q.b)*uThere[k];}
float ring(int k,float a){float d=abs(mod(a+1.5708+3.14159,TAU)-3.14159)-uWave[k];return exp(-d*d*9.);}
vec4 proj(vec3 p){p=uR*p;float w=(8.-p.z)/8.;return vec4(p.x*226./720.,p.y*226./450.+w*35./450.,-p.z/4.*w,w);}
)GLSL";
// ---------------------------------------------------------------- fibres: ribbons of light, as many as the card likes
static const char* fibre[2] { R"GLSL(
uniform int uS;uniform float uGain;out vec4 vC;out float vX;
void main(){int per=2*uS+2,id=gl_InstanceID*64+gl_VertexID/per,c=gl_VertexID%per;float t=float(c/2)/float(uS),sd=(c&1)==0?-1.:1.;
 uint u=uint(id)*7U+11U;int k=id&1;float a1=h1(u),a2=h1(u+1U),a3=h1(u+2U),a4=h1(u+3U),a5=h1(u+4U),ty=h1(u+5U);float sg=k==0?-1.:1.,R=R1(k),here=uThere[k];
 vec2 root,dir;float th,len,z0=0.,z1=0.,z2=0.,br,wd=1.;vec3 c0=vec3(1),c1=vec3(1);int kind;
 if(ty<.66){ // from the rim, outward and inward
  float a=a1*TAU,ca=cos(a),sa=sin(a),f=.5+.5*sa,out1=ca*sg,side=smoothstep(-.25,.45,out1);float n=now(k,f),d=more(k,f)/3.;d=d<1.?d:1.+.55*(d-1.);float cl=fb(vec2(a*22.+float(k)*9.,3.*float(k)+uT*.05)),fine=ns(vec2(a*90.,float(k)*5.)),pulse=ring(k,a)*uKick[k];
  root=vec2(cx(k)+R*ca,R*sa);
  if(ty<.36){kind=0;len=(.022+.05*n*n+.41*d*side*(.72+.5*n)+.10*pulse+.12*uBurst)*(.22+.95*a2)*(.5+.95*cl);dir=vec2(ca,sa);th=(.9+.5*cl+.35*sin(uT*.9+a*5.+cl*4.))*(sa>0.?-1.:1.)*sg;br=(.18+d*side*.50+.35*n*n+.7*pulse)*(.5+fine);z1=len*(a3-.25)*1.1;z2=len*(.5+.6*a4);c0=vec3(1.);c1=vec3(.30,.42,1.25);}
  else{kind=1;len=(.11+.52*pow(a2,2.6)*(.42+.55*d*side+.5*(1.-side))+.16*n*n+.12*pulse)*(.4+cl);dir=-vec2(ca,sa);th=.7*sg*(ns(vec2(a*3.+float(k)*5.,1.))-.2)+.30*sin(uT*.6+a*3.);br=(.40+.95*n*n+.8*pulse)*(.25+1.15*fine);z1=-.42*len;c0=vec3(1.1,1.03,.97);c1=vec3(1.05,.52,.24);}
 }else if(ty<.965){ // long threads in the bowl, along the pull between the two
  kind=2;float a=a1*TAU,r=sqrt(a2)*.985;vec2 q=r*vec2(cos(a),sin(a));root=vec2(cx(k),0)+R*q;float dk=fb(q*1.6+vec2(float(k)*7.+3.,uT*.045));float ma=smoothstep(.43,.68,dk+.07*(uFlow[k]-.4));vec2 w=vec2(cx(k),0)+q;
  float an=1.1*sin(q.y*2.2+float(k)*3.1*uOffK)+.5*sin(q.x*2.6)+1.7*(fb(w*.55+uT*.03)-.5)+.22*sin(uT*.5+w.x);vec2 q2=q+.3*vec2(cos(an),sin(an));float an2=1.1*sin(q2.y*2.2+float(k)*3.1*uOffK)+.5*sin(q2.x*2.6)+1.7*(fb((vec2(cx(k),0)+q2)*.55+uT*.03)-.5)+.22*sin(uT*.5+w.x);
  dir=vec2(cos(an),sin(an));th=clamp((an2-an)*1.6,-2.,2.);len=.34+.34*a4;float n=now(k,1.-r);br=ma*(.05+.24*a3)*(.42+1.7*n*n+.55*uKick[k]);z0=(a5-.5)*.16;float ti=fb(w*.9+9.);c0=c1=mix(vec3(.80,.88,1.22),vec3(1.22,.97,.76),ti);wd=.8;
 }else{ // what holds them together
  kind=3;k=id>>1&1;float q=k==0?1.:-1.,yv=sqrt(max(0.,uRad*uRad-uSep*uSep));float w=(.13+.4*a2)*clamp(uSep*1.5,0.,1.);root=vec2((a1-.5)*w*2.-w*.5,q*(yv+pow(a3,1.6)*.34));dir=vec2(1,0);len=w;th=0.;br=.15*uOffK*exp(-pow(a3,3.2)*2.5)*min(uThere.x,uThere.y);c0=c1=vec3(.62,.82,1.35);z0=(a4-.5)*.2;}
 vec3 P[2];for(int i=0;i<2;i++){float e=t+float(i)*.04,h=abs(th)<.01?.01:th;vec2 p=vec2(-dir.y,dir.x);vec2 x=root+len*(dir*sin(h*e)/h+p*(1.-cos(h*e))/h);if(kind==3)x.y-=sign(root.y)*(pow(x.x/.75,2.)*.18);vec2 q=(x-vec2(cx(k),0))/R;float r2=dot(q,q);float zb=kind==1||kind==2?-.34*max(0.,1.-r2)*R:0.;P[i]=vec3(x,z0*(1.-min(r2,1.)*.8)+z1*e+z2*e*e+zb);}
 vec2 q=(P[0].xy-vec2(cx(k),0))/R;float a0;if(kind==2)a0=sin(3.14159*t)*fall(.93,1.,length(q));else if(kind==3){vec2 l=P[0].xy-vec2(cx(0),0),r=P[0].xy-vec2(cx(1),0);a0=sin(3.14159*t)*smoothstep(.97,1.03,min(length(l),length(r))/uRad);}else a0=(1.-t)*(1.-t);
 vec4 A=proj(P[0]),B=proj(P[1]);vec2 e=(B.xy/B.w-A.xy/A.w)*uRes;float l=length(e);e=l>1e-5?e/l:vec2(1,0);float w=wd*uPx*(kind==2||kind==3?.62:mix(.85,.38,t))/A.w,ww=max(w,.55);A.xy+=vec2(-e.y,e.x)*sd*(ww+.5)*2./uRes*A.w;gl_Position=A;vX=sd*(ww+.5)/ww;
 float lit=kind==3?1.:uHear[k]*here;vec3 col=mix(c0,c1,kind<2?smoothstep(.05,.95,t):t);vC=vec4(col*br*a0*lit*(w/ww)*uGain,1.);if(br*lit<2e-4)gl_Position=vec4(9,9,9,1);}
)GLSL", R"GLSL(#version 150
in vec4 vC;in float vX;out vec4 o;void main(){float a=max(0.,1.-vX*vX);o=vec4(vC.rgb*a,1.);}
)GLSL" };
// ---------------------------------------------------------------- turned models: the scale, the glowing rim, the lens
static const char* solidV = R"GLSL(
in vec3 aP;in vec3 aN;uniform int uK;uniform float uZ;out vec3 vP,vN,vL;
void main(){vec3 p=aP*R1(uK);p.x+=cx(uK);p.z+=uZ;vP=uR*p;vN=uR*aN;vL=aP;gl_Position=proj(p);}
)GLSL";
static const char* metalF = R"GLSL(
in vec3 vP,vN,vL;uniform int uK;out vec4 o;
float line(float x,float w){float d=abs(x),e=fwidth(x);return 1.-smoothstep(w-e*.5,w+e,d);}
void main(){vec3 N=normalize(vN),V=normalize(vec3(0,0,8)-vP);float a=atan(vL.y,vL.x),r=length(vL.xy),f=.5+.5*sin(a);
 // the scale: thirds of an octave, longer at the edges of the six bands
 float ac=abs(cos(a)),px=max(fwidth(r),1e-5),sp=1./30.,m=(fract(f/sp)-.5)*sp*2./max(ac,.05),rin=smoothstep(1.050-px,1.050+px,r),rout=1.-smoothstep(1.064-px,1.064+px,r);
 float s=(1.-smoothstep(.0016-px*.5,.0016+px,abs(m)))*rin*rout*.75;float E[5]=float[5](.133,.272,.455,.666,.833);for(int i=0;i<5;i++)s*=smoothstep(.010,.014,abs(f-E[i])*2./max(ac,.05));for(int i=0;i<5;i++){float d=(f-E[i])*2./max(ac,.05);s=max(s,(1.-smoothstep(.0030-px*.5,.0030+px,abs(d)))*rin*(1.-smoothstep(1.080-px,1.080+px,r)));}s*=smoothstep(.12,.22,ac);
 vec3 Rf=reflect(-V,N);float brush=.75+.5*ns(vec2(a*2.,r*900.));float an=pow(max(0.,1.-abs(dot(normalize(vec3(-sin(a),cos(a),0.)),normalize(Rf+vec3(.0,.0,.8))))),3.);
 float box=smoothstep(.55,.9,Rf.y+.25*sin(uT*.23)+.3*Rf.x)*.55+.9*exp(-pow((Rf.x*.8+Rf.y*.35-.9*sin(uT*.17))/.10,2.))*.4;
 float n=now(uK,f);float glow=exp(-(r-1.)*26.)*(.9+2.*n*n+1.4*uKick[uK]*ring(uK,a));vec3 c=vec3(.004)+vec3(.30,.31,.34)*box*brush*.085+vec3(.018)*an*brush+vec3(.95,.93,.9)*glow*.10*max(.15,dot(N,normalize(vec3(-vL.xy,.25))*.5+vec3(0,0,.5)));
 float on=smoothstep(.0,.5,n);c=mix(c,vec3(.55,.56,.6)*(.30+1.8*on*on),s);o=vec4(c*mix(.35,1.,uThere[uK])*mix(.8,1.,uHear[uK]),1.);}
)GLSL";
static const char* rimF = R"GLSL(
in vec3 vP,vN,vL;uniform int uK;uniform float uLev;out vec4 o;
void main(){vec3 N=normalize(vN),V=normalize(vec3(0,0,8)-vP);float a=atan(vL.y,vL.x),f=.5+.5*sin(a),n=now(uK,f),nv=max(0.,dot(N,V));float fine=.6+.65*fb(vec2(a*42.,float(uK)))+.35*ns(vec2(a*260.,uT*.7));float e=(.55+1.9*n*n+1.8*uKick[uK]*ring(uK,a)+uBurst)*fine*(.35+.65*nv);
 float ghost=(1.-uThere[uK])*(.10+.05*sin(uT*1.3))*step(.35,fract(a*TAU*1.6));o=vec4(vec3(1.,.985,.96)*(e*uHear[uK]*uThere[uK]*1.5+ghost)*uLev,1.);}
)GLSL";
static const char* glassF = R"GLSL(
in vec3 vP,vN,vL;uniform int uK;uniform sampler2D uA,uS1;uniform float uAm;out vec4 o;
vec3 film(float x){return .5+.5*cos(TAU*(x*vec3(1.,1.18,1.42)+vec3(.0,.10,.22)));}
void main(){vec3 N=normalize(vN),V=normalize(vec3(0,0,8)-vP);vec2 uv=gl_FragCoord.xy/uRes;float r=length(vL.xy),nv=clamp(dot(N,V),0.,1.),fr=pow(1.-nv,3.);vec2 d=-N.xy*vec2(uRes.y/uRes.x,1.)*(.020+.050*r*r)*uAm;
 float ds=.10+.9*smoothstep(.55,1.,r);vec3 c=vec3(texture(uA,uv+d*(1.+.10*ds)).r,texture(uA,uv+d).g,texture(uA,uv+d*(1.-.12*ds)).b);vec3 soft=texture(uS1,uv+d).rgb;
 vec3 Rf=reflect(-V,N);float b1=exp(-pow((Rf.y-.42-.06*sin(uT*.2)+.25*Rf.x)/.05,2.))*fall(.1,.75,abs(Rf.x+.15)),b2=exp(-pow((Rf.x-.55-.10*sin(uT*.13+float(uK)))/.035,2.))*fall(.1,.6,abs(Rf.y+.1)),b3=exp(-pow((Rf.x*.8+Rf.y*.6+.62)/.10,2.));
 vec3 ir=film(1.6*nv+.35*r+.12*fb(vL.xy*2.+uT*.04)+uT*.01);float cover=fall(.97,1.,r);vec3 add=ir*(.030*b1+.024*b2+.012*b3)+ir*fr*.05*(.4+uFlow[uK])+soft*ir*.10*smoothstep(.3,1.,r);o=vec4(mix(texture(uA,uv).rgb,c*(1.-.10*fr)+add*uAm*mix(.3,1.,uThere[uK]),cover),1.);}
)GLSL";
static const char* dust[2] { R"GLSL(
out float vA,vB;float q1(float n){return fract(sin(n*91.7+1.7)*43758.5453);}
void main(){float k=float(gl_VertexID),s=q1(k);vec3 q=vec3(q1(k+.3),q1(k+.6),q1(k+.9)),T=vec3(q1(k+2.)-.5,q1(k+3.)*.5+.1,q1(k+4.)-.5)*(uT*.012+(uFlow.x+uFlow.y)*.0);q=fract(q+T);vec3 f=smoothstep(vec3(0),vec3(.12),q)*(vec3(1)-smoothstep(vec3(.88),vec3(1),q));vec3 p=(q-.5)*vec3(7.4,4.6,3.6)+vec3(0,0,.5);gl_Position=proj(p);float co=abs(p.z-.2);float sz=uPx*(1.1+1.4*s*s+9.*co*co*s);gl_PointSize=clamp(sz,1.,uPx*16.);
 float l=0.;for(int i=0;i<2;i++){float d=abs(length(p.xy-vec2(cx(i),0))-uRad);l+=(.25+uFlow[i]+uKick[i]*.8)*uThere[i]/(1.+d*d*22.);}vB=co;vA=f.x*f.y*f.z*(.03+l*.5)*(.5+.5*sin(uT*(.6+s)+k))/(1.+sz*sz/(uPx*uPx)*.12);}
)GLSL", R"GLSL(#version 150
in float vA,vB;out vec4 o;float fall(float a,float b,float x){return 1.-smoothstep(a,b,x);}
void main(){vec2 q=gl_PointCoord*2.-1.;float r=length(q),m=mix(exp(-r*r*4.),fall(.86,1.,r)*(.6+.4*smoothstep(.5,.95,r)),smoothstep(.3,.8,vB))*step(r,1.);o=vec4(vec3(1.,.985,.96)*m*vA,1.);}
)GLSL" };
// ---------------------------------------------------------------- the finish
static const char* quad = R"GLSL(#version 150
out vec2 v;void main(){v=vec2((gl_VertexID<<1)&2,gl_VertexID&2);gl_Position=vec4(v*2.-1.,0.,1.);}
)GLSL";
static const char* down = R"GLSL(#version 150
in vec2 v;uniform sampler2D uA;uniform vec2 uE;out vec4 o;void main(){vec3 c=texture(uA,v).rgb*.25;for(int i=0;i<4;i++)c+=.1875*texture(uA,v+uE*vec2(i<2?-1.:1.,(i&1)==0?-1.:1.)).rgb;o=vec4(min(c,vec3(12.)),1.);}
)GLSL";
static const char* blur = R"GLSL(#version 150
in vec2 v;uniform sampler2D uA;uniform vec2 uE;out vec4 o;void main(){vec3 c=vec3(0);float w=0.;for(int i=-5;i<=5;i++){float g=exp(-float(i*i)/9.);c+=texture(uA,v+uE*float(i)).rgb*g;w+=g;}o=vec4(c/w,1.);}
)GLSL";
static const char* copy = R"GLSL(#version 150
in vec2 v;uniform sampler2D uA;out vec4 o;void main(){o=vec4(texture(uA,v).rgb,1.);}
)GLSL";
static const char* finish = R"GLSL(#version 150
in vec2 v;uniform sampler2D uA,uB0,uB1,uB2,uB3,uB4;uniform float uT;uniform vec2 uRes;out vec4 o;
void main(){vec2 d=(v-.5);vec3 c=texture(uA,v).rgb;c+=texture(uB0,v).rgb*.10+texture(uB1,v).rgb*.10+texture(uB2,v).rgb*.075+texture(uB3,v).rgb*vec3(.045,.048,.058)+texture(uB4,v).rgb*vec3(.030,.034,.048);c=1.-exp(-c*1.4);float g=fract(sin(dot(gl_FragCoord.xy+fract(uT)*61.,vec2(12.9898,78.233)))*43758.5453)-.5;c+=g*(1.2/255.+.012*sqrt(max(c.g,0.)));o=vec4(c,1.);}
)GLSL";
}
