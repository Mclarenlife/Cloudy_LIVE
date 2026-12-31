#pragma once
#include <math/vec3.h>
#include <math/vec4.h>
#include <cmath>
#include <vector>
#include <cstdint>

namespace live {
using V = filament::math::float3;
using F = filament::math::float4;
constexpr float pi = 3.14159265f;
constexpr V night{.006f, .006f, .014f}, steel{.026f, .028f, .047f}, trim{1.7f, 1.2f, .68f};
struct Vertex {
    V point;
    F color, data;
};

// Colors carry a material selector in w. The entire bowl and crowd are one
// static indexed mesh. Only the light ribbons are streamed per frame.
enum Surface { Solid, Screen, Deck, Person, Phone, Chrome, Ribbon };
struct Mesh {
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;
    uint32_t seed = 721;
    float rnd() {
        seed = 1664525 * seed + 1013904223;
        return (seed >> 8) / 16777216.f;
    }
    void quad(Vertex a, Vertex b, Vertex c, Vertex d) {
        uint32_t k = vertices.size();
        vertices.insert(vertices.end(), {a, b, c, d});
        indices.insert(indices.end(), {k, k + 1, k + 2, k, k + 2, k + 3});
    }
    void face(V a, V b, V c, V d, V color, int type = Solid, F prop = {}) {
        F k{color, float(type)};
        quad({a, k, prop}, {b, k, prop}, {c, k, prop}, {d, k, prop});
    }
    void box(V at, V size, V color, int type = Solid, F prop = {}) {
        V x{size.x * .5f, 0, 0}, y{0, size.y * .5f, 0}, z{0, 0, size.z * .5f};
        for (float s : {-1.f, 1.f}) {
            V a = at + x * s, b = at + z * s, c = at + y * s;
            face(a - y - z, a - y + z, a + y + z, a + y - z, color * .58f, type, prop);
            face(b - x - y, b + x - y, b + x + y, b - x + y, color * .84f, type, prop);
            face(c - x - z, c + x - z, c + x + z, c - x + z, color, type, prop);
        }
    }
    void rod(V a, V b, float r, V color, int type = Solid, F prop = {}, int sides = 5) {
        V dir = normalize(b - a),
          x = normalize(cross(dir, abs(dir.y) < .9f ? V{0, 1, 0} : V{1, 0, 0})) * r, y = cross(dir, x);
        V last = x;
        for (int i = 1; i <= sides; i++) {
            float f = 2 * pi * i / sides;
            V next = x * cosf(f) + y * sinf(f);
            face(a + last, a + next, b + next, b + last, color * (.8f + .2f * cosf(f)), type, prop);
            last = next;
        }
    }
    void ring(V o, V x, V y, float r, V color, int type = Solid, float tune = 0) {
        V a = o + x;
        for (int i = 1; i <= 96; i++) {
            float t = 2 * pi * i / 96;
            V b = o + x * cosf(t) + y * sinf(t);
            rod(a, b, r, color, type, {t * 3, 0, tune, 0});
            a = b;
        }
    }
    // Faceted tapered segments, cut on the same axis as the limb.
    void shell(V a, V b, float w, float h, float depth = 1) {
        V dir = normalize(b - a), x = normalize(cross(dir, V{0, 0, 1})), z = cross(x, dir);
        auto point = [&](float u, float t) {
            float radius = (w + (h - w) * u) * (.68f + .42f * sinf(pi * u));
            V n = x * cosf(t) + z * sinf(t) * depth;
            return Vertex{a + (b - a) * u + n * radius,
                          F{normalize(n + dir * ((u - .5f) * .64f)), float(Chrome)},
                          {}};
        };
        for (int i = 0; i < 14; i++)
            for (int j = 0; j < 5; j++) {
                float t = i * 2 * pi / 14, e = t + 2 * pi / 14, u = j * .2f;
                quad(point(u, t), point(u, e), point(u + .2f, e), point(u + .2f, t));
            }
    }
    void statue() {
        shell({0, 8, 0}, {0, 9.8f, 0}, 1.48f, 1.04f, .69f);
        shell({0, 9.55f, 0}, {0, 12.5f, 0}, .96f, 2.07f, .63f);
        shell({0, 12.1f, 0}, {0, 13.4f, 0}, .5f, .42f);
        shell({0, 12.94f, .12f}, {0, 14.9f, 0}, .67f, .93f, .96f);
        shell({0, 14.54f, 0}, {0, 15.14f, -.25f}, .9f, .02f);
        for (float s : {-1.f, 1.f}) {
            V elbow{s * 2.24f, 10.16f, -.1f}, wrist{s * 2.7f, 8.5f, .7f};
            shell({s * 1.54f, 12.44f, 0}, elbow, .57f, .34f);
            shell(elbow, wrist, .42f, .21f);
            shell(wrist, {s * 2.76f, 7.8f, 1}, .26f, .11f);
            V knee{s * .6f, 5.72f, s * .21f + .3f}, ankle{s * .33f, 2.83f, s * .34f};
            shell({s * .68f, 8.98f, 0}, knee, .73f, .39f);
            shell(knee, ankle, .47f, .19f);
            shell(ankle, {s * .33f, 2.37f, s * .34f + .48f}, .26f, .14f);
            for (int j = 0; j < 7; j++) {
                float a = j * .20f;
                shell({s * .39f, 11.17f - a, 0}, {s * (4.45f + j * .34f), 17.3f - j * 1.06f, -1.9f},
                      .38f, .012f, .64f);
            }
        }
        ring({0, 13.8f, -2.1f}, {3.26f, 0, 0}, {0, 3.26f, 0}, .045f, {4.4f, 2.4f, .9f}, Ribbon);
        ring({0, 13.8f, -2.14f}, {3.57f, 0, 0}, {0, 3.57f, 0}, .022f, trim, Ribbon, .48f);
    }
    void panel(float x, float y, float z, float width, float height, float tilt) {
        auto point = [&](float u, float v) {
            V p{x + u * width * cosf(tilt), y + v * height, z + u * width * sinf(tilt)};
            return Vertex{p, {1, 1, 1, float(Screen)}, {p.x / 21, (p.y - 4) / 21, 0, 0}};
        };
        quad(point(-.5, -.5), point(.5, -.5), point(.5, .5), point(-.5, .5));
    }
    void stage() {
        box({0, .9f, -36}, {80, 1.8f, 15}, night);
        box({0, 1.16f, -36}, {75, 1.2f, 14}, steel, Deck);
        for (int i = -10; i <= 10; i++) {
            float x = 2.2f * i, h = 22 - .024f * x * x;
            panel(x, 2 + h * .5f, -40, 2.13f, h, 0);
            box({x, 2.15f + h, -40}, {1.9f, .09f, .24f}, trim, Ribbon, {float(i), 0, 1, 0});
        }
        for (float s : {-1.f, 1.f}) {
            for (int j = 0; j < 4; j++) {
                float x = s * (26 + 3.45f * j), z = -39 + 2.05f * j, h = 18 - j * 1.86f;
                panel(x, h * .5f + 2, z, 3.58f, h, s * .54f);
                box({x, h + 2.1f, z}, {2.89f, .08f, .4f}, trim, Ribbon, {float(j), 0, 1, 0});
            }
            for (float x : {24.2f, 40.f}) {
                for (float offset : {-.5f, .5f})
                    box({s * x + offset, 12, -35}, {.22f, 24, .38f}, steel);
                for (int i = 0; i < 20; i++) {
                    float dx = i % 2 ? .5f : -.5f;
                    rod({s * x + dx, i * 1.2f, -35}, {s * x - dx, (i + 1) * 1.2f, -35}, .066f, steel);
                    box({s * x, i * 1.2f, -34.58f}, {.35f, .3f, .4f}, trim, Ribbon,
                        {i * .8f, 0, .84f, 0});
                }
            }
        }
        // The catwalks intersect beneath a raised octagonal turntable.
        for (int axis = 0; axis < 2; axis++) {
            auto pt = [axis](float x, float y, float z) { return axis ? V{z, y, x} : V{x, y, z}; };
            float start = axis ? -31 : -33, end = axis ? 31 : 35;
            box(pt(0, .8f, (start + end) * .5f), pt(4.9f, 1.6f, end - start), night);
            box(pt(0, 1.61f + axis * .01f, (start + end) * .5f), pt(4.9f, .02f, end - start), steel,
                Deck);
            for (float s : {-1.f, 1.f}) {
                for (int j = int(start); j < end; j++) {
                    box(pt(2.42f * s, 1.67f, j + .5f), pt(.093f, .085f, .98f), trim, Ribbon,
                        {float(j) * .21f, 0, .13f, 0});
                    if (j % 2 == 0)
                        box(pt(2.65f * s, 1.59f, j), {.26f, .32f, .31f}, steel);
                }
            }
        }
        auto hub = [&](V o, float radius, int steps) {
            for (int step = 0; step < steps; step++) {
                float r = radius - .44f * step, y = 1.75f + .14f * step;
                for (int i = 0; i < 8; i++) {
                    float t = (i + .5f) * pi / 4;
                    V a = o + V{r * cosf(t), y, r * sinf(t)},
                      b = o + V{r * cosf(t + pi / 4), y, r * sinf(t + pi / 4)};
                    face(a, b, b - V{0, y, 0}, a - V{0, y, 0}, night);
                    face(o + V{0, y, 0}, a, b, o + V{0, y, 0}, steel, Deck);
                    rod(a, b, .048f, trim, Ribbon, {float(i), 0, step == 0 ? .35f : .95f, 0});
                }
            }
        };
        hub({}, 8.5f, 5);
        hub({0, 0, 36}, 7, 4);
        for (int i = 0; i < 4; i++) {
            float z = 10.f + i * 4.1f;
            ring({0, 1.67f, z}, {4, 0, 0}, {0, 4, 0}, .21f, night);
            ring({0, 1.67f, z + .19f}, {3.89f, 0, 0}, {0, 3.89f, 0}, .053f, trim, Ribbon, .12f);
        }
        statue();
    }
    void phone(V p, float phase, float sway, float amp) {
        V rgb = mix(V{1, .58f, .26f}, V{.71f, .85f, 1}, rnd()) * amp;
        auto v = [&](float x, float y) { return Vertex{p, F{rgb, float(Phone)}, {x, y, phase, sway}}; };
        quad(v(-1, -1), v(1, -1), v(1, 1), v(-1, 1));
    }
    void stadium() {
        box({0, -.27f, 0}, {220, .42f, 250}, night * .14f);
        for (int deck = 0; deck < 3; deck++) {
            auto pos = [deck](float t, float row) {
                float f = deck * 6 + row * .47f;
                return V{(53 + f) * cosf(t), 2 + deck * 10 + row * .51f, (67 + f) * sinf(t)};
            };
            for (int i = 0; i < 144; i++) {
                float t = i * pi / 72, b = t + pi / 72;
                face(pos(t, 0), pos(b, 0), pos(b, 16), pos(t, 16), night * .33f);
                face(pos(t, 0), pos(b, 0), pos(b, 0) - V{0, 2, 0}, pos(t, 0) - V{0, 2, 0}, steel * .4f);
                rod(pos(t, 0), pos(b, 0), .043f, {.23f, .14f, .13f}, Ribbon, {t * 4, 0, .4f, 0});
                if (i % 6 == 0)
                    rod(pos(t, 0), pos(t, 16), .095f, steel);
                if (deck == 2) {
                    rod(pos(t, 16), pos(b, 16), .32f, steel);
                    if (i % 2 == 0)
                        rod(pos(t, 16), pos(t, 16) + V{0, 3, 0}, .12f, steel);
                    rod(pos(t, 16) + V{0, 3, 0}, pos(b, 16) + V{0, 3, 0}, .18f, steel);
                }
            }
            for (int row = 0; row < 16; row++)
                for (int j = 0; j < 800; j++) {
                    if (j % 32 < 2 || rnd() < .30f)
                        continue;
                    float t = 2 * pi * (j + rnd() * .57f) / 800;
                    phone(pos(t, row) + V{0, .54f + rnd() * .4f, 0}, rnd(), 0, .44f + 1.1f * rnd());
                }
        }
        for (int i = 0; i < 4300; i++) {
            float t = rnd() * pi * 2;
            phone({94 * cosf(t), 27 + rnd() * 92, 94 * sinf(t)}, rnd(), 0, .04f + .28f * rnd());
        }
        for (int row = 0; row < 111; row++)
            for (int j = -55; j <= 55; j++) {
                float x = (j + rnd() * .7f) * .86f, z = -28 + row * .82f + rnd() * .56f;
                if (x * x / 2500 + z * z / 4060 > 1 || (abs(x) < 4 && z < 43) ||
                    (abs(z) < 3.6f && abs(x) < 32) || x * x + z * z < 80 ||
                    x * x + (z - 36) * (z - 36) < 62 || rnd() < .075f)
                    continue;
                V o{x, 0, z};
                float f = rnd(), h = 1.5f + .35f * rnd(), hand = .6f * rnd();
                V shade = V{.022f, .023f, .038f} * (.08f + .56f * rnd()), up{0, h, 0};
                F a{0, 0, f, 1};
                bool near = abs(x) < 18 && z > 5 && z < 42;
                if (near) {
                    rod(o, o + up * .82f, .236f, shade, Person, a);
                    rod(o + up * .8f, o + up * .98f, .143f, shade, Person, a, 7);
                    rod(o + up * .98f, o + up, .109f, shade * 1.9f, Person, a, 7);
                    for (float s : {-1.f, 1.f}) {
                        V elbow = o + up * .74f + V{s * .35f, .12f, -.1f};
                        rod(o + up * .72f, elbow, .084f, shade, Person, a);
                        rod(elbow, o + up + V{s * .2f, hand - .06f, -.14f}, .057f, shade, Person, a);
                    }
                } else {
                    V side{.19f, 0, .08f};
                    face(o - side, o + side, o + side + up, o - side + up, shade, Person, a);
                }
                if (rnd() < .53f)
                    phone(o + up + V{.2f, hand, -.13f}, f, 1, .63f + 1.94f * rnd());
            }
    }
};
} // namespace live
