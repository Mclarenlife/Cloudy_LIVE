package app

import (
	"fmt"
	"os"
	"path/filepath"

	"github.com/ebitengine/purego"
	_ "github.com/egoist/mygo/native" // register MyGo's NSView host
	"github.com/egoist/mygo/ui"
)

type concertSurface struct {
	cover func(uintptr, *byte, int32)

	banner        func(uintptr, string, string)
	lastBanner    concertBanner
	view          uintptr
	lyric         func(uintptr, string, string)
	lastLine      concertText
	draw          func(uintptr, *concertFrame)
	hide, release func(uintptr)
}

func (h *concertSurface) NativeView() uintptr { return h.view }
func (h *concertSurface) open() error {
	if h.view != 0 {
		return nil
	}
	exe, err := os.Executable()
	if err != nil {
		return err
	}
	lib, err := purego.Dlopen(filepath.Join(filepath.Dir(exe), "../Frameworks/LiveStage.dylib"), purego.RTLD_LOCAL|purego.RTLD_NOW)
	if err != nil {
		return err
	}
	var create func() uintptr
	purego.RegisterLibFunc(&create, lib, "CLCreate")
	purego.RegisterLibFunc(&h.cover, lib, "CLCover")
	purego.RegisterLibFunc(&h.banner, lib, "CLBanner")
	purego.RegisterLibFunc(&h.lyric, lib, "CLLyrics")
	purego.RegisterLibFunc(&h.draw, lib, "CLDraw")
	purego.RegisterLibFunc(&h.hide, lib, "CLHide")
	purego.RegisterLibFunc(&h.release, lib, "CLRelease")
	h.view = create()
	if h.view == 0 {
		return fmt.Errorf("Metal 或舞台材质不可用")
	}
	return nil
}
func (h *concertSurface) close() {
	if h.view != 0 {
		h.release(h.view)
		h.view = 0
		h.lastLine = concertText{}
		h.lastBanner = concertBanner{}
	}
}

func (h *concertSurface) mount(rect func() ui.Rect) {
	ui.NativeView(h).Style(at(rect)).PassThrough(true)
}
func (h *concertSurface) suspend() {
	if h.view != 0 {
		h.hide(h.view)
	}
}
func (h *concertSurface) present(f concertFrame, credits concertBanner, line concertText, cover []byte, changed bool, _ ui.Size, _ float32) {
	if h.view == 0 {
		return
	}
	if changed {
		if len(cover) == concertCoverSize*concertCoverSize*4 {
			h.cover(h.view, &cover[0], int32(len(cover)))
		} else {
			h.cover(h.view, nil, 0)
		}
	}
	if credits != h.lastBanner {
		h.banner(h.view, credits.title, credits.artist)
		h.lastBanner = credits
	}
	if line != h.lastLine {
		h.lyric(h.view, line.left, line.right)
		h.lastLine = line
	}
	h.draw(h.view, &f)
}
