package app

import (
	"math"
	"time"

	"github.com/nya-owo/cloudy/internal/music"
	"github.com/nya-owo/cloudy/internal/player"
)

// The fields cross the native boundary in the order of live::Frame.
type concertFrame = [51]float32

// These two channels follow the six cover components.
const (
	roofChannel    = 30
	densityChannel = 31
)

func concertRoof(bpm float64) float32 {
	if bpm <= 0 {
		return 0
	}
	return clamp01(float32((108 - bpm) / 12))
}

// Require activity across bands, not just a loud bass note.
func concertDensity(lo, mid, hi, attacks, width float32) float32 {
	return clamp01(.88*min(lo, mid, hi) + .37*(lo+mid+hi)/3 + .41*attacks + .18*width)
}

type concertAudio struct {
	low, mid, high, loud, width, onset float32
	bpm                                float64
	synced                             bool
}

func concertSample(p *player.Player) (concertAudio, bool) {
	var s concertAudio
	levels, ok := p.Levels()
	if an, valid := p.Analysis(); valid {
		// Compute both channels before comparing spectral balance.
		for i := range an.L {
			v := (an.L[i] + an.R[i]) * .5
			switch {
			case i < 17:
				s.low += v / 17
			case i < 42:
				s.mid += v / 25
			default:
				s.high += v / 22
			}
		}
		s.loud = clamp01(float32(math.Sqrt(float64(an.RmsL+an.RmsR) * 1.7)))
		s.width = clamp01(1 - an.Corr)
	} else if ok {
		for i, v := range levels {
			switch {
			case i < 6:
				s.low += v / 6
			case i < 16:
				s.mid += v / 10
			default:
				s.high += v / float32(len(levels)-16)
			}
		}
		s.loud = clamp01(s.low*.62 + s.mid*.75 + s.high*.48)
	} else {
		return s, false
	}
	bpm, confidence, heard := p.AnalysisBPM()
	if heard && confidence >= .2 && bpm >= 50 && bpm <= 230 {
		s.bpm = bpm
		if elapsed, found := p.AnalysisSinceBeat(); found && elapsed >= 0 {
			s.synced = elapsed < 90*time.Millisecond
			s.onset = float32(math.Exp(-elapsed.Seconds()*10)) * s.low
		}
	}
	return s, true
}

type conductor struct {
	block         blocking
	walkReady     time.Duration
	burst         liveBurst
	wall, oldWall int
	wallBeat      float64
	wallLevel     float32
	wallSet       bool

	track                             music.TrackKey
	prev, nextWave                    time.Duration
	beat, lastCut, tempo              float64
	fixture, seed, roof, density      float32
	slow, energy, drive, attacks      float32
	low, mid, high, width             float32
	prevLo, prevHi, kick, spark, lift float32
	cue, previous                     int
	ready                             bool
}

func (d *conductor) reset(key music.TrackKey, pos time.Duration) {
	var seed uint32
	for _, r := range key.Key() {
		seed = 31*seed + uint32(r)
	}
	beat := pos.Seconds() * 1.8
	*d = conductor{track: key, prev: pos, tempo: 108, beat: beat, lastCut: beat, seed: float32(seed%997) / 997}
}

// Streaming fallback until the complete recording is available.
func (d *conductor) selectCue() int {
	if d.energy < .08 {
		return 0
	}
	rise := d.energy - d.slow
	bass := d.low - d.mid
	shine := d.high - d.mid
	scores := [6]float32{
		1.26 - 1.52*d.drive - .35*d.attacks - rise,             // eclipse, solitary follow spots
		.49 + d.width*.86 - max(bass, -.14)*.55 - d.attacks*.5, // aurora, parallel rakes
		.27 + d.attacks*.52 + bass*.78 + d.drive*.32,           // city, crossed banks
		.31 + d.lift*1.41 + rise*1.4 + shine*.67 + d.width*.25, // build, iris
		-.24 + d.drive*1.14 + d.attacks*.55 + rise*1.15,        // peak, full fan
		.44 + d.mid*.56 - d.low*.32 + shine*.29 - d.width*.14,  // flowing ribbons
	}
	best := 0
	for i := range scores {
		if scores[i] > scores[best] {
			best = i
		}
	}
	return best
}

func (d *conductor) advance(s concertAudio, dt float64) {
	blend := func(rate float64) float32 { return float32(-math.Expm1(-dt * rate)) }
	if s.bpm > 0 {
		d.tempo += (s.bpm - d.tempo) * float64(blend(1.5))
		d.roof = lerp(d.roof, concertRoof(s.bpm), blend(1.1))
	}
	old := d.beat
	d.beat += dt * d.tempo / 60
	// Nudge an integrated beat clock toward detected onsets without seeking backwards.
	if s.synced && dt > 0 {
		d.beat += math.Max(-dt*.65, math.Min(dt*.65, math.Round(d.beat)-d.beat))
	}
	if !d.ready {
		d.slow, d.energy = s.loud, s.loud
		d.low, d.mid, d.high, d.width = s.low, s.mid, s.high, s.width
		d.prevLo, d.prevHi = s.low, s.high
	}

	sub := clamp01((s.low - d.prevLo) * 4)
	air := clamp01((s.high - d.prevHi) * 6)
	d.prevLo, d.prevHi = s.low, s.high
	d.kick = max(max(sub, s.onset), d.kick*(1-blend(7)))
	d.spark = max(air, d.spark*(1-blend(11)))
	d.attacks = lerp(d.attacks, max(d.kick, d.spark), blend(1.4))
	d.energy = lerp(d.energy, s.loud, blend(2.6))
	d.slow = lerp(d.slow, s.loud, blend(.19))
	d.low = lerp(d.low, s.low, blend(6))
	d.mid = lerp(d.mid, s.mid, blend(4))
	d.high = lerp(d.high, s.high, blend(7))
	d.width = lerp(d.width, s.width, blend(2))
	d.density = lerp(d.density, concertDensity(d.low, d.mid, d.high, d.attacks, d.width), blend(1.15))
	d.drive = clamp01(.76*d.energy + .29*d.attacks + 1.95*(d.energy-d.slow) + .21*d.lift)
	if !d.ready {
		d.wallBeat = d.beat
		d.ready = true
		d.cue = d.selectCue()
		d.previous = d.cue
		d.fixture = d.drive
		d.lastCut = d.beat
		return
	}
	// A substantial rise or breakdown can interrupt a phrase on a beat.
	// A steady mix stays in its current look until the dynamics change.
	age := d.beat - d.lastCut
	if int(old) != int(d.beat) {
		d.fixture = d.drive
	}
	bar := int(old/4) != int(d.beat/4)
	hit := s.synced || int(old) != int(d.beat)
	// The streaming path uses the same independent hold as a scored song.
	// Let density settle before choosing the baseline, then decide on downbeats.
	if bar && !d.wallSet {
		d.wallLevel, d.wallSet = d.density, true
	} else if bar && d.beat-d.wallBeat >= 32 && concertAbs(d.density-d.wallLevel) >= .16 {
		if next := concertWallLook(d.cue, d.density, d.wall); next != d.wall {
			d.oldWall, d.wall, d.wallBeat, d.wallLevel = d.wall, next, d.beat, d.density
		}
	}
	strong := d.energy-d.slow > .12 || d.slow-d.energy > .14 || d.lift > .56

	if age >= 3.85 && ((strong && hit) || (age >= 15.85 && bar && (d.energy-d.slow > .07 || d.slow-d.energy > .07))) {
		cue := d.selectCue()
		if cue != d.cue {
			d.previous, d.cue = d.cue, cue
			d.lastCut = d.beat
		}
	}
}

func (d *conductor) read(p *player.Player, pref concertPreferences, motion int) concertFrame {
	pos, tr := p.Position(), p.Current()
	if tr == nil {
		return concertFrame{}
	}
	if d.tempo == 0 || tr.Key() != d.track || pos < d.prev || pos-d.prev > 450*time.Millisecond {
		d.reset(tr.Key(), pos)
	}
	dt := (pos - d.prev).Seconds()
	d.prev = pos
	if pos >= d.nextWave && p.Duration() > 0 {
		d.nextWave = pos + 400*time.Millisecond
		wave, n := p.Wave()
		i := int(float64(pos) / float64(p.Duration()) * player.WaveBuckets)
		d.lift = 0
		if i >= 2 && i+4 < n {
			before := wave[i-2] + wave[i-1] + wave[i]
			after := wave[i+2] + wave[i+3] + wave[i+4]
			d.lift = clamp01((after - before) / (.025 + before))
		}
	}
	if s, ok := concertSample(p); ok && (!d.ready || dt > 0) {
		d.advance(s, dt)
		d.burst.observe(pos, dt, s.loud)
	} else if p.Playing() && dt > 0 {
		d.beat += dt * d.tempo / 60
		d.kick *= float32(math.Exp(-dt * 7))
		d.spark *= float32(math.Exp(-dt * 11))
	}
	if pref.Palette == 0 || pref.Palette == 4 {
		pref.Palette = 1
	}
	d.walk(pos, dt)
	f := d.frame(pos, pref, motion)
	d.block.step.apply(&f)
	if pref.Camera == 0 && motion == 2 {
		f[8] = float32(streamCamera(pos))
	}
	d.burst.cue.apply(&f, pos)
	return f
}

func (d *conductor) frame(pos time.Duration, pref concertPreferences, motion int) concertFrame {
	beat, t := float32(d.beat), float32(pos.Seconds())
	kick, spark, lift := d.kick, d.spark, d.lift
	age := max(0, float32(d.beat-d.lastCut))
	blend := clamp01(age / 1.4)
	camera := pref.Camera
	cue, previous := d.cue, d.previous
	energy, drive, lo, mid, hi, width := d.energy, d.drive, d.low, d.mid, d.high, d.width
	soft := float32(0)
	if pref.Soft || motion < 2 {
		kick, spark, lift, soft = 0, 0, 0, 1
		blend = clamp01(age / 2.6)
	}
	if motion < 2 {
		t, beat, age, blend = 0, 0, 0, 1
		if camera == 5 {
			camera = 1
		}
		cue, previous = 0, 0
		if motion == 0 {
			energy, drive, lo, mid, hi, width = .4, .35, .36, .4, .28, 0
		}
	}
	frame := concertFrame{t, kick, energy, beat, lo, mid, hi, lift, float32(camera), float32(pref.Quality + 1), float32(motion), float32(pref.Palette),
		float32(cue), float32(previous), blend, drive, spark, width, age, d.seed, float32(pref.Screen), float32(pref.Lights), soft, d.fixture}
	if pref.Scene == 1 {
		frame[50] = 1
	}
	frame[roofChannel], frame[densityChannel] = d.roof, d.density
	if motion == 2 {
		frame[32], frame[33], frame[34] = float32(d.oldWall), float32(d.wall), clamp01(float32(d.beat-d.wallBeat)/4)
	}
	return frame
}
