package app

import (
	"image"
	"image/color"
	"testing"
	"time"

	"github.com/egoist/mygo/ui"
	"github.com/nya-owo/cloudy/internal/music"
)

func TestConcertControls(t *testing.T) {
	for _, size := range [][2]float32{{880, 580}, {1200, 800}} {
		for _, dark := range []bool{true, false} {
			a := newTestApp()
			a.settings = defaultSettings()
			tr := fixtureTrack(1, music.Track{Name: "现场测试", Duration: 200000})
			a.pl.Cue([]music.Track{tr})
			a.pl.SetLyrics(nil)
			a.nowPlaying = true
			tt := ui.NewTester(a.view, size[0], size[1])
			tt.SetDark(dark)
			settle := func() { tt.Frame(); tt.Advance(time.Second); tt.Frame() }
			settle()
			tt.Click("现场")
			settle()
			if a.npPane != paneConcert {
				t.Fatalf("cannot open concert at %v dark=%v", size, dark)
			}
			tt.Click("现场设置")
			settle()
			if _, ok := tt.Find("场景"); !ok {
				t.Fatal("missing stage selector")
			}
			if _, ok := tt.Find("减弱闪光"); !ok {
				t.Fatalf("missing lighting menu at %v dark=%v", size, dark)
			}
			tt.Click("减弱闪光")
			settle()
			if !a.settings.Concert.Soft {
				t.Fatal("flash reduction did not toggle")
			}
			tt.Click("歌词")
			settle()
			if a.npPane != paneLyrics || a.pl.Current().Key() != tr.Key() {
				t.Fatal("failed to return to the same song")
			}
		}
	}
}

// Identical time and tempo must not produce an identical show for every mix.
func TestConcertCuesFollowAudio(t *testing.T) {
	tests := []struct {
		name   string
		sample concertAudio
		want   int
	}{
		{"silence", concertAudio{}, 0},
		{"wide pads", concertAudio{loud: .66, width: .85, low: .13, mid: .38, high: .36}, 1},
		{"bass groove", concertAudio{loud: .69, low: .8, mid: .22, high: .1}, 2},
		{"voice", concertAudio{loud: .68, low: .21, mid: .71, high: .49}, 5},
	}
	for _, tc := range tests {
		var d conductor
		d.reset(music.TrackKey{}, 0)
		for n := 0; n < 80; n++ {
			d.advance(tc.sample, 1./30)
		}
		if d.cue != tc.want {
			t.Errorf("%s got cue %d want %d", tc.name, d.cue, tc.want)
		}
	}
	var d conductor
	d.reset(music.TrackKey{}, 0)
	for n := 0; n < 900; n++ {
		d.advance(concertAudio{}, 1./30)
	}
	if d.cue != 0 || d.drive != 0 {
		t.Error("sustained silence should not cycle the rig")
	}
}

func TestConcertPhraseAndSeek(t *testing.T) {
	var d conductor
	d.reset(music.TrackKey{}, 0)
	firstPeak := false
	for n := 0; n < 640; n++ {
		s := concertAudio{loud: .23, low: .1, mid: .2, high: .05, bpm: 120}
		if n >= 105 {
			s.loud = .96
			s.low = .68
			s.mid = .53
			s.high = .49
		}
		if n >= 105 && n%15 == 0 {
			s.onset = 1
			s.synced = true
		}
		lastCut, prev := d.lastCut, d.cue
		d.advance(s, 1./30)
		if d.cue != prev && d.beat-lastCut < 3.85 {
			t.Fatal("unstable cue")
		}
		if d.cue == 4 && n < 200 {
			firstPeak = true
		}
	}
	if !firstPeak {
		t.Fatal("no fan on the first big rise")
	}
	d.kick, d.lift, d.spark = 1, 1, 1
	f := d.frame(time.Second, concertPreferences{Soft: true, Screen: 4, Lights: 2}, 2)
	if f[1] != 0 || f[7] != 0 || f[16] != 0 || f[20] != 4 || f[21] != 2 || f[22] != 1 {
		t.Fatal("manual overrides or flash reduction lost")
	}
	d.reset(music.TrackKey{}, 9*time.Second)
	if d.ready || d.lift != 0 || d.kick != 0 || d.drive != 0 || d.lastCut != d.beat {
		t.Fatal("stale activity after seek")
	}
}

func TestConcertAperture(t *testing.T) {
	from, box := ui.Rect{X: 38, Y: 606, W: 924, H: 74}, ui.Rect{W: 1000, H: 700}
	for _, k := range []float32{0, .17, .55, .91, 1, .72, .25, .81, 0} {
		clip, inner, r := concertAperture(from, box, k)
		if clip != lerpRect(from, box, k) || clip.X+inner.X != 0 || clip.Y+inner.Y != 0 || inner.W != box.W || inner.H != box.H || r != from.H*.5*(1-k) {
			t.Fatalf("stage stretched at %f: %v %v", k, clip, inner)
		}
	}
}
func TestConcertThumbnail(t *testing.T) {
	if concertThumbnail(nil) != nil {
		t.Fatal("empty cover")
	}
	img := image.NewRGBA(image.Rect(4, 7, 12, 11))
	for y := 7; y < 11; y++ {
		for x := 6; x < 10; x++ {
			img.SetRGBA(x, y, color.RGBA{R: 184, G: 34, B: 82, A: 255})
		}
	}
	p := concertThumbnail(img)
	if len(p) != concertCoverSize*concertCoverSize*4 || p[0] != 184 || p[len(p)-1] != 255 {
		t.Fatal("crop or channel order")
	}
}

func TestConcertSceneSwitch(t *testing.T) {
	var d conductor
	pref := concertPreferences{Camera: 1, Screen: 11}
	first := d.frame(10*time.Second, pref, 2)
	pref.Scene = 1
	ring := d.frame(10*time.Second, pref, 2)
	if first[50] != 0 || ring[50] != 1 || ring[20] != 11 {
		t.Fatal("stage choice")
	}
	ring[50] = 0
	if first != ring {
		t.Fatal("stage change altered timing, camera or colors")
	}
}
