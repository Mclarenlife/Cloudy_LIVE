package app

import (
	"time"

	"github.com/nya-owo/cloudy/internal/beat"
)

const burstCooldown = 8 * time.Second

type burstCue struct {
	at       time.Duration
	strength float32
}

func (cue burstCue) apply(f *concertFrame, pos time.Duration) {
	age := pos - cue.at
	if cue.strength > 0 && age >= 0 && age < 2200*time.Millisecond && f[10] == 2 && f[22] == 0 {
		f[38], f[39] = float32(age.Seconds()), cue.strength
	}
}

// Measure sustained contrast and the local slope separately. The first
// rejects isolated hits, the second rejects even a large, slow crescendo.
func concertBursts(s *beat.ConcertScore) []burstCue {
	if s.FPS < 5 {
		return nil
	}
	frames := func(sec float64) int { return max(1, int(sec*s.FPS+.5)) }
	pre, post, edge := frames(2.2), frames(.76), frames(.24)
	sum := make([]float64, len(s.Points)+1)
	for i, p := range s.Points {
		sum[i+1] = sum[i] + float64(p.Power)
	}
	mean := func(a, b int) float32 { return float32((sum[b] - sum[a]) / float64(b-a)) }
	var cues []burstCue
	for i := pre; i+post <= len(s.Points); i++ {
		before, after := mean(i-pre, i-edge), mean(i+edge, i+post)
		if before > .38 || after < .60 || after-before < .36 || mean(i, i+edge)-mean(i-edge, i) < .20 {
			continue
		}
		// Center on the rising edge of the symmetrically smoothed envelope.
		mid := (before + after) * .5
		if s.Points[i-1].Power >= mid || s.Points[i].Power < mid {
			continue
		}
		cues = append(cues, burstCue{s.Time(i), clamp01((after - before) * 1.55)})
		i += frames(burstCooldown.Seconds()) - 1
	}
	return cues
}

// A live stream has no look-ahead. Wait for sustained loudness before firing.
type liveBurst struct {
	quiet, window, loud float64
	cue                 burstCue
}

func (b *liveBurst) observe(pos time.Duration, dt float64, power float32) {
	if dt <= 0 {
		return
	}
	if power < .38 {
		b.quiet += dt
		if b.quiet >= 2.2 {
			b.window = .55
		}
		b.loud = 0
		return
	}
	b.quiet = 0
	b.window -= dt
	if b.window <= 0 || power < .68 {
		b.loud = 0
		return
	}
	b.loud += dt
	if b.loud >= .25 && (b.cue.strength == 0 || pos-b.cue.at >= burstCooldown) {
		b.cue = burstCue{pos, power}
		b.window = 0
	}
}
