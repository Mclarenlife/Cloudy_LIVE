package app

import (
	"math"
	"strings"
	"time"

	"github.com/nya-owo/cloudy/internal/lyrics"
	"github.com/nya-owo/cloudy/internal/music"
)

// Only positive track-level evidence switches instruments. Loading, failed
// lyrics and instrumental breaks within a vocal track are separate cases.
func (a *app) concertLead(tr *music.Track, mode int) (moving, keys bool) {
	raw, loaded := a.pl.Lyrics()
	wiki := &a.more.wiki
	if mode == 3 || (wiki.track == tr.Ref() && wiki.wiki != nil && wiki.wiki.Features.Instrumental) || instrumentalTrack(tr.Name, raw) {
		return false, true
	}
	return mode != 1 && concertVocals(raw, loaded, a.pl.LyricsFailed(), mode == 2), false
}

func vocalText(text string) bool {
	v := strings.Trim(strings.ToLower(strings.TrimSpace(text)), "()（）[]【】 ")
	switch v {
	case "", "instrumental", "纯音乐", "純音樂", "伴奏", "间奏", "間奏", "前奏", "尾奏", "intro", "outro", "interlude", "solo", "music", "♪", "♫", "…", "...":
		return false
	}
	return !lyrics.IsCredit(text)
}

func instrumentalTrack(title string, lines []lyrics.Line) bool {
	if pureMusic(lines) {
		return true
	}
	label := strings.ToLower(strings.TrimSpace(title))
	for _, s := range []string{"纯音乐", "純音樂", "instrumental", "伴奏", "inst.", "inst"} {
		if label == s || strings.HasSuffix(label, " - "+s) || strings.HasSuffix(label, " ("+s+")") || strings.HasSuffix(label, "("+s+")") || strings.HasSuffix(label, "（"+s+"）") || strings.HasSuffix(label, "["+s+"]") {
			return true
		}
	}
	said := false
	for _, l := range lines {
		switch strings.ToLower(strings.Trim(strings.TrimSpace(l.Text), "()（）[]【】 ")) {
		case "instrumental", "伴奏", "純音樂", "純音樂，請欣賞", "纯音乐":
			said = true
		default:
			if vocalText(l.Text) {
				return false
			}
		}
	}
	return said
}

func concertVocals(lines []lyrics.Line, loaded, failed, allowUnknown bool) bool {
	if !loaded || failed {
		return allowUnknown
	}
	for _, l := range lines {
		if vocalText(l.Text) {
			return true
		}
	}
	return allowUnknown && len(lines) == 0
}

// Sample directly in shifted lyric time so scrubbing, pausing and hiding
// the screens all give the same microphone position. Hold through breaths.
func concertSinging(lines []lyrics.Line, pos time.Duration) float32 {
	if len(lines) == 0 {
		return 0
	}
	if lyrics.IsPlain(lines) {
		if concertVocals(lines, true, false, false) {
			return 1
		}
		return 0
	}
	const hold = 320 * time.Millisecond
	const travel = 480 * time.Millisecond
	var weight float32
	// Check the current phrase and any phrase about to start, ignoring
	// credits or section labels between them.
	i := lyrics.Index(lines, pos)
	for j := max(0, i); j < len(lines) && lines[j].At <= pos+hold+travel; j++ {
		l := lines[j]
		if !vocalText(l.Text) {
			continue
		}
		end := l.End
		if l.Timed && len(l.Words) > 0 && l.Words[len(l.Words)-1].End > l.At {
			end = l.Words[len(l.Words)-1].End
		}
		if end <= l.At {
			end = l.At + 6*time.Second
		}
		gap := max(l.At-pos, pos-end)
		weight = max(weight, stageEase(float32(hold+travel-gap)/float32(travel)))
	}
	return weight
}

type footsteps struct {
	distance, cycles, run, stride, invite float32
	intensity, bassJump, guitarJump       float32
}

func stageEase(x float32) float32 {
	x = clamp01(x)
	return x * x * (3 - 2*x)
}

// Use one transport clock for movement and gestures. A stationary singer
// still performs; zero distance anchors the performer at centre stage.
type blocking struct {
	step                                               footsteps
	moveUntil, stopUntil, inviteAt, runUntil, nextJump float32
	jumpAt                                             [2]float32
	count, stops                                       int
}

func (b *blocking) sample(now, dt, power, beat float32, hook, peak, release bool) footsteps {
	if b.step.distance == 0 {
		b.step.distance = .001
		b.moveUntil = now + 3.6
		b.runUntil = -1
		b.inviteAt = -10
		b.jumpAt = [2]float32{-10, -10}
	}
	if release && now >= b.runUntil+1 {
		b.runUntil = now + 2.45
		b.moveUntil = b.runUntil + .35
		b.stopUntil = 0
		if now < b.inviteAt {
			b.inviteAt = -10
		}
	}
	if now >= b.moveUntil && b.stopUntil == 0 {
		b.stops++
		b.stopUntil = now + 4.8 + float32(b.stops%3)*.82
		if hook || peak || b.stops%2 == 0 || now-b.runUntil < 1 {
			b.inviteAt = now + 1.18
		}
	}
	if b.stopUntil > 0 && now >= b.stopUntil {
		b.stopUntil = 0
		b.moveUntil = now + 3.4 + float32(b.stops%4)*.64
	}
	var speed, run, energy float32
	if now < b.moveUntil {
		speed = 1
	}
	if now < b.runUntil {
		run = 1
	}
	if peak || release || run > 0 {
		energy = 1
	} else if hook {
		energy = .62
	}
	b.step.intensity += (energy - b.step.intensity) * float32(-math.Expm1(-float64(dt)*4))
	if now >= b.nextJump && (peak || hook || power > .58) && (release || (peak && power > .42 && math.Mod(float64(beat), 4) < .22)) {
		b.jumpAt[b.count%2] = now
		if peak {
			b.jumpAt[(b.count+1)%2] = now + .145
		}
		b.nextJump = now + 5.75
		b.count++
	}
	age := now - b.inviteAt
	b.step.invite = stageEase(age/.58) * stageEase((2.62-age)/.63) * (1 - stageEase(b.step.stride))
	b.step.bassJump = clamp01(now - b.jumpAt[0])
	b.step.guitarJump = clamp01(now - b.jumpAt[1])
	b.step.advance(dt, run, power, speed)
	return b.step
}

func (p *footsteps) advance(dt, target, power, speed float32) {
	p.run += (target - p.run) * float32(-math.Expm1(-float64(dt)*4))
	delta := min(1, dt*1.95)
	p.stride += min(delta, max(-delta, speed-p.stride))
	travel := dt * stageEase(p.stride) * (1.38 + .46*power + 2.64*p.run)
	p.distance += travel
	p.cycles += travel / (1.82 + .96*p.run)
}

func (p footsteps) apply(frame *concertFrame) {
	if frame[10] == 2 {
		frame[40], frame[41], frame[42] = p.distance, p.cycles, p.run
		frame[43], frame[44] = stageEase(p.stride), p.invite
		frame[45], frame[46], frame[47] = p.intensity, p.bassJump, p.guitarJump
	}
}

// Integrate once in song time. Peak entrances, pronounced dynamic changes
// and confirmed drops may start a sprint. A steady beat alone cannot.
func (r *arrangement) blockSinger() {
	s := r.score
	r.steps = make([]footsteps, len(s.Points))
	dt := float32(1 / s.FPS)
	var block blocking
	slow, fast := s.Points[0].Power, s.Points[0].Power
	next, burst := 1, 0
	ready := 0
	for i, pt := range s.Points {
		fast += min(1, dt*6) * (pt.Power - fast)
		slow += min(1, dt*.73) * (pt.Power - slow)
		start := false
		if next < len(r.parts) && i >= r.parts[next].start {
			a, b := r.parts[next-1], r.parts[next]
			start = b.cue == 4 || (b.cue == 2 && b.level-a.level > .29)
			next++
		}
		if burst < len(r.bursts) && s.Time(i) >= r.bursts[burst].at {
			start = true
			burst++
		}
		if start || (i >= ready && i > int(s.FPS) && concertAbs(fast-slow) > .20 && max(fast, slow) > .50) {
			start = true
			ready = i + int(s.FPS*6)
		}
		cue := r.parts[next-1].cue
		r.steps[i] = block.sample(float32(i)*dt, dt, pt.Power, pt.Phase, cue == 2, cue == 4, start)
	}
}

func (d *conductor) walk(pos time.Duration, dt float64) {
	start := pos >= d.walkReady && (concertAbs(d.energy-d.slow) > .18 || d.cue == 4 && d.previous != 4 && d.beat-d.lastCut < 1)
	if start {
		d.walkReady = pos + 6*time.Second
	}
	d.block.sample(float32(pos.Seconds()), float32(dt), d.energy, float32(d.beat), d.cue == 2, d.cue == 4, start)
}
