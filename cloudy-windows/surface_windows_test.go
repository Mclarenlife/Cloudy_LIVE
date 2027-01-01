package app

import (
	"github.com/egoist/mygo/ui"
	"os"
	"testing"
)

func TestConcertWindowsSurface(t *testing.T) {
	for _, tc := range []struct {
		size           ui.Size
		scale, quality float32
		w, h           int
	}{
		{ui.Size{Width: 1920, Height: 1080}, 1, 0, 1280, 720},
		{ui.Size{Width: 1200, Height: 810}, 2, 1, 1600, 1080},
		{ui.Size{Width: 1080, Height: 1920}, 2, 2, 1214, 2160},
		{ui.Size{Width: 801, Height: 551}, 1, 1, 800, 550},
		{ui.Size{}, 1, 1, 0, 0},
	} {
		w, h := stageExtent(tc.size, tc.scale, tc.quality)
		if w != tc.w || h != tc.h {
			t.Fatalf("got %dx%d for %+v", w, h, tc)
		}
	}
	worker := stageWorker{jobs: make(chan stageRequest, 1)}
	worker.queue(stageRequest{width: 880})
	worker.queue(stageRequest{})
	worker.queue(stageRequest{width: 1200, credits: concertBanner{"歌名", "artist"}, pixels: []byte{9}, line: concertText{"original", "译文"}})
	j := <-worker.jobs
	if j.width != 1200 || j.credits.title != "歌名" || j.line.right != "译文" || j.pixels[0] != 9 {
		t.Fatal("dropped metadata on resume")
	}
}

func TestConcertWindowsPackage(t *testing.T) {
	if os.Getenv("CLOUDY_CHECK_PACKAGE") != "1" {
		t.Skip("requires staged application")
	}
	if _, err := loadStage(); err != nil {
		t.Fatal(err)
	}
}
