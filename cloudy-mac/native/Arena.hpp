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
enum Surface { Solid, Screen, Deck, Person, Phone, Chrome, Ribbon, Detail, LyricPanel };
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
            // Articulated shoulder plates, visor and tapered illuminated ribs.
            shell({s * 1.53f, 12.6f, -.14f}, {s * 2.14f, 11.85f, .08f}, .47f, .56f, .87f);
            for (int j = 0; j < 5; j++) {
                float y = 12.28f - .42f * j, reach = 1.45f - .115f * j;
                shell({s * .14f, y - .4f, .72f}, {s * reach, y, .29f}, .097f, .16f, .61f);
                rod({s * .12f, y - .53f, .76f}, {s * reach, y - .13f, .36f}, .017f, trim, Detail);
            }
            rod({0, 14.1f, .92f}, {s * .62f, 14.2f, .62f}, .041f, trim, Detail);
            for (int j = 0; j < 6; j++) {
                float a = j * .20f;
                shell({s * .39f, 11.17f - a, 0}, {s * (3.92f + j * .32f), 17.3f - j * 1.06f, -1.9f},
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
    // The wall is flanked by suspended speaker arrays, backlit trusses and
    // staggered light boxes. Leave open gaps for smoke behind the decks.
    void rig() {
        for (float s : {-1.f, 1.f}) {
            for (int i = 0; i < 16; i++) {
                float x = s * (i * 2.45f), next = x + s * 2.45f;
                float y = 26 - .006f * x * x, end = 26 - .006f * next * next;
                for (float dy : {0.f, 1.f})
                    rod({x, y + dy, -38}, {next, end + dy, -38}, .106f, steel);
                rod({x, y, -38}, {next, end + 1, -38}, .057f, steel);
                rod({x, y + 1, -38}, {next, end, -38}, .057f, steel);
                box({x, y - .43f, -38}, {.76f, .75f, .92f}, night);
                box({x, y - .49f, -37.51f}, {.36f, .24f, .09f}, trim, Ribbon,
                    {float(i) * .33f, 0, .46f, 0});
                float h = 1.3f + 1.45f * cosf(i * .66f);
                box({x, 2 + h * .45f, -31}, {2.23f, std::max(.11f, h), 2}, night);
                for (int j = 0; j < 5; j++) {
                    box({x + float(j) * .43f * s, 2.26f, -29.9f}, {.32f, .065f, .16f}, trim, Ribbon,
                        {i * .34f, 0, 1, 0});
                }
            }
            for (float x : {22.1f, 38.f}) {
                for (float dx : {-.5f, .5f})
                    rod({s * x + dx, 16, -34}, {s * x + dx, 26 - .006f * x * x, -38}, .043f, steel);
                for (int j = 0; j < 12; j++) {
                    float y = 16.7f - j * .54f, z = -34 + j * j * .005f;
                    box({s * x, y, z}, {1.48f, .511f, .99f}, night * .21f);
                    box({s * x, y - .24f, z + .5f}, {1.4f, .035f, .04f}, steel);
                    box({s * x + .58f, y, z + .51f}, {.035f, .03f, .05f}, trim, Ribbon);
                }
            }
            for (int i = 0; i < 14; i++) {
                float x = s * (4.8f + i * 1.78f);
                box({x, 1.4f, -28.1f}, {1.65f, 1.4f, 1.35f}, night);
                for (int j = 0; j < 3; j++)
                    box({x, 1.85f - j * .53f, -27.39f}, {1.55f, .066f, .05f}, trim, Ribbon,
                        {float(i) * .52f, 0, .84f, 0});
            }
        }
    }
    void stage() {
        rig();
        // Dedicated continuous panels in front of the segmented video wall.
        // Collapse them in the vertex shader while the song is instrumental.
        for (float side : {-1.f, 1.f}) {
            auto v = [side](float u, float v) {
                float x = side * 23.f + u * 14.9f;
                return Vertex{{x, 14.3f + v * 4.65f, -26.7f + u * side * 2.5f},
                              F{1, 1, 1, float(LyricPanel)},
                              {.5f + .5f * u, .5f - .5f * v, 0, 0}};
            };
            quad(v(-1, -1), v(1, -1), v(1, 1), v(-1, 1));
        }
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
    // Tapered silhouettes. Store the rim factor per vertex so a passing light
    // catches hair, shoulders and raised hands without brightening the entire pit.
    void guest(V o, float height, float seed, bool close) {
        float lean = .23f * (seed - .5f);
        float yaw = std::atan2(o.x, o.z + 23) + .64f * (rnd() - .5f);
        V across{cosf(yaw), 0, -sinf(yaw)}, front{-sinf(yaw), 0, -cosf(yaw)};
        V up{0, 1, 0};
        float build = .83f + .31f * rnd(), hair = .79f + .49f * rnd();
        V tone = mix(V{.022f, .025f, .049f}, V{.061f, .03f, .018f}, rnd()) * (.29f + .42f * rnd());
        auto point = [&](float x, float y, float z) {
            return o + across * (x + lean * y) + up * (height * y) + front * z;
        };
        V neck = point(0, .83f, 0), head = point(0, .925f, .02f);
        bool recording = rnd() < .46f;
        float reach = -.036f + .215f * rnd();
        if (!close) {
            // Distant figures still have shoulders, heads and an occasional raised arm.
            auto strip = [&](V a, V b, float x, float y, float rim) {
                face(a - across * x, a + across * x, b + across * y, b - across * y, tone, Person,
                     {0, rim, seed, 1});
            };
            strip(o, point(0, .77f, 0), .16f, .225f * build, .13f);
            strip(point(0, .77f, 0), neck, .225f * build, .08f, .7f);
            strip(neck, head, .08f, .115f * hair, .25f);
            strip(head, point(0, 1, .012f), .115f * hair, .072f, .86f);
            if (recording || seed < .3f) {
                V hand = point(.19f, 1 + reach, .13f);
                strip(point(.17f, .75f, 0), hand, .064f, .044f, .6f);
                if (recording)
                    phone(hand + up * .06f, seed, 1, .44f + 1.36f * rnd());
            }
            return;
        }
        auto band = [&](V bottom, V top, float r, float l, float depth, float rim, V color) {
            for (int j = 0; j < 6; j++) {
                auto vertex = [&](int i, V p, float width) {
                    float u = i * pi / 3;
                    V n = across * cosf(u) + front * sinf(u) * depth;
                    return Vertex{p + n * width,
                                  F{color * (.81f + .18f * sinf(u)), float(Person)},
                                  {0, rim * (.37f + .63f * std::abs(cosf(u))), seed, 1}};
                };
                quad(vertex(j, bottom, r), vertex(j + 1, bottom, r), vertex(j + 1, top, l),
                     vertex(j, top, l));
            }
        };
        V shoulder = point(0, .766f, 0), waist = point(0, .52f, 0);
        band(waist, shoulder, .17f * build, .26f * build, .64f, .21f, tone);
        band(shoulder, neck, .26f * build, .079f, .68f, 1, tone);
        band(neck, head, .071f, .126f * hair, .98f, .34f, tone * .64f);
        band(head, point(0, .988f, 0), .126f * hair, .086f * hair, 1, .61f, tone * .49f);
        band(point(0, .988f, 0), point(0, 1.011f, 0), .086f * hair, 0, 1, 1, tone * .54f);
        bool pair = rnd() < .25f;
        float handX = pair ? .01f : .17f;
        for (float side : {-1.f, 1.f}) {
            bool raised = recording ? (side > 0 || pair) : rnd() > .61f;
            V start = point(side * .19f, .76f, 0);
            V elbow = point(side * (.27f + .09f * rnd()), raised ? .86f : .6f, .09f);
            V hand = point(recording ? handX + .049f * side : side * (.16f + .19f * rnd()),
                           raised ? 1 + reach : .73f, .21f);
            F data{0, .65f, seed, 1};
            rod(start, elbow, .061f, tone, Person, data, 4);
            rod(elbow, hand, .046f, tone * 1.4f, Person, data, 4);
            rod(hand, hand + up * .094f, .048f, tone * 1.8f, Person, data, 4);
            if (raised && !recording) {
                for (float dx : {-.026f, .026f})
                    rod(hand + up * .066f, hand + up * .175f + across * dx, .013f, tone * 1.8f, Person,
                        data, 3);
            }
        }
        if (recording)
            phone(point(handX, 1 + reach, .21f) + up * .09f, seed, 1, .73f + 1.29f * rnd());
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
                if (i % 12 == 0) {
                    V p = pos(t, 2);
                    box(p, {2.6f, 1.7f, 2.8f}, night * .09f);
                    box(p + V{0, .95f, 0}, {1.12f, .12f, 1.18f}, V{.1f, .62f, .34f});
                }
                if (deck == 2) {
                    rod(pos(t, 16), pos(b, 16), .32f, steel);
                    if (i % 2 == 0)
                        rod(pos(t, 16), pos(t, 16) + V{0, 3, 0}, .12f, steel);
                    rod(pos(t, 16) + V{0, 3, 0}, pos(b, 16) + V{0, 3, 0}, .18f, steel);
                }
            }
            for (int row = 0; row < 16; row++)
                for (int j = 0; j < 800; j++) {
                    if (j % 32 < 2 || rnd() < .39f)
                        continue;
                    float t = 2 * pi * (j + rnd() * .57f) / 800;
                    phone(pos(t, row) + V{0, .54f + rnd() * .4f, 0}, rnd(), 0, .23f + 1.26f * rnd());
                }
        }
        for (int i = 0; i < 4300; i++) {
            float t = rnd() * pi * 2;
            phone({94 * cosf(t), 27 + rnd() * 92, 94 * sinf(t)}, rnd(), 0, .04f + .28f * rnd());
        }
        for (int row = 0; row < 111; row++)
            for (int j = -55; j <= 55; j++) {
                float x = (j + rnd() * .93f) * .86f, z = -28 + row * .82f + rnd() * .74f;
                if (x * x / 2500 + z * z / 4060 > 1 || (abs(x) < 4 && z < 43) ||
                    (abs(z) < 3.6f && abs(x) < 32) || x * x + z * z < 80 ||
                    x * x + (z - 36) * (z - 36) < 62 || rnd() < .075f)
                    continue;
                // Keep the travelling audience camera out of the nearest row.
                if (x > -17 && x < -7 && z > 22.1f && z < 25)
                    continue;
                bool close =
                    (x > -20 && x < -2 && z > 13 && z < 26) || (abs(x) < 11 && z > 39 && z < 54);
                guest({x, 0, z}, 1.48f + .42f * rnd(), rnd(), close);
            }
    }
};
} // namespace live
