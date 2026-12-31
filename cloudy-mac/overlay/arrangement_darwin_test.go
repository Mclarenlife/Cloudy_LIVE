package app

import (
	"github.com/nya-owo/cloudy/internal/beat"
	"github.com/nya-owo/cloudy/internal/lyrics"
	"github.com/nya-owo/cloudy/internal/music"
	"testing"
	"time"
)

func TestConcertArrangement(t *testing.T) {
	s := &beat.ConcertScore{FPS: 100}
	for i := 0; i < 6400; i++ {
		if i%200 == 0 {
			s.Bars = append(s.Bars, i)
		}
		e := []float32{.12, .44, .66, .45, .67, .42, .99, .15}[i/800]
		pt := beat.ConcertPoint{Phase: float32(i) / 50, Power: e, Bass: e, Air: e, Mid: .29}
		if i%50 < 6 {
			pt.Kick = 1
		}
		s.Points = append(s.Points, pt)
	}
	s.Bars = append(s.Bars, 6400)
	var lines []lyrics.Line
	for j, v := range []string{"", "打开窗", "同一句", "走过桥", "同一句", "大海边", "最亮处", ""} {
		if v != "" {
			lines = append(lines, lyrics.Line{Text: v, At: time.Duration(j*8) * time.Second, End: time.Duration(j*8+7) * time.Second})
		}
	}
	var plan arrangement
	plan.prepare(s, lines, 0)
	for second, role := range map[int]string{1: "前奏", 11: "主歌", 19: "副歌", 35: "副歌", 51: "高潮", 62: "尾奏"} {
		if got := plan.parts[plan.partAt(time.Duration(second)*time.Second)].name; got != role {
			t.Errorf("%ds got %s want %s: %v", second, got, role, plan.parts)
		}
	}
	pref := concertPreferences{}
	before := plan.frame(19*time.Second, pref, 2)
	plan.frame(51*time.Second, pref, 2)
	after := plan.frame(19*time.Second, pref, 2)
	if before != after || before[1] == 0 {
		t.Fatal("seek changed lighting or failed to find kick")
	}
	if before[11] != plan.frame(51*time.Second, pref, 2)[11] {
		t.Fatal("lost song palette")
	}
	if concertLines(lines, 9*time.Second, false).left != "打开窗" || concertLines(lines, 16*time.Second, false).left != "同一句" || concertLines(lines, 61*time.Second, false).left != "" {
		t.Fatal("incorrect lyric timing")
	}
}

func TestConcertCoverColors(t *testing.T) {
	for _, tc := range []struct {
		h       float64
		channel int
	}{{27, 0}, {145, 1}, {265, 2}} {
		cols := concertCover(&artwork{hues: []coverHue{{tc.h, .18}, {tc.h + 25, .11}}})
		if cols[tc.channel] != 1 {
			t.Errorf("cover hue %f produced %v", tc.h, cols)
		}
		var f concertFrame
		f[11] = 2
		concertApplyCover(&f, concertPreferences{Palette: 2}, cols)
		if f[11] != 2 || f[24] != 0 {
			t.Fatal("cover overrode manual choice")
		}
		concertApplyCover(&f, concertPreferences{}, cols)
		if f[11] != 0 || f[24+tc.channel] != 1 || f[27] != cols[3] {
			t.Fatal("frame lost cover")
		}
	}
	if concertCover(nil) != [6]float32{} || concertCover(&artwork{failed: true}) != [6]float32{} {
		t.Fatal("missing cover should keep audio palette")
	}
	silver := concertCover(&artwork{})
	if silver[0] < .25 || silver[2]-silver[0] > .2 {
		t.Fatal("monochrome artwork should keep neutral hues")
	}
}

func TestConcertSideScreens(t *testing.T) {
	if got := concertLines([]lyrics.Line{{At: lyrics.Untimed, Text: "Plain"}}, time.Second, true); got != (concertText{}) {
		t.Fatal("displayed untimed lyrics")
	}
	lines := []lyrics.Line{
		{At: time.Second, End: 3 * time.Second, Text: "Glow", Translation: "微光"},
		{At: 4 * time.Second, End: 6 * time.Second, Text: "Echo", Translation: " "},
		{At: 7 * time.Second, End: 9 * time.Second, Text: " ", Translation: "跳过"},
	}
	for _, tc := range []struct {
		sec  int
		on   bool
		want concertText
	}{
		{0, true, concertText{}},
		{2, true, concertText{"Glow", "微光"}},
		{2, false, concertText{"Glow", "Glow"}},
		{5, true, concertText{"Echo", "Echo"}},
		{8, true, concertText{}},
		{10, true, concertText{}},
	} {
		if got := concertLines(lines, time.Duration(tc.sec)*time.Second, tc.on); got != tc.want {
			t.Errorf("at %ds trans=%t got %+v want %+v", tc.sec, tc.on, got, tc.want)
		}
	}
}

func TestConcertBanner(t *testing.T) {
	tr := &music.Track{Name: "  逆光 ", Artists: []music.Artist{{Name: "星"}, {Name: "Nova"}}}
	if got := concertCredits(tr); got != (concertBanner{"逆光", "星, Nova"}) {
		t.Fatal(got)
	}
	tr.Name = "Blue"
	tr.Artists = nil
	if got := concertCredits(tr); got != (concertBanner{"Blue", ""}) {
		t.Fatal(got)
	}
	if got := concertCredits(nil); got != (concertBanner{}) {
		t.Fatal(got)
	}
}

func TestConcertRig(t *testing.T) {
	for _, tempo := range []float64{0, 78, 102, 171} {
		s := &beat.ConcertScore{BPM: tempo, FPS: 100, Bars: []int{0, 200, 400}}
		for i := 0; i < 400; i++ {
			x := beat.ConcertPoint{Phase: float32(i) / 50, Power: .6, Bass: .6}
			if i >= 200 {
				x.Mid = .72
				x.Air = .61
				x.Width = .5
				x.Snare = .3
			}
			s.Points = append(s.Points, x)
		}
		var r arrangement
		r.prepare(s, nil, 0)
		a := r.frame(time.Second, concertPreferences{}, 2)
		b := r.frame(3*time.Second, concertPreferences{}, 2)
		if b[densityChannel] <= a[densityChannel]+.35 {
			t.Fatal("no response to orchestration")
		}
		concertApplyCover(&b, concertPreferences{}, [6]float32{1, .1, 0, 0, 1, 1})
		if b[roofChannel] != concertRoof(tempo) || (tempo == 78 && b[roofChannel] != 1) || (tempo == 102 && b[roofChannel] != .5) || ((tempo == 0 || tempo == 171) && b[roofChannel] != 0) {
			t.Fatal("roof", tempo, b)
		}
		if a != r.frame(time.Second, concertPreferences{}, 2) {
			t.Fatal("stale lights after seek")
		}
	}
}

func TestConcertStableWall(t *testing.T) {
	s := &beat.ConcertScore{BPM: 120, FPS: 2}
	r := arrangement{score: s}
	for i := 0; i < 32; i++ {
		s.Bars = append(s.Bars, i*4)
		r.parts = append(r.parts, concertPart{i * 4, "phase", i % 6, .6, []int{3, 2, 1}})
		for j := 0; j < 4; j++ {
			s.Points = append(s.Points, beat.ConcertPoint{Phase: float32(i*4 + j)})
		}
		level := float32(.36)
		if i == 11 || i >= 16 && i < 20 {
			level = .81
		}
		r.density = append(r.density, level)
	}
	s.Bars = append(s.Bars, len(s.Points))
	r.directVideo()
	if len(r.walls) != 3 || r.walls[1].start != 16*4 || r.walls[2].start != 24*4 {
		t.Fatal(r.walls)
	}
	var a, b concertFrame
	r.videoAt(&a, 66, 0)
	r.videoAt(&b, 95, 0)
	r.videoAt(&b, 66, 0)
	if a != b || a[34] != .5 || a[32] == a[33] {
		t.Fatal("video seek", a, b)
	}
}
