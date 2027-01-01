package app

import (
	"image"
	"image/png"
	"os"
	"path/filepath"
	"runtime"
	"testing"

	"github.com/egoist/mygo/ui"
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

// Optional driver test for a Vulkan-enabled build host. Exercises the actual
// packaged shader binaries and Go-to-DLL ABI, including paused first draw.
func TestConcertWindowsRender(t *testing.T) {
	dir := os.Getenv("CLOUDY_STAGE_CAPTURE")
	if dir == "" {
		t.Skip("no Vulkan device requested")
	}
	runtime.LockOSThread()
	defer runtime.UnlockOSThread()
	d, err := loadStage()
	if err != nil {
		t.Fatal(err)
	}
	stage := d.create(&d.solid[0], int32(len(d.solid)), &d.air[0], int32(len(d.air)))
	if stage == 0 {
		t.Fatal("Vulkan unavailable")
	}
	defer d.destroy(stage)
	d.cover(stage, nil, 0)
	d.text(stage, "Cloudy Live", "现场乐队", "Sound check", "现场试音")
	for i, scene := range []float32{1, 0, 1} {
		w, h := 512, 336
		if i == 1 {
			w, h = 576, 324
		}
		f := concertFrame{53, .5, .5, 10, .5, .5, .5, .5, 1, 1, 2, 0, 1, 1, 0, .6, .6, .4, 1, .5, 11}
		f[50] = scene
		name := []string{"crown", "runway", "floor"}[i]
		if i == 2 {
			f[8] = 10
			d.text(stage, "Cloudy Live", "现场乐队", "", "")
		}
		img := image.NewRGBA(image.Rect(0, 0, w, h))
		if rc := d.draw(stage, &f, int32(w), int32(h), &img.Pix[0]); rc != 1 {
			t.Fatal("render failed", name, rc)
		}
		var light, dark int
		for n := 0; n < len(img.Pix); n += 4 {
			y := int(img.Pix[n]) + int(img.Pix[n+1]) + int(img.Pix[n+2])
			if y > 320 {
				light++
			}
			if y < 200 {
				dark++
			}
		}
		if light < 1000 || dark < 1000 {
			t.Fatalf("invalid %s: %d light, %d dark", name, light, dark)
		}
		file, err := os.Create(filepath.Join(dir, name+".png"))
		if err != nil {
			t.Fatal(err)
		}
		err = png.Encode(file, img)
		file.Close()
		if err != nil {
			t.Fatal(err)
		}
	}
}
