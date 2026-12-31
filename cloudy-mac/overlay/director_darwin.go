package app

import (
	"math"
	"time"
)

type concertCut struct{ index, camera int }

// A wide shot always separates two inserts. Camera 15 is the travelling
// establishing shot, adjusted for both lyric screens only when needed.
var arenaCameras = [...]int{15, 9, 10, 3, 15, 8, 4, 6, 15, 7, 5, 1, 2, 10}
var closeCameras = [...]int{11, 13, 14, 12}

func finishDirection(f *concertFrame, manual int, timed, moving bool) {
	if !moving {
		clear(f[40:45])
	}
	if manual != 0 {
		return
	}
	if f[8] == 15 && !timed {
		f[8] = 0
	}
	if f[8] == 13 && !moving && f[49] == 0 && f[48] == 0 {
		f[8] = 10
	}
}

func streamCamera(pos time.Duration) int {
	// No tempo prediction in streaming mode: varying tempo estimates must
	// not flip the director back and forth across an edit.
	const slot = 4500 * time.Millisecond
	n := int(pos / slot)
	if n%2 == 1 && pos%slot >= 3*time.Second {
		return closeCameras[(n/2)%len(closeCameras)]
	}
	return arenaCameras[n%len(arenaCameras)]
}

func (r *arrangement) directCuts() {
	s := r.score
	r.cuts = nil
	if len(s.Bars) < 2 || s.FPS <= 0 {
		return
	}
	frames := func(seconds float64) int { return max(1, int(math.Round(seconds*s.FPS))) }
	// One insert per two shots. Prioritize actions within the insert and
	// rotate across all four performers before featuring anyone twice.
	var used [4]bool
	var lastCamera, featured, part int
	pool := arenaCameras
	for bar, shot := 0, 0; bar+1 < len(s.Bars); shot++ {
		start := s.Bars[bar]
		for part+1 < len(r.parts) && r.parts[part+1].start <= start {
			part++
		}
		section := r.parts[part]
		hot := section.cue == 2 || section.cue == 4
		target := 4.6
		if hot {
			target = 3.35
		} else if section.level < .35 {
			target = 5.4
		}
		end := bar + 1
		for end+1 < len(s.Bars) && s.Bars[end]-start < frames(target-.65) {
			end++
		}
		stop := s.Bars[end]
		k := shot % len(pool)
		if k == 0 {
			pool = arenaCameras
		}
		// Move the band forward in the rotation at a chorus entrance.
		if hot && k != 0 && pool[k] != 15 && lastCamera != 10 {
			for j := k + 1; j < len(pool); j++ {
				if pool[j] == 10 {
					pool[k], pool[j] = pool[j], pool[k]
					break
				}
			}
		}
		camera := pool[k]
		if camera == lastCamera && k+1 < len(pool) {
			pool[k], pool[k+1] = pool[k+1], pool[k]
			camera = pool[k]
		}
		lastCamera = camera
		r.cuts = append(r.cuts, concertCut{start, camera})
		if shot%2 == 1 && stop-start >= frames(2.65) && stop < len(s.Points) {
			// Snap to the last few beats, capping the real duration even
			// when the detected tempo is half the played tempo.
			beat := 60 / max(50, s.BPM)
			seconds := math.Round(1.55/beat) * beat
			cut := stop - frames(min(1.88, max(1.14, seconds)))
			cut = max(cut, start+frames(1.42))
			if featured%4 == 0 {
				clear(used[:])
			}
			best, choice := -1., 0
			for k, cam := range closeCameras {
				if used[k] {
					continue
				}
				score := 0.
				for j := cut; j < stop; j++ {
					p := s.Points[j]
					strength := p.Bass
					switch cam {
					case 12:
						strength = p.Mid + p.Air*.4
					case 13:
						strength = .52
					case 14:
						strength = max(p.Kick, p.Snare)
					}
					if j < len(r.steps) {
						v := r.steps[j]
						if cam == 13 {
							strength += v.invite * 3
						}
						if (cam == 11 && v.bassJump > 0 && v.bassJump < .9) || (cam == 12 && v.guitarJump > 0 && v.guitarJump < .9) {
							strength += 1.6
						}
					}
					score += float64(strength)
				}
				if score > best {
					best, choice = score, k
				}
			}
			used[choice] = true
			featured++
			r.cuts = append(r.cuts, concertCut{cut, closeCameras[choice]})
		}
		bar = end
	}
	r.matchAction()
}

// Move an existing edit by at most one bar to catch an action. Never add
// extra cuts or extend a solo; leave room on either side for a wide shot.
func (r *arrangement) matchAction() {
	s := r.score
	if len(r.steps) != len(s.Points) || s.FPS < 5 {
		return
	}
	span := int(math.Round(s.FPS * min(1.6, 240/max(50, s.BPM))))
	hold := int(s.FPS * 1.3)
	for i := 1; i+1 < len(r.cuts); i++ {
		shot := &r.cuts[i]
		before, after := r.cuts[i-1], &r.cuts[i+1]
		if shot.camera == 10 && (before.camera <= 10 || before.camera == 15) {
			// A full band jump should be in frame before takeoff.
			for j := max(before.index+hold, shot.index-span); j < shot.index; j++ {
				p := r.steps[j]
				if p.intensity > .08 && min(p.bassJump, p.guitarJump) < .15 {
					shot.index = j
					break
				}
			}
		}
		if shot.camera != 13 || i+2 >= len(r.cuts) {
			continue
		}
		// Let the singer finish planting their feet, then show the
		// raised microphone and the audience response in the same shot.
		width := after.index - shot.index
		start := max(shot.index-span, before.index+hold)
		stop := min(shot.index+span, r.cuts[i+2].index-hold-width)
		if stop <= start {
			continue
		}
		best := shot.index
		var sum, high float32
		for j := start; j < stop+width; j++ {
			sum += r.steps[j].invite
			if j >= start+width {
				sum -= r.steps[j-width].invite
			}
			if j >= start+width-1 && sum > high {
				high = sum
				best = j - width + 1
			}
		}
		if high > .45*float32(width) {
			shot.index = best
			after.index = best + width
		}
	}
}
