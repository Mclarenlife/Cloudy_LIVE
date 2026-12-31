#include <filament/SwapChain.h>
#import <Cocoa/Cocoa.h>
#import <Metal/Metal.h>
#import <QuartzCore/CAMetalLayer.h>
#include <filament/Engine.h>
#include <filament/Scene.h>
#include <filament/Camera.h>
#include <filament/Renderer.h>
#include <filament/RenderableManager.h>
#include <filament/View.h>
#include <filament/Viewport.h>
#include <filament/Material.h>
#include <filament/MaterialInstance.h>
#include <filament/VertexBuffer.h>
#include <filament/IndexBuffer.h>
#include <utils/EntityManager.h>
#include <filament/Texture.h>
#include <filament/TextureSampler.h>
#include "Show.hpp"

namespace live {
using namespace filament;
template <class T> backend::BufferDescriptor buffer(std::vector<T> &vec) {
    auto *copy = new std::vector<T>(std::move(vec));
    return {copy->data(), copy->size() * sizeof(T),
            [](void *, size_t, void *p) { delete static_cast<std::vector<T> *>(p); }, copy};
}

struct Batch {
    VertexBuffer *vb = nullptr;
    IndexBuffer *ib = nullptr;
    Material *material = nullptr;
    utils::Entity entity;
    MaterialInstance *params() { return material->getDefaultInstance(); }
    void init(Engine &engine, Scene *scene, NSData *blob, Mesh &m, Material *shared = nullptr) {
        material = shared ? shared : Material::Builder().package(blob.bytes, blob.length).build(engine);
        using Attr = VertexAttribute;
        using Type = VertexBuffer::AttributeType;
        vb = VertexBuffer::Builder()
                 .vertexCount(m.vertices.size())
                 .bufferCount(1)
                 .attribute(Attr::POSITION, 0, Type::FLOAT3, offsetof(Vertex, point), sizeof(Vertex))
                 .attribute(Attr::CUSTOM0, 0, Type::FLOAT4, offsetof(Vertex, color), sizeof(Vertex))
                 .attribute(Attr::CUSTOM1, 0, Type::FLOAT4, offsetof(Vertex, data), sizeof(Vertex))
                 .build(engine);
        ib = IndexBuffer::Builder()
                 .indexCount(m.indices.size())
                 .bufferType(IndexBuffer::IndexType::UINT)
                 .build(engine);
        vb->setBufferAt(engine, 0, buffer(m.vertices));
        ib->setBuffer(engine, buffer(m.indices));
        entity = utils::EntityManager::get().create();
        RenderableManager::Builder(1)
            .geometry(0, RenderableManager::PrimitiveType::TRIANGLES, vb, ib)
            .boundingBox({{0, 30, 0}, {160, 160, 160}})
            .material(0, params())
            .culling(false)
            .castShadows(false)
            .receiveShadows(false)
            .build(engine, entity);
        scene->addEntity(entity);
    }
    void clear(Engine &e, bool shared = false) {
        e.destroy(entity);
        utils::EntityManager::get().destroy(entity);
        e.destroy(vb);
        e.destroy(ib);
        if (!shared)
            e.destroy(material);
    }
};

struct Concert {
    Engine *engine;
    SwapChain *chain;
    Renderer *renderer;
    Scene *scene;
    View *view;
    Camera *camera;
    utils::Entity cameraID;
    Batch stage, air, players;
    Texture *text, *marquee, *cover;
    static constexpr int coverSide = 256;
    NSData *lastCover;
    bool coverInitialized = false;
    void updateCover(NSData *data) {
        if (coverInitialized && lastCover == data)
            return;
        constexpr size_t bytes = coverSide * coverSide * 4;
        bool valid = data.length == bytes;
        stage.params()->setParameter("hasCover", float(valid));
        if (valid || !coverInitialized) {
            auto *copy = calloc(bytes, 1);
            if (!copy)
                return;
            if (valid)
                memcpy(copy, data.bytes, bytes);
            cover->setImage(
                *engine, 0,
                Texture::PixelBufferDescriptor(copy, bytes, Texture::Format::RGBA, Texture::Type::UBYTE,
                                               [](void *ptr, size_t, void *) { free(ptr); }));
        }
        lastCover = data;
        coverInitialized = true;
    }
    NSString *lastTitle, *lastArtist;
    static constexpr int stripW = 2304, stripH = 256;
    // The third row holds a complete pair. Reserve room for both fields
    // before truncating either, so a long title never evicts the artist.
    static void crownLine(NSString *title, NSString *artist) {
        const CGFloat width = stripH * (pi * .5 * crownRadius(crownTop - crownHeight * .5)) /
                              (crownHeight * sqrtf(1 + coneSlope * coneSlope));
        CGContextScaleCTM(NSGraphicsContext.currentContext.CGContext, stripW / width, 1);
        bool paired = title.length && artist.length;
        CGFloat gap = paired ? stripH * .61 : 0, available = width * .744 - gap;
        auto run = [](NSString *text, bool name, int size) {
            NSString *value =
                [[text componentsSeparatedByCharactersInSet:NSCharacterSet.newlineCharacterSet]
                    componentsJoinedByString:@" "];
            NSString *family = name ? @"AvenirNext-Medium" : @"AvenirNext-DemiBold";
            auto font = [NSFont fontWithName:family size:size]
                            ?: [NSFont systemFontOfSize:size weight:NSFontWeightMedium];
            NSMutableParagraphStyle *style = [NSMutableParagraphStyle new];
            style.lineBreakMode = NSLineBreakByTruncatingTail;
            return
                [[NSAttributedString alloc] initWithString:value
                                                attributes:@{
                                                    NSFontAttributeName : font,
                                                    NSForegroundColorAttributeName : NSColor.whiteColor,
                                                    NSParagraphStyleAttributeName : style,
                                                    NSKernAttributeName : @(size * (name ? .051 : .023))
                                                }];
        };
        for (int size = 145; size >= 95; size -= 5) {
            auto song = run(title, false, size), who = run(artist, true, size * .92);
            CGFloat w = song.size.width, v = who.size.width;
            if (w + v > available && size > 95)
                continue;
            if (w + v > available) {
                w = std::min(w, std::max(available * .56, available - v));
                v = std::min(v, available - w);
            }
            CGFloat x = (width - w - gap - v) * .5;
            auto paint = [](NSAttributedString *line, CGFloat origin, CGFloat span) {
                if (!line.length)
                    return;
                CGFloat height = ceil(line.size.height);
                [line drawInRect:NSMakeRect(origin, (stripH - height) * .5, ceil(span) + 2, height + 2)];
            };
            paint(song, x, w);
            if (paired) {
                [NSColor.whiteColor setFill];
                [[NSBezierPath bezierPathWithOvalInRect:NSMakeRect(x + w + gap * .5 - 12,
                                                                   stripH * .5 - 12, 24, 24)] fill];
            }
            paint(who, x + w + gap, v);
            break;
        }
    }
    // Draw the three credit rows only on a metadata change.
    void updateBanner(NSString *title, NSString *artist) {
        if ([lastTitle isEqualToString:title] && [lastArtist isEqualToString:artist])
            return;
        constexpr size_t area = stripW * stripH;
        auto *pixels = (uint8_t *)calloc(area * 3, 1);
        if (!pixels)
            return;
        lastTitle = [title copy];
        lastArtist = [artist copy];
        for (int row = 0; row < 3; row++) {
            NSString *value = row ? artist : title;
            if (!value.length && row < 2)
                continue;
            value = [[value componentsSeparatedByCharactersInSet:NSCharacterSet.newlineCharacterSet]
                componentsJoinedByString:@" "];
            auto gray = CGColorSpaceCreateDeviceGray();
            auto ctx = CGBitmapContextCreate(pixels + row * area, stripW, stripH, 8, stripW, gray,
                                             kCGImageAlphaNone);
            CGColorSpaceRelease(gray);
            if (!ctx)
                continue;
            [NSGraphicsContext saveGraphicsState];
            NSGraphicsContext.currentContext = [NSGraphicsContext graphicsContextWithCGContext:ctx
                                                                                       flipped:NO];
            if (row == 2) {
                crownLine(title, artist);
                [NSGraphicsContext restoreGraphicsState];
                CGContextRelease(ctx);
                continue;
            }
            // Match font proportions to each physical sign, independent of atlas width.
            CGFloat width = stripH * (row ? sideWidth / artistHeight : mainWidth / titleHeight);
            CGContextScaleCTM(ctx, stripW / width, 1);
            NSMutableParagraphStyle *style = [NSMutableParagraphStyle new];
            style.alignment = NSTextAlignmentCenter;
            style.lineBreakMode = NSLineBreakByTruncatingTail;
            NSString *family = row ? @"AvenirNextCondensed-DemiBold" : @"AvenirNext-DemiBold";
            NSRegularExpression *han =
                [NSRegularExpression regularExpressionWithPattern:@"[一-鿿㐀-䶿　-〿！-～]+"
                                                          options:0
                                                            error:nil];
            NSArray *runs = [han matchesInString:value options:0 range:NSMakeRange(0, value.length)];
            CGFloat inset = width * .067;
            for (int size = row ? 112 : 116; size >= 76; size -= 4) {
                auto *font = [NSFont fontWithName:family size:size]
                                 ?: [NSFont systemFontOfSize:size weight:NSFontWeightSemibold];
                auto *line = [[NSMutableAttributedString alloc]
                    initWithString:value
                        attributes:@{
                            NSFontAttributeName : font,
                            NSForegroundColorAttributeName : NSColor.whiteColor,
                            NSParagraphStyleAttributeName : style,
                            NSKernAttributeName : @(size * (row ? .126 : .057))
                        }];
                auto *cjk = [NSFont fontWithName:row ? @"PingFangSC-Medium" : @"PingFangSC-Semibold"
                                            size:size * .9];
                if (cjk)
                    for (NSTextCheckingResult *match in runs) {
                        [line addAttribute:NSFontAttributeName value:cjk range:match.range];
                        [line addAttribute:NSKernAttributeName value:@(size * .104) range:match.range];
                    }
                NSSize measured = line.size;
                if (measured.width > width - 2 * inset && size > 76)
                    continue;
                [line drawInRect:NSMakeRect(inset, (stripH - measured.height) * .5, width - 2 * inset,
                                            ceil(measured.height) + 2)];
                break;
            }
            [NSGraphicsContext restoreGraphicsState];
            CGContextRelease(ctx);
        }
        marquee->setImage(
            *engine, 0,
            Texture::PixelBufferDescriptor(pixels, area * 3, Texture::Format::R, Texture::Type::UBYTE,
                                           [](void *data, size_t, void *) { free(data); }));
        marquee->generateMipmaps(*engine);
    }
    NSString *lastLeft, *lastRight;
    bool initializedText = false;
    static constexpr int labelW = 1536, labelH = 896;
    static void rasterize(NSString *line, uint8_t *mask) {
        if (line.length) {
            CGColorSpaceRef gray = CGColorSpaceCreateDeviceGray();
            CGContextRef context =
                CGBitmapContextCreate(mask, labelW, labelH, 8, labelW, gray, kCGImageAlphaNone);
            CGColorSpaceRelease(gray);
            [NSGraphicsContext saveGraphicsState];
            NSGraphicsContext.currentContext = [NSGraphicsContext graphicsContextWithCGContext:context
                                                                                       flipped:NO];
            NSMutableParagraphStyle *style = [NSMutableParagraphStyle new];
            style.alignment = NSTextAlignmentCenter;
            style.lineBreakMode = NSLineBreakByWordWrapping;
            NSStringDrawingOptions opts =
                NSStringDrawingUsesLineFragmentOrigin | NSStringDrawingUsesFontLeading;
            for (int size = 114; size >= 30; size -= 4) {
                NSDictionary *attrs = @{
                    NSFontAttributeName : [NSFont systemFontOfSize:size weight:NSFontWeightSemibold],
                    NSForegroundColorAttributeName : NSColor.whiteColor,
                    NSParagraphStyleAttributeName : style
                };
                auto rect = [line boundingRectWithSize:NSMakeSize(labelW - 128, CGFLOAT_MAX)
                                               options:opts
                                            attributes:attrs];
                if ((rect.size.height > labelH - 120 || rect.size.width > labelW - 128) && size > 30)
                    continue;
                [line drawWithRect:NSMakeRect(64, (labelH - rect.size.height) * .5, labelW - 128,
                                              ceil(rect.size.height) + 2)
                           options:opts
                        attributes:attrs];
                break;
            }
            [NSGraphicsContext restoreGraphicsState];
            CGContextRelease(context);
        }
    }
    // Both halves of the R8 atlas belong to one timestamp. Send them together
    // so a seek or a language switch never leaves one side a line behind.
    void updateLabel(NSString *left, NSString *right) {
        if ([lastLeft isEqualToString:left] && [lastRight isEqualToString:right])
            return;
        lastLeft = [left copy];
        lastRight = [right copy];
        stage.params()->setParameter("hasText", float(left.length > 0));
        if (!left.length && initializedText)
            return;
        constexpr size_t area = labelW * labelH;
        auto *mask = (uint8_t *)calloc(2 * area, 1);
        if (!mask) {
            stage.params()->setParameter("hasText", 0.f);
            return;
        }
        initializedText = true;
        rasterize(left, mask);
        if ([right isEqualToString:left])
            memcpy(mask + area, mask, area);
        else
            rasterize(right, mask + area);
        text->setImage(*engine, 0,
                       Texture::PixelBufferDescriptor(mask, 2 * area, Texture::Format::R,
                                                      Texture::Type::UBYTE,
                                                      [](void *data, size_t, void *) { free(data); }));
    }

    bool circular = false;
    // Only the selected building occupies GPU memory. Keep the player,
    // material instance, lyric atlas and playback clock across a change.
    void setLayout(bool ring, NSData *solid) {
        Mesh bowl;
        if (ring)
            bowl.roundStage();
        else
            bowl.stage();
        bowl.stadium(ring);
        size_t letters = bowl.vertices.size();
        // Typeset the backline names once, using local macOS fonts.
        constexpr int bw = 256, bh = 80;
        std::vector<uint8_t> pixels(bw * bh * 2);
        auto gray = CGColorSpaceCreateDeviceGray();
        for (int i = 0; i < 2; i++) {
            auto ctx = CGBitmapContextCreate(pixels.data() + i * bw * bh, bw, bh, 8, bw, gray,
                                             kCGImageAlphaNone);
            if (!ctx)
                continue;
            [NSGraphicsContext saveGraphicsState];
            NSGraphicsContext.currentContext = [NSGraphicsContext graphicsContextWithCGContext:ctx
                                                                                       flipped:NO];
            NSString *name = i ? @"aguilar" : @"Marshall";
            NSFont *font = [NSFont fontWithName:i ? @"AvenirNext-BoldItalic" : @"SnellRoundhand-Black"
                                           size:112];
            NSDictionary *attrs = @{
                NSFontAttributeName : font ?: [NSFont boldSystemFontOfSize:95],
                NSForegroundColorAttributeName : NSColor.whiteColor
            };
            NSSize size = [name sizeWithAttributes:attrs];
            CGFloat scale = std::min(244. / size.width, 78. / size.height);
            CGContextScaleCTM(ctx, scale, scale);
            [name drawAtPoint:NSMakePoint((bw / scale - size.width) * .5,
                                          (bh / scale - size.height) * .5)
                withAttributes:attrs];
            [NSGraphicsContext restoreGraphicsState];
            CGContextRelease(ctx);
        }
        CGColorSpaceRelease(gray);
        for (int label = 0; label < 3; label++) {
            const bool bass = label == 0;
            auto *ink = pixels.data() + (bass ? bw * bh : 0);
            // Extrude only the letter strokes; the grille is visible
            // through the counters and the spaces between letters.
            for (int row = 0; row < bh; row++) {
                for (int col = 0; col < bw;) {
                    if (ink[row * bw + col] < 72) {
                        col++;
                        continue;
                    }
                    int first = col++;
                    while (col < bw && ink[row * bw + col] >= 72)
                        col++;
                    backlineLetter(bowl, label, float(first) / bw, float(col) / bw, float(row) / bh,
                                   float(row + 1) / bh);
                }
            }
        }
        if (ring)
            for (size_t i = letters; i < bowl.vertices.size(); i++) {
                V &p = bowl.vertices[i].point;
                p += V{p.x < 0 ? 4.01f : -4.01f, 2.2f, 30.33f};
            }
        auto *material = stage.material;
        if (material) {
            scene->remove(stage.entity);
            stage.clear(*engine, true);
        }
        stage.init(*engine, scene, solid, bowl, material);
        circular = ring;
    }
    Concert(CAMetalLayer *layer, NSData *solid, NSData *haze, bool ring) {
        engine = Engine::create(Engine::Backend::METAL);
        auto &e = *engine;
        chain = e.createSwapChain((__bridge void *)layer, 0);
        renderer = e.createRenderer();
        Renderer::ClearOptions clear;
        clear.clear = true;
        clear.clearColor = {.002f, .003f, .009f, 1};
        renderer->setClearOptions(clear);
        scene = e.createScene();
        cameraID = utils::EntityManager::get().create();
        camera = e.createCamera(cameraID);
        view = e.createView();
        view->setScene(scene);
        view->setCamera(camera);
        view->setAntiAliasing(View::AntiAliasing::FXAA);
        setLayout(ring, solid);
        Performance initial(Frame{});
        players.init(e, scene, nil, initial, stage.material);
        text = Texture::Builder()
                   .width(labelW)
                   .height(2 * labelH)
                   .levels(1)
                   .format(Texture::InternalFormat::R8)
                   .build(e);
        stage.params()->setParameter("words", text, TextureSampler(TextureSampler::MagFilter::LINEAR));
        marquee = Texture::Builder()
                      .width(stripW)
                      .height(3 * stripH)
                      .levels(5)
                      .usage(Texture::Usage::DEFAULT | Texture::Usage::BLIT_SRC |
                             Texture::Usage::BLIT_DST | Texture::Usage::GEN_MIPMAPPABLE)
                      .format(Texture::InternalFormat::R8)
                      .build(e);
        stage.params()->setParameter("credits", marquee,
                                     TextureSampler(TextureSampler::MinFilter::LINEAR_MIPMAP_LINEAR,
                                                    TextureSampler::MagFilter::LINEAR));
        cover = Texture::Builder()
                    .width(coverSide)
                    .height(coverSide)
                    .levels(1)
                    .format(Texture::InternalFormat::SRGB8_A8)
                    .build(e);
        stage.params()->setParameter("cover", cover, TextureSampler(TextureSampler::MagFilter::LINEAR));
        Mesh shafts;
        // Preallocate the common quad index pattern. Only submit the active prefix.
        for (int i = 0; i < maxAirQuads; i++)
            shafts.quad({}, {}, {}, {});
        air.init(e, scene, haze, shafts);
        air.params()->setParameter("wall", F{sideCenter, tanf(sideAngle)});
        air.params()->setParameter("extent", F{sideWidth * .5f * cosf(sideAngle), sideHeight * .5f,
                                               artistHeight * .5f, titleHeight * .5f});
    }
    void draw(Frame f, uint32_t w, uint32_t h) {
        if (circular != (f.circular > 0))
            setLayout(f.circular > 0, nil);
        if (!renderer->beginFrame(chain))
            return;
        Shot shot(f);
        view->setViewport({0, 0, w, h});
        BloomOptions glow;
        glow.enabled = true;
        glow.strength = circular ? .217f : .154f;
        glow.levels = f.quality == 0 ? 4 : 6;
        glow.resolution = f.quality == 0 ? 192 : 360;
        view->setBloomOptions(glow);
        float aspect = float(w) / h;
        float fov = shot.fov + std::max(0.f, 1.42f - aspect) * 23.f;
        if (!circular && f.camera == 10)
            fov = std::max(fov, 360.f / pi * atanf(10.55f / ((shot.eye.z + 29.5f) * aspect)));
        if (f.camera == 11 || f.camera == 12)
            fov = std::max(fov, 360.f / pi * atanf(2.54f / (5.5f * aspect)));
        if (!circular && f.camera == 15) {
            float span = 47.f + .5f * fabsf(shot.eye.x);
            fov = std::max(fov, 360.f / pi * atanf(span / ((shot.eye.z + 30.f) * aspect)));
        }
        camera->setProjection(fov, aspect, .18, 310);
        camera->lookAt(shot.eye, shot.aim);
        F pulse{f.time, f.kick, f.power, f.beat};
        stage.params()->setParameter("pulse", pulse);
        stage.params()->setParameter("lead",
                                     F{leadPosition(f), circular ? (f.screen > 0 ? 2.f : 1.f) : 0.f});
        stage.params()->setParameter("bands", F{f.low, f.mid, f.high, f.lift});
        stage.params()->setParameter("hue", F{shot.hue, f.drive});
        stage.params()->setParameter("accent", F{shot.accent, f.spark});
        float screen = f.screen > 0 && f.screen <= 11 ? f.screen - 1 : -1;
        stage.params()->setParameter("show", F{screen < 0 ? f.wallFrom : screen,
                                               screen < 0 ? f.wallTo : screen, f.wallMix, f.soft});
        stage.params()->setParameter("pit", F{f.width, f.seed, f.fixture, f.motion});
        stage.params()->setParameter("eye", F{shot.eye, 1});
        F pools[roofPairs];
        for (int i = 0; i < roofPairs; i++)
            pools[i] = poolAt(f, i);
        stage.params()->setParameter("pools", pools, roofPairs);
        air.params()->setParameter("pulse", pulse);
        air.params()->setParameter("eye", F{shot.eye, circular ? -1.f : float(lastLeft.length > 0)});
        Performance band(f);
        players.vb->setBufferAt(*engine, 0, buffer(band.vertices));
        Mesh beams;
        beams.vertices.reserve(maxAirQuads * 4);
        beams.indices.reserve(maxAirQuads * 6);
        direct(beams, f, shot);
        auto &rm = engine->getRenderableManager();
        auto count = std::min(beams.indices.size(), size_t(maxAirQuads) * 6);
        beams.vertices.resize(count / 6 * 4);
        rm.setGeometryAt(rm.getInstance(air.entity), 0, RenderableManager::PrimitiveType::TRIANGLES,
                         air.vb, air.ib, 0, count);
        air.vb->setBufferAt(*engine, 0, buffer(beams.vertices));
        renderer->render(view);
        renderer->endFrame();
    }
    ~Concert() {
        auto &e = *engine;
        e.destroy(view);
        e.destroy(scene);
        e.destroy(renderer);
        players.clear(e, true);
        stage.clear(e);
        air.clear(e);
        e.destroy(cover);
        e.destroy(text);
        e.destroy(marquee);
        e.destroyCameraComponent(cameraID);
        utils::EntityManager::get().destroy(cameraID);
        e.destroy(chain);
        Engine::destroy(&engine);
    }
};
} // namespace live

@interface CLStage : NSView {
  @public
    std::unique_ptr<live::Concert> concert;
    live::Frame frameData;
    BOOL active;
    int generation;
}
@property(nonatomic, copy) NSString *line, *rightLine, *songTitle, *artist;
@property(nonatomic, strong) NSData *coverPixels;
@property(nonatomic, strong) NSData *solid;
@property(nonatomic, strong) NSData *haze;
- (void)renderStage;
@end

@implementation CLStage
- (NSView *)hitTest:(NSPoint)point {
    return nil;
}
- (void)setFrameSize:(NSSize)size {
    if (NSEqualSizes(self.frame.size, size))
        return;
    [super setFrameSize:size];
    if (active)
        [self renderStage];
}
- (void)viewDidMoveToWindow {
    if (active)
        [self renderStage];
}
- (void)renderStage {
    if (!self.window || self.bounds.size.width < 2 || self.bounds.size.height < 2 || !active)
        return;
    CAMetalLayer *surface = (CAMetalLayer *)self.layer;
    CGSize size = self.bounds.size;
    CGFloat limit = frameData.quality == 0 ? 1280 : frameData.quality == 1 ? 1600 : 2160;
    CGFloat scale = std::min(self.window.backingScaleFactor, limit / std::max(size.width, size.height));
    CGSize pixels = CGSizeMake(floor(size.width * scale), floor(size.height * scale));
    if (!CGSizeEqualToSize(surface.drawableSize, pixels))
        surface.drawableSize = pixels;
    if (!concert)
        concert =
            std::make_unique<live::Concert>(surface, self.solid, self.haze, frameData.circular > 0);
    concert->updateCover(self.coverPixels);
    concert->updateBanner(self.songTitle ?: @"", self.artist ?: @"");
    concert->updateLabel(self.line ?: @"", self.rightLine ?: @"");
    concert->draw(frameData, pixels.width, pixels.height);
}
@end

extern "C" void *CLCreate() {
    @autoreleasepool {
        id<MTLDevice> gpu = MTLCreateSystemDefaultDevice();
        if (!gpu)
            return nullptr;
        CLStage *v = [[CLStage alloc] initWithFrame:NSZeroRect];
        NSString *dir = NSBundle.mainBundle.resourcePath;
        v.solid = [NSData dataWithContentsOfFile:[dir stringByAppendingPathComponent:@"stage.filamat"]];
        v.haze = [NSData dataWithContentsOfFile:[dir stringByAppendingPathComponent:@"air.filamat"]];
        if (!v.solid.length || !v.haze.length)
            return nullptr;
        CAMetalLayer *layer = [CAMetalLayer layer];
        layer.device = gpu;
        v.layer = layer;
        v.wantsLayer = YES;
        return (__bridge_retained void *)v;
    }
}
extern "C" void CLCover(void *handle, const uint8_t *pixels, int32_t length) {
    @autoreleasepool {
        CLStage *v = (__bridge CLStage *)handle;
        constexpr int size = live::Concert::coverSide;
        v.coverPixels =
            pixels && length == size * size * 4 ? [NSData dataWithBytes:pixels length:length] : nil;
    }
}
extern "C" void CLBanner(void *handle, const char *title, const char *artist) {
    @autoreleasepool {
        CLStage *v = (__bridge CLStage *)handle;
        v.songTitle = title ? [NSString stringWithUTF8String:title] : @"";
        v.artist = artist ? [NSString stringWithUTF8String:artist] : @"";
    }
}
extern "C" void CLLyrics(void *handle, const char *utf8, const char *right) {
    @autoreleasepool {
        CLStage *v = (__bridge CLStage *)handle;
        v.rightLine = right ? [NSString stringWithUTF8String:right] : @"";
        v.line = utf8 ? [NSString stringWithUTF8String:utf8] : @"";
    }
}
extern "C" void CLDraw(void *handle, const float *state) {
    @autoreleasepool {
        CLStage *v = (__bridge CLStage *)handle;
        static_assert(sizeof(live::Frame) == 51 * sizeof(float));
        memcpy(&v->frameData, state, sizeof(live::Frame));
        if (!v->active) {
            v->active = YES;
            v->generation++;
        }
        [v renderStage];
    }
}
extern "C" void CLHide(void *handle) {
    CLStage *v = (__bridge CLStage *)handle;
    v->active = NO;
    int token = ++v->generation;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 3 * NSEC_PER_SEC), dispatch_get_main_queue(), ^{
      if (token == v->generation)
          v->concert.reset();
    });
}
extern "C" void CLRelease(void *handle) {
    CLStage *v = (__bridge_transfer CLStage *)handle;
    v->active = NO;
    v->generation++;
    v->concert.reset();
}
