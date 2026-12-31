package app

import (
	xdraw "golang.org/x/image/draw"
	"image"
	"math"

	s "github.com/egoist/mygo/style"
)

// Use the same perceptual hue clusters as Cloudy's cover-aware logo.
// Lock the hue pair to this cover, adjusting luminance for emissive LEDs.
func concertCover(art *artwork) [6]float32 {
	if art == nil || art.failed {
		return [6]float32{}
	}
	if len(art.hues) < 2 {
		return [6]float32{.38, .41, .48, .92, .94, 1}
	}
	var colors [6]float32
	for j, h := range art.hues[:2] {
		light := float32(.61)
		if j == 1 {
			light = .75
		}
		rgb := s.Oklch(light, float32(min(.255, max(.155, h.c*1.25))), float32(h.h))
		linear := func(x uint8) float32 {
			c := float64(x) / 255
			if c <= .04045 {
				return float32(c / 12.92)
			}
			return float32(math.Pow((c+.055)/1.055, 2.4))
		}
		r, g, b := linear(rgb.R), linear(rgb.G), linear(rgb.B)
		peak := max(.001, r, g, b)
		colors[3*j], colors[3*j+1], colors[3*j+2] = r/peak, g/peak, b/peak
	}
	return colors
}

func concertApplyCover(frame *concertFrame, pref concertPreferences, colors [6]float32) {
	if pref.Palette != 0 || colors == [6]float32{} {
		return
	}
	frame[11] = 0
	copy(frame[24:30], colors[:])
}

// Build this on the artwork decoder's worker, never on the display tick.
const concertCoverSize = 256

func concertThumbnail(img image.Image) []byte {
	if img == nil || img.Bounds().Empty() {
		return nil
	}
	b := img.Bounds()
	side := min(b.Dx(), b.Dy())
	origin := b.Min.Add(image.Pt((b.Dx()-side)/2, (b.Dy()-side)/2))
	dst := image.NewRGBA(image.Rect(0, 0, concertCoverSize, concertCoverSize))
	xdraw.ApproxBiLinear.Scale(dst, dst.Bounds(), img, image.Rectangle{Min: origin, Max: origin.Add(image.Pt(side, side))}, xdraw.Src, nil)
	return dst.Pix
}
