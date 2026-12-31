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
	if !instrumentalTrack("Test", pure) || !instrumentalTrack("曲名 (Instrumental)", vocal) || concertVocals(nil, true, false, false) || concertVocals(nil, false, false, false) || concertVocals(nil, true, true, false) {
		t.Fatal("expected fixed position")
	}
	if !concertVocals(vocal, true, false, false) || !concertVocals(nil, true, false, true) {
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

func TestConcertMicAndKeyboard(t *testing.T) {
	lines := []lyrics.Line{
		{At: 0, End: time.Second, Text: "作曲 : Cloudy"},
		{At: 3 * time.Second, End: 5 * time.Second, Text: "First"},
		{At: 5500 * time.Millisecond, End: 9 * time.Second, Text: "Second", Timed: true, Words: []lyrics.Word{{Start: 6 * time.Second, End: 7 * time.Second}}},
		{At: 10 * time.Second, Text: "[Instrumental]"},
		{At: 14 * time.Second, Text: "Third"},
	}
	for ms, want := range map[int]float32{0: 0, 2000: 0, 2440: .5, 3000: 1, 5250: 1, 5500: 1, 7000: 1, 8000: 0, 10500: 0, 14000: 1} {
		if got := concertSinging(lines, time.Duration(ms)*time.Millisecond); concertAbs(got-want) > .001 {
			t.Fatal(ms, got, want)
		}
	}
	if instrumentalTrack("Song", lines) || instrumentalTrack("Song", nil) || !instrumentalTrack("Song", lines[3:4]) {
		t.Fatal("instrumental break or missing lyrics confused with track role")
	}
	if concertSinging([]lyrics.Line{{At: lyrics.Untimed, Text: "Sing"}}, time.Second) != 1 {
		t.Fatal("plain lyrics")
	}
	f := concertFrame{8: 13, 40: 3, 44: 1, 49: 1}
	finishDirection(&f, 0, false, false)
	if f[8] != 13 || f[40] != 0 || f[44] != 0 {
		t.Fatal("keyboard camera or travel", f)
	}
}
func TestConcertWallChoices(t *testing.T) {
	seen := map[int]bool{}
	for i := 0; i < 6; i++ {
		for _, density := range []float32{.1, .94} {
			look := concertWallLook(i, density, -1)
			if look < 0 || look >= 10 || concertWallLook(i, density, look) == look {
				t.Fatal(i, look)
			}
			seen[look] = true
		}
	}
	if len(seen) != 10 {
		t.Fatal(seen)
	}
}
