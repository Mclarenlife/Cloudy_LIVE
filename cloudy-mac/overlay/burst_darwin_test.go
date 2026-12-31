package app

import (
	"testing"
	"time"

	"github.com/nya-owo/cloudy/internal/beat"
)

func TestConcertBursts(t *testing.T) {
	s := &beat.ConcertScore{FPS: 100, Points: make([]beat.ConcertPoint, 2400)}
	for i := range s.Points {
		s.Points[i].Power = .18
		if i < 60 || i == 310 || i >= 400 && i < 580 || i >= 900 && i < 1050 || i >= 2000 {
			s.Points[i].Power = .84
		}
		if i >= 1300 && i < 1700 {
			s.Points[i].Power += float32(i-1300) / 510
		}
	}
	cues := concertBursts(s)
	if len(cues) != 2 || cues[0].at != 4*time.Second || cues[1].at != 20*time.Second {
		t.Fatalf("unexpected cues %v", cues)
	}
	for _, test := range []struct {
		pos          time.Duration
		motion       int
		soft, active bool
	}{
		{4800, 2, false, true}, {6500, 2, false, false}, {3900, 2, false, false}, {4300, 2, false, true}, {4100, 1, false, false}, {4100, 2, true, false},
	} {
		f := (&conductor{}).frame(0, concertPreferences{Soft: test.soft}, test.motion)
		cues[0].apply(&f, test.pos*time.Millisecond)
		if (f[39] > 0) != test.active || test.active && f[38] != float32(test.pos-4000)/1000 {
			t.Fatal(test, f)
		}
	}
	var b liveBurst
	for i := 0; i < 90; i++ {
		p := float32(.17)
		if i >= 70 {
			p = .82
		}
		b.observe(time.Duration(i)*40*time.Millisecond, .04, p)
		if (b.cue.strength > 0) != (i >= 76) {
			t.Fatal(i, b)
		}
	}
}
