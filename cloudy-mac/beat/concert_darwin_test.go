package beat

import (
	"context"
	"io"
	"math"
	"testing"
	"time"
)

type concertClicks struct {
	at    int
	muted bool
}

func (c *concertClicks) SampleRate() int { return 44100 }
func (c *concertClicks) Channels() int   { return 1 }
func (c *concertClicks) Read(dst []float32) (int, error) {
	n := min(len(dst), 44100*12-c.at)
	if n <= 0 {
		return 0, io.EOF
	}
	for j := 0; j < n; j++ {
		x := float64(c.at%22050) / 44100
		dst[j] = 0
		if !c.muted && x < .15 {
			dst[j] = float32(.8 * math.Sin(2*math.Pi*86*x) * math.Exp(-32*x))
		}
		c.at++
	}
	return n, nil
}

func TestConcertHitMap(t *testing.T) {
	scan := func(mute bool) *ConcertScore {
		return ScanConcert(context.Background(), &concertClicks{muted: mute}, 12*time.Second, func(int) {})
	}
	s := scan(false)
	if s == nil || math.Abs(s.BPM-120) > 2 {
		t.Fatal("incorrect tempo")
	}
	for i := 1; i < 23; i++ {
		t0 := time.Duration(i) * 500 * time.Millisecond
		var peak float32
		for j := s.Index(t0 - 35*time.Millisecond); j < s.Index(t0+40*time.Millisecond); j++ {
			peak = max(peak, s.Points[j].Kick)
		}
		if peak < .6 || s.Points[s.Index(t0+250*time.Millisecond)].Kick > .08 {
			t.Fatalf("missing attack or false pulse at %s, %.2f", t0, peak)
		}
	}
	for _, p := range scan(true).Points {
		if p.Kick > 0 || p.Snare > 0 {
			t.Fatal("silence triggered drum lights")
		}
	}
	ctx, cancel := context.WithCancel(context.Background())
	cancel()
	if ScanConcert(ctx, &concertClicks{}, 12*time.Second, func(int) {}) != nil {
		t.Fatal("cancelled track returned a plan")
	}
}
