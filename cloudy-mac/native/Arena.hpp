#pragma once
#include <math/vec3.h>
#include <math/vec4.h>
#include <cmath>
#include <algorithm>
#include <initializer_list>
#include <vector>
#include <cstdint>

namespace live {
using V = filament::math::float3;
using F = filament::math::float4;
constexpr float pi = 3.14159265f;
constexpr V night{.006f, .006f, .014f}, steel{.026f, .028f, .047f}, trim{1.7f, 1.2f, .68f};
constexpr float mainWidth = 38, titleHeight = 3.9f, artistHeight = 3.05f;
constexpr V sideCenter{31.45f, 13.5f, -35};
constexpr float sideWidth = 21, sideHeight = 12.25f, sideAngle = .39f;
constexpr int roofPairs = 4;
inline V roofLamp(int i, float side) { return {side * (5 + 8.f * i), 27.8f, -23.3f}; }
struct Vertex {
    V point;
    F color, data;
};

// Colors carry a material selector in w. The entire bowl and crowd are one
// static indexed mesh. Only the light ribbons are streamed per frame.
enum Surface {
    Solid,
    Screen,
    Deck,
    Person,
    Phone,
    Chrome,
    Ribbon,
    Detail,
    LyricPanel,
    Banner,
    Musician,
    Canopy,
    Skirt,
    Disc,
    Rigging,
    Crown,
    LightStick
};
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
    void statue();
    void band(bool circular = false);
    void roundStage();
    // A single uninterrupted LED surface in a recessed frame. The right
    // display selects the lower half of the shared text texture.
    void panel(V center, float width, float height, float tilt, int side) {
        V across{cosf(tilt), 0, sinf(tilt)}, up{0, 1, 0};
        V normal = cross(across, up);
        auto point = [&](float u, float v) { return center + across * (width * u) + up * (height * v); };
        auto pixel = [&](float u, float v) {
            F uv = side == 0 ? F{u * width / height, v + .39f, 0, 0}
                             : F{u + .5f, .5f - v, float(side > 0), 0};
            return Vertex{point(u, v), {1, 1, 1, float(side == 0 ? Screen : LyricPanel)}, uv};
        };
        quad(pixel(-.5, -.5), pixel(.5, -.5), pixel(.5, .5), pixel(-.5, .5));
        float rise = side == 0 ? titleHeight : artistHeight;
        auto sign = [&](float u, float v) {
            V pos = point(u - .5f, .5f) + up * (.55f + rise * (1 - v));
            return Vertex{pos, {1, 1, 1, float(Banner)}, {u, v, float(side != 0), 0}};
        };
        quad(sign(0, 1), sign(1, 1), sign(1, 0), sign(0, 0));
        for (float u : {0.f, 1.f}) {
            V base = sign(u, 1).point, top = sign(u, 0).point;
            face(base, top, top - normal * .52f, base - normal * .52f, steel);
            rod(point(u - .5f, .5f), top, .075f, steel);
        }
        V corners[] = {point(-.5, -.5), point(.5, -.5), point(.5, .5), point(-.5, .5)};
        for (int i = 0; i < 4; i++) {
            V a = corners[i], b = corners[(i + 1) % 4], out = normalize(cross(b - a, normal)) * .23f;
            face(a, b, b + out, a + out, steel);
            face(a + out, b + out, b + out - normal * .68f, a + out - normal * .68f, night);
            rod(a + out, b + out, .077f, trim, Ribbon, {float(i), 0, .8f, 1});
            int bulbs = int(length(b - a) / 1.05f);
            for (int k = 0; k < bulbs; k++) {
                V center = a + (b - a) * ((k + .5f) / bulbs) + out + normal * .11f;
                V dx = normalize(b - a) * .14f, dy = normalize(out) * .09f;
                face(center - dx - dy, center + dx - dy, center + dx + dy, center - dx + dy, trim,
                     Ribbon, {k * .24f, 0, .65f, 2});
            }
        }
    }
    // Suspend the speakers in the gaps, clear of the entire image area.
    void roofTruss() {
        constexpr V alloy{.135f, .151f, .185f};
        // Two lattice chords and diagonal cross bracing, suspended over the apron.
        for (int j = -21; j < 21; j++) {
            float x = j * 2;
            for (float z : {-25.f, -23.5f}) {
                V a{x, 29, z}, b{x + 2, 29, z}, h{0, 1.55f, 0};
                rod(a, b, .136f, alloy);
                rod(a + h, b + h, .118f, alloy);
                rod(a, b + h, .083f, alloy);
                rod(b, a + h, .083f, alloy);
                if (j % 3 == 0)
                    rod(a, a + h, .12f, steel);
            }
            rod({x, 29, -25}, {x + 2, 29, -23.5f}, .09f, alloy);
            if (j % 4 == 0)
                rod({x, 30.55f, -23.5f}, {x, 31.5f - .003f * x * x, -38}, .13f, alloy);
        }
        for (float side : {-1.f, 1.f}) {
            for (int j = 0; j < 14; j++) {
                float y = 1 + 2.f * j;
                V a{side * 42, y, -24}, b{side * 43.4f, y, -24}, h{0, 2, 0};
                rod(a, a + h, .18f, alloy);
                rod(b, b + h, .18f, alloy);
                rod(a, b + h, .092f, alloy);
                rod(b, a + h, .092f, alloy);
            }
            for (int i = 0; i < roofPairs; i++) {
                V o = roofLamp(i, side);
                box(o + V{0, 1.09f, -.49f}, {1.68f, .43f, 1.24f}, steel);
                for (float s : {-1.f, 1.f})
                    box(o + V{.7f * s, .53f, -.48f}, {.19f, 1, .74f}, alloy);
                rod(o + V{0, .65f, -.92f}, o, .62f, steel, Solid, {}, 12);
                rod(o, o + V{0, -.17f, .24f}, .46f, alloy, Solid, {}, 12);
            }
        }
    }
    void rig() {
        roofTruss();
        for (float s : {-1.f, 1.f}) {
            for (int i = 0; i < 16; i++) {
                float x = s * (i * 2.45f), next = x + s * 2.45f;
                float y = 31 - .003f * x * x, end = 31 - .003f * next * next;
                for (float dy : {0.f, 1.f})
                    rod({x, y + dy, -38}, {next, end + dy, -38}, .106f, steel);
                rod({x, y, -38}, {next, end + 1, -38}, .057f, steel);
                rod({x, y + 1, -38}, {next, end, -38}, .057f, steel);
                box({x, y - .43f, -38}, {.76f, .75f, .92f}, night);
                box({x, y - .49f, -37.51f}, {.54f, .32f, .09f}, trim, Ribbon,
                    {float(i) * .33f, 0, .46f, 2});
                if (i < 4)
                    continue;
                float h = 1.3f + 1.45f * cosf(i * .66f);
                box({x, 2 + h * .45f, -31}, {2.23f, std::max(.11f, h), 2}, night);
                for (int j = 0; j < 5; j++) {
                    box({x + float(j) * .43f * s, 2.26f, -29.9f}, {.32f, .065f, .16f}, trim, Ribbon,
                        {i * .34f, 0, 1, 0});
                }
            }
            for (float x : {20.25f, 42.65f}) {
                for (float dx : {-.5f, .5f})
                    rod({s * x + dx, 16, -34}, {s * x + dx, 31 - .003f * x * x, -38}, .043f, steel);
                for (int j = 0; j < 12; j++) {
                    float y = 16.7f - j * .54f, z = -34 + j * j * .005f;
                    box({s * x, y, z}, {1.48f, .511f, .99f}, night * .21f);
                    box({s * x, y - .24f, z + .5f}, {1.4f, .035f, .04f}, steel);
                    box({s * x + .58f, y, z + .51f}, {.035f, .03f, .05f}, trim, Ribbon);
                }
            }
            for (int i = 3; i < 14; i++) {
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
        band();
        box({0, .9f, -36}, {86, 1.8f, 15}, night);
        box({0, 1.16f, -36}, {84, 1.2f, 14}, steel, Deck);
        panel({0, 13.5f, -39.5f}, mainWidth, 21, 0, 0);
        for (float s : {-1.f, 1.f}) {
            panel({s * sideCenter.x, sideCenter.y, sideCenter.z}, sideWidth, sideHeight, s * sideAngle,
                  int(s));
            for (float x : {20.25f, 42.65f}) {
                for (float offset : {-.5f, .5f})
                    box({s * x + offset, 12, -35}, {.22f, 24, .38f}, steel);
                for (int i = 0; i < 20; i++) {
                    float dx = i % 2 ? .5f : -.5f;
                    rod({s * x + dx, i * 1.2f, -35}, {s * x - dx, (i + 1) * 1.2f, -35}, .066f, steel);
                    box({s * x, i * 1.2f, -34.58f}, {.54f, .43f, .42f}, trim, Ribbon,
                        {i * .8f, 0, .84f, 2});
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
    // The GPU swings the free end of the luminous tube. The handle shares
    // the same animation seed and anchor as the raised hand.
    void glowStick(V hand, float phase, float gain = 1.f) {
        V light = mix(V{1, .64f, .31f}, V{.72f, .87f, 1}, phase) * gain;
        auto v = [&](float x, float y) {
            return Vertex{hand, F{light, float(LightStick)}, F{x, y, phase, 1}};
        };
        quad(v(-1, 0), v(1, 0), v(1, 1), v(-1, 1));
    }
    static V inward(V o) { return normalize(V{-o.x, 0, -o.z}); }
    // Tapered silhouettes. Store the rim factor per vertex so a passing light
    // catches hair, shoulders and raised hands without brightening the entire pit.
    void guest(V o, float height, float seed, bool close, bool circular = false) {
        float lean = .23f * (seed - .5f);
        V front;
        if (circular) {
            front = inward(o);
        } else {
            float yaw = std::atan2(o.x, o.z + 23) + .64f * (rnd() - .5f);
            front = {-sinf(yaw), 0, -cosf(yaw)};
        }
        V across{-front.z, 0, front.x};
        V up{0, 1, 0};
        float build = .83f + .31f * rnd(), hair = .79f + .49f * rnd();
        V tone = mix(V{.022f, .025f, .049f}, V{.061f, .03f, .018f}, rnd()) * (.29f + .42f * rnd());
        auto point = [&](float x, float y, float z) {
            return o + across * (x + lean * y) + up * (height * y) + front * z;
        };
        V neck = point(0, .83f, 0), head = point(0, .925f, .02f);
        bool recording = rnd() < (circular ? .135f : .46f);
        bool waving = circular && !recording && seed < .55f;
        float sideOfStick = seed < .275f ? -1.f : 1.f;
        // A forward chin and a light cheek patch distinguish the face
        // from the dark back of the head, even in a side-on crowd shot.
        auto cheek = [&](float depth) {
            V chin = point(0, .875f, depth), brow = point(0, .943f, depth + .016f);
            V w = across * .068f * hair;
            face(chin - w * .78f, chin + w * .78f, brow + w, brow - w, {.20f, .104f, .068f}, Person,
                 {0, .76f, seed, 1});
        };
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
            if (circular)
                cheek(.041f);
            if (recording || waving || seed < .3f) {
                float side = waving ? sideOfStick : 1.f;
                V hand = point(side * .19f, 1 + reach, circular ? .24f : .13f);
                strip(point(side * .17f, .75f, 0), hand, .064f, .044f, .6f);
                if (waving)
                    glowStick(hand, seed);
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
        if (circular) {
            cheek(.147f * hair);
            V nose = point(0, .898f, .15f * hair);
            rod(nose, nose + front * .036f, .023f, {.23f, .119f, .079f}, Person, {0, .84f, seed, 1}, 4);
        }
        bool pair = rnd() < .25f;
        float handX = pair ? .01f : .17f;
        for (float side : {-1.f, 1.f}) {
            bool holds = waving && side == sideOfStick;
            bool raised = holds || (recording ? (side > 0 || pair) : rnd() > .61f);
            V start = point(side * .19f, .76f, 0);
            V elbow = point(side * (.27f + .09f * rnd()), raised ? .86f : .6f, .09f);
            V hand = point(recording ? handX + .049f * side : side * (.16f + .19f * rnd()),
                           raised ? 1 + reach : .73f, .21f);
            F data{0, .65f, seed, 1};
            rod(start, elbow, .061f, tone, Person, data, 4);
            rod(elbow, hand, .046f, tone * 1.4f, Person, data, 4);
            rod(hand, hand + up * .094f, .048f, tone * 1.8f, Person, data, 4);
            if (holds)
                glowStick(hand + up * .046f, seed);
            else if (raised && !recording) {
                for (float dx : {-.026f, .026f})
                    rod(hand + up * .066f, hand + up * .175f + across * dx, .013f, tone * 1.8f, Person,
                        data, 3);
            }
        }
        if (recording)
            phone(point(handX, 1 + reach, .21f) + up * .09f, seed, 1, .73f + 1.29f * rnd());
    }
    void stadium(bool circular = false) {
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
                    if (j % 32 < 2 || rnd() < (circular ? .77f : .39f))
                        continue;
                    float t = 2 * pi * (j + rnd() * .57f) / 800;
                    if (circular) {
                        // Seated silhouettes on the three tiers look at the same centre.
                        guest(pos(t, row), 1.06f + .21f * rnd(), rnd(), false, true);
                    } else
                        phone(pos(t, row) + V{0, .54f + rnd() * .4f, 0}, rnd(), 0, .23f + 1.26f * rnd());
                }
        }
        for (int i = 0; i < 4300; i++) {
            float t = rnd() * pi * 2;
            phone({94 * cosf(t), 27 + rnd() * 92, 94 * sinf(t)}, rnd(), 0, .04f + .28f * rnd());
        }
        if (circular) {
            // Stagger the standing pit in concentric rows with eight radial aisles.
            for (int row = 0; row < 61; row++) {
                float r = 13.8f + row * .79f;
                int n = int(2 * pi * r / .73f);
                for (int j = 0; j < n; j++) {
                    float a = 2 * pi * (j + rnd() * .71f) / n;
                    if ((row > 9 && fabsf(sinf(4 * a + .83f)) * r < 3.2f) || rnd() < .041f)
                        continue;
                    float radius = r + .54f * rnd();
                    V o{radius * sinf(a), 0, radius * cosf(a)};
                    if (o.x * o.x / 2560 + o.z * o.z / 4050 > 1)
                        continue;
                    bool detailed = row < 4 || (o.z > 28 && o.z < 42 && fabsf(o.x) < 17 && row % 4 == 0);
                    guest(o, 1.56f + .39f * rnd(), rnd(), detailed, true);
                }
            }
            return;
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

#include "Sculpture.hpp"

#include "Band.hpp"
#include "RoundStage.hpp"
