package app

import (
	"math"
	"strings"
	"time"

	"github.com/nya-owo/cloudy/internal/lyrics"
	"github.com/nya-owo/cloudy/internal/music"
)

// Use the entire song's lyric status, never the currently visible line.
// No lyric lookup or audio demixing is initiated by the renderer.
func (a *app) singerMoves(tr *music.Track, mode int) bool {
	if tr == nil || mode == 1 {
		return false
	}
	raw, loaded := a.pl.Lyrics()
	wiki := &a.more.wiki
	if wiki.track == tr.Ref() && wiki.wiki != nil && wiki.wiki.Features.Instrumental {
		return false
	}
	return concertVocals(tr.Name, raw, loaded, a.pl.LyricsFailed(), mode == 2)
}

func concertVocals(title string, lines []lyrics.Line, loaded, failed, allowUnknown bool) bool {
	if pureMusic(lines) {
		return false
	}
	label := strings.ToLower(strings.TrimSpace(title))
	for _, s := range []string{"纯音乐", "純音樂", "instrumental", "伴奏", "inst.", "inst"} {
		if label == s || strings.HasSuffix(label, " - "+s) || strings.HasSuffix(label, " ("+s+")") || strings.HasSuffix(label, "("+s+")") || strings.HasSuffix(label, "（"+s+"）") || strings.HasSuffix(label, "["+s+"]") {
			return false
		}
	}
	if !loaded || failed {
		return allowUnknown
	}
	for _, line := range lines {
		v := strings.Trim(strings.ToLower(strings.TrimSpace(line.Text)), "()（）[]【】 ")
		if v == "" || lyrics.IsCredit(v) || v == "instrumental" || v == "纯音乐" || v == "純音樂" || v == "伴奏" {
			continue
		}
		return true
	}
	return allowUnknown && len(lines) == 0
}

type footsteps struct{ distance, cycles, run float32 }

func (p *footsteps) advance(dt, target, power float32) {
	p.run += (target - p.run) * float32(-math.Expm1(-float64(dt)*4))
	travel := dt * (1.38 + .46*power + 2.64*p.run)
	p.distance += travel
	p.cycles += travel / (1.82 + .96*p.run)
}

func (p footsteps) apply(frame *concertFrame) {
	if frame[10] == 2 {
		frame[40], frame[41], frame[42] = p.distance, p.cycles, p.run
	}
}

// Integrate once in song time. Peak entrances, pronounced dynamic changes
// and confirmed drops may start a sprint. A steady beat alone cannot.
func (r *arrangement) blockSinger() {
	s := r.score
	r.steps = make([]footsteps, len(s.Points))
	dt := float32(1 / s.FPS)
	var p footsteps
	slow, fast := s.Points[0].Power, s.Points[0].Power
	next, burst := 1, 0
	until, ready := 0, 0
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
			until = i + int(s.FPS*2.6)
			ready = i + int(s.FPS*6)
		}
		target := float32(0)
		if i < until {
			target = 1
		}
		r.steps[i] = p
		p.advance(dt, target, pt.Power)
	}
}

func (d *conductor) walk(pos time.Duration, dt float64) {
	if pos >= d.walkReady && (concertAbs(d.energy-d.slow) > .18 || d.cue == 4 && d.previous != 4 && d.beat-d.lastCut < 1) {
		d.runUntil = pos + 2600*time.Millisecond
		d.walkReady = pos + 6*time.Second
	}
	target := float32(0)
	if pos < d.runUntil {
		target = 1
	}
	d.steps.advance(float32(dt), target, d.energy)
}
