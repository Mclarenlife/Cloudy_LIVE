package app

import (
	"testing"
	"time"

	"github.com/nya-owo/cloudy/internal/beat"
)

func TestConcertAutoDirector(t *testing.T) {
	for _, tempo := range []float64{65, 121, 173} {
		s := &beat.ConcertScore{FPS: 100, BPM: tempo}
		for i := 0; i < 16800; i++ {
			phase := float64(i) * tempo / 6000
			if int(phase/4) >= len(s.Bars) {
				s.Bars = append(s.Bars, i)
			}
			s.Points = append(s.Points, beat.ConcertPoint{Phase: float32(phase), Power: .77, Bass: .53})
		}
		s.Bars = append(s.Bars, len(s.Points))
		r := arrangement{score: s, parts: []concertPart{{0, "hook", 4, 1, []int{3, 4}}}, density: make([]float32, len(s.Bars)-1)}
		r.blockSinger()
		r.directVideo()
		seen := map[int]bool{}
		for i, c := range r.cuts {
			var f concertFrame
			r.videoAt(&f, c.index, 0)
			finishDirection(&f, 0, true, true)
			if int(f[8]) != c.camera {
				t.Fatal("timed lyrics overrode cut", c)
			}
			seen[c.camera] = true
			if i > 0 && r.cuts[i-1].camera == c.camera {
				t.Fatal("repeat", i, c)
			}
			if c.camera >= 11 && c.camera <= 14 {
				next := r.cuts[i+1]
				if next.index-c.index > 190 || next.index-c.index < 95 || next.camera >= 11 && next.camera <= 14 {
					t.Fatal("long or consecutive closeup", c, next)
				}
			}
			f[8] = 13
			finishDirection(&f, 0, true, false)
			if f[8] == 13 {
				t.Fatal("instrumental closeup")
			}
			f[8] = 11
			r.videoAt(&f, c.index, 11)
			finishDirection(&f, 11, true, true)
			if f[8] != 11 {
				t.Fatal("manual angle lost")
			}
		}
		for i := 1; i <= 15; i++ {
			if !seen[i] {
				t.Fatal("missing camera", i, tempo, r.cuts)
			}
		}
	}
	var count int
	for i := 0; i < 900; i++ {
		c := streamCamera(time.Duration(i) * 100 * time.Millisecond)
		if c >= 11 && c <= 14 {
			count++
		} else {
			count = 0
		}
		if count > 16 {
			t.Fatal("live closeup too long")
		}
	}
}
func TestConcertChoreography(t *testing.T) {
	var b blocking
	var stopped, invites, jumps int
	for i := 0; i < 2700; i++ {
		p := b.sample(float32(i)/100, .01, .8, float32(i)/50, i > 600, i > 1200, i == 1200)
		if p.stride == 0 {
			stopped++
		}
		if p.invite > .8 {
			invites++
			if p.stride > .05 {
				t.Fatal("interaction while running", p)
			}
		}
		if p.bassJump > .3 && p.bassJump < .6 {
			jumps++
		}
		if i < 1200 && (p.bassJump < 1 || p.guitarJump < 1) {
			t.Fatal("jump before peak")
		}
	}
	if stopped < 750 || invites < 100 || jumps < 20 {
		t.Fatal(stopped, invites, jumps)
	}
}

func TestConcertActionCut(t *testing.T) {
	r := arrangement{score: &beat.ConcertScore{FPS: 100, BPM: 120, Points: make([]beat.ConcertPoint, 1400)}, steps: make([]footsteps, 1400),
		cuts: []concertCut{{0, 9}, {415, 10}, {640, 13}, {790, 2}, {1100, 3}}}
	for i := range r.steps {
		r.steps[i].bassJump = clamp01(float32(i-292) / 100)
		r.steps[i].guitarJump = 1
		if i >= 292 && i <= 387 {
			r.steps[i].intensity = .9
		}
		if i >= 730 && i < 880 {
			r.steps[i].invite = 1
		}
	}
	r.matchAction()
	if r.cuts[1].index != 292 || r.cuts[2].index != 730 || r.cuts[3].index != 880 {
		t.Fatal(r.cuts)
	}
}
