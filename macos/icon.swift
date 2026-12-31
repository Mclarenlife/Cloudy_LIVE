import AppKit

// Use the same cloud and waveform as the stage header.
let svg = try String(contentsOfFile: "public/cloud.svg", encoding: .utf8)
    .replacingOccurrences(of: "width=\"52\" height=\"44\"", with: "width=\"780\" height=\"660\"")
guard let mark = NSImage(data: Data(svg.utf8)) else { fatalError("Invalid cloud.svg") }
for size in [16, 32, 128, 256, 512] {
    for scale in [1, 2] {
        let width = size * scale
        let bitmap = NSBitmapImageRep(bitmapDataPlanes: nil, pixelsWide: width, pixelsHigh: width,
            bitsPerSample: 8, samplesPerPixel: 4, hasAlpha: true, isPlanar: false,
            colorSpaceName: .deviceRGB, bytesPerRow: 0, bitsPerPixel: 0)!
        let context = NSGraphicsContext(bitmapImageRep: bitmap)!
        NSGraphicsContext.current = context
        let factor = CGFloat(width) / 1024
        context.cgContext.scaleBy(x: factor, y: factor)
        let tile = NSBezierPath(roundedRect: NSRect(x: 100, y: 100, width: 824, height: 824),
                                xRadius: 185, yRadius: 185)
        let top = NSColor(srgbRed: 0.19, green: 0.14, blue: 0.35, alpha: 1)
        let bottom = NSColor(srgbRed: 0.035, green: 0.024, blue: 0.085, alpha: 1)
        NSGradient(starting: bottom, ending: top)!.draw(in: tile, angle: 70)
        NSColor.white.withAlphaComponent(0.16).setStroke()
        tile.lineWidth = 4
        tile.stroke()
        mark.draw(in: NSRect(x: 190, y: 240, width: 644, height: 545))
        NSGraphicsContext.current = nil
        let file = "build/Cloudy.iconset/icon_\(size)x\(size)" + (scale == 2 ? "@2x" : "") + ".png"
        try bitmap.representation(using: .png, properties: [:])!.write(to: URL(fileURLWithPath: file))
    }
}
