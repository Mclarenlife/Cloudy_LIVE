package app

import (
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
