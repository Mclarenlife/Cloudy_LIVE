#pragma once
#include "Arena.hpp"
namespace live {
struct Frame {
    float time, kick, power, beat, low, mid, high, lift;
    float camera, quality, motion, palette;
    float cue, previous, blend, drive, spark, width, age, seed;
    float screen, lights, soft, fixture;
    float cover[6];
    float roof, density;
};

struct Shot {
    V eye, aim, hue, accent, theme;
    float blend;
    float fov;
    Shot(const Frame &f) {
        float t = f.time;
        float drift = f.motion == 2 ? sinf(t * .17f) : 0;
        int cam = int(f.camera);
        if (!cam && f.motion == 2) {
            static const int cut[] = {1, 3, 2, 1, 4, 3, 5, 1};
            cam = cut[int(f.beat / 16) % 8];
        }
        aim = {0, 7, -6};
        fov = 43;
        switch (cam) {
        case 2:
            eye = {-6.8f + drift * 1.8f, 4.28f, 19.6f};
            aim = {0, 9.45f, 0};
            fov = 43;
            break;
        case 3:
            eye = {31 + drift * 12, 25 + drift * 5, 56};
            aim = {0, 4, -4};
            fov = 49;
            break;
        case 4:
            eye = {-12 + drift * 7, 74, 17};
            aim = {0, 0, -5};
            fov = 63;
            break;
        case 6:
        case 7:
        case 8:
            // Three dolly heights with a clear sightline to both side walls.
            eye = {drift * 5, 11 + drift * 1.5f, 48 + 3 * drift};
            if (cam == 7)
                eye = {-7 + drift * 6, 20 + drift * 3, 53};
            if (cam == 8)
                eye = {4 + drift * 3, 9.5f, 44 + 2 * drift};
            aim = {0, 9, -12};
            fov = 41;
            break;
        case 5:
            eye = {sinf(t * .116f) * 23, 8 + drift * 3, cosf(t * .116f) * 23};
            aim = {0, 8, 0};
            fov = 52;
            break;
        default:
            eye = {-3 + drift * 8, 10 + 4 * drift, 52 - 5 * drift};
            break;
        }
        // Spectral energy colours the highlights independently from the back wall.
        static constexpr V primary[] = {{1, .074f, .008f}, {.035f, .29f, 1},  {1, .014f, .13f},
                                        {.34f, .031f, 1},  {1, .045f, .002f}, {.011f, .40f, .64f}};
        static constexpr V secondary[] = {{1, .51f, .14f},  {.015f, 1, .68f}, {.066f, .42f, 1},
                                          {1, .094f, .53f}, {1, .53f, .062f}, {.67f, .63f, 1}};
        blend = f.blend * f.blend * (3 - 2 * f.blend);
        int from = int(f.previous), to = int(f.cue);

        hue = mix(primary[from], primary[to], blend);
        accent = mix(secondary[from], secondary[to], blend);
        if (int(f.palette) == 0 && f.cover[0] + f.cover[1] + f.cover[2] > 0) {
            hue = {f.cover[0], f.cover[1], f.cover[2]};
            accent = {f.cover[3], f.cover[4], f.cover[5]};
        }
        if (int(f.palette) == 1) {
            hue = primary[4];
            accent = secondary[4];
        }
        if (int(f.palette) == 2) {
            hue = primary[1];
            accent = {.41f, .84f, 1};
        }
        if (int(f.palette) == 3) {
            hue = primary[3];
            accent = secondary[3];
        }
        theme = hue;
        // Retain the original cover hue for the hook, independently of the video wall.
        float release = .5f * f.fixture + .26f * f.lift;
        hue = mix(hue, accent, .055f * f.high + .36f * release);
        accent = mix(accent, V{1, .94f, .84f}, .42f * release);
        hue *= .69f + .5f * f.fixture;
    }
};

// Pair each ceiling beam with its actual moving footprint among the audience.
inline F poolAt(const Frame &f, int i) {
    float a = .21f * f.beat + i * .85f;
    float spread = .6f + .4f * sinf(a * .56f);
    return {10 + 7.f * i + 6.f * sinf(a), 4 + 14 * spread + 10 * cosf(a * .74f + i),
            4.7f + 1.4f * spread, f.roof * (.39f + .23f * f.power + .16f * spread)};
}
inline float entrance(float x) {
    x = std::clamp(x, 0.f, 1.f);
    return x * x * (3 - 2 * x);
}
struct Lighting {
    float amount, hook;
    V wash;
    explicit Lighting(const Frame &f, const Shot &shot) {
        // The active fraction changes on bar lines, with extra circuits
        // reserved for a lift and the final hook. No random per-frame gating.
        float start = f.motion == 2 ? entrance(f.time / 8) : 1;
        float density = std::clamp(f.density, 0.f, 1.f);
        float base = .04f + .46f * f.fixture + .39f * density + .13f * f.lift;
        auto isHook = [](float cue) { return cue == 2 || cue == 4 ? 1.f : 0.f; };
        hook = (1 - shot.blend) * isHook(f.previous) + shot.blend * isHook(f.cue);
        amount = std::clamp((base + .21f * hook) * (.30f + .70f * start), .07f, 1.f);
        V early = mix(shot.accent, shot.theme, .17f + .37f * density);
        wash = mix(early, shot.theme, hook);
    }
    float gate(int slot, int n) const {
        float rank = (float(slot) + .28f) / n;
        return entrance((amount - rank) * n + .46f);
    }
};
constexpr int maxAirQuads = 896;

// The narrow and broad ends carry radius as a varying. Dividing transverse
// distance by the interpolated radius keeps the core centred on both triangles.
inline void direct(Mesh &out, const Frame &f, const Shot &shot) {
    const float t = f.time, b = f.beat, e = f.drive, k = f.kick, a = f.spark;
    const V white{.79f, .88f, 1};
    const Lighting lights(f, shot);
    const V tint = shot.hue, edge = shot.accent;
    const V wash = lights.wash;
    const V secondary = mix(edge, shot.theme, lights.hook * .94f);
    auto sprite = [&](V o, float w, float h, V color, float mode, float seed) {
        V eye = normalize(shot.eye - o), x = normalize(cross(eye, V{0, 1, 0})), y = cross(x, eye);
        auto v = [&](float u, float v) {
            return Vertex{o + x * u * w + y * v * h, F{color, mode}, {u, v, seed, 0}};
        };
        out.quad(v(-1, -1), v(1, -1), v(1, 1), v(-1, 1));
    };
    auto beam = [&](V start, V end, float radius, V color, float seed, float mode = 0) {
        V axis = end - start, normal = cross(axis, shot.eye - start);
        if (dot(normal, normal) < .00001f)
            return;
        normal = normalize(normal);
        float base = std::min(.13f, radius * .51f);
        auto v = [&](float side, float y) {
            float r = y ? radius : base;
            return Vertex{
                (y ? end : start) + normal * (side * r), F{color, mode}, {side * r, y, seed, r}};
        };
        out.quad(v(-1, 0), v(1, 0), v(1, 1), v(-1, 1));
    };
    if (f.roof > .001f)
        for (int i = 0; i < roofPairs; i++) {
            F pool = poolAt(f, i);
            for (float s : {-1.f, 1.f}) {
                V start = roofLamp(i, s);
                V c = mix(white, secondary, .52f) * pool.w;
                beam(start, {pool.x * s, 1.15f, pool.y}, pool.z, c, i, 4);
                sprite(start, 2.6f, 1.72f, c * 3.6f, 2, i);
            }
        }
    const float sway = sinf(.49f * b + f.seed * 6), tilt = sinf(.26f * b + .4f);
    // Each bank has a physical origin at the sides of the stage, the runway
    // or the circular turntable. Change the fixture count at musical boundaries.
    int level = int(std::min(3.f, floorf(f.fixture * 4 + .5f)));
    auto bank = [&](int look, float weight) {
        if (weight < .006f)
            return;
        float intensity = weight * (.105f + .46f * e + .86f * k + .19f * a) * (1 - .21f * f.soft);
        auto lamp = [&](V o, V aim, float size, V color, int id) {
            beam(o, aim, size, color * intensity, id);
            sprite(o, .99f, .73f, color * (2.7f * intensity), 2, 0);
        };
        // The footprint of the sweeping fixtures also lights a stripe of the pit.
        for (float s : {-1.f, 1.f}) {
            if (look == 0 || look == 3) {
                int n = look == 0 ? 5 : 19;
                for (int i = 0; i < n; i++) {
                    float u = float(i) / (n - 1);
                    float active = lights.gate((i * 7) % n, n);
                    if (active <= 0)
                        continue;
                    V o{s * (4 + u * 30), 2.36f, -30};
                    V end = look == 0
                                ? V{o.x + s * tilt * 6, 47, -21 + 4 * sway}
                                : V{-o.x * (.38f + .65f * tilt), 35 + 12 * e, 9 + u * 22 + sway * 7};
                    lamp(o, end, look == 0 ? 1.34f : 1.65f,
                         mix(wash, secondary, u) * active * (.78f + .32f * u), i);
                }
            }
            if (look == 1 || look == 2 || look == 4 || look == 5) {
                int n = (look == 4 ? 14 : look == 2 ? 10 : 6) + 6;
                for (int i = 0; i < n; i++) {
                    float active = lights.gate((i * 7) % n, n);
                    if (active <= 0)
                        continue;
                    float u = float(i) / (n - 1), phase = b * .42f + u * 3;
                    V o{s * (26 + u * 10), 2.38f, -30};
                    V end;
                    if (look == 1) {
                        o = {s * 20.25f, 5 + u * 17, -34.3f};
                        end = o + V{-s * (39 + 19 * tilt), 4 + 11 * sway, 73};
                    } else if (look == 2) {
                        o = {s * 20.25f, 5 + u * 17, -34.3f};
                        end = {-s * (48 + 24 * u + 16 * sway), 10 + 43 * (1 - u) + 9 * tilt,
                               46 + f.width * 13};
                    } else if (look == 4) {
                        end = {s * (-37 + 119 * u + 12 * sway), 29 + 29 * sinf(u * pi) + 14 * tilt,
                               53 - u * 17};
                    } else {
                        end = {s * (14 + 48 * cosf(phase)), 30 + 20 * sinf(phase), 48};
                    }
                    float gate = .64f + .36f * cosf(phase * 2 + s * 1.1f);
                    V color = mix(wash, secondary, .38f * u) * active;
                    lamp(o, end, 1.11f + f.width * 1.34f + u * .47f, color * gate * 1.37f, 23 + i);
                    if ((look == 2 || look == 4) && i % 3 == 0 && level >= 1)
                        beam(o, end + V{0, -7, 0}, .105f,
                             wash * (active * intensity * (1.3f + f.high + 2 * a)), 2);
                }
            }
            if (look == 2 || look == 3 || look == 5) {
                for (int j = -13; j <= 13; j++) {
                    if (abs(j) < 4)
                        continue;
                    float step = .5f + .5f * cosf(j * .49f - b * 1.6f + s);
                    float active = lights.gate((abs(j) * 3) % 10, 10);
                    if (step < .42f || active <= 0)
                        continue;
                    V o{s * 2.63f, 1.86f, j * 2.f};
                    lamp(o, o + V{s * (2 + tilt * 2), 3 + step * (5 + 10 * f.lift), 1}, .54f,
                         mix(wash, secondary, step) * active * (step - .42f) * 1.85f, j);
                }
            }
        }
        int n = look == 0 ? 14 : look == 1 ? 8 : look == 4 ? 36 : 22;
        for (int j = 0; j < n; j++) {
            float active = lights.gate((j * 5) % (n / 2), n / 2);
            if (active <= 0)
                continue;
            float u = 2 * pi * j / n;
            V dir{cosf(u), 0, sinf(u)}, o = dir * 6.7f + V{0, 2.05f, 0};
            float twist = look == 5 ? 1.25f + .31f * sway : .16f * tilt;
            V ray{cosf(u + twist), 0, sinf(u + twist)};
            float r = look == 0   ? 5
                      : look == 1 ? 23
                      : look == 2 ? 12
                      : look == 3 ? 1
                      : look == 4 ? 7 + tilt * 4
                                  : 17;
            float chase = .5f + .5f * cosf(u * 3 - b * 1.56f);
            V end = ray * r + V{0, look == 1 ? 13.f : 36 + 9 * tilt + 6 * f.lift, 0};
            V c = mix(wash, secondary, chase) * active * (.34f + chase * .53f);
            lamp(o, end, look == 1 ? 1.8f : .66f, c, j + 53);
        }
        if ((look == 2 || look == 4 || look == 5) && lights.amount > .64f) {
            float turn = .019f + .16f * sinf(f.time * .25f) + .052f * sinf(.19f * f.beat);
            V origin = Figure::world(Figure::head({0, -.43f, 4.84f}));
            V laser{cosf(turn) * origin.x - sinf(turn) * origin.z, origin.y,
                    sinf(turn) * origin.x + cosf(turn) * origin.z};
            for (int j = -3; j <= 3; j++)
                beam(laser, {(-34 + 24 * sway) + j * 2.5f, 6 + 4 * tilt + float(j), 63}, .062f,
                     secondary * intensity * (1 + f.high + a), j);
            sprite(laser, 1, .33f, secondary * intensity * 2, 2, 0);
        }
    };
    if (f.lights >= 1 && f.lights <= 6)
        bank(int(f.lights) - 1, 1);
    else if (f.cue == f.previous)
        bank(int(f.cue), 1);
    else {
        bank(int(f.previous), 1 - shot.blend);
        bank(int(f.cue), shot.blend);
    }
    // Drum transients have their own fixtures. A kick opens the apron from
    // the centre, while the treble attack throws shorter cross-stage cuts.
    if (f.soft == 0 && f.motion == 2) {
        float phase = b - std::floor(b);
        for (float side : {-1.f, 1.f}) {
            if (k > .055f) {
                for (int j = 0; j < 10; j++) {
                    float active = lights.gate((j * 3) % 10, 10);
                    if (active <= 0)
                        continue;
                    float u = j / 9.f;
                    V o{side * (5 + u * 25), 2.34f, -27};
                    float flare = k * (1.15f - .42f * u);
                    V c = secondary * flare * active;
                    beam(o, o + V{side * (u * 21 - 8 + 6 * phase), 9 + 24 * k, 6 + 17 * u},
                         .56f + .54f * k, c * 1.6f, j);
                    sprite(o, 2.6f, 1.34f, c * 3.1f, 2, 0);
                }
            }
            if (a > .17f) {
                for (int j = 0; j < 4; j++) {
                    float active = lights.gate(j, 4);
                    if (active <= 0)
                        continue;
                    V o{side * 20.25f, 19 + j * 1.73f, -34};
                    beam(o, {-side * 46, 11 + 6 * j + 5 * a, 24}, .68f, wash * (.95f * a * active),
                         16 + j);
                }
            }
        }
    }
    // Layers of ground fog spill out from the turntable and the back wall.
    for (float s : {-1.f, 1.f}) {
        for (int i = 0; i < 8; i++) {
            V o{s * (2 + i * 4.5f), 3.1f, -28 + 3 * cosf(t * .22f + i)};
            sprite(o, 10, 5 + i % 3, mix(tint, edge, .23f) * (.51f + .57f * f.low), 1, i * 4 + s);
        }
        for (int i = 0; i < 8; i++) {
            float u = i * .41f + t * .043f;
            V o{s * (8 + 2 * sinf(u * 6)) * sinf(u), 2.45f, cosf(u) * 7.5f};
            sprite(o, 5 + i % 3, 2.6f + f.low * 1.3f,
                   mix(V{.16f, .18f, .48f}, edge, .18f) * (.54f + e * .53f), 1, i * 7 + s);
        }
        for (int i = 0; i < 4; i++) {
            V o{s * (9 + 10.f * i), 6 + 2.f * (i % 2), -25 + 3 * tilt};
            sprite(o, 14, 12, mix(tint, white, .44f) * (.125f + .15f * e), 1, 79 + i);
        }
        // Expanding short plumes on an energy release, not every drum hit.
        if (f.soft == 0 && f.cue != f.previous && f.age < 4 && (int(f.cue) == 4 || int(f.cue) == 2) &&
            level >= 2) {
            float pressure = sinf(pi * f.age / 4);
            for (int i = 0; i < 6; i++) {
                float h = 2 + f.age * (1.8f + e);
                V o{s * (5.f + i * 5.6f), 1.95f + h * .74f, -28};
                sprite(o, 1.2f + f.age * .81f, h, mix(white, edge, .36f) * (pressure * 1.9f), 3, i);
            }
        }
    }
}
} // namespace live
