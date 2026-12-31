export const clamp = (n, max = 1) => Math.max(0, Math.min(n, max))
const average = (xs) => xs.reduce((sum, x) => sum + x, 0) / Math.max(1, xs.length)

// Positive energy changes in 10 ms windows. Compare the onset envelope to
// delayed copies, accounting for half-time ambiguity and the overlap length.
export function tempo(flux) {
  const mean = average(flux)
  const peaks = flux.map((x) => Math.max(0, x - mean))
  let best = 0,
    lag = 0
  for (let d = 32; d <= 84 && d * 3 < peaks.length; d++) {
    let dot = 0,
      a = 0,
      b = 0
    for (let i = d; i < peaks.length; i++) {
      const x = peaks[i],
        y = peaks[i - d]
      dot += x * y
      a += x * x
      b += y * y
    }
    const score = (dot / (Math.sqrt(a * b) + 1e-9)) * (1 - (0.12 * Math.abs(d - 50)) / 34)
    if (score > best) {
      best = score
      lag = d
    }
  }
  return best > 0.075 ? Math.round(6000 / lag) : 0
}

export function analyse(samples, rate) {
  const flux = [],
    power = [],
    high = [],
    bass = []
  let lp = 0,
    prev = 0,
    level = 0,
    last = 0
  const alpha = 1 - Math.exp((-2 * Math.PI * 155) / rate)
  for (let j = 0; j < samples.length;) {
    const end = Math.min(samples.length, Math.round(((flux.length + 1) * rate) / 100))
    let sum = 0,
      treble = 0,
      low = 0
    for (; j < end; j++) {
      const x = samples[j]
      lp += (x - lp) * alpha
      low += lp * lp
      sum += x * x
      treble += (x - prev) ** 2
      prev = x
    }
    const rms = Math.sqrt((sum * 100) / rate),
      kick = Math.sqrt((low * 100) / rate)
    flux.push(Math.max(0, rms - level) + Math.max(0, kick - last) * 0.75)
    power.push(rms)
    bass.push(kick)
    high.push(Math.sqrt((treble * 100) / rate))
    level = rms
    last = kick
  }
  const bpm = tempo(flux),
    base = average(power)
  const bright = clamp((average(high) / (base + 0.00001)) * 2.1)
  const weight = clamp(average(bass) / (base + 0.00001))
  const stride = Math.round(24000 / (bpm || 110))
  const bars = []
  for (let i = 0; i < power.length; i += stride) {
    const e = average(power.slice(i, i + stride))
    const edge = average(high.slice(i, i + stride))
    bars.push({ time: i / 100, level: e + 0.6 * edge })
  }
  const ref = bars.map((b) => b.level).sort((a, b) => a - b)[Math.floor(0.9 * bars.length)] || 1
  for (const b of bars) b.energy = clamp(b.level / ref)
  for (let i = 0; i < bars.length; i++) {
    const b = bars[i],
      next = bars[i + 1]?.energy ?? 0
    b.kind =
      b.energy < 0.07
        ? '静默'
        : next - b.energy > 0.22
          ? '蓄势'
          : b.energy >= 0.89
            ? '高潮'
            : b.energy < 0.48
              ? '舒缓'
              : '律动'
    b.drop = b.energy > 0.78 && b.energy - (bars[i - 1]?.energy ?? b.energy) > 0.15
  }
  const wave = Array.from({ length: 160 }, (_, i) => {
    const lo = Math.floor((i * power.length) / 160),
      hi = Math.floor(((i + 1) * power.length) / 160)
    return clamp(average(power.slice(lo, hi)) / ref)
  })
  const style =
    base < 0.001
      ? '静默'
      : bright > 0.67
        ? '明亮'
        : weight > 0.68
          ? '重低音'
          : bpm >= 115
            ? '动感'
            : '舒缓'
  return {
    bpm,
    bars,
    wave,
    bright,
    weight,
    style,
    seed: (bright * 21 + weight * 14 + power.length * 0.00013) % 6.28,
  }
}

// Stateless shot selection also works when seeking or joining midway.
export function direct(score, t, meter) {
  const { bars, bpm, seed } = score
  let lo = 0,
    hi = bars.length
  while (lo + 1 < hi) {
    const m = (lo + hi) >> 1
    if (bars[m].time <= t) lo = m
    else hi = m
  }
  const b = bars[lo] || { time: 0, energy: meter.mid, kind: '实时' }
  const dt = t - b.time,
    energy = clamp(b.energy * 0.44 + meter.mid * 0.35 + meter.low * 0.21)
  const lead = b.kind === '蓄势' ? clamp(dt / Math.max(0.1, bars[lo + 1].time - b.time)) : 0
  const accent = b.drop ? Math.exp(-dt * 1.4) : 0
  const beat = (t * (bpm || 106)) / 60
  const motion = beat * (0.24 + 0.14 * score.bright + 0.08 * score.weight)
  const interval = bpm ? (score.weight > 0.7 || score.bright > 0.6 ? 1536 : 1920) / bpm : 16
  const shot = Math.floor(t / interval)
  const shotSeed = Math.floor(seed * 13)
  let camera = shot === 0 ? 0 : 1 + ((shot * 3 + shotSeed) % 5)
  if (b.drop || lead > 0.5) camera = 0
  return {
    ...meter,
    energy,
    accent,
    lead,
    beat,
    motion,
    camera,
    kind: b.kind,
    timbre: score.bright * 0.57 + score.weight * 0.43,
    seed,
    burst: b.drop && dt < 2.8 ? dt : -1,
    pattern: (Math.floor(beat / 16) + shotSeed) % 4,
    hue:
      (score.bright - 0.42) * 0.36 +
      (score.weight - 0.54) * 0.22 +
      0.06 * Math.sin(seed * 3) +
      0.033 * Math.sin(motion * 0.34 + seed),
  }
}
