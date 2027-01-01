#pragma once
#include <filament/SwapChain.h>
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

struct Package {
    const void *bytes;
    size_t length;
};
struct Batch {
    VertexBuffer *vb = nullptr;
    IndexBuffer *ib = nullptr;
    Material *material = nullptr;
    utils::Entity entity;
    MaterialInstance *params() { return material->getDefaultInstance(); }
    void init(Engine &engine, Scene *scene, Package blob, Mesh &m, Material *shared = nullptr) {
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

struct StageRenderer {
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

    static constexpr int labelW = 1536, labelH = 896, stripW = 2304, stripH = 256, bw = 256, bh = 80;
    using Lettering = void (*)(uint8_t *);
    Lettering lettering;
    bool hasLyrics = false;
    StageRenderer(const StageRenderer &) = delete;
    StageRenderer &operator=(const StageRenderer &) = delete;
    bool circular = false;
    // Only the selected building occupies GPU memory. Keep the player,
    // material instance, lyric atlas and playback clock across a change.
    void setLayout(bool ring, Package solid) {
        Mesh bowl;
        if (ring)
            bowl.roundStage();
        else
            bowl.stage();
        bowl.stadium(ring);
        size_t letters = bowl.vertices.size();
        std::vector<uint8_t> pixels(bw * bh * 2);
        lettering(pixels.data());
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
    StageRenderer(Engine *gpu, SwapChain *surface, Package solid, Package haze, bool ring,
                  Lettering labels)
        : engine(gpu), chain(surface), lettering(labels) {
        auto &e = *engine;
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
        players.init(e, scene, {}, initial, stage.material);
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
    bool render(Frame f, uint32_t w, uint32_t h, bool allowSkip = true) {
        if (circular != (f.circular > 0))
            setLayout(f.circular > 0, {});
        if (!renderer->beginFrame(chain) && allowSkip)
            return false;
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
        air.params()->setParameter("eye", F{shot.eye, circular ? -1.f : float(hasLyrics)});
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
        return true; // The host may issue readPixels before endFrame.
    }
    ~StageRenderer() {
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
