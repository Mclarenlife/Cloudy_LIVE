#include "../cloudy-mac/native/StageRenderer.hpp"
#include "WindowsText.hpp"
#include <atomic>
#include <chrono>
#include <cstring>
#include <memory>
#include <thread>

namespace live {
struct WindowsStage : StageRenderer {
    uint32_t width = 16, height = 16;
    std::wstring title, artist, left, right;
    bool initialized = false;
    WindowsStage(Engine *gpu, Package solid, Package haze)
        : StageRenderer(gpu, gpu->createSwapChain(16, 16, SwapChain::CONFIG_READABLE), solid, haze,
                        false, Ink::backline) {}

    void upload(Texture *destination, std::vector<uint8_t> pixels,
                Texture::Format fmt = Texture::Format::R) {
        auto *storage = new std::vector<uint8_t>(std::move(pixels));
        destination->setImage(
            *engine, 0,
            Texture::PixelBufferDescriptor(
                storage->data(), storage->size(), fmt, Texture::Type::UBYTE,
                [](void *, size_t, void *p) { delete static_cast<std::vector<uint8_t> *>(p); },
                storage));
    }
    void album(const uint8_t *data, int bytes) {
        constexpr int n = coverSide * coverSide * 4;
        bool valid = data && bytes == n;
        stage.params()->setParameter("hasCover", float(valid));
        std::vector<uint8_t> rgba(n);
        if (valid)
            std::memcpy(rgba.data(), data, n);
        upload(cover, std::move(rgba), Texture::Format::RGBA);
    }
    void update(std::wstring song, std::wstring who, std::wstring original, std::wstring translation) {
        if (!initialized || song != title || who != artist) {
            title = std::move(song);
            artist = std::move(who);
            constexpr size_t area = stripW * stripH;
            std::vector<uint8_t> pixels(area * 3);
            const float arc = pi * .5f * crownRadius(crownTop - .5f * crownHeight) /
                              (crownHeight * sqrtf(1 + coneSlope * coneSlope));
            float ratios[] = {mainWidth / titleHeight, sideWidth / artistHeight, arc};
            for (int i = 0; i < 3; i++) {
                Ink ink(int(stripH * ratios[i]), stripH);
                ink.sign(i == 1 ? artist : title, i == 2 ? artist : L"", i == 2 ? 144 : 112, i == 2);
                ink.output(pixels.data() + i * area, stripW);
            }
            upload(marquee, std::move(pixels));
            marquee->generateMipmaps(*engine);
        }
        if (!initialized || left != original || right != translation) {
            left = std::move(original);
            right = std::move(translation);
            hasLyrics = !left.empty();
            stage.params()->setParameter("hasText", float(hasLyrics));
            if (hasLyrics || !initialized) {
                constexpr size_t area = labelW * labelH;
                std::vector<uint8_t> pixels(area * 2);
                if (hasLyrics) {
                    Ink ink(labelW, labelH);
                    ink.lyrics(left);
                    ink.output(pixels.data(), labelW);
                    if (left != right) {
                        ink.clear();
                        ink.lyrics(right);
                    }
                    ink.output(pixels.data() + area, labelW);
                }
                upload(text, std::move(pixels));
            }
        }
        initialized = true;
    }
    // Keep host memory out of the backend queue. A late callback (driver
    // timeout) retains the scratch buffer but never a pointer into Go.
    struct Readback {
        std::vector<uint8_t> pixels;
        std::atomic<bool> ready{false};
    };
    std::shared_ptr<Readback> scratch = std::make_shared<Readback>();
    int draw(Frame f, uint32_t w, uint32_t h, uint8_t *out) {
        if (!out || w < 2 || h < 2 || w > 2160 || h > 2160)
            return -1;
        if (w != width || h != height) {
            auto *replacement = engine->createSwapChain(w, h, SwapChain::CONFIG_READABLE);
            if (!replacement)
                return -1;
            engine->destroy(chain);
            chain = replacement;
            width = w;
            height = h;
        }
        // The producer already drops stale frames. Do not skip the final
        // pose on a paused track even if Filament suggests skipping.
        // Pre-warm the first frame even on a paused track. Filament may
        // still be compiling its material variants on the first submission.
        if (scratch->pixels.empty() && render(f, w, h, false)) {
            renderer->endFrame();
            engine->flushAndWait();
        }
        if (!render(f, w, h, false))
            return 0;
        using Ticket = std::shared_ptr<Readback>;
        scratch->pixels.resize(w * h * 4);
        scratch->ready = false;
        renderer->readPixels(0, 0, w, h,
                             Texture::PixelBufferDescriptor(
                                 scratch->pixels.data(), scratch->pixels.size(), Texture::Format::RGBA,
                                 Texture::Type::UBYTE,
                                 [](void *, size_t, void *p) {
                                     std::unique_ptr<Ticket> ref(static_cast<Ticket *>(p));
                                     (*ref)->ready = true;
                                 },
                                 new Ticket(scratch)));
        renderer->endFrame();
        // Software Vulkan and first-use shader compilation can take seconds.
        // This wait runs on the renderer thread, never on the UI thread.
        if (!engine->flushAndWait(60000000000ULL))
            return -2;
        auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);
        while (!scratch->ready) {
            engine->pumpMessageQueues();
            if (scratch->ready)
                break;
            if (std::chrono::steady_clock::now() > deadline)
                return -3;
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        std::memcpy(out, scratch->pixels.data(), scratch->pixels.size());
        return 1;
    }
};

#define API extern "C" __declspec(dllexport)
API WindowsStage *CLCreate(const void *solid, int n, const void *air, int m) noexcept {
    if (!solid || !air || n < 1 || m < 1)
        return nullptr;
    Engine *engine = nullptr;
    try {
        engine = Engine::create(Engine::Backend::VULKAN);
        if (!engine)
            return nullptr;
        return new WindowsStage(engine, {solid, size_t(n)}, {air, size_t(m)});
    } catch (...) {
        if (engine)
            Engine::destroy(&engine);
        return nullptr;
    }
}
API void CLDestroy(WindowsStage *stage) { delete stage; }
API void CLCover(WindowsStage *stage, const uint8_t *rgba, int n) {
    if (stage)
        stage->album(rgba, n);
}
API void CLText(WindowsStage *stage, const char *title, const char *artist, const char *left,
                const char *right) {
    if (stage)
        stage->update(wide(title), wide(artist), wide(left), wide(right));
}
API int CLDraw(WindowsStage *stage, const float *data, uint32_t w, uint32_t h, uint8_t *out) noexcept {
    static_assert(sizeof(Frame) == 51 * sizeof(float));
    if (!stage || !data)
        return -1;
    Frame frame;
    std::memcpy(&frame, data, sizeof(frame));
    try {
        return stage->draw(frame, w, h, out);
    } catch (...) {
        return -4;
    }
}
} // namespace live
