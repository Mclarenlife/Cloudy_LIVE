import * as T from 'three'
import { mergeGeometries } from 'three/addons/utils/BufferGeometryUtils.js'

export function random(seed) {
  return () => (seed = (Math.imul(seed, 1664525) + 1013904223) >>> 0) / 4294967296
}

export function audience(scene, uniforms) {
  const rand = random(2026)
  const parts = []
  function add(geometry, kind, x, y, z = 0, angle = 0) {
    const g = geometry.index ? geometry.toNonIndexed() : geometry
    g.deleteAttribute('uv')
    g.rotateZ(angle).translate(x, y, z)
    g.setAttribute(
      'part',
      new T.Float32BufferAttribute(new Array(g.attributes.position.count).fill(kind), 1),
    )
    parts.push(g)
  }
  add(new T.CylinderGeometry(0.22, 0.14, 1, 6), 0, 0, 0.71)
  add(new T.SphereGeometry(0.173, 7, 5).scale(0.95, 1.16, 1), 0, 0, 1.389)
  add(new T.CylinderGeometry(0.059, 0.075, 0.66, 4), 1, 0.33, 1.32, 0, -0.44)
  add(new T.CylinderGeometry(0.06, 0.076, 0.64, 4), 3, -0.31, 1.27, 0, 0.42)
  add(new T.BoxGeometry(0.039, 0.46, 0.04), 2, 0.539, 1.834, 0, -0.41)
  const g = new T.InstancedBufferGeometry().copy(mergeGeometries(parts))
  const seats = []
  for (let r = 0; r < 95; r++) {
    for (let i = -73; i <= 73; i++) {
      let z = 10 + r * 0.67 + rand() * 0.35
      const x = (i + rand() * 0.52) * 0.71
      if ((z < 30 && Math.abs(x) < (z > 24 ? 6 : 3.4)) || rand() < 0.14) continue
      const y = Math.max(0, (Math.abs(x) - 28) * 0.35) + Math.max(0, (z - 33) * 0.25)
      seats.push([x, y, z, rand() * 120])
    }
  }
  for (let i = seats.length - 1; i > 0; i--) {
    const j = Math.floor(rand() * (i + 1))
    ;[seats[i], seats[j]] = [seats[j], seats[i]]
  }
  g.setAttribute('seat', new T.InstancedBufferAttribute(new Float32Array(seats.flat()), 4))
  const mat = new T.ShaderMaterial({
    uniforms,
    vertexShader: `
    attribute vec4 seat;
    attribute float part;
    varying vec3 rgb;
    uniform float beat,energy,t,hit,hue;
    void main(){
      float f=seat.w;
      float phase=beat*3.14159+t*.24+f*.12;
      float drive=.5+.5*sin(phase*2.);
      float height=.88+.27*fract(f);
      vec3 p=position;
      float swing=.46*sin(phase)+sin(f*5.)*.32;
      if(part>.5){
        float signX=part==3.?-1.:1.;
        float a=signX*(swing-(fract(f*4.)<(part==3.?.82:.34)?1.95:.0));
        vec2 elbow=vec2(signX*.18,1.07);
        p.xy=mat2(cos(a),sin(a),-sin(a),cos(a))*(p.xy-elbow)+elbow;
      }
      p.x+=.085*sin(phase+f)*p.y;
      p.y=p.y*height+drive*.12*energy;
      float rim=max(0.,dot(normal,normalize(vec3(-seat.x*.03,.65,-1.))));
      rgb=vec3(.016,.009,.046)+vec3(.4,.09,.55)*pow(rim,2.)*(.56+hit*.4);
      rgb+=vec3(.16,.018,.32)*max(0.,normal.y)*(.45+.55*fract(f*14.));
      if(part==2.){
        float phaseColor=fract(f*9.+.05*floor(seat.z)+hue);
        rgb=phaseColor<.39?vec3(1.,.18,.65):phaseColor<.71?vec3(.55,.26,1.):phaseColor<.93?vec3(.13,.77,1.):vec3(1.,.83,.66);
        rgb*=.48+.6*drive+.3*hit;
      }
      gl_Position=projectionMatrix*modelViewMatrix*vec4(p+seat.xyz,1.);
    }`,
    fragmentShader: `varying vec3 rgb;void main(){gl_FragColor=vec4(rgb,1.);}`,
  })
  const mesh = new T.Mesh(g, mat)
  mesh.frustumCulled = false
  scene.add(mesh)
  return (fraction) => {
    g.instanceCount = Math.min(seats.length, Math.floor(10000 * fraction))
  }
}
