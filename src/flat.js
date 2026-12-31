// Canvas fallback for browsers without a usable WebGL2 context.
export function flatStage(canvas) {
  const ctx = canvas.getContext('2d')
  let people = []
  return {
    resize() {
      canvas.width = innerWidth
      canvas.height = innerHeight
    },
    members(list) {
      people = list
    },
    render(t, s, o) {
      const { width: w, height: h } = canvas
      const hue = 275 + (o.tint ?? s.hue) * 360
      const sky = ctx.createLinearGradient(0, 0, 0, h)
      for (const [y, c] of [
        [0, 5],
        [0.35, 25],
        [0.56, 57],
        [0.72, 11],
        [1, 3],
      ])
        sky.addColorStop(y, 'hsl(' + (hue + y * 110) + ' 84% ' + c + '%)')
      ctx.fillStyle = sky
      ctx.fillRect(0, 0, w, h)
      ctx.fillStyle = '#ffcf93'
      ctx.beginPath()
      ctx.arc(w / 2, h * 0.43, h * (0.11 + 0.038 * s.energy), 0, 2 * Math.PI)
      ctx.fill()
      for (let i = -24; i <= 24; i++) {
        const x = w * (0.5 + i / 48),
          height = h * (0.05 + 0.12 * s.mid + 0.07 * Math.sin(i * 0.63 + t))
        ctx.fillStyle = '#150f32'
        ctx.fillRect(x, h * 0.67 - height, w / 47, height + h)
        if (i % 2 === 0) {
          ctx.strokeStyle = 'hsla(' + (hue + 50 * Math.sin(i)) + ' 90% 69% / 65%)'
          ctx.lineWidth = 2 + s.low * 5
          ctx.beginPath()
          ctx.moveTo(x, h * 0.67 - height)
          ctx.lineTo(x + Math.sin(t + i) * w * 0.23, h * 0.12)
          ctx.stroke()
        }
      }
      for (let i = 0; i < 850 * o.density; i++) {
        ctx.fillStyle = i % 3 ? '#d555ed' : '#48c8ff'
        ctx.fillRect(
          (i * 257.3) % w,
          h * (0.69 + 0.122 * Math.cos(i * 2.17)) + 0.005 * h * Math.sin(t * 4 + i),
          2,
          6,
        )
      }
      people.forEach((m, i) => o.marker(m.id, ((i + 1) / (people.length + 1)) * 1.7 - 0.85, -0.12, 0))
      return 0
    },
  }
}
