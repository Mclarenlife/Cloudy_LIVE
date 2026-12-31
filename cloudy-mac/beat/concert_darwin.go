// Whole-song analysis for the macOS concert view. The detector and beat
// placement routines are those already used by Cloudy's beat package.
package beat

import (
	"context"
	"io"
	"math"
	"sort"
	"time"
)

type ConcertPoint struct {
	Power, Bass, Mid, Air, Width float32
	Kick, Snare, Phase           float32
}

type ConcertScore struct {
	FPS, BPM, Confidence float64
	Points               []ConcertPoint
	Bars                 []int
}

func (s *ConcertScore) Index(t time.Duration) int {
	return min(len(s.Points)-1, max(0, int(math.Round(t.Seconds()*s.FPS))))
}
func (s *ConcertScore) Time(i int) time.Duration {
	return time.Duration(float64(i) * float64(time.Second) / s.FPS)
}

type concertDecoder interface {
	SampleRate() int
	Channels() int
	Read([]float32) (int, error)
}

func ScanConcert(ctx context.Context, src concertDecoder, length time.Duration, progress func(int)) *ConcertScore {
	rate, ch := src.SampleRate(), src.Channels()
	if rate < 8000 || rate > 384000 || ch < 1 || ch > 32 || length <= 0 {
		return nil
	}
	d := newDetector(rate)
	score := &ConcertScore{FPS: d.fps()}
	samples := make([]float32, 4096*ch)
	stereo := make([]float32, 8192)
	var onsets, bass, subPower []float32
	var total int
	var width float32
	column := func(all, lo float32) {
		onsets = append(onsets, all)
		bass = append(bass, lo)
		var power, sub, mid, hi, lowEnergy float64
		for j, db := range d.last {
			linear := math.Pow(10, db*.1)
			power += linear
			if j < d.bass {
				lowEnergy += linear
			}
			v := max(0, min(1, (db+73)/68))
			switch {
			case j < d.bass:
				sub += v / float64(d.bass)
			case j < 28:
				mid += v / float64(28-d.bass)
			default:
				hi += v / float64(Bands-28)
			}
		}
		subPower = append(subPower, float32(math.Sqrt(lowEnergy)))
		score.Points = append(score.Points, ConcertPoint{Power: float32(math.Sqrt(power)), Bass: float32(sub), Mid: float32(mid), Air: float32(hi), Width: width})
	}
	for ctx.Err() == nil {
		n, err := src.Read(samples)
		if err != nil && err != io.EOF {
			return nil
		}
		var diff, energy float64
		frames := n / ch
		for j := 0; j < frames; j++ {
			l, r := samples[ch*j], samples[ch*j+min(1, ch-1)]
			stereo[2*j], stereo[2*j+1] = l, r
			diff += float64((l - r) * (l - r))
			energy += float64(l*l + r*r)
		}
		width = float32(min(1, diff/(1e-7+energy)))
		d.write(stereo[:frames*2], column)
		total += frames
		elapsed := float64(total) / float64(rate)
		if elapsed > 1800 {
			return nil
		}
		progress(min(98, int(100*elapsed/length.Seconds())))
		if n == 0 || err == io.EOF {
			break
		}
	}
	// A cancelled download or an incomplete decoder must not replace the live show.
	if ctx.Err() != nil || len(onsets) < 12 || float64(total)/float64(rate) < length.Seconds()*.91 {
		return nil
	}
	d.write(make([]float32, 2*d.hop), column)
	// Detector column one is centred on audio frame zero.
	score.Points = score.Points[1:]
	onsets = onsets[1:]
	bass = bass[1:]
	score.placeConcert(onsets, bass, subPower[1:])
	return score
}

func concertPercentile(x []float32, percent int) float32 {
	v := append([]float32(nil), x...)
	sort.Slice(v, func(i, j int) bool { return v[i] < v[j] })
	return v[(len(v)-1)*percent/100]
}

func (s *ConcertScore) placeConcert(all, bass, subPower []float32) {
	n := len(all)
	power := make([]float32, n)
	hits := make([]float32, n)
	highs := make([]float32, n)
	for i, p := range s.Points {
		power[i] = p.Power
		highs[i] = max(0, all[i]-bass[i])
		hits[i] = all[i] + bass[i]*1.7
	}
	ref := max(.001, concertPercentile(power, 94))
	strength := level(hits, int(s.FPS/2))
	per, clarity, ok := period(strength, s.FPS, DefaultMinBPM, DefaultMaxBPM)
	var at []int
	phase := 0
	if ok && clarity >= .095 {
		at = walk(strength, per)
		phase = downbeat(bass, at, 4)
		s.BPM = 60 * s.FPS / per
		s.Confidence = clarity
	} else {
		// A quiet passage still needs a slow clock for the camera. Never invent drum hits.
		per = s.FPS * 60 / 90
	}
	s.Bars = []int{0}
	for i := phase; i < len(at); i += 4 {
		if float64(at[i]) > per*1.9 {
			s.Bars = append(s.Bars, at[i])
		}
	}
	if len(at) == 0 {
		for i := 4 * per; i < float64(n); i += 4 * per {
			s.Bars = append(s.Bars, int(i))
		}
	}
	s.Bars = append(s.Bars, n)
	// Use actual bass energy as well as spectral change: the low end of
	// sustained notes can have substantial log-flux without a new drum hit.
	subRef := max(.0001, concertPercentile(subPower, 95))
	lowRise := make([]float32, n)
	for i := 3; i < n-2; i++ {
		lowRise[i] = max(0, max(subPower[i], subPower[i+1])-subPower[i-3]) / subRef
	}
	detect := func(flux []float32, low bool) {
		scale := max(float32(1), concertPercentile(flux, 99))
		candidates := make([]float32, n)
		for i := 2; i < n-2; i++ {
			p := s.Points[i+1]
			if p.Power < .06*ref {
				continue
			}
			strength := min(1, flux[i]/scale)
			if low {
				if lowRise[i] < .085 || subPower[i+1] < subRef*.18 {
					continue
				}
				strength = .37*strength + .83*lowRise[i]
			} else if p.Air < .15 || strength < .55 || bass[i] > .54*flux[i] {
				continue
			}
			// Keep syncopation on strong attacks, reject weak off-grid noise.
			j := sort.SearchInts(at, i)
			dist := n
			if j < len(at) {
				dist = at[j] - i
			}
			if j > 0 {
				dist = min(dist, i-at[j-1])
			}
			if len(at) > 0 && float64(dist) > s.FPS*.068 {
				if strength < .78 {
					continue
				}
				strength *= .73
			} else if low {
				strength *= 1.35
			}
			if strength > .34 {
				candidates[i] = min(1, strength)
			}
		}
		radius := int(s.FPS * .16)
		for i, v := range candidates {
			if v == 0 {
				continue
			}
			top := true
			for j := max(0, i-radius); j <= min(n-1, i+radius); j++ {
				if candidates[j] > v || (j < i && candidates[j] == v) {
					top = false
					break
				}
			}
			if !top {
				continue
			}
			for j := i; j < n && float64(j-i) < s.FPS*.32; j++ {
				elapsed := float64(j-i) / s.FPS
				gain := v * float32(math.Exp(-max(0, elapsed-.041)*18))
				if low {
					s.Points[j].Kick = max(s.Points[j].Kick, gain)
				} else {
					s.Points[j].Snare = max(s.Points[j].Snare, gain)
				}
			}
		}
	}
	detect(bass, true)
	detect(highs, false)
	for i, j := 0, 0; i < n; i++ {
		for j+1 < len(at) && at[j+1] <= i {
			j++
		}
		b := float64(i) / per
		if len(at) > 0 {
			spacing := per
			if j+1 < len(at) {
				spacing = float64(at[j+1] - at[j])
			}
			b = float64(j-phase+4) + float64(i-at[j])/spacing
		}
		p := &s.Points[i]
		p.Phase = float32(max(0, b))
		p.Power = min(1, p.Power/ref)
	}
	// Symmetric smoothing avoids delaying stage exposure relative to the music.
	raw := append([]ConcertPoint(nil), s.Points...)
	for i := range raw {
		lo, hi := max(0, i-9), min(n, i+10)
		var e, l, m, h, w float32
		for _, v := range raw[lo:hi] {
			e += v.Power
			l += v.Bass
			m += v.Mid
			h += v.Air
			w += v.Width
		}
		a := float32(hi - lo)
		p := &s.Points[i]
		p.Power, p.Bass, p.Mid, p.Air, p.Width = e/a, l/a, m/a, h/a, w/a
	}
}
