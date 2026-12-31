import Foundation

@main
enum SpectrumTests {
    static func main() {
        let spectrum = Spectrum()
        for (expected, bin) in [4, 40, 256, 0].enumerated() {
            let samples = (0..<2048).map { Float(sin(2 * .pi * Double(bin * $0) / 2048)) * 0.3 }
            var frames = [[Float]]()
            // Real audio callbacks do not necessarily align with FFT windows.
            for chunk in [samples.prefix(777), samples.dropFirst(777)] {
                chunk.withUnsafeBufferPointer { spectrum.append($0) { frames.append($0) } }
            }
            precondition(frames.count == 1)
            for (i, value) in frames[0].enumerated() {
                precondition((0...1).contains(value))
                precondition(i == expected ? value > 0.5 : value < 0.01)
            }
        }
        print("PASS: low, mid, high and silence")
    }
}
