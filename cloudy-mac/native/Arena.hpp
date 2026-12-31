#pragma once
#include <math/vec3.h>
#include <math/vec4.h>
#include <cmath>
#include <initializer_list>
#include <vector>
#include <cstdint>

namespace live {
using V = filament::math::float3;
using F = filament::math::float4;
constexpr float pi = 3.14159265f;
constexpr V night{.006f, .006f, .014f}, steel{.026f, .028f, .047f}, trim{1.7f, 1.2f, .68f};
constexpr V sideCenter{31.45f, 13.5f, -35};
constexpr float sideWidth = 21, sideHeight = 12.25f, sideAngle = .39f;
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
    // Each seam has its own normal and material response. A section is an
    // octagonal cut through a casting, specified from bottom to top.
    struct Cut {
        float y, x, z, width, depth;
    };
    void metal(V a, V b, V c, V d, float finish) {
        V normal = normalize(cross(b - a, c - a));
        face(a, b, c, d, normal, Chrome, {finish, 0, 0, 0});
    }
    void casting(std::initializer_list<Cut> cuts, float finish) {
        auto point = [](Cut cut, int i) {
            static constexpr float x[] = {-.58f, .58f, 1, 1, .58f, -.58f, -1, -1};
            static constexpr float z[] = {1, 1, .45f, -.45f, -1, -1, -.45f, .45f};
            return V{cut.x + x[i] * cut.width, cut.y, cut.z + z[i] * cut.depth};
        };
        Cut prev = *cuts.begin();
        for (auto it = cuts.begin() + 1; it != cuts.end(); ++it) {
            for (int i = 0; i < 8; ++i) {
                int j = (i + 1) % 8;
                metal(point(prev, i), point(prev, j), point(*it, j), point(*it, i), finish);
            }
            prev = *it;
        }
        for (Cut cap : {*cuts.begin(), prev}) {
            for (int i = 1; i < 7; i += 2)
                metal(point(cap, 0), point(cap, i), point(cap, i + 1), point(cap, i + 2), finish);
        }
    }
    // A folded blade with an offset central ridge and a dark return edge.
    void plate(V a, V b, V c, V d, V peak, float finish) {
        V edge[] = {a, b, c, d}, back{0, 0, .13f};
        for (int i = 0; i < 4; i++) {
            V u = edge[i], v = edge[(i + 1) % 4];
            metal(u, v, peak, peak, finish);
            metal(u, v, v - back, u - back, .18f);
            metal(u - back, v - back, peak - back * 3, peak - back * 3, .55f * finish);
        }
    }
    void statue() {
        constexpr float shadow = .12f, gunmetal = .43f, silver = .94f;
        constexpr V ivory{2.7f, 2.25f, 1.7f};
        // Spine, pelvic girdle, breastplate, neck and stepped helmet.
        casting({{8, 0, 0, .63f, .54f},
                 {8.83f, 0, 0, 1.24f, .78f},
                 {9.68f, 0, 0, .81f, .57f},
                 {11.5f, 0, 0, 1.63f, .86f},
                 {12.42f, 0, -.1f, 1.8f, .71f},
                 {12.86f, 0, -.1f, .73f, .5f}},
                shadow);
        casting({{12.46f, 0, 0, .56f, .48f}, {13.55f, 0, 0, .44f, .44f}}, gunmetal);
        casting({{13.18f, 0, .34f, .31f, .42f},
                 {13.57f, 0, .16f, .66f, .66f},
                 {14.43f, 0, 0, .78f, .81f},
                 {14.95f, 0, -.13f, .61f, .62f},
                 {15.2f, 0, -.28f, .26f, .38f}},
                gunmetal);
        casting({{13.91f, 0, .54f, .52f, .37f}, {14.27f, 0, .44f, .76f, .49f}}, shadow);
        for (float s : {-1.f, 1.f}) {
            auto P = [s](float x, float y, float z) { return V{s * x, y, z}; };
            auto seam = [&](V a, V b, float r = .028f) { rod(a, b, r, trim, Detail); };
            plate(P(.015, 14.26, .99), P(.8, 14.42, .46), P(.57, 14.94, .24), P(.035, 15.26, .06),
                  P(.24, 14.72, .88), silver);
            plate(P(.04, 13.15, .85), P(.71, 13.58, .48), P(.78, 14.09, .6), P(.05, 13.88, .96),
                  P(.35, 13.72, .99), silver);
            plate(P(.61, 13.69, .35), P(.88, 13.97, .03), P(1.28, 15.56, -.66), P(.59, 14.61, -.1),
                  P(.86, 14.48, .25), gunmetal);
            rod(P(.025, 14.08, 1.02), P(.68, 14.23, .78), .054f, ivory, Detail);
            // Interleaved collar, breast, and floating abdominal plates.
            plate(P(.05, 12.19, 1), P(1.6, 12.17, .4), P(1.39, 13.24, -.34), P(.51, 12.72, .36),
                  P(.94, 12.61, .86), silver);
            plate(P(.09, 11.07, 1), P(1.41, 11.54, .76), P(1.87, 12.39, .55), P(.16, 12.1, 1.02),
                  P(.82, 11.92, 1.38), silver);
            seam(P(.2, 11.18, 1.09), P(1.4, 11.63, .85));
            for (int j = 0; j < 4; j++) {
                float y = 10.45f - .465f * j, w = 1.35f - .12f * j;
                plate(P(.025, y, .93), P(w, y + .48, .38), P(w + .09, y + .95, .53),
                      P(.025, y + .36, 1.02), P(.46, y + .42, 1.12), j % 2 ? .66f : silver);
            }
            plate(P(.12, 8.02, .69), P(1.3, 8.49, .51), P(1.48, 9.49, .06), P(.08, 8.76, .95),
                  P(.79, 8.84, 1), gunmetal);
            // Flared shoulder, recessed elbow and two-piece gauntlet.
            casting({{9.81f, s * 2.38f, -.19f, .33f, .38f},
                     {11.35f, s * 2.11f, .05f, .55f, .52f},
                     {12.61f, s * 1.78f, 0, .48f, .48f}},
                    gunmetal);
            plate(P(1.57, 11.62, .51), P(2.84, 11.49, .19), P(2.38, 12.74, .06), P(1.42, 12.99, .17),
                  P(2.23, 12.32, .91), silver);
            seam(P(1.72, 11.63, .55), P(2.72, 11.52, .29));
            casting({{8.31f, s * 2.93f, .92f, .26f, .25f},
                     {9.48f, s * 2.63f, .27f, .52f, .56f},
                     {10.02f, s * 2.41f, -.11f, .38f, .42f}},
                    gunmetal);
            plate(P(2.7, 8.3, 1.13), P(3.15, 8.46, .91), P(3.09, 10.1, .22), P(2.14, 9.67, .54),
                  P(2.79, 9.51, .97), silver);
            casting({{7.82f, s * 3, 1.08f, .34f, .25f}, {8.31f, s * 2.92f, .92f, .26f, .26f}}, shadow);
            for (int j = 0; j < 4; j++) {
                float x = 2.77f + .16f * j, y = 7.25f + .06f * abs(j - 1);
                casting({{y, x * s, 1.28f, .057f, .085f},
                         {y + .24f, x * s, 1.13f, .071f, .11f},
                         {7.9f, x * s, 1.14f, .073f, .13f}},
                        .79f);
            }
            casting({{7.59f, s * 2.49f, 1.42f, .08f, .09f}, {8.16f, s * 2.72f, 1.09f, .12f, .11f}},
                    gunmetal);
            // Offset feet and knee joints give the figure a planted stance.
            float z = s * .48f;
            casting({{5.48f, s * .98f, z + .34f, .36f, .4f},
                     {7.55f, s * .82f, z * .53f, .68f, .69f},
                     {8.63f, s * .69f, 0, .46f, .57f}},
                    gunmetal);
            plate(P(.73, 6.09, z + .66), P(1.36, 6.28, z + .38), P(1.58, 8.23, .46), P(.37, 7.98, .67),
                  P(.99, 7.21, z * .71f + .94), silver);
            casting({{2.74f, s * 1.34f, z, .31f, .32f},
                     {4.87f, s * 1.13f, z + .06f, .51f, .52f},
                     {5.84f, s * .98f, z + .34f, .36f, .34f}},
                    shadow);
            plate(P(.95, 5.09, z + .92), P(1.49, 5.65, z + .53), P(1.01, 6.2, z + .65),
                  P(.55, 5.71, z + .56), P(1, 5.68, z + 1.21), silver);
            plate(P(1.1, 2.83, z + .45), P(1.62, 2.95, z + .29), P(1.64, 5.38, z + .46),
                  P(.62, 5.27, z + .63), P(1.22, 4.54, z + .9), .8f);
            seam(P(1.33, 3.09, z + .57), P(1.24, 4.57, z + .94));
            casting({{2.31f, s * 1.4f, z + .38f, .5f, .94f},
                     {2.59f, s * 1.4f, z + .38f, .47f, .96f},
                     {3.1f, s * 1.33f, z, .32f, .43f}},
                    .73f);
            // Two swept spars carry overlapping, individually folded vanes.
            for (int j = 0; j < 7; j++) {
                float t = j / 6.f;
                float x = 3.17f + 4.11f * sinf(t * 1.85f), y = 18.45f - 9.55f * t * t - 1.21f * t;
                float root = 12.14f - 2.18f * t;
                V a = P(.53, root, -.73), b = P(x * .62, y * .7 + root * .3 - .61, -1.42),
                  c = P(x, y, -2.85), d = P(x * .73 - .66, y * .76 + root * .24 + .47, -1.97),
                  ridge = P(x * .57, root + (y - root) * .59, -.91);
                plate(a, b, c, d, ridge, j % 2 ? .54f : .89f);
                seam(ridge, c, .034f);
                if (j % 2 == 0)
                    seam(a, ridge, .018f);
            }
        }
        // Luminous diamond set into the central keel.
        V core{0, 11.74f, 1.47f};
        for (float s : {-1.f, 1.f}) {
            V a = core + V{0, .53f, 0}, b = core + V{s * .32f, 0, 0}, c = core - V{0, .56f, 0};
            metal(a, b, c, c, shadow);
            rod(a, b, .052f, ivory, Detail);
            rod(b, c, .052f, ivory, Detail);
        }
        ring({0, 13.8f, -3.2f}, {3.41f, 0, 0}, {0, 3.41f, 0}, .046f, ivory, Ribbon);
        ring({0, 13.8f, -3.26f}, {3.64f, 0, 0}, {0, 3.64f, 0}, .018f, trim, Ribbon, .48f);
    }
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
        V corners[] = {point(-.5, -.5), point(.5, -.5), point(.5, .5), point(-.5, .5)};
        for (int i = 0; i < 4; i++) {
            V a = corners[i], b = corners[(i + 1) % 4], out = normalize(cross(b - a, normal)) * .23f;
            face(a, b, b + out, a + out, steel);
            face(a + out, b + out, b + out - normal * .68f, a + out - normal * .68f, night);
            rod(a + out, b + out, .048f, trim, Ribbon, {float(i), 0, .8f, 0});
        }
    }
    // Suspend the speakers in the gaps, clear of the entire image area.
    void rig() {
        for (float s : {-1.f, 1.f}) {
            for (int i = 0; i < 16; i++) {
                float x = s * (i * 2.45f), next = x + s * 2.45f;
                float y = 27 - .003f * x * x, end = 27 - .003f * next * next;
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
            for (float x : {20.25f, 42.65f}) {
                for (float dx : {-.5f, .5f})
                    rod({s * x + dx, 16, -34}, {s * x + dx, 27 - .003f * x * x, -38}, .043f, steel);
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
        box({0, .9f, -36}, {86, 1.8f, 15}, night);
        box({0, 1.16f, -36}, {84, 1.2f, 14}, steel, Deck);
        panel({0, 13.5f, -39.5f}, 38, 21, 0, 0);
        for (float s : {-1.f, 1.f}) {
            panel({s * sideCenter.x, sideCenter.y, sideCenter.z}, sideWidth, sideHeight, s * sideAngle,
                  int(s));
            for (float x : {20.25f, 42.65f}) {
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
