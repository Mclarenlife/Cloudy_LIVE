package app

import (
	"testing"
	"time"

	"github.com/nya-owo/cloudy/internal/beat"
	"github.com/nya-owo/cloudy/internal/lyrics"
)

func TestConcertSinger(t *testing.T) {
	vocal := []lyrics.Line{{Text: "Sing with us"}}
	pure := []lyrics.Line{{Text: "作曲 : Cloudy"}, {Text: "纯音乐，请欣赏"}}
	if concertVocals("Test", pure, true, false, true) || concertVocals("曲名 (Instrumental)", vocal, true, false, true) || concertVocals("Test", nil, true, false, false) || concertVocals("Test", nil, false, false, false) || concertVocals("Test", nil, true, true, false) {
		t.Fatal("expected fixed position")
	}
	if !concertVocals("Test", vocal, true, false, false) || !concertVocals("Test", nil, true, false, true) {
		t.Fatal("expected movement")
	}
	s := &beat.ConcertScore{FPS: 100, BPM: 120}
	for i := 0; i < 2000; i++ {
		if i%200 == 0 {
			s.Bars = append(s.Bars, i)
		}
		e := float32(.22)
		if i >= 800 {
			e = .89
		}
		s.Points = append(s.Points, beat.ConcertPoint{Power: e, Phase: float32(i) / 50})
	}
	s.Bars = append(s.Bars, 2000)
	var r arrangement
	r.prepare(s, nil, 0)
	walk := r.frame(time.Second*3, concertPreferences{}, 2)
	run := r.frame(time.Second*9, concertPreferences{}, 2)
	still := r.frame(time.Second*9, concertPreferences{}, 1)
	if walk[40] < 3 || run[42] < .9 || walk[42] > .05 || still[40] != 0 || run != r.frame(9*time.Second, concertPreferences{}, 2) {
		t.Fatal(walk, run, still)
	}
	for i, v := range r.steps[1:] {
		if v.distance < r.steps[i].distance || v.distance-r.steps[i].distance > .05 {
			t.Fatal("jump", i)
		}
	}
}
