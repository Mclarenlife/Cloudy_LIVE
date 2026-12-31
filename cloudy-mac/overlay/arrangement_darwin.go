package app

import (
	"fmt"
	"sort"
	"strings"
	"time"
	"unicode"

	"github.com/nya-owo/cloudy/internal/beat"
	"github.com/nya-owo/cloudy/internal/lyrics"
)

type concertPart struct {
	start int
	name  string
	cue   int
	level float32
	shots []int
}
type wallCue struct{ start, look int }
type cameraKey struct{ start, pose int }
type arrangement struct {
	cuts    []concertCut
	steps   []footsteps
	bursts  []burstCue
	walls   []wallCue
	route   []cameraKey
	score   *beat.ConcertScore
	parts   []concertPart
	first   *lyrics.Line
	n       int
	shift   time.Duration
	palette int
	density []float32
}

type phraseStats struct {
	start, end                                                 int
	power, bass, mid, air, attacks, width, repeat, voice, rise float32
}

func (p phraseStats) energy() float32 { return .56*p.power + .18*p.air + .12*p.bass + .14*p.attacks }
func concertAbs(v float32) float32 {
	if v < 0 {
		return -v
	}
	return v
}

// Estimate the sung sections using distant repetitions, excluding credits,
// punctuation, ad-libs and immediate echoes.
func concertWords(line string) string {
	if lyrics.IsCredit(line) {
		return ""
	}
	key := strings.Map(func(r rune) rune {
		if unicode.IsLetter(r) || unicode.IsDigit(r) {
			return unicode.ToLower(r)
		}
		return -1
	}, line)
	if len([]rune(key)) < 3 {
		return ""
	}
	return key
}

func (r *arrangement) prepare(s *beat.ConcertScore, lines []lyrics.Line, shift time.Duration) {
	if lyrics.IsPlain(lines) {
		lines = nil
	}
	var first *lyrics.Line
	if len(lines) > 0 {
		first = &lines[0]
	}
	if s == r.score && first == r.first && len(lines) == r.n && shift == r.shift {
		return
	}
	*r = arrangement{score: s, first: first, n: len(lines), shift: shift}
	if s == nil {
		return
	}
	bars := make([]phraseStats, len(s.Bars)-1)
	r.density = make([]float32, len(bars))
	var meanAir, meanBass, meanWidth float32
	for i := range bars {
		u := &bars[i]
		u.start, u.end = s.Bars[i], s.Bars[i+1]
		for _, x := range s.Points[u.start:u.end] {
			u.power += x.Power
			u.bass += x.Bass
			u.mid += x.Mid
			u.air += x.Air
			u.width += x.Width
			u.attacks += max(x.Kick, x.Snare)
		}
		n := float32(u.end - u.start)
		u.power /= n
		u.bass /= n
		u.mid /= n
		u.air /= n
		u.width /= n
		u.attacks = clamp01(2.3 * u.attacks / n)
		r.density[i] = concertDensity(u.bass, u.mid, u.air, u.attacks, u.width)
		meanAir += u.air
		meanBass += u.bass
		meanWidth += u.width
	}
	// One colour family per recording. Sections change its shade and contrast.
	r.palette = 1
	if meanWidth > .25*float32(len(bars)) || meanAir > meanBass*1.09 || (s.BPM > 0 && s.BPM < 95) {
		r.palette = 2
	}
	if meanAir > .34*float32(len(bars)) && meanBass > .38*float32(len(bars)) && s.BPM > 130 {
		r.palette = 3
	}
	type span struct{ first, last time.Duration }
	repeats := map[string]span{}
	vocalStart := time.Duration(-1)
	for _, line := range lines {
		k := concertWords(line.Text)
		if k == "" {
			continue
		}
		if vocalStart < 0 {
			vocalStart = max(0, line.At-shift)
		}
		p, found := repeats[k]
		if !found {
			p.first = line.At
		}
		p.last = line.At
		repeats[k] = p
	}
	for i, line := range lines {
		key := concertWords(line.Text)
		if key == "" {
			continue
		}
		from := line.At - shift
		to := line.End - shift
		if to <= from {
			to = from + 4*time.Second
		}
		to = min(to, from+8*time.Second)
		if i+1 < len(lines) {
			to = min(to, lines[i+1].At-shift)
		}
		j := sort.SearchInts(s.Bars, s.Index(from)+1) - 1
		rep := repeats[key]
		for ; j < len(bars) && s.Time(bars[j].start) < to; j++ {
			u := &bars[j]
			a, b := s.Time(u.start), s.Time(u.end)
			fraction := float32(max(0, min(b, to)-max(a, from))) / float32(b-a)
			u.voice += fraction
			if rep.last-rep.first >= 12*time.Second {
				u.repeat += fraction
			}
		}
	}
	// Pick musical boundaries close to groups of four bars. Changes in vocal
	// activity and repeated text can move a boundary away from the bar group.
	var phrases []phraseStats
	for i := 0; i < len(bars); {
		end := min(i+4, len(bars))
		best := float32(.09)
		for j := i + 2; j <= i+6 && j < len(bars)-1; j++ {
			a, b := bars[j-1], bars[j]
			change := concertAbs(a.energy()-b.energy()) + .22*concertAbs(a.repeat-b.repeat) + .14*concertAbs(a.voice-b.voice) + .3*concertAbs(a.air-b.air) - .045*concertAbs(float32(j-i-4))
			if change > best {
				best = change
				end = j
			}
		}
		if vocalStart >= 4*time.Second && s.Time(bars[i].start) < vocalStart {
			entrance := sort.SearchInts(s.Bars, s.Index(vocalStart))
			if entrance > 0 && s.Time(s.Bars[entrance])-vocalStart > vocalStart-s.Time(s.Bars[entrance-1]) {
				entrance--
			}
			if entrance >= i+2 && entrance <= end+1 {
				end = entrance
			}
		}
		if len(bars)-end < 2 {
			end = len(bars)
		}
		p := phraseStats{start: bars[i].start, end: bars[end-1].end}
		for _, u := range bars[i:end] {
			weight := float32(u.end-u.start) / float32(p.end-p.start)
			p.power += weight * u.power
			p.bass += weight * u.bass
			p.air += weight * u.air
			p.attacks += weight * u.attacks
			p.width += weight * u.width
			p.voice += weight * u.voice
			p.repeat += weight * u.repeat
		}
		p.rise = bars[end-1].energy() - bars[i].energy()
		phrases = append(phrases, p)
		i = end
	}
	var mean, peak float32
	peakIndex := -1
	for i, p := range phrases {
		mean += p.energy() / float32(len(phrases))
		if p.energy() >= peak {
			peak = p.energy()
			peakIndex = i
		}
	}
	// Audio recurrence compares the contour within a phrase, not just its gain.
	recurrence := func(i int) bool {
		p := phrases[i]
		for j, v := range phrases {
			if j >= i-1 && j <= i+1 {
				continue
			}
			var diff float32
			for k := 0; k < 16; k++ {
				x, y := s.Points[p.start+(p.end-p.start)*k/16], s.Points[v.start+(v.end-v.start)*k/16]
				diff += concertAbs(x.Power-y.Power) + concertAbs(x.Bass-y.Bass) + concertAbs(x.Air-y.Air) + .32*concertAbs(x.Kick-y.Kick)
			}
			if diff/16 < .21 {
				return true
			}
		}
		return false
	}
	for i, p := range phrases {
		e := p.energy()
		part := concertPart{p.start, "主歌", 5, .42, []int{1, 6, 7, 2}}
		switch {
		case (vocalStart >= 4*time.Second && s.Time(p.end) <= vocalStart+time.Second) || (i == 0 && p.repeat < .25 && (p.voice < .1 || e < mean*.77)):
			part = concertPart{p.start, "前奏", 0, .24, []int{3, 1, 8, 6}}
		case i == len(phrases)-1 && e < mean*.85 && p.repeat < .16:
			part = concertPart{p.start, "尾奏", 0, .19, []int{1, 3}}
		case i == peakIndex && peak > mean*1.07 && peak > .21:
			part = concertPart{p.start, "高潮", 4, 1, []int{8, 2, 3, 9}}
		case p.repeat > .41 || (e > mean*1.05 && (len(repeats) == 0 || p.repeat > .14) && recurrence(i) && e > .22):
			part = concertPart{p.start, "副歌", 2, .82, []int{7, 3, 6, 8}}
		case i+1 < len(phrases) && phrases[i+1].energy() > e+.095 && p.rise > .045 && i > 0:
			part = concertPart{p.start, "铺垫", 3, .60, []int{6, 2, 1}}
		case (len(repeats) > 0 && p.voice < .07) || (i > 0 && e < mean*.74):
			part = concertPart{p.start, "间奏", 1, .32, []int{3, 4, 9, 6}}
		case len(repeats) == 0:
			part = concertPart{p.start, "主题", 5, .48, []int{8, 2, 3, 9}}
		}
		if len(r.parts) > 0 && r.parts[len(r.parts)-1].name == part.name {
			continue
		}
		r.parts = append(r.parts, part)
	}
	r.bursts = concertBursts(s)
	r.blockSinger()
	r.directVideo()
}

// A light cue is only a suggestion at a confirmed change of texture.
func concertWallLook(cue int, density float32, prev int) int {
	// Each arrangement has a quiet and a dense treatment, selected
	// only at a sustained musical change, never from a frame timer.
	alternatives := [...]int{8, 6, 7, 7, 9, 6}
	threshold := [...]float32{.39, .34, .68, .59, .72, .43}
	look := cue
	if density >= threshold[cue] {
		look = alternatives[cue]
	}
	if look == prev {
		if cue != prev {
			return cue
		}
		return alternatives[cue]
	}
	return look
}

func (r *arrangement) directVideo() {
	s := r.score
	r.route = nil
	r.directCuts()
	r.walls = []wallCue{{0, r.parts[0].cue}}
	// Require two sustained bars away from the held baseline. Never cut on
	// just a lyric boundary, camera change or a transient drum fill.
	base := (r.density[0] + r.density[min(1, len(r.density)-1)]) * .5
	last := 0
	part, step, next := 0, 0, 0
	for i, level := range r.density {
		start := s.Bars[i]
		if part+1 < len(r.parts) && start >= r.parts[part+1].start {
			part++
			step = 0
		}
		section := r.parts[part]
		if i >= next {
			pose := section.shots[step%len(section.shots)]
			if len(r.route) > 0 && pose == r.route[len(r.route)-1].pose {
				step++
				pose = section.shots[step%len(section.shots)]
			}
			r.route = append(r.route, cameraKey{start, pose})
			step++
			hold := 4
			if section.level > .7 {
				hold = 3
			}
			if s.BPM > 144 {
				hold++
			}
			next = i + hold
		}
		if i-last < 8 || i+1 == len(r.density) {
			continue
		}
		delta, nextDelta := level-base, r.density[i+1]-base
		if concertAbs(delta) < .13 || concertAbs(nextDelta) < .13 || delta*nextDelta <= 0 {
			continue
		}
		mean := (level + r.density[i+1]) * .5
		prev := r.walls[len(r.walls)-1].look
		if look := concertWallLook(section.cue, mean, prev); look != prev {
			r.walls = append(r.walls, wallCue{start, look})
			last, base = i, mean
		}
	}
}

func (r *arrangement) videoAt(frame *concertFrame, index, manual int) {
	s := r.score
	phase := s.Points[index].Phase
	k := sort.Search(len(r.walls), func(i int) bool { return r.walls[i].start > index }) - 1
	w := r.walls[k]
	frame[32], frame[33] = float32(r.walls[max(0, k-1)].look), float32(w.look)
	frame[34] = clamp01((phase - s.Points[w.start].Phase) / 4)
	n := sort.Search(len(r.route), func(i int) bool { return r.route[i].start > index }) - 1
	a, b := r.route[n], r.route[min(n+1, len(r.route)-1)]
	frame[8] = float32(manual)
	if manual == 0 && len(r.cuts) > 0 {
		i := sort.Search(len(r.cuts), func(i int) bool { return r.cuts[i].index > index }) - 1
		frame[8] = float32(r.cuts[max(i, 0)].camera)
	}
	frame[35], frame[36] = float32(a.pose), float32(b.pose)
	frame[37] = clamp01((phase - s.Points[a.start].Phase) / max(1, s.Points[b.start].Phase-s.Points[a.start].Phase))
}

func (r *arrangement) partAt(pos time.Duration) int {
	i := r.score.Index(pos)
	return max(0, sort.Search(len(r.parts), func(j int) bool { return r.parts[j].start > i })-1)
}

// Stateless lookup makes a seek land in exactly the same lighting and shot.
func (r *arrangement) frame(pos time.Duration, pref concertPreferences, motion int) concertFrame {
	s := r.score
	point := s.Points[s.Index(pos)]
	// Compensate about one display interval for rendering and presentation.
	pulse := s.Points[s.Index(pos+30*time.Millisecond)]
	j := r.partAt(pos)
	part := r.parts[j]
	prior := r.parts[max(0, j-1)]
	d := conductor{low: point.Bass, mid: point.Mid, high: point.Air, energy: point.Power, width: point.Width,
		drive: clamp01(part.level * (.25 + .84*point.Power)), fixture: part.level, beat: float64(point.Phase), lastCut: float64(s.Points[part.start].Phase),
		cue: part.cue, previous: prior.cue, kick: pulse.Kick, spark: pulse.Snare}
	if j+1 < len(r.parts) {
		next := r.parts[j+1]
		left := s.Points[next.start].Phase - point.Phase
		d.lift = clamp01((1 - left/4) * max(0, next.level-part.level) * 2)
	}
	if pref.Palette == 0 || pref.Palette == 4 {
		pref.Palette = r.palette
	}
	frame := d.frame(pos, pref, motion)
	r.steps[s.Index(pos)].apply(&frame)
	if i := sort.Search(len(r.bursts), func(i int) bool { return r.bursts[i].at > pos }); i > 0 {
		r.bursts[i-1].apply(&frame, pos)
	}
	if motion == 2 {
		r.videoAt(&frame, s.Index(pos), pref.Camera)
	}
	frame[roofChannel] = concertRoof(s.BPM)
	// Fade in the new bank during beat one. Lookups remain deterministic on seek.
	bar := max(0, min(len(r.density)-1, sort.SearchInts(s.Bars, s.Index(pos)+1)-1))
	ramp := clamp01(point.Phase - s.Points[s.Bars[bar]].Phase)
	frame[densityChannel] = lerp(r.density[max(0, bar-1)], r.density[bar], ramp*ramp*(3-2*ramp))
	if motion == 2 && !pref.Soft {
		// Keep the kick attack sharp. Its decay is already fitted to audio time.
		frame[1] = clamp01(pulse.Kick * 1.23)
		frame[16] = clamp01(pulse.Snare * 1.16)
	}
	return frame
}

func (a *app) concertPlanMenu() menuAction {
	r := &a.concert.plan
	score, pct := a.pl.ConcertScore()
	item := menuAction{label: "演出编排", note: "实时跟随"}
	if score == nil || len(r.parts) == 0 || r.score != score {
		if pct >= 0 {
			item.note = fmt.Sprintf("分析中 %d%%", pct)
		}
		return item
	}
	active := r.partAt(a.pl.Position())
	item.note = r.parts[active].name
	var entries []menuAction
	for i, part := range r.parts {
		at := score.Time(part.start)
		entries = append(entries, menuAction{label: clock(at) + "  " + part.name, checked: i == active, do: func() {
			if cur, _ := a.pl.ConcertScore(); cur == score {
				a.pl.Seek(at)
			}
		}})
	}
	item.sub = [][]menuAction{entries}
	return item
}
