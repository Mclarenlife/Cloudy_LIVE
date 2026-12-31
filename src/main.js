import './style.css'
import {
  createIcons,
  createElement,
  Users,
  Plus,
  Settings,
  Video,
  ChevronDown,
  AudioLines,
  EyeOff,
  Maximize,
  Minimize,
  Shuffle,
  SkipBack,
  Play,
  Pause,
  SkipForward,
  Repeat,
  Repeat1,
  Volume2,
  VolumeX,
  ListMusic,
  X,
  Check,
  FolderOpen,
  MonitorSpeaker,
  Cloud,
  Headphones,
  Copy,
  UserRound,
  LogOut,
  Aperture,
  Disc3,
  Radio,
  CircleStop,
  Music2,
} from 'lucide'
import { createStage, views } from './stage.js'
import { flatStage } from './flat.js'
import { direct, clamp } from './score.js'
import { soundEngine } from './audio.js'
import { rooms } from './rooms.js'

const $ = (id) => document.getElementById(id)
const el = (tag, text = '') => Object.assign(document.createElement(tag), { textContent: text })
const main = document.querySelector('main'),
  panel = $('panel'),
  content = $('content')
createIcons({
  icons: {
    Users,
    Plus,
    Settings,
    Video,
    ChevronDown,
    AudioLines,
    EyeOff,
    Maximize,
    Shuffle,
    SkipBack,
    Play,
    SkipForward,
    Repeat,
    Volume2,
    ListMusic,
    X,
  },
})
const icon = (id, glyph) => $(id).replaceChildren(createElement(glyph))
let toastTimer
function notify(text) {
  clearTimeout(toastTimer)
  $('status').hidden = false
  $('status').textContent = text
  toastTimer = setTimeout(() => ($('status').hidden = true), 3300)
}
const reduced = matchMedia('(prefers-reduced-motion: reduce)').matches
const options = {
  quality: 1,
  density: 1,
  pulse: !reduced,
  shake: false,
  effects: true,
  cam: reduced ? 0 : -1,
  fps: 60,
  gpu: true,
  marker(id, x, y, z) {
    const tag = markers.get(id)
    if (!tag) return
    tag.hidden = z > 1 || z < -1 || Math.abs(x) > 1 || Math.abs(y) > 1
    tag.style.left = (x + 1) * 50 + '%'
    tag.style.top = (1 - y) * 50 + '%'
  },
}
try {
  Object.assign(options, JSON.parse(localStorage.getItem('live.preferences') || '{}'))
} catch {}
function persist() {
  const { follow, marker, ...prefs } = options
  try {
    localStorage.setItem('live.preferences', JSON.stringify(prefs))
  } catch {}
}
const markers = new Map()
let gpu,
  stage,
  dirty = true
const fallback = flatStage($('flat'))
const mac = window.webkit?.messageHandlers?.cloudyLive
const engine = soundEngine(notify, refresh, mac)
const { audio, queue } = engine
const people = rooms(engine, notify, roster)
function chooseRenderer() {
  if (options.gpu && !gpu) {
    try {
      gpu = createStage($('stage'))
    } catch {
      notify('WebGL 2 不可用，已启用二维兼容模式')
      options.gpu = false
    }
  }
  stage = options.gpu ? gpu : fallback
  $('stage').hidden = !options.gpu
  $('flat').hidden = options.gpu
  stage.members(people.members)
  resize()
}
function resize() {
  stage.resize(options.quality)
  dirty = true
}
window.addEventListener('resize', resize)
chooseRenderer()
$('stage').addEventListener('webglcontextlost', (e) => {
  e.preventDefault()
  options.gpu = false
  chooseRenderer()
  notify('图形设备暂时不可用，已切换到二维模式')
})
let shuffle = false,
  repeat = false,
  drag = false
const palettes = [
  ['智能配色', null],
  ['落日余晖', 0],
  ['极光蓝', -0.193],
  ['翡翠之夜', -0.43],
  ['琥珀暖金', 0.145],
]
function refresh() {
  const local = engine.mode === 'local',
    locked = !local || !!people.guest
  $('title').textContent = engine.song.title
  $('artist').textContent = engine.song.artist
  $('viewName').textContent = !options.gpu
    ? '二维舞台'
    : options.follow
      ? '观众视角'
      : options.cam === -1
        ? '自动运镜'
        : views[options.cam]
  $('palette').textContent = palettes.find((p) => p[1] == (options.tint ?? null))[0]
  for (const id of ['prev', 'next', 'shuffle', 'loop', 'progress']) $(id).disabled = locked
  for (const id of ['mute', 'volume']) $(id).disabled = !local
  const capturing = !!mac && engine.mode === 'capture'
  $('play').hidden = capturing
  $('stopCapture').hidden = !capturing
  $('play').disabled = locked
  $('roomLabel').textContent = people.members.length ? '一起听 · ' + people.members.length : '一起听'
  dirty = true
}
function roster(list) {
  markers.clear()
  $('markers').replaceChildren()
  if (!list.find((m) => m.id === options.follow)) options.follow = null
  for (const m of list) {
    const tag = el('button', m.name)
    tag.style.setProperty('--tone', m.color)
    tag.onclick = () => member(m)
    markers.set(m.id, tag)
    $('markers').append(tag)
  }
  stage.members(list)
  refresh()
  if (!panel.hidden && ['room', 'member'].includes(panel.dataset.id)) openPanel('room')
}
function close() {
  panel.hidden = true
  panel.dataset.id = ''
}
$('close').onclick = close
function show(id, title) {
  panel.hidden = false
  panel.dataset.id = id
  const left = ['camera', 'color'].includes(id)
  panel.className = left ? 'bottom left' : id === 'queue' ? 'bottom' : ''
  panel.querySelector('h2').textContent = title
  content.replaceChildren()
}
function row(glyph, label, fn, on = false, tone) {
  const button = el('button')
  button.className = 'row'
  if (tone) {
    const dot = el('i')
    dot.className = 'dot'
    dot.style.setProperty('--tone', tone)
    button.append(dot)
  } else button.append(createElement(glyph))
  button.append(el('span', label))
  if (on) {
    button.classList.add('on')
    button.append(createElement(Check))
  }
  button.onclick = fn
  content.append(button)
}
function action(text, fn) {
  const button = el('button', text)
  button.className = 'action'
  button.onclick = fn
  content.append(button)
}
function desc(text) {
  content.append(el('p', text))
}
function setting(text, key, values) {
  const label = el('label', text)
  const control = el(values ? 'select' : 'input')
  if (values) {
    for (const [k, v] of values) control.add(new Option(v, k, false, options[key] === k))
  } else {
    control.type = 'checkbox'
    control.checked = options[key]
  }
  control.onchange = () => {
    options[key] = values ? Number(control.value) : control.checked
    if (key === 'gpu') {
      chooseRenderer()
      control.checked = options.gpu
    }
    if (key === 'quality') resize()
    persist()
    refresh()
  }
  label.append(control)
  content.append(label)
}
function member(m) {
  show('member', '观众信息')
  row(UserRound, m.name + (m.id === people.id ? '（我）' : ''), () => {}, false, m.color)
  desc(
    (engine.mode === 'cloud' ? 'Cloudy 一起听' : people.members[0]?.id === m.id ? '房主' : '在线听众') +
      ' · ' +
      engine.song.title,
  )
  desc('观众席 · ' + (people.members.findIndex((p) => p.id === m.id) + 1) + ' 号')
  if (options.gpu)
    action('从这个座位观看', () => {
      options.follow = m.id
      close()
      refresh()
    })
  row(Users, '返回成员列表', () => openPanel('room'))
}
function stopExternal() {
  people.disconnect()
  if (engine.mode !== 'local') engine.select(engine.index, false)
  close()
}
$('stopCapture').onclick = stopExternal
const choose = () => {
  close()
  $('files').click()
}
function openPanel(id) {
  if (id === 'source') {
    show(id, '添加音乐')
    row(FolderOpen, '选择本地音乐', choose)
    desc('支持多选，也可以直接把音频文件拖到舞台。')
    if (engine.mode !== 'local')
      row(CircleStop, '断开当前音源', stopExternal)
    else {
      row(MonitorSpeaker, mac ? '连接 Mac 系统音频' : '共享系统或标签页音频', () => {
        close()
        people.disconnect()
        people.leave()
        engine.capture()
      })
      desc(
        mac
          ? '首次使用请允许系统音频录制。仅在本机分析频谱，不保存音频或画面。'
          : '在浏览器弹窗中勾选共享音频。画面不会被读取或保存。',
      )
      if (mac && location.port !== '4177')
        return desc('4177 端口已被占用。退出占用端口的服务并重启应用，即可连接 Cloudy。')
      row(Cloud, '连接 Cloudy 播放器', () => {
        close()
        people.connect()
      })
      desc(mac ? '需要运行带连接模块的 Cloudy 客户端。' : '需要启动本地服务并在 Cloudy 中安装连接模块。')
    }
  }
  if (id === 'settings') {
    show(id, '演出设置')
    setting('WebGL 2 硬件加速', 'gpu')
    setting('渲染画质', 'quality', [
      [0, '节能'],
      [1, '标准'],
      [2, '高画质'],
    ])
    setting('帧率上限', 'fps', [
      [24, '24 FPS'],
      [30, '30 FPS'],
      [60, '60 FPS'],
      [90, '90 FPS'],
      [120, '120 FPS'],
    ])
    setting('观众密度', 'density', [
      [0, '关闭'],
      [0.25, '25%'],
      [0.5, '50%'],
      [1, '100%'],
    ])
    setting('激光与粒子', 'effects')
    setting('节拍亮度脉冲', 'pulse')
    setting('镜头震动', 'shake')
    desc(mac ? '关闭硬件加速可使用二维舞台。' : '切换到其他标签页时暂停绘制。关闭硬件加速可使用二维舞台。')
  }
  if (id === 'camera') {
    show(id, '选择机位')
    if (!options.gpu) return desc('在演出设置中开启 WebGL 2 即可使用多机位。')
    ;['自动运镜', ...views].forEach((name, i) =>
      row(
        i ? Video : Aperture,
        name,
        () => {
          options.follow = null
          options.cam = i - 1
          persist()
          refresh()
          close()
        },
        options.cam === i - 1 && !options.follow,
      ),
    )
  }
  if (id === 'color') {
    show(id, '舞台色彩')
    palettes.forEach(([name, value], i) =>
      row(
        Disc3,
        name,
        () => {
          options.tint = value
          persist()
          refresh()
          close()
        },
        value === (options.tint ?? null),
        ['#d3a6ff', '#ff668a', '#6695ff', '#24e1bd', '#ffbf57'][i],
      ),
    )
  }
  if (id === 'queue') {
    show(id, '播放列表 · ' + queue.length)
    queue.forEach((song, i) =>
      row(
        Music2,
        song.title,
        () => {
          if (people.guest) return notify('当前由房主控制播放')
          people.disconnect()
          engine.select(i)
          close()
        },
        i === engine.index && engine.mode === 'local',
      ),
    )
    row(Plus, '添加本地音乐', choose)
  }
  if (id === 'room') {
    show(id, '一起听')
    if (people.room || engine.mode === 'cloud') {
      if (people.room) {
        row(Copy, '房间码  ' + people.room, async () => {
          try {
            await navigator.clipboard.writeText(location.origin + '/?room=' + people.room)
            notify('邀请链接已复制')
          } catch {
            prompt('复制邀请链接', location.origin + '/?room=' + people.room)
          }
        })
        desc('房主控制播放。使用本地音乐时，每人需添加同名、同大小的文件。')
      } else desc('Cloudy 房间 · ' + people.members.length + ' 人')
      for (const m of people.members)
        row(UserRound, m.name + (m.id === people.id ? '（我）' : ''), () => member(m), false, m.color)
      row(LogOut, people.room ? '退出房间' : '断开 Cloudy', () => {
        close()
        people.disconnect()
        people.leave()
      })
    } else {
      const name = el('input')
      name.type = 'text'
      name.maxLength = 16
      name.placeholder = '输入昵称'
      name.value = people.name === '听众' ? '' : people.name
      content.append(name)
      const enter = (code) => {
        close()
        people.join(code, name.value)
      }
      action('创建房间', () =>
        enter(
          Array.from(crypto.getRandomValues(new Uint8Array(8)), (v) =>
            v.toString(16).padStart(2, '0'),
          ).join(''),
        ),
      )
      const code = el('input')
      code.type = 'text'
      code.placeholder = '输入 16 位房间码'
      code.maxLength = 16
      code.value = new URLSearchParams(location.search).get('room') || ''
      content.append(code)
      row(Headphones, '加入房间', () => enter(code.value.trim()))
      desc('连接同一台 Live 服务后即可一起听。房间只同步成员和播放状态，不上传音频。')
    }
  }
  if (id === 'score') {
    show(id, '音乐分析')
    const s = engine.score
    desc([s.style, s.bpm ? s.bpm + ' BPM' : '节奏检测中', $('bpm').title].filter(Boolean).join(' · '))
    if (s.wave) {
      const chart = el('canvas')
      chart.style = 'position:static;width:100%;height:55px'
      chart.width = 640
      chart.height = 110
      const ctx = chart.getContext('2d')
      s.wave.forEach((v, i) => {
        ctx.fillStyle = i / 160 < audio.currentTime / audio.duration ? '#ff82bb' : '#968ae5'
        ctx.fillRect(4 * i, 55 - 54 * v, 3, 108 * v)
      })
      content.append(chart)
      let last = ''
      for (const b of s.bars)
        if (b.kind !== last) {
          row(Radio, clock(b.time) + '　' + b.kind, () => {
            if (!people.guest) {
              audio.currentTime = b.time
              close()
            }
          })
          last = b.kind
        }
    } else desc('实时模式根据频谱变化估算节拍。')
  }
}
for (const button of document.querySelectorAll('[data-panel]'))
  button.onclick = () =>
    panel.dataset.id === button.dataset.panel ? close() : openPanel(button.dataset.panel)
document.addEventListener('pointerdown', (e) => {
  if (!e.target.closest('#panel,[data-panel],#markers,#bpm')) close()
})
$('bpm').onclick = () => openPanel('score')
function addFiles(files) {
  const items = Array.from(files).filter(
    (f) => f.type.startsWith('audio/') || /\.(mp3|ogg|wav|flac|aac|m4a|opus)$/i.test(f.name),
  )
  if (!items.length) return notify('请选择音频文件')
  const start = queue.length
  for (const f of items)
    queue.push({
      title: f.name.replace(/\.[^.]+$/, ''),
      artist: '本地音乐 · ' + (f.name.split('.').pop() || '').toUpperCase(),
      file: f,
    })
  people.disconnect()
  if (!people.guest) engine.select(start)
  notify('已添加 ' + items.length + ' 首音乐')
}
$('files').onchange = (e) => {
  addFiles(e.target.files)
  e.target.value = ''
}
window.ondragover = (e) => {
  e.preventDefault()
  $('drop').hidden = false
}
$('drop').ondragleave = () => ($('drop').hidden = true)
window.ondrop = (e) => {
  e.preventDefault()
  $('drop').hidden = true
  addFiles(e.dataTransfer.files)
}
function move(dir) {
  if (people.guest || engine.mode !== 'local') return
  engine.select(
    engine.index +
      (shuffle && queue.length > 1 ? 1 + Math.floor(Math.random() * (queue.length - 1)) : dir),
  )
}
$('prev').onclick = () => move(-1)
$('next').onclick = () => move(1)
$('play').onclick = () => (audio.paused ? engine.start() : audio.pause())
$('shuffle').onclick = () => {
  $('shuffle').classList.toggle('on', (shuffle = !shuffle))
  notify(shuffle ? '随机播放' : '顺序播放')
}
$('loop').onclick = () => {
  repeat = !repeat
  icon('loop', repeat ? Repeat1 : Repeat)
  $('loop').classList.toggle('on', repeat)
  $('loop').title = repeat ? '单曲循环' : '列表循环'
  notify($('loop').title)
}
audio.onended = () => {
  if (!people.guest) {
    if (repeat) {
      audio.currentTime = 0
      engine.start()
    } else move(1)
  }
}
audio.onplay = () => {
  icon('play', Pause)
  $('play').title = '暂停 (空格)'
  dirty = true
}
audio.onpause = () => {
  icon('play', Play)
  $('play').title = '播放 (空格)'
  dirty = true
}
audio.onerror = () => notify('音频解码失败，请换一个浏览器支持的文件')
audio.onseeked = () => (dirty = true)
const progress = $('progress'),
  volume = $('volume')
function fill(range) {
  range.style.setProperty('--p', (100 * range.value) / range.max + '%')
}
progress.oninput = () => {
  drag = true
  fill(progress)
  audio.currentTime = Number(progress.value)
  dirty = true
}
progress.onchange = progress.onblur = () => (drag = false)
let previous = 0.65
volume.oninput = () => {
  engine.level = Number(volume.value)
  fill(volume)
  icon('mute', engine.level ? Volume2 : VolumeX)
}
$('mute').onclick = () => {
  if (engine.level) previous = engine.level
  volume.value = engine.level ? 0 : previous
  volume.oninput()
}
function clean(on) {
  close()
  main.classList.toggle('clean', on)
}
$('focus').onclick = () => {
  clean(true)
  notify('点击画面或按 H 恢复控制栏')
}
main.addEventListener('pointerdown', () => {
  if (main.classList.contains('clean')) clean(false)
})
$('screen').onclick = async () => {
  if (mac) return mac.postMessage('fullscreen')
  try {
    if (document.fullscreenElement) await document.exitFullscreen()
    else await main.requestFullscreen()
  } catch {
    notify('浏览器不支持全屏')
  }
}
document.onfullscreenchange = () => icon('screen', document.fullscreenElement ? Minimize : Maximize)
document.addEventListener('keydown', (e) => {
  if (e.key === 'Escape') {
    clean(false)
    close()
    return
  }
  if (e.ctrlKey || e.metaKey || e.altKey || e.target.matches('select,input[type=text]')) return
  const button = { ' ': 'play', m: 'mute', f: 'screen', h: 'focus' }[e.key.toLowerCase()]
  if (button) {
    e.preventDefault()
    if (button === 'focus' && main.classList.contains('clean')) clean(false)
    else $(button).click()
  }
  if (['ArrowLeft', 'ArrowRight'].includes(e.key) && !progress.disabled && !e.target.matches('input')) {
    audio.currentTime = clamp(audio.currentTime + (e.key === 'ArrowRight' ? 5 : -5), audio.duration || 0)
  }
})
function clock(t) {
  return Math.floor(t / 60) + ':' + String(Math.floor(t % 60)).padStart(2, '0')
}
let last = -1e3,
  lastUI = -1e3
function draw(now) {
  requestAnimationFrame(draw)
  if (document.hidden || (!dirty && now - last < 1000 / options.fps - 0.5)) return
  last = now
  const { time, playing, duration, meter } = engine.read(now)
  const s = direct(engine.score, time, meter)
  if (now - lastUI > 120 || dirty) {
    $('current').textContent = clock(time)
    $('duration').textContent = duration ? clock(duration) : '直播'
    if (!drag) {
      progress.max = duration || 1
      progress.value = duration ? time : 0
      fill(progress)
    }
    const tempo = engine.score.bpm
    $('bpm').lastElementChild.textContent = tempo ? tempo + ' BPM' : '实时频谱'
    $('bpm').title = s.kind
    lastUI = now
  }
  if (dirty || playing) {
    stage.render(time, s, options)
    dirty = false
  }
}
document.addEventListener('visibilitychange', () => (dirty = true))
if (mac) {
  document.body.classList.add('mac')
  icon('stopCapture', CircleStop)
  window.cloudyMac = (event, values) => {
    if (event === 'open') choose()
    else if (['settings', 'source', 'queue', 'room', 'camera', 'color'].includes(event)) {
      clean(false)
      openPanel(event)
    } else if (event === 'expanded' || event === 'windowed') {
      icon('screen', event === 'expanded' ? Minimize : Maximize)
    } else engine.systemAudio(event, values)
  }
}
engine.select(0, false)
requestAnimationFrame(draw)
if (new URLSearchParams(location.search).has('room')) openPanel('room')
