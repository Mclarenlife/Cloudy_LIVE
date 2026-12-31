// Linear screen coordinates, with a common horizon across the LED panels.
export const vertex = `
varying vec2 v;
void main(){
  v=uv;
  gl_Position=projectionMatrix*modelViewMatrix*vec4(position,1.);
}`
export const noise = `
float hash(vec2 p) {
  vec3 q=fract(p.xyx*vec3(.1031,.1030,.0973));
  q+=dot(q,q.yzx+33.33);
  return fract((q.x+q.y)*q.z);
}
float noise(vec2 p){
  vec2 i=floor(p), f=fract(p);
  f=f*f*(3.-2.*f);
  return mix(mix(hash(i),hash(i+vec2(1,0)),f.x),
             mix(hash(i+vec2(0,1)),hash(i+1.),f.x),f.y);
}
float fbm(vec2 p){
  float s=.0, a=.53;
  for(int i=0;i<5;i++){s+=a*noise(p);p=mat2(1.65,-1.25,1.25,1.65)*p+3.1;a*=.5;}
  return s;
}
vec3 shift(vec3 c,float a){
  vec3 k=vec3(.57735);
  a*=6.283;
  return clamp(c*cos(a)+cross(k,c)*sin(a)+k*dot(k,c)*(1.-cos(a)),0.,1.);
}`
export const led =
  noise +
  `
varying vec2 v;
uniform float t,hue,energy,hit,aspect,off,side,timbre,seed,low,high;
void main(){
  vec2 p=vec2((v.x-.5)*aspect+off,v.y-.27);
  float x=p.x;
  float y=abs(p.y);
  float river=step(p.y,0.);
  float ripples=noise(vec2(x*42.,y*330.-t*2.));
  x+=river*(ripples-.5)*(.12+.65*y);
  y+=river*.02*ripples;
  vec2 s=vec2(x,y-.205);
  float r=length(s);
  vec3 c=mix(vec3(1.,.145,.37),vec3(.12,.018,.39),smoothstep(.0,.65,y));
  c+=vec3(.46,.11,.06)*exp(-r*1.9);
  float clouds=fbm(vec2(x*2.+t*.016,y*7.));
  c+=vec3(.6,.14,.32)*(clouds-.46);
  c+=vec3(.35,.23,.32)*pow(max(0.,1.-r),5.);
  float size=.227+.047*timbre+.007*hit+.023*energy;
  float angle=atan(s.y,s.x);
  float petals=3.+floor(seed*2.);
  float radius=r+.015*low*sin(petals*angle+t*.7)+.009*high*cos(angle*29.-t);
  float ring=abs(fract((radius-size)*11.-t*.26)-.5);
  c+=vec3(.49,.22,.51)*exp(-ring*19.)*exp(-5.*abs(r-size))*energy;
  float veil=sin(5.*x+t*.3+seed)+cos(11.*x+seed+.14*t);
  c+=vec3(.24,.08,.42)*exp(-8.*abs(y-.42-.14*veil))*high;
  float band=smoothstep(.04,.058,y+.018)+step(.4,fract(y*25.-t*.07))*.8;
  float disc=(1.-smoothstep(size-.002,size+.002,r))*clamp(band+smoothstep(.05,.27,y),0.,1.);
  vec3 sun=mix(vec3(1.,.31,.12),vec3(1.,1.,.82),smoothstep(.0,.46,y));
  c=mix(c,sun,disc);
  c+=.52*vec3(1.,.44,.08)*exp(-20.*abs(r-size));
  float star=hash(floor(vec2(x,y)*120.));
  c+=step(.996,star)*smoothstep(.25,.48,y)*(.4+.25*sin(star*6294.+t));
  for(int i=0;i<4;i++){
    float fi=float(i);
    float u=abs(x)+fi*2.53+.008*t*(1.+fi);
    float h=(.05+smoothstep(.09,.81,abs(x))*(.47+.05*sin(x*3.+t*.1)))*(.91-.15*fi);
    h*=.22+1.12*fbm(vec2(u*4.,fi*7.));
    h+=.025*(3.-fi);
    vec3 ridge=mix(vec3(.65,.13,.47),vec3(.035,.012,.145),fi*.32);
    ridge+=exp(-abs(h-y)*28.)*vec3(.24,.025,.08);
    ridge+=.09*noise(vec2(x*56.-y*50.,y*22.));
    c=mix(c,ridge,1.-smoothstep(h,h+.002,y));
  }
  if(p.y<0.){
    c=mix(c,vec3(.095,.012,.25),.4+y);
    c+=vec3(1.,.29,.2)*smoothstep(.38,.76,ripples)*exp(-abs(x)*6.);
    c+=.26*ripples*vec3(.8,.16,.44);
  }
  c+=vec3(1.,.22,.22)*.27*exp(-y*21.);
  c*=.95+.05*cos(v.y*920.);
  gl_FragColor=vec4(shift(c,hue)*(.93+.09*energy+.12*hit),1.);
}`
export const sky =
  noise +
  `
varying vec2 v;
uniform float t, hue;
void main(){
  vec2 p=(v-.5)*vec2(2.3,1.);
  float m=fbm(p*7.+vec2(.013*t,0.));
  float a=exp(-length(p*vec2(2.1,4.8))*2.3);
  vec3 col=vec3(.009,.009,.035)+vec3(.28,.036,.47)*(m+.3)*a;
  col+=vec3(.14,.06,.42)*m*exp(-abs(p.y)*10.);
  float star=hash(floor(p*340.));
  col+=step(.997,star)*(.08+.4*hash(floor(p*340.)+43.))*(.7+.28*sin(t+star*7234.));
  gl_FragColor=vec4(shift(col,hue),1.);
}`
export const fog =
  noise +
  `
varying vec2 v;
uniform float t,hue,energy;
void main(){
  vec2 p=v*2.-1.;
  float n=fbm(vec2(p.x*5.-.07*t,p.y*2.+.07*t));
  float a=smoothstep(.22,.78,n)*(1.-smoothstep(.15,1.,length(p)));
  gl_FragColor=vec4(shift(mix(vec3(.25,.08,.95),vec3(1.,.19,.58),n),hue),a*(.32+energy*.33));
}`
export const deck =
  noise +
  `
varying vec2 v;
uniform float t,hue,energy,hit,width;
void main(){
  float x=abs(v.x-.5)*width;
  float d=1.-v.y;
  float grain=noise(vec2(x*5.,v.y*260.+t*.05));
  float l=exp(-x*.55)+.23*pow(max(0.,cos(x*2.2)),8.)+.14;
  vec3 c=vec3(.052,.025,.14)+vec3(1.,.16,.41)*l*(.13+grain*.59)*(.55+energy*.32+hit*.26);
  c+=vec3(.34,.08,.52)*pow(grain,3.)*.48;
  c*=.58+.42*d;
  c*=.76+.24*smoothstep(.0,.02,fract(v.y*12.));
  gl_FragColor=vec4(shift(c,hue),1.);
}`
export const shaft = `
varying vec2 v;
varying vec3 rgb;
void main(){
  float d=abs(2.*v.x-1.);
  float a=(exp(-d*d*7.)+.16*exp(-d*d*40.))*(1.-smoothstep(.15,1.,v.y));
  gl_FragColor=vec4(rgb,a/(1.+v.y*1.9));
}`
