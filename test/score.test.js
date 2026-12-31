import { test } from 'node:test'
import assert from 'node:assert/strict'
import { analyse, tempo, direct } from '../src/score.js'

test('periodic transients produce the expected tempo, silence has no BPM', () => {
  for (const period of [40, 50, 60, 75]) {
    const seq = Array.from({ length: 2200 }, (_, i) => +(i % period === 0))
    assert.equal(tempo(seq), Math.round(6000 / period))
  }
  const silence = analyse(new Float32Array(8000), 8000)
  assert.equal(silence.bpm, 0)
  assert.equal(silence.bars[0].kind, '静默')
  assert.ok(silence.wave.every((v) => v === 0))
})
test('a large change in energy cues a build and a drop. Seeking is deterministic', () => {
  const samples = new Float32Array(16000 * 12)
  for (let i = 0; i < samples.length; i++) {
    const t = i / 16000
    samples[i] = Math.sin(t * 2 * Math.PI * 94) * Math.exp(-15 * (t % 0.5)) * (t < 4 ? 0.3 : 1)
  }
  const score = analyse(samples, 16000)
  assert.equal(score.bpm, 120)
  assert.equal(score.bars[1].kind, '蓄势')
  assert.equal(score.bars[2].drop, true)
  const meter = { low: 0.6, mid: 0.5, high: 0.1, kick: 0.1 }
  const cue = direct(score, 4.1, meter)
  assert.ok(cue.accent > 0.7)
  direct(score, 11, meter)
  assert.deepEqual(direct(score, 4.1, meter), cue)
  assert.ok(direct(score, 3.9, meter).lead > 0.9)
  assert.notEqual(direct(score, 7, meter).energy, direct(score, 7, { ...meter, low: 0 }).energy)
})
test('different spectra yield distinct light and camera motion', () => {
  const tone = (f) =>
    analyse(
      Float32Array.from({ length: 22050 }, (_, i) => 0.3 * Math.sin((i * 2 * Math.PI * f) / 22050)),
      22050,
    )
  const low = tone(65),
    high = tone(5800)
  assert.ok(low.weight > high.weight)
  assert.ok(low.bright < high.bright)
  const meter = { low: 0, high: 0.4, mid: 0.5, kick: 0 }
  assert.notEqual(direct(low, 4, meter).motion, direct(high, 4, meter).motion)
  assert.notEqual(direct(low, 4, meter).hue, direct(high, 4, meter).hue)
})
