package app

import (
	"fmt"
	"image"
	"os"
	"path/filepath"
	"runtime"
	"sync"
	"time"

	"github.com/ebitengine/purego"
	"github.com/egoist/mygo"
	s "github.com/egoist/mygo/style"
	"github.com/egoist/mygo/ui"
	"golang.org/x/sys/windows"
)

// Packaged resources sit beside the executable in their own subdirectory.
// The isolated profile may still supply an explicit resource override.
func init() {
	if exe, err := os.Executable(); err == nil && filepath.Base(exe) == "Cloudy.exe" {
		mygo.App.SetName("Cloudy")
		mygo.App.SetVersion("1.5.10.14")
		mygo.App.SetPath(mygo.PathResources, filepath.Join(filepath.Dir(exe), "resources"))
	}
}

// The DLL receives only flat buffers. It copies metadata and cover pixels
// before returning and finishes readback before returning the frame.
type stageDLL struct {
	create     func(*byte, int32, *byte, int32) uintptr
	destroy    func(uintptr)
	draw       func(uintptr, *concertFrame, int32, int32, *byte) int32
	cover      func(uintptr, *byte, int32)
	text       func(uintptr, string, string, string, string)
	solid, air []byte
}

var loadStage = sync.OnceValues(func() (*stageDLL, error) {
	exe, err := os.Executable()
	if err != nil {
		return nil, err
	}
	dir := filepath.Dir(exe)
	d := new(stageDLL)
	for name, dst := range map[string]*[]byte{"stage": &d.solid, "air": &d.air} {
		b, err := os.ReadFile(filepath.Join(dir, "resources", name+".filamat"))
		if err != nil || len(b) == 0 {
			return nil, fmt.Errorf("missing %s.filamat", name)
		}
		*dst = b
	}
	lib, err := windows.LoadLibraryEx(filepath.Join(dir, "LiveStage.dll"), 0, windows.LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|windows.LOAD_LIBRARY_SEARCH_SYSTEM32)
	if err != nil {
		return nil, err
	}
	for name, target := range map[string]any{"CLCreate": &d.create, "CLDestroy": &d.destroy, "CLDraw": &d.draw, "CLCover": &d.cover, "CLText": &d.text} {
		proc, err := windows.GetProcAddress(lib, name)
		if err != nil {
			windows.FreeLibrary(lib)
			return nil, err
		}
		purego.RegisterFunc(target, proc)
	}
	return d, nil
})

type stageRequest struct {
	frame         concertFrame
	credits       concertBanner
	line          concertText
	pixels        []byte
	width, height int
	generation    uint64
}

type concertSurface struct {
	worker     *stageWorker
	generation uint64
	bitmap     *ui.Bitmap
	shown      *image.RGBA
	status     *ui.Signal[string]
}
type stageWorker struct {
	jobs       chan stageRequest
	stop, done chan struct{}
	spare      chan *image.RGBA
}

func (h *concertSurface) open() error {
	if _, err := loadStage(); err != nil {
		return err
	}
	if h.bitmap == nil {
		h.bitmap = ui.NewBitmap(image.NewRGBA(image.Rect(0, 0, 1, 1)))
	}
	h.status = ui.NewSignal("")
	return nil
}
func (h *concertSurface) mount(rect func() ui.Rect) {
	ui.Image(h.bitmap).Fit(ui.FillBox).Style(at(rect)).PassThrough(true)
	status := h.status
	when(func() bool { return status.Get() != "" }, func() {
		ui.Column().Style(fills, centered).PassThrough(true).Children(func() {
			ui.Text(func() string { return status.Get() }).Style(s.TextColor(white))
		})
	})
}

func stageExtent(size ui.Size, scale, quality float32) (int, int) {
	if size.Width < 2 || size.Height < 2 || scale <= 0 {
		return 0, 0
	}
	limit := float32(1600)
	if quality <= 0 {
		limit = 1280
	} else if quality >= 2 {
		limit = 2160
	}
	scale = min(scale, limit/max(size.Width, size.Height))
	return max(2, int(size.Width*scale)&^1), max(2, int(size.Height*scale)&^1)
}

// A slow GPU may drop an intermediate pose, never a lyric or cover update.
// Every job describes a whole frame, including the current album image.
func (w *stageWorker) queue(j stageRequest) {
	select {
	case <-w.jobs:
	default:
	}
	w.jobs <- j
}
func (h *concertSurface) present(f concertFrame, b concertBanner, l concertText, pix []byte, _ bool, size ui.Size, scale float32) {
	width, height := stageExtent(size, scale, f[9])
	if width == 0 {
		return
	}
	if h.worker == nil {
		w := &stageWorker{make(chan stageRequest, 1), make(chan struct{}), make(chan struct{}), make(chan *image.RGBA, 2)}
		h.worker = w
		go w.run(h)
	}
	h.worker.queue(stageRequest{f, b, l, pix, width, height, h.generation})
}
func (h *concertSurface) suspend() {
	h.generation++
	if h.worker != nil {
		h.worker.queue(stageRequest{})
	}
}
func (h *concertSurface) close() {
	h.generation++
	if w := h.worker; w != nil {
		h.worker = nil
		close(w.stop)
		select {
		case <-w.done:
		case <-time.After(2 * time.Second):
		}
	}
}

// A Filament engine must stay on its owner thread, including shutdown.
// The player never waits on the driver while opening or resizing a stage.
func (w *stageWorker) run(h *concertSurface) {
	runtime.LockOSThread()
	defer runtime.UnlockOSThread()
	defer close(w.done)
	d, _ := loadStage()
	var handle uintptr
	var last *byte
	var idle <-chan time.Time
	release := func() {
		if handle != 0 {
			d.destroy(handle)
			handle = 0
		}
		last = nil
	}
	defer release()
	for {
		select {
		case <-w.stop:
			return
		case <-idle:
			release()
			idle = nil
		case j := <-w.jobs:
			if j.width == 0 {
				idle = time.After(3 * time.Second)
				continue
			}
			idle = nil
			fresh := handle == 0
			if fresh {
				handle = d.create(&d.solid[0], int32(len(d.solid)), &d.air[0], int32(len(d.air)))
				if handle == 0 {
					w.publish(h, j.generation, nil, "现场初始化失败，请检查 Vulkan 显卡驱动和舞台资源")
					select {
					case <-w.stop:
						return
					case <-time.After(time.Second):
					}
					continue
				}
			}
			var cover *byte
			if len(j.pixels) == concertCoverSize*concertCoverSize*4 {
				cover = &j.pixels[0]
			}
			if fresh || cover != last {
				d.cover(handle, cover, int32(len(j.pixels)))
				last = cover
			}
			d.text(handle, j.credits.title, j.credits.artist, j.line.left, j.line.right)
			var img *image.RGBA
			select {
			case img = <-w.spare:
			default:
			}
			bounds := image.Rect(0, 0, j.width, j.height)
			if img == nil || img.Rect != bounds {
				img = image.NewRGBA(bounds)
			}
			result := d.draw(handle, &j.frame, int32(j.width), int32(j.height), &img.Pix[0])
			if result > 0 {
				w.publish(h, j.generation, img, "")
			} else if result < 0 {
				release()
				w.publish(h, j.generation, nil, "舞台渲染失败，请检查显卡驱动")
				select {
				case <-w.stop:
					return
				case <-time.After(time.Second):
				}
			}
		}
	}
}

func (w *stageWorker) publish(h *concertSurface, gen uint64, img *image.RGBA, msg string) {
	// At most one unpresented image while the main thread is busy.
	ack := make(chan struct{})
	mygo.RunOnMain(func() {
		defer close(ack)
		if h.worker != w || gen != h.generation {
			return
		}
		h.status.Set(msg)
		if img == nil {
			return
		}
		h.bitmap.Update(img)
		if h.shown != nil {
			select {
			case w.spare <- h.shown:
			default:
			}
		}
		h.shown = img
	})
	select {
	case <-ack:
	case <-w.stop:
	}
}
