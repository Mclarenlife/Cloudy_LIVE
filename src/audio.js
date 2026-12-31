import { clamp, tempo } from './score.js'
import ScoreWorker from './worker.js?worker&inline'

export const emptyScore = () => ({
  bars: [],
  bright: 0.42,
  weight: 0.54,
  bpm: 0,
  style: '实时',
  seed: 0,
})
export function soundEngine(notify, update, mac) {
  const audio = new Audio()
  const queue = [{ title: 'Afterglow', artist: 'Cloudy Live · 原创试听', url: '/afterglow.mp3' }]
  let index = 0,
    stream,
    system,
    input,
    source,
    analyser,
    ctx,
    volume,
    worker,
    generation = 0
  let score = emptyScore(),
    mode = 'local',
    cloud = null,
    received = 0
  let history = [],
    lastPower = 0,
    peak = 0,
    kick = 0,
    lastHit = 0,
    lastTempo = 0
  let epoch = 0,
    cloudTick = 0
  const bins = new Uint8Array(1024)
  audio.preload = 'auto'
  let level = 0.65
  function init() {
    if (!ctx) {
      ctx = new AudioContext()
      source = ctx.createMediaElementSource(audio)
      analyser = ctx.createAnalyser()
      analyser.fftSize = 2048
      analyser.smoothingTimeConstant = 0.66
      analyser.maxDecibels = -14
      volume = ctx.createGain()
      volume.gain.value = level
      source.connect(volume)
      volume.connect(ctx.destination)
      source.connect(analyser)
    }
    return ctx.resume()
  }
  async function start() {
    if (mode !== 'local') return
    try {
      await init()
      await audio.play()
    } catch (e) {
      if (e.name !== 'AbortError') notify('无法播放，请检查文件格式或点击播放重试')
    }
  }
  function reset() {
    worker?.terminate()
    worker = null
    generation++
    score = emptyScore()
    history = []
    peak = lastPower = kick = lastHit = lastTempo = 0
  }
  async function prepare(song) {
    reset()
    const id = generation
    if (song.score) {
      score = song.score
      return
    }
    if (song.file?.size > 120 * 1024 * 1024 || audio.duration > 900) return
    try {
      const raw = song.file ? await song.file.arrayBuffer() : await (await fetch(song.url)).arrayBuffer()
      if (id !== generation) return
      const context = new OfflineAudioContext(1, 1, 22050)
      const buffer = await context.decodeAudioData(raw)
      if (id !== generation) return
      const samples = buffer.getChannelData(0).slice()
      worker = new ScoreWorker()
      worker.onmessage = (e) => {
        if (id !== generation) return
        score = song.score = e.data
        worker.terminate()
        worker = null
        update()
      }
      worker.postMessage({ samples, rate: buffer.sampleRate }, [samples.buffer])
    } catch {
      if (id === generation) notify('整曲分析不可用，已切换到实时分析')
    }
  }
  function stopExternal() {
    if (system) {
      mac.postMessage('stop')
      system = null
    }
    mode = 'local'
    cloud = null
    if (stream) {
      for (const track of stream.getTracks()) track.stop()
      stream = null
    }
    input?.disconnect()
    input = null
    if (source) {
      source.disconnect()
      source.connect(volume)
      source.connect(analyser)
    }
  }
  function select(i, play = true) {
    stopExternal()
    audio.pause()
    reset()
    index = (i + queue.length) % queue.length
    const song = queue[index]
    for (const other of queue)
      if (other !== song && other.file && other.url) {
        URL.revokeObjectURL(other.url)
        other.url = null
      }
    song.url ??= URL.createObjectURL(song.file)
    audio.src = song.url
    audio.onloadedmetadata = () => {
      if (mode === 'local') {
        prepare(song)
        update()
      }
    }
    audio.load()
    if (play) start()
    update()
  }
  function systemAudio(event, values) {
    if (!system) return
    if (event === 'failed') {
      select(index, false)
      notify('未能获取音频，请检查系统设置中的屏幕与系统音频录制权限')
    } else if (event === 'started') {
      system.ready = true
      epoch = performance.now()
      update()
    } else if (event === 'levels') {
      system.levels = values
      system.received = performance.now()
    }
  }
  async function capture() {
    if (mac) {
      stopExternal()
      audio.pause()
      reset()
      source?.disconnect()
      mode = 'capture'
      system = { ready: false, levels: [0, 0, 0], received: 0 }
      epoch = performance.now()
      update()
      mac.postMessage('capture')
      return
    }
    if (!navigator.mediaDevices?.getDisplayMedia) return notify('请在本机 Edge 或 Chrome 中打开')
    try {
      const media = await navigator.mediaDevices.getDisplayMedia({ video: true, audio: true })
      if (!media.getAudioTracks().length) {
        media.getTracks().forEach((t) => t.stop())
        return notify('没有收到音频，请勾选共享音频')
      }
      await init()
      stopExternal()
      audio.pause()
      reset()
      source.disconnect()
      stream = media
      mode = 'capture'
      epoch = performance.now()
      input = ctx.createMediaStreamSource(media)
      input.connect(analyser)
      for (const track of media.getTracks())
        track.onended = () => {
          if (stream === media) select(index, false)
        }
      update()
    } catch (e) {
      if (e.name !== 'NotAllowedError') notify('无法连接音频，请检查共享权限')
    }
  }
  function bridge(frame) {
    if (mode !== 'cloud' || cloud?.id !== frame.id) {
      stopExternal()
      audio.pause()
      reset()
      mode = 'cloud'
      if (source) source.disconnect()
    }
    cloud = frame
    received = performance.now()
    if (frame.bpm > 0) score.bpm = frame.bpm
    update()
  }
  function read(now) {
    // The WebSocket client owns bridge timeouts and the associated seat list.
    const remote = mode === 'cloud'
    const playing = remote ? cloud.playing : mode === 'capture' || !audio.paused
    const time = remote
      ? cloud.time + (playing ? Math.min(0.17, (now - received) / 1000) : 0)
      : mode === 'capture'
        ? (now - epoch) / 1000
        : audio.currentTime
    let low = 0,
      mid = 0,
      high = 0
    if (playing) {
      if (remote) {
        const data = cloud.bands
        const n = data.length
        const avg = (a, b) => data.slice(a, b).reduce((s, x) => s + x, 0) / Math.max(1, b - a)
        low = avg(0, n >> 2)
        mid = avg(n >> 2, n >> 1)
        high = avg(n >> 1, n)
      } else if (system) {
        if (now - system.received < 250) [low, mid, high] = system.levels
      } else {
        analyser.getByteFrequencyData(bins)
        const band = (a, b) => {
          let sum = 0,
            count = 0
          for (
            let i = Math.ceil((2048 * a) / ctx.sampleRate);
            i < Math.min(1024, (2048 * b) / ctx.sampleRate);
            i++
          ) {
            sum += bins[i]
            count++
          }
          return clamp(sum / Math.max(1, count) / 220)
        }
        low = band(32, 165)
        mid = band(170, 2200)
        high = band(4000, 12000)
      }
      const power = low + 0.26 * mid
      const rise = Math.max(0, power - lastPower)
      peak = peak * 0.94 + rise * 0.06
      if (rise > Math.max(0.055, peak * 2.2) && now - lastHit > 230) {
        kick = clamp(rise * 4.5)
        lastHit = now
      }
      kick *= Math.exp(-Math.max(0, now - cloudTick) * 0.008)
      lastPower = power
      if (!score.bars.length) {
        history.push({ power: rise, time: now })
        while (history.length && history[0].time < now - 11000) history.shift()
        if (now - lastTempo > 2500 && history.length > 80) {
          const envelope = Array(1102).fill(0)
          for (const h of history) envelope[Math.floor((now - h.time) / 10)] = h.power
          const estimate = tempo(envelope)
          if (estimate && (!remote || !cloud.bpm)) score.bpm = estimate
          lastTempo = now
        }
        score.bright = score.bright * 0.98 + high * 0.02
        score.weight = score.weight * 0.98 + low * 0.02
      }
    } else if (time === 0) {
      low = 0.48
      mid = 0.54
      high = 0.49
    }
    cloudTick = now
    return {
      playing,
      time,
      duration: remote ? cloud.duration : mode === 'capture' ? 0 : audio.duration || 0,
      meter: { low, mid, high, kick: playing ? kick : 0 },
    }
  }
  return {
    audio,
    queue,
    select,
    start,
    capture,
    systemAudio,
    read,
    bridge,
    init,
    set level(v) {
      level = v
      if (volume) volume.gain.setTargetAtTime(v, ctx.currentTime, 0.01)
    },
    get level() {
      return level
    },
    get index() {
      return index
    },
    get mode() {
      return mode
    },
    get score() {
      return score
    },
    get song() {
      return mode === 'cloud'
        ? { title: cloud.title, artist: 'Cloudy · 实时演出' }
        : mode === 'capture'
          ? {
              title: '系统音频',
              artist: system && !system.ready ? '等待 macOS 授权…' : '实时演出 · 在来源应用控制播放',
            }
          : queue[index]
    },
  }
}
