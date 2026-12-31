package app

import (
	"fmt"
	"math"
	"os"
	"path/filepath"
	"time"

	"github.com/ebitengine/purego"
	_ "github.com/egoist/mygo/native" // register MyGo's NSView host
	s "github.com/egoist/mygo/style"
	"github.com/egoist/mygo/ui"
	"github.com/nya-owo/cloudy/internal/lyrics"
	"github.com/nya-owo/cloudy/internal/music"
	"github.com/nya-owo/cloudy/internal/player"
)

type concertPreferences struct {
	Camera   int
	Palette  int
	Quality  int // zero means default
	Captions bool
	Soft     bool
}
type concertHost struct {
	view          uintptr
	draw          func(uintptr, *[12]float32)
	hide, release func(uintptr)
}

func (h *concertHost) NativeView() uintptr { return h.view }
func (h *concertHost) open() error {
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
	purego.RegisterLibFunc(&h.draw, lib, "CLDraw")
	purego.RegisterLibFunc(&h.hide, lib, "CLHide")
	purego.RegisterLibFunc(&h.release, lib, "CLRelease")
	h.view = create()
	if h.view == 0 {
		return fmt.Errorf("Metal 或舞台材质不可用")
	}
	return nil
}
func (h *concertHost) close() {
	if h.view != 0 {
		h.release(h.view)
		h.view = 0
	}
}

// The envelope is reset on a seek or track change. Timings are in audible
// media seconds, independent of the monitor's frame rate and playback rate.
type conductor struct {
	track                  music.TrackKey
	prev                   time.Duration
	power, low, kick, lift float32
	nextWave               time.Duration
	beat                   float64
}

func (d *conductor) read(p *player.Player, pref concertPreferences, motion int) [12]float32 {
	pos := p.Position()
	tr := p.Current()
	if tr == nil {
		return [12]float32{}
	}
	dt := (pos - d.prev).Seconds()
	if tr.Key() != d.track || dt < 0 || dt > .45 {
		*d = conductor{track: tr.Key()}
		dt = 0
	}
	d.prev = pos
	levels, ok := p.Levels()
	band := func(bins []float32) float32 {
		var total float32
		for _, v := range bins {
			total += v * v
		}
		return clamp01(float32(math.Sqrt(float64(total)/float64(len(bins)))) * 1.6)
	}
	lo, mid, hi := band(levels[:6]), band(levels[6:16]), band(levels[16:])
	if an, valid := p.Analysis(); valid && ok {
		lo = max(lo, an.Low)
		hi = max(hi, band(an.R[44:]))
	}
	if !ok {
		lo, mid, hi = .36, .4, .28
	}
	instant := lo*.5 + mid*.35 + hi*.15
	if dt <= 0 {
		d.power = instant
	} else {
		d.power = lerp(d.power, instant, float32(1-math.Exp(-dt*4)))
	}
	d.kick = max(d.kick*float32(math.Exp(-dt*8)), clamp01((lo-d.low)*3))
	d.low = lo
	bpm, confidence, heard := p.AnalysisBPM()
	if !heard || confidence < .2 {
		bpm = 108
	}
	if elapsed, recent := p.AnalysisSinceBeat(); recent && heard && confidence >= .2 {
		d.kick = max(d.kick, float32(math.Exp(-elapsed.Seconds()*9))*lo)
	}
	if !ok || dt == 0 {
		d.kick = 0
	}
	if pos >= d.nextWave && p.Duration() > 0 {
		d.nextWave = pos + 400*time.Millisecond
		wave, n := p.Wave()
		i := int(float64(pos) / float64(p.Duration()) * player.WaveBuckets)
		d.lift = 0
		if i >= 2 && i+4 < n {
			before := wave[i-2] + wave[i-1] + wave[i]
			after := wave[i+2] + wave[i+3] + wave[i+4]
			d.lift = clamp01((after - before) / (.025 + before))
		}
	}
	// Integrate tempo changes so an updated estimate never jumps several shots.
	if dt == 0 && d.beat == 0 {
		d.beat = pos.Seconds() * bpm / 60
	}
	d.beat += dt * bpm / 60
	beat := float32(d.beat)
	t := float32(pos.Seconds())
	camera := pref.Camera
	if motion < 2 {
		t, beat = 0, 0
		if camera == 5 {
			camera = 1
		}
		d.kick, d.lift = 0, 0
		if motion == 0 {
			d.power, lo, mid, hi = .4, .36, .4, .28
		}
	}
	if pref.Soft {
		d.kick = 0
		d.lift = 0
	}
	return [12]float32{t, d.kick, d.power, beat, lo, mid, hi, d.lift, float32(camera), float32(pref.Quality + 1), float32(motion), float32(pref.Palette)}
}

func (a *app) concertView() {
	host := &a.concert
	if a.win == nil {
		return
	} // layout-only MyGo tests
	if err := host.open(); err != nil {
		fmt.Fprintln(os.Stderr, "Cloudy 现场:", err)
		ui.Column().Style(fills, centered).Children(func() {
			ui.Text("现场加载失败，请检查 Metal 支持和应用资源").Style(s.TextColor(white))
		})
		return
	}
	ui.NativeView(host).Style(fills).PassThrough(true)
	ui.OnCleanup(func() {
		if host.view != 0 {
			host.hide(host.view)
		}
	})
	c := ui.Current()
	var d conductor
	ticks := ticking(func() time.Duration {
		if a.settings.Concert.Quality < 0 {
			return time.Second / 24
		}
		return time.Second / 30
	}, func() bool { return !c.WindowHidden().Get() && a.npShown() && a.pl.Playing() && a.motion != motionOff })
	type sample struct {
		Tick    int
		Pos     time.Duration
		Style   concertPreferences
		Motion  int
		Hidden  bool
		Track   music.TrackKey
		Playing bool
	}
	follow(func() sample {
		m := 2
		if a.motion == motionLite {
			m = 1
		}
		if a.motion == motionOff {
			m = 0
		}
		state := sample{Tick: ticks(), Style: a.settings.Concert, Motion: m, Hidden: c.WindowHidden().Get() || !a.npShown(), Playing: a.pl.Playing()}
		if tr := a.pl.Current(); tr != nil {
			state.Track = tr.Key()
		}
		if !state.Playing {
			state.Pos = a.pl.Position()
		}
		return state
	}, func(state, _ sample) {
		if host.view == 0 {
			return
		}
		if state.Hidden {
			host.hide(host.view)
			return
		}
		frame := d.read(a.pl, state.Style, state.Motion)
		host.draw(host.view, &frame)
	})
}
func (a *app) concertCaption() {
	ui.Column().Style(s.Grow(1), s.Align(s.Center), s.Justify(s.End), s.PaddingBottom(20)).PassThrough(true).Children(func() {
		when(func() bool { return a.settings.Concert.Captions }, func() {
			hidden := ui.Current().WindowHidden()
			tick := ticking(func() time.Duration { return 90 * time.Millisecond }, func() bool { return a.npShown() && a.pl.Playing() && !hidden.Get() })
			line := now(func() string {
				tick()
				lines, _ := a.shownLyrics()
				if len(lines) == 0 || lyrics.IsPlain(lines) {
					return ""
				}
				pos := a.lyricPos()
				i := lyrics.Index(lines, pos)
				if i < 0 || lines[i].End > 0 && pos > lines[i].End+time.Second {
					return ""
				}
				return lines[i].Text
			})
			ui.Text(line).Style(s.FontSize(19), s.FontWeight(700), s.SingleLine(true), s.TextColor(white), s.PaddingX(32))
		})
	})
}
func (a *app) concertMenu() {
	pref := &a.settings.Concert
	b := ui.ButtonBase().Style(s.Padding(6, 10, 6, 14), s.Radius(999), s.Gap(4), s.Align(s.Center), s.Background(s.Transparent), s.Hover(s.Background(white.Alpha(.06))), turnColors).FocusRing(false).Label("现场设置").Tooltip("机位、灯光与画质")
	b.Children(func() {
		ui.Text("现场设置").Style(s.FontSize(13), s.FontWeight(600), s.TextColor(white.Alpha(.82)))
		ui.Icon(iconDown).Style(square(12), s.TextColor(white.Alpha(.82)))
	})
	b.OnClick(func() {
		choose := func(title string, field *int, offset int, labels ...string) menuAction {
			item := menuAction{label: title}
			var options []menuAction
			for i, name := range labels {
				n := i + offset
				if n == *field {
					item.note = name
				}
				options = append(options, menuAction{label: name, checked: n == *field, do: func() { *field = n; a.settings.save() }})
			}
			item.sub = [][]menuAction{options}
			return item
		}
		a.menuBelow(b, false, [][]menuAction{{
			choose("机位", &pref.Camera, 0, "自动导播", "舞台正面", "内场前排", "高空摇臂", "俯瞰全场", "环绕中心台"),
			choose("灯光", &pref.Palette, 0, "自动变色", "熔金", "冰蓝", "紫罗兰"),
			choose("画质", &pref.Quality, -1, "节能", "标准", "精细"),
		}, {
			{label: "显示歌词", checked: pref.Captions, do: func() { pref.Captions = !pref.Captions; a.settings.save() }},
			{label: "减弱闪光", checked: pref.Soft, do: func() { pref.Soft = !pref.Soft; a.settings.save() }},
		}}, nil)
	})
}
