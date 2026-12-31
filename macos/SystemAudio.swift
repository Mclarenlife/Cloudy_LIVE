import Accelerate
import ScreenCaptureKit

// ScreenCaptureKit is configured for mono Float32 at 48 kHz. Only three
// normalized band levels cross into WebKit, about 23 times per second.
final class Spectrum {
    private let size = 2048
    private let transform = try! vDSP.DiscreteFourierTransform(count: 2048, direction: .forward,
                                     transformType: .complexComplex, ofType: Float.self)
    private let window = vDSP.window(ofType: Float.self, usingSequence: .hanningDenormalized,
                                    count: 2048, isHalfWindow: false)
    private let zero = [Float](repeating: 0, count: 2048)
    private var samples = [Float]()

    func append(_ buffer: UnsafeBufferPointer<Float>, emit: ([Float]) -> Void) {
        samples.append(contentsOf: buffer)
        while samples.count >= size {
            let input = vDSP.multiply(window, Array(samples.prefix(size)))
            samples.removeFirst(size)
            var real = zero, imaginary = zero
            transform.transform(inputReal: input, inputImaginary: zero,
                                outputReal: &real, outputImaginary: &imaginary)
            func band(_ bins: Range<Int>) -> Float {
                var power: Float = 0
                for i in bins {
                    let re = real[i], im = imaginary[i]
                    power += re * re + im * im
                }
                // Map -70 dB to -10 dB to the stage's 0...1 scale.
                let rms = sqrt(power / Float(bins.count)) * 4 / Float(size)
                return min(1, max(0, (20 * log10(max(1e-7, rms)) + 70) / 60))
            }
            emit([band(1..<8), band(8..<94), band(171..<513)])
        }
    }
}

final class SystemAudio: NSObject, SCStreamOutput, SCStreamDelegate {
    private let queue = DispatchQueue(label: "CloudyLIVE.audio")
    private let spectrum = Spectrum()
    private var stream: SCStream?
    private var stopped = false
    private let send: @MainActor (String, [Float]) -> Void

    init(send: @escaping @MainActor (String, [Float]) -> Void) {
        self.send = send
    }

    @MainActor func start() async {
        do {
            let content = try await SCShareableContent.excludingDesktopWindows(false, onScreenWindowsOnly: true)
            guard !stopped else { return }
            guard let display = content.displays.first else { return fail() }
            let filter = SCContentFilter(display: display, excludingWindows: [])
            let config = SCStreamConfiguration()
            config.capturesAudio = true
            config.excludesCurrentProcessAudio = true
            config.sampleRate = 48000
            config.channelCount = 1
            let source = SCStream(filter: filter, configuration: config, delegate: self)
            try source.addStreamOutput(self, type: .audio, sampleHandlerQueue: queue)
            stream = source
            try await source.startCapture()
            if stopped {
                try? await source.stopCapture()
            } else {
                send("started", [])
            }
        } catch {
            fail()
        }
    }

    @MainActor func stop() {
        stopped = true
        stream?.stopCapture(completionHandler: nil)
        stream = nil
    }

    @MainActor private func fail() {
        guard !stopped else { return }
        stop()
        send("failed", [])
    }

    func stream(_ stream: SCStream, didStopWithError error: Error) {
        Task { @MainActor in self.fail() }
    }

    func stream(_ stream: SCStream, didOutputSampleBuffer buffer: CMSampleBuffer,
                of type: SCStreamOutputType) {
        guard type == .audio, buffer.isValid, buffer.dataReadiness == .ready,
              let format = buffer.formatDescription?.audioStreamBasicDescription,
              format.mFormatID == kAudioFormatLinearPCM, format.mBitsPerChannel == 32,
              format.mFormatFlags & kAudioFormatFlagIsFloat != 0 else { return }
        try? buffer.withAudioBufferList { list, _ in
            guard let first = list.first, let data = first.mData else { return }
            let samples = UnsafeBufferPointer(start: data.assumingMemoryBound(to: Float.self),
                                              count: Int(first.mDataByteSize) / 4)
            spectrum.append(samples) { levels in
                Task { @MainActor in
                    if !self.stopped { self.send("levels", levels) }
                }
            }
        }
    }
}
