package app

import (
	"fmt"
	"os"
	"path/filepath"
	"strings"
	"time"

	"github.com/ebitengine/purego"
	_ "github.com/egoist/mygo/native" // register MyGo's NSView host
	s "github.com/egoist/mygo/style"
	"github.com/egoist/mygo/ui"
	"github.com/nya-owo/cloudy/internal/lyrics"
	"github.com/nya-owo/cloudy/internal/music"
)

type concertPreferences struct {
	Camera         int
	Palette        int
	Screen, Lights int
	Quality        int // zero means default
	Captions       bool
	HideWallLyrics bool
	Soft           bool
}
type concertBanner struct{ title, artist string }

func concertCredits(tr *music.Track) concertBanner {
	if tr == nil {
		return concertBanner{}
	}
	return concertBanner{strings.TrimSpace(tr.Name), strings.TrimSpace(tr.ArtistNames())}
}

type concertHost struct {
	banner        func(uintptr, string, string)
	lastBanner    concertBanner
	plan          arrangement
	view          uintptr
	lyric         func(uintptr, string, string)
	lastLine      concertText
	draw          func(uintptr, *concertFrame)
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
func (h *concertHost) close() {
	if h.view != 0 {
		h.release(h.view)
		h.view = 0
		h.lastLine = concertText{}
		h.lastBanner = concertBanner{}
	}
}

type concertText struct{ left, right string }

func concertLines(lines []lyrics.Line, pos time.Duration, translate bool) concertText {
	if lyrics.IsPlain(lines) {
		return concertText{}
	}
	i := lyrics.Index(lines, pos)
	if i < 0 || lyrics.IsCredit(lines[i].Text) {
		return concertText{}
	}
	end := lines[i].End
	if end <= lines[i].At {
		end = lines[i].At + 8*time.Second
	}
	if pos > end+250*time.Millisecond {
		return concertText{}
	}
	left := strings.TrimSpace(lines[i].Text)
	right := strings.TrimSpace(lines[i].Translation)
	if left == "" || !translate || right == "" {
		right = left
	}
	return concertText{left, right}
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
		host.plan = arrangement{}
		if host.view != 0 {
			host.hide(host.view)
		}
	})
	c := ui.Current()
	var d conductor
	var lastCover *artwork
	var colors [6]float32
	ticks := ticking(func() time.Duration {
		if a.settings.Concert.Quality < 0 {
			return time.Second / 24
		}
		return time.Second / 30
	}, func() bool { return !c.WindowHidden().Get() && a.npShown() && a.pl.Playing() && a.motion != motionOff })
	type sample struct {
		Tick     int
		Pos      time.Duration
		Style    concertPreferences
		Motion   int
		Hidden   bool
		Track    music.TrackKey
		Playing  bool
		Banner   concertBanner
		Line     concertText
		Timed    bool
		Progress int
		Cover    *artwork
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
			state.Banner = concertCredits(tr)
			if state.Style.Palette == 0 {
				// Query this track's cache key, since npArt may still refer to
				// the previous track while the new image loads.
				state.Cover = a.art.get(sizedImage(tr.Album.ImageURL, 600), true)
			}
			_, state.Progress = a.pl.ConcertScore()
			if !state.Style.HideWallLyrics {
				lines, _ := a.shownLyrics()
				state.Timed = len(lines) > 0 && !lyrics.IsPlain(lines)
				state.Line = concertLines(lines, a.lyricPos(), a.settings.LyricTrans)
			}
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
		lines, _ := a.shownLyrics()
		score, _ := a.pl.ConcertScore()
		shift := time.Duration(0)
		if tr := a.pl.Current(); tr != nil {
			shift = a.lyricShift(tr.Ref())
		}
		host.plan.prepare(score, lines, shift)
		var frame concertFrame
		if score != nil {
			frame = host.plan.frame(a.pl.Position(), state.Style, state.Motion)
		} else {
			frame = d.read(a.pl, state.Style, state.Motion)
		}
		// Keep the two side displays in frame throughout a timed song, including
		// short gaps, so individual words never cause camera cuts.
		if state.Timed && state.Style.Camera == 0 {
			switch frame[8] {
			case 3, 4:
				frame[8] = 7
			case 2, 5:
				frame[8] = 8
			default:
				frame[8] = 6
			}
		}
		if state.Cover != lastCover {
			lastCover = state.Cover
			colors = concertCover(lastCover)
		}
		concertApplyCover(&frame, state.Style, colors)
		if state.Banner != host.lastBanner {
			host.banner(host.view, state.Banner.title, state.Banner.artist)
			host.lastBanner = state.Banner
		}
		if state.Line != host.lastLine {
			host.lyric(host.view, state.Line.left, state.Line.right)
			host.lastLine = state.Line
		}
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
			a.concertPlanMenu(),
			choose("机位", &pref.Camera, 0, "自动导播", "舞台正面", "内场前排", "高空摇臂", "俯瞰全场", "环绕中心台"),
			choose("配色", &pref.Palette, 0, "跟随封面", "熔金", "冰蓝", "紫罗兰", "按音频选色"),
			choose("巨幕", &pref.Screen, 0, "跟随音乐", "日蚀", "极光", "夜城", "万花镜", "日冕", "声浪"),
			choose("灯阵", &pref.Lights, 0, "跟随音乐", "垂直光幕", "平行扫光", "交叉矩阵", "收束天幕", "全场扇形", "螺旋追光"),
			choose("画质", &pref.Quality, -1, "节能", "标准", "精细"),
		}, {
			{label: "巨幕歌词", checked: !pref.HideWallLyrics, do: func() { pref.HideWallLyrics = !pref.HideWallLyrics; a.settings.save() }},
			{label: "底部字幕", checked: pref.Captions, do: func() { pref.Captions = !pref.Captions; a.settings.save() }},
			{label: "减弱闪光", checked: pref.Soft, do: func() { pref.Soft = !pref.Soft; a.settings.save() }},
		}}, nil)
	})
}
