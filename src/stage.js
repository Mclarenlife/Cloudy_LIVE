import * as T from 'three'
import { mergeGeometries } from 'three/addons/utils/BufferGeometryUtils.js'
import * as fx from './visual.js'
import { audience, random } from './crowd.js'

const V = T.Vector3
const { sin, cos, PI } = Math
const plane = new T.PlaneGeometry()
const addBlend = { transparent: true, depthWrite: false, blending: T.AdditiveBlending }
const mat = (color) => new T.MeshBasicMaterial({ color })
const uniform = (value) => ({ value })
export const views = ['舞台全景', '左侧摇臂', '右侧摇臂', '高空俯瞰', '前排视角', '环绕镜头']

// All beams in one batch. Each beam expands in camera space and fades
// along its length as well as across its width.
class Lights {
  constructor(scene) {
    this.geometry = new T.BufferGeometry()
    for (const [name, n] of [
      ['position', 3],
      ['color', 3],
      ['uv', 2],
    ]) {
      const buf = new T.BufferAttribute(new Float32Array(6 * 512 * n), n)
      this.geometry.setAttribute(name, buf.setUsage(T.DynamicDrawUsage))
    }
    const m = new T.ShaderMaterial({
      ...addBlend,
      side: T.DoubleSide,
      vertexColors: true,
      vertexShader: `varying vec2 v;varying vec3 rgb;
      void main(){v=uv;rgb=color;gl_Position=projectionMatrix*modelViewMatrix*vec4(position,1.);}`,
      fragmentShader: fx.shaft,
    })
    m.forceSinglePass = true
    const mesh = new T.Mesh(this.geometry, m)
    mesh.frustumCulled = false
    scene.add(mesh)
    this.d = new V()
    this.eye = new V()
  }
  start(cam) {
    this.cam = cam
    this.n = 0
  }
  ray(a, b, r, w, c, power) {
    const d = this.d.subVectors(b, a).cross(this.eye.subVectors(this.cam, a)).normalize()
    const { position, color, uv } = this.geometry.attributes
    for (const k of [0, 1, 2, 2, 1, 3]) {
      const y = k >> 1,
        x = k % 2,
        l = (y ? w : r) * (x ? 1 : -1),
        p = y ? b : a
      position.setXYZ(this.n, p.x + l * d.x, p.y + l * d.y, p.z + l * d.z)
      uv.setXY(this.n, x, y)
      color.setXYZ(this.n++, c.r * power, c.g * power, c.b * power)
    }
  }
  done() {
    this.geometry.setDrawRange(0, this.n)
    for (const a of Object.values(this.geometry.attributes)) a.needsUpdate = true
  }
}

export function createStage(canvas) {
  const renderer = new T.WebGLRenderer({
    canvas,
    alpha: false,
    antialias: true,
    powerPreference: 'high-performance',
  })
  const scene = new T.Scene(),
    camera = new T.PerspectiveCamera(44, 1, 0.15, 240)
  const rand = random(1948),
    lights = new Lights(scene)
  const uniforms = Object.fromEntries(
    ['t', 'energy', 'hit', 'beat', 'hue', 'timbre', 'seed', 'low', 'high'].map((k) => [k, uniform(0)]),
  )
  const shader = (fragmentShader, params = {}, extra = {}) =>
    new T.ShaderMaterial({
      vertexShader: fx.vertex,
      fragmentShader,
      uniforms: {
        ...uniforms,
        ...Object.fromEntries(Object.entries(params).map(([k, v]) => [k, uniform(v)])),
      },
      ...extra,
    })
  function mesh(geo, m, x, y, z, sx = 1, sy = 1, sz = 1) {
    const o = new T.Mesh(geo, m)
    o.position.set(x, y, z)
    o.scale.set(sx, sy, sz)
    scene.add(o)
    return o
  }
  const dark = mat(0x070515),
    steel = mat(0x30254a),
    pink = mat(0xff58b9),
    ice = mat(0x8de5ff),
    purple = mat(0x8956ff)
  const batches = new Map()
  function solid(geo, m, x, y, z, angle = 0) {
    geo.rotateZ(angle).translate(x, y, z)
    if (!batches.has(m)) batches.set(m, [])
    batches.get(m).push(geo.index ? geo.toNonIndexed() : geo)
  }
  const box = (x, y, z, w, h, l, m = dark, angle = 0) =>
    solid(new T.BoxGeometry(w, h, l), m, x, y, z, angle)
  const sky = mesh(plane, shader(fx.sky), 0, 8, -68, 320, 145)
  sky.renderOrder = -5
  const glowCanvas = document.createElement('canvas')
  glowCanvas.width = glowCanvas.height = 128
  const ctx = glowCanvas.getContext('2d'),
    grad = ctx.createRadialGradient(64, 64, 0, 64, 64, 64)
  for (const [pos, a] of [
    [0, 1],
    [0.065, 0.9],
    [0.15, 0.44],
    [0.28, 0.2],
    [0.55, 0.068],
    [1, 0],
  ])
    grad.addColorStop(pos, 'rgba(255,255,255,' + a + ')')
  ctx.fillStyle = grad
  ctx.fillRect(0, 0, 128, 128)
  const sprite = new T.CanvasTexture(glowCanvas)
  const flares = []
  function flare(x, y, z, s, col) {
    flares.push({ x, y, z, s, col })
  }
  function panel(x, y, z, w, h, rot, offset) {
    mesh(plane, shader(fx.led, { aspect: w / h, off: offset, side: 0 }), x, y, z, w, h).rotation.y = rot
    for (const d of [-1, 1]) {
      const dx = d * (w / 2 + 0.15)
      box(x + dx * cos(rot), y, z - dx * sin(rot), 0.23, h + 0.6, 0.38, steel)
      box(x + dx * cos(rot), y, z - dx * sin(rot) + 0.26, 0.061, h + 0.16, 0.06, purple)
    }
  }
  panel(0, 9.15, 0, 31, 14, 0, 0)
  for (const d of [-1, 1]) {
    for (let j = 0; j < 3; j++) {
      const x = d * (19 + j * 4.9),
        h = [12.2, 14.8, 10.7][j]
      panel(x, 2 + h / 2, 1 + j * 1.9, 4.25, h, -d * 0.33, d * (0.51 + j * 0.29))
      box(x, 2.24 + h, 1 + j * 1.9, 4.35, 0.075, 0.18, pink)
    }
    for (let j = 0; j < 6; j++) {
      const x = d * (32 + j * 0.92),
        h = 10 - j * 1.17
      box(x, h * 0.5 + 1, 6, h * 0.043, h, 0.58)
      box(x, h * 0.5 + 1, 6.35, 0.13, h, 0.08, j % 2 ? pink : purple)
    }
    // Suspended line arrays
    for (let j = 0; j < 10; j++) {
      box(d * 16.3, 16.3 - j * 0.62, 4 + j * j * 0.012, 1.16, 0.59, 0.94)
      box(d * 16.3, 16.45 - j * 0.62, 4.49 + j * j * 0.012, 1, 0.026, 0.02, steel)
    }
  }
  function truss(y, z, w, slope = 0, centre = 0) {
    const yy = (x) => y + x * slope
    for (const dy of [-0.41, 0.41]) box(centre, y + dy, z, w, 0.108, 0.14, steel, Math.atan(slope))
    for (let x = -w / 2; x < w / 2; x++)
      box(centre + x + 0.5, yy(x + 0.5), z, 0.072, 1.3, 0.075, steel, (x % 2 === 0 ? 1 : -1) * 0.87)
  }
  truss(17.15, 1, 32)
  truss(20.1, -2, 42)
  for (const d of [-1, 1]) {
    truss(17.7, 4, 18, -d * 0.19, d * 25)
    truss(15.4, 7, 14, -d * 0.32, d * 32)
  }
  for (let i = -18; i <= 18; i++) {
    box(i * 1.08, 19.62, -2, 0.54, 0.4, 0.5)
    box(i * 1.08, 19.45, -1.71, 0.38, 0.097, 0.06, i % 3 ? purple : pink)
    if (i % 3 === 0) flare(i * 1.08, 19.44, -1.64, 2, 0xff54ea)
  }
  // Stage, illuminated risers and runway
  box(0, -0.32, 20, 180, 0.55, 160)
  box(0, 0.82, 3, 74, 1.63, 12)
  box(0, 0.79, 17, 5, 1.57, 17)
  box(0, 0.79, 26.5, 10, 1.57, 4)
  function floor(x, y, z, w, h) {
    mesh(plane, shader(fx.deck, { width: w }), x, y, z, w, h).rotation.x = -PI / 2
  }
  floor(0, 1.65, 3, 74, 12)
  floor(0, 1.59, 17, 5, 17)
  floor(0, 1.59, 26.5, 10, 4)
  for (const d of [-1, 1]) {
    for (let i = 0; i < 3; i++) {
      box(d * (2.45 - i * 0.105), 1.613, 16.8, 0.064, 0.036, 15.7, i ? purple : pink)
      box(d * 19.8, 1.59 - i * 0.32, 9.02, 34.4, 0.065, 0.042, i ? purple : pink)
    }
    box(d * 4.98, 1.627, 26.5, 0.062, 0.042, 4, pink)
    for (let j = 0; j < 7; j++) {
      box(d * (6.1 + j * 1.13), 1.8, 7.92, 0.71, 0.39, 0.61)
      box(d * (6.1 + j * 1.13), 1.98, 8.25, 0.53, 0.06, 0.02, ice)
    }
  }
  for (let i = 0; i < 3; i++) box(0, 1.58 - i * 0.28, 28.53, 10, 0.063, 0.048, i ? purple : pink)
  for (let i = 0; i < 5; i++) {
    box(0, 1.69 + (4 - i) * 0.156, 3 + i * 0.61, 10 + i * 1.6, 0.29, 0.69)
    box(0, 1.81 + (4 - i) * 0.156, 3.36 + i * 0.61, 10 + i * 1.6, 0.047, 0.045, pink)
  }
  // DJ console with a backlit equalizer
  box(0, 3, 3, 5.9, 1.42, 1.41)
  box(0, 3.69, 3.73, 6, 0.07, 0.08, ice)
  for (let i = -11; i <= 11; i++)
    box(i * 0.21, 3, 3.73, 0.088, 0.27 + rand() * 0.66, 0.043, i % 3 ? pink : ice)
  const lamps = []
  function lamp(x, y, z, group, i) {
    box(x, y, z, 0.64, 0.54, 0.67)
    box(x, y, z + 0.37, 0.38, 0.21, 0.055, ice)
    flare(x, y, z + 0.52, 3.3, group === 1 ? 0xb68aff : 0xff5dcb)
    lamps.push({ a: new V(x, y, z + 0.5), group, i })
  }
  for (const d of [-1, 1]) {
    for (let i = 1; i <= 9; i++) lamp(d * i * 1.68, 16.79, 1, 1, i)
    for (let i = 0; i < 8; i++) lamp(d * (17.6 + i * 2.2), 18.71 - i * 0.42, 4, 2, i)
    for (let i = 0; i < 9; i++) lamp(d * (4 + i * 3.35), 2, 6.7, 3, i)
    for (let i = 0; i < 15; i++) {
      const x = d * (3.3 + i * 2.22)
      flare(x, 1.86, 9.14, 2.8, i % 2 ? 0x855aff : 0xff3296)
      box(x, 1.85, 8.82, 0.53, 0.39, 0.57)
      box(x, 1.88, 9.135, 0.39, 0.12, 0.034, i % 2 ? pink : ice)
    }
  }
  for (const [m, geos] of batches) mesh(mergeGeometries(geos), m, 0, 0, 0)
  const flareGeo = new T.BufferGeometry()
  flareGeo.setAttribute(
    'position',
    new T.Float32BufferAttribute(
      flares.flatMap((f) => [f.x, f.y, f.z]),
      3,
    ),
  )
  flareGeo.setAttribute(
    'tint',
    new T.Float32BufferAttribute(
      flares.flatMap((f) => new T.Color(f.col).toArray()),
      3,
    ),
  )
  flareGeo.setAttribute(
    'size',
    new T.Float32BufferAttribute(
      flares.map((f) => f.s),
      1,
    ),
  )
  const res = uniform(900)
  scene.add(
    new T.Points(
      flareGeo,
      new T.ShaderMaterial({
        ...addBlend,
        uniforms: { ...uniforms, map: uniform(sprite), res },
        vertexShader: `attribute float size;attribute vec3 tint;varying vec3 c;uniform float hit,res;
    void main(){vec4 p=modelViewMatrix*vec4(position,1.);gl_Position=projectionMatrix*p;
      gl_PointSize=res*size*(1.+hit*.52)/max(1.,-p.z);c=tint;}`,
        fragmentShader: `uniform sampler2D map;varying vec3 c;
      void main(){float a=texture2D(map,gl_PointCoord).a;gl_FragColor=vec4(c*2.3+vec3(a*a),a);}`,
      }),
    ),
  )
  const haze = shader(fx.fog, {}, addBlend)
  for (const d of [-1, 1]) {
    mesh(plane, haze, d * 17, 4, 9.5, 32, 9)
    mesh(plane, haze, d * 21, 15, 6, 43, 18)
  }
  const particles = new T.BufferGeometry()
  particles.setAttribute(
    'position',
    new T.Float32BufferAttribute(
      Array.from({ length: 3600 }, () => [(rand() - 0.5) * 84, rand() * 30, rand() * 38]).flat(),
      3,
    ),
  )
  const burst = uniform(-1)
  const dust = new T.Points(
    particles,
    new T.ShaderMaterial({
      ...addBlend,
      uniforms: { ...uniforms, burst, res },
      vertexShader: `uniform float t,res,burst,energy; varying vec4 c;
    void main(){
      vec3 p=position;
      float f=fract(p.x*124.7);
      p.y=mod(p.y+t*(.16+f*.42),30.);
      p.x+=sin(t*.32+p.y);
      c=vec4(1.,.32+f*.4,.72,.3+energy*.48);
      float size=.025+.067*f;
      if(burst>=0. && f<.42){
        p.y=2.+(10.+position.y*.38)*burst-6.*burst*burst;
        p.z=8.+position.z*.16*burst;
        p.x=sign(p.x)*(6.+floor(abs(p.x)/14.)*8.)+sin(position.z)*burst*3.;
        size=.14;c=vec4(1.,.68,.3,1.-burst/2.8);
      }
      vec4 mv=modelViewMatrix*vec4(p,1.);
      gl_Position=projectionMatrix*mv;gl_PointSize=clamp(res*size/-mv.z,1.,9.);
    }`,
      fragmentShader: `varying vec4 c;void main(){gl_FragColor=c*(1.-smoothstep(.1,.5,length(gl_PointCoord-.5)));}`,
    }),
  )
  dust.frustumCulled = false
  scene.add(dust)
  const density = audience(scene, uniforms)
  const seats = new Map()
  function members(list) {
    for (const obj of seats.values()) scene.remove(obj)
    seats.clear()
    list.forEach((m, i) => {
      const o = new T.Group()
      const x = (i % 2 ? 1 : -1) * (6.9 + (Math.floor(i / 2) % 4) * 2.3),
        z = 24 + Math.floor(i / 8) * 3
      o.position.set(x, 0, z)
      const jacket = mesh(new T.CylinderGeometry(0.31, 0.21, 1.5, 8), mat(m.color), 0, 1, 0)
      const head = mesh(new T.SphereGeometry(0.25, 10, 8), mat(0xffb694), 0, 1.95, 0)
      const wand = mesh(new T.BoxGeometry(0.088, 1.06, 0.08), mat(m.color), 0.48, 1.93, 0)
      wand.rotation.z = -0.48
      o.add(jacket, head, wand)
      scene.add(o)
      seats.set(m.id, o)
    })
  }
  const point = new V(),
    target = new V()
  function resize(q) {
    const scale = [0.68, 1, 1.45][q]
    renderer.setPixelRatio(Math.min(scale, devicePixelRatio, (1920 / innerWidth) * 1.25))
    renderer.setSize(innerWidth, innerHeight, false)
    res.value = canvas.height
    camera.aspect = innerWidth / innerHeight
    camera.updateProjectionMatrix()
  }
  function render(t, s, opts) {
    const { energy, beat, motion, lead, low, high, mid } = s
    const h = opts.tint ?? s.hue,
      hit = opts.pulse ? Math.max(s.kick, s.accent) : 0
    const time = motion + 0.23 * t
    for (const [k, v] of Object.entries({
      t: time,
      hue: h,
      energy,
      hit,
      beat,
      timbre: s.timbre,
      seed: s.seed,
      low,
      high,
    }))
      uniforms[k].value = v
    burst.value = opts.effects ? s.burst : -1
    dust.visible = opts.effects
    dust.geometry.setDrawRange(0, [700, 2200, 3600][opts.quality])
    density([0.12, 0.44, 1][opts.quality] * opts.density)
    camera.fov = 44
    const id = opts.cam < 0 ? s.camera : opts.cam
    const path = opts.cam < 0 ? motion * 0.175 : 0
    const pos = [
      [sin(path) * 2, 12.3 + sin(path) * 1.3, 56 + 2 * sin(path * 0.7)],
      [-24 + 3 * sin(path), 10, 42 + 3 * cos(path)],
      [23, 8.7 + 2 * sin(path), 43 + cos(path) * 3],
      [10 * sin(path), 28, 46 + cos(path) * 4],
      [1.2, 4.3, 36 + 2 * sin(path)],
      [27 * sin(path + 0.48), 16 + 4 * sin(path), 46 + 5 * cos(path)],
    ][id]
    camera.position.set(...pos)
    target.set(0, id === 3 ? 3 : 5.5, 4)
    if (opts.follow && seats.has(opts.follow)) {
      camera.position.copy(seats.get(opts.follow).position)
      camera.position.y = 2.68
      target.set(0, 8, 0)
    } else {
      const narrow = Math.min(1, Math.max(0, (1.5 - camera.aspect) / 1.02))
      camera.position.z += 2 + narrow * 10
      camera.position.y += narrow * 9
      camera.fov = 44 + narrow * 6
    }
    camera.updateProjectionMatrix()
    if (opts.shake) camera.position.y += hit * 0.12
    camera.lookAt(target)
    camera.updateMatrixWorld()
    for (const [key, o] of seats) {
      o.position.y = 0.13 * sin(beat * PI)
      o.visible = opts.follow !== key
      point.copy(o.position)
      point.y += 2.6
      point.project(camera)
      opts.marker(key, point.x, point.y, point.z)
    }
    const c = new T.Color(),
      b = new V()
    lights.start(camera.position)
    for (const { a, group, i } of lamps) {
      const d = Math.sign(a.x),
        swing = sin(time * (0.48 + s.timbre * 0.61) + i * (0.25 + s.timbre * 0.27) + s.pattern * 1.3)
      let width = 1.6,
        amp = 0.68
      if (group === 1) {
        b.set(a.x + d * (swing * 11 + 6 - 13 * lead), -1, 17 + cos(i + time * 0.28) * 9)
        width = 2 + mid * 2
        amp = 0.39 + mid * 0.36
      } else if (group === 2) {
        b.set(a.x + d * (i * 3 - 9 + 8 * swing), 39 + energy * 12, 13)
        width = 2.5 + high * 3
        amp = 0.79 + high * 0.56
      } else {
        b.set(a.x + d * ((i - 3) * 4 + 11 * swing - 13 * lead), 23 + 12 * low, 14 + cos(i) * 6)
        width = 1.3 + low * 1.3
        amp = 0.51 + low * 0.51
      }
      c.setHSL(
        h + [0.81, 0.69, 0.72, 0.91][group] + (i % 3 === 1 ? -0.11 : 0.015 * sin(i + time * 0.31)),
        0.98,
        0.66,
      )
      lights.ray(a, b, 0.19, width, c, amp * (0.45 + energy * 0.53 + hit * 0.31) * (1 - lead * 0.65))
    }
    if (opts.effects)
      for (const d of [-1, 1])
        for (let j = 0; j < 2; j++) {
          const a = new V(d * (j ? 26 : 10.7), j ? 8 : 2.3, j ? 6 : 7)
          c.setHSL(h + (j ? 0.531 : 0.895), 1, 0.62)
          for (let i = 0; i < 12; i++) {
            const phase = i / 11
            b.set(
              d * (21 + phase * 32 + sin(time * 0.6) * 10),
              5 + phase * (17 + mid * 12) + sin(time * 0.9 + j * 2) * 5,
              24,
            )
            lights.ray(a, b, 0.034, 0.085, c, (0.46 + high * 0.74) * (1 - lead * 0.7))
          }
        }
    lights.done()
    renderer.render(scene, camera)
    return id
  }
  return { resize, render, members }
}
