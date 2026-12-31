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
    float wallFrom, wallTo, wallMix;
    float shotFrom, shotTo, travel;
    float burstAge, burstStrength;
    float distance, cycles, run;
    float stride, invite, intensity, bassJump, guitarJump;
    float singing, keys, circular;
};
} // namespace live
#include "Performance.hpp"
namespace live {

struct Shot {
    V eye, aim, hue, accent, theme;
    float blend;
    float fov;
    void roundCamera(const Frame &f, int cam, float drift) {
        float t = f.time;
        auto crane = [&](float a, float r, float height, float look, float angle) {
            eye = radial(a, r, height);
            aim = {0, look, 0};
            fov = angle;
        };
        switch (cam) {
        case 1:
            crane(.028f * drift, 63.8f, 11.35f, 20.58f, 42.5f);
            break;
        case 2:
            crane(-.25f + .15f * drift, 21, 3.06f, 6.55f, 39);
            break;
        case 3:
            crane(.78f + .078f * drift, 57, 21 + 5 * drift, 18.8f, 46);
            break;
        case 4:
            crane(1.54f + .19f * drift, 53, 31, 13, 49);
            break;
        case 5:
            crane(t * .115f, 42, 7.5f + 2 * drift, 13, 55);
            break;
        case 6:
            crane(.72f * drift, 37, 5.55f, 9.2f, 39);
            break;
        case 7:
            crane(-.79f + .081f * drift, 55, 20 + 10 * drift, 16, 46);
            break;
        case 8:
            crane(.104f, 42 + 13 * drift, 8, 12 + 3 * drift, 42);
            break;
        case 9:
            crane(1.56f + .24f * drift, 47, 13 + 3 * drift, 15.5f, 53);
            break;
        case 10:
            // Stay beneath the sloping wall while exposing the circular LED floor.
            crane(.28f * drift, 13.7f, 10.95f + 1.53f * drift, 4.61f, 47);
            break;
        case 11:
        case 12: {
            float s = cam == 11 ? -1.f : 1.f;
            eye = {s * 4.61f + .51f * drift, 5.68f, 5.93f};
            aim = {s * 3.42f, 5.24f, .28f};
            fov = 36;
            break;
        }
        case 13: {
            V p = leadPosition(f);
            float a = atan2f(p.x, p.z) + .32f + .12f * drift;
            eye = p + radial(a, f.keys ? 4.23f : 6.6f, f.keys ? 3.04f : 1.97f);
            aim = p + V{0, f.keys ? 1.6f : 1.34f, .17f};
            fov = 32;
            break;
        }
        case 14:
            eye = {2.1f + .43f * drift, 8.51f, 1.57f};
            aim = {0, 5.74f, -2.35f};
            fov = 36;
            break;
        default: {
            float u = f.travel * f.travel * (3 - 2 * f.travel);
            float a = f.shotFrom + (f.shotTo - f.shotFrom) * u;
            crane(.085f * sinf(a * 1.63f) + .04f * drift, 62.5f + 1.5f * drift, 11.85f + 1.7f * cosf(a),
                  20.12f, 44);
        }
        }
    }
    Shot(const Frame &f) {
        float t = f.time;
        float drift = f.motion == 2 ? sinf(t * .17f) : 0;
        int cam = int(f.camera);
        if (f.motion < 2 && (cam == 0 || ((cam >= 5 && cam <= 9) || cam == 15)))
            cam = 1;
        aim = {0, 7, -6};
        fov = 43;
        if (f.circular)
            roundCamera(f, cam, drift);
        else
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
            case 0:
            case 15: {
                // Camera knots use the song timeline. The lyric rail substitutes
                // wider viewpoints without losing the beat-aligned movement.
                struct Pose {
                    V eye, aim;
                    float fov;
                };
                static constexpr Pose arena[] = {
                    {{0, 10, 54}, {0, 9, -10}, 43},   {{-7, 5, 25}, {0, 9, 0}, 46},
                    {{24, 29, 54}, {0, 6, -9}, 47},   {{-15, 53, 32}, {0, 4, -5}, 58},
                    {{14, 10, 24}, {0, 9, 0}, 48},    {{-25, 12, 41}, {0, 9, -7}, 48},
                    {{-17, 24, 62}, {0, 7, -10}, 40}, {{1, 7, 35}, {0, 9, -5}, 45},
                    {{29, 10, 40}, {0, 10, -11}, 48}};
                static constexpr Pose rail[] = {
                    {{0, 11, 48}, {0, 9, -14}, 41},   {{-5, 8, 42}, {0, 9, -13}, 40},
                    {{14, 21, 53}, {0, 10, -18}, 41}, {{-8, 30, 59}, {0, 6, -14}, 42},
                    {{12, 10, 50}, {0, 10, -14}, 40}, {{-15, 13, 49}, {0, 10, -16}, 39},
                    {{-12, 23, 60}, {0, 7, -14}, 38}, {{2, 9, 40}, {0, 10, -16}, 39},
                    {{16, 13, 48}, {0, 10, -17}, 42}};
                auto poses = cam == 15 ? rail : arena;
                int from = int(f.shotFrom), to = int(f.shotTo);
                float u = f.travel;
                if (!from || !to) {
                    static constexpr int path[] = {3, 1, 6, 8, 9, 7, 2, 1};
                    float k = t / 8;
                    from = path[int(k) % 8];
                    to = path[(int(k) + 1) % 8];
                    u = k - floorf(k);
                }
                auto &a = poses[std::clamp(from, 1, 9) - 1], &b = poses[std::clamp(to, 1, 9) - 1];
                float v = u * u * (3 - 2 * u), arch = 4 * v * (1 - v);
                eye = mix(a.eye, b.eye, v);
                eye.x += drift * 1.9f;
                eye.y += arch * (cam == 15 ? 1.9f : 3.7f);
                eye.z += arch * (cam == 15 ? 1.4f : -3.f);
                aim = mix(a.aim, b.aim, v);
                fov = a.fov + (b.fov - a.fov) * v - arch * 1.25f;
                break;
            }
            case 11:
            case 12: {
                float d = cam == 11 ? -1.f : 1.f;
                eye = {d * 6.68f + drift * .86f, 3.89f + drift * .16f, -24.72f};
                aim = {d * 6.8f, 3.43f, -30.3f};
                fov = 36;
                break;
            }
            case 14:
                eye = {1.84f + drift * .64f, 7.34f, -29.54f};
                aim = {0, 4.58f, -34.15f};
                fov = 35;
                break;
            case 13: {
                V lead = leadPosition(f);
                if (f.keys > 0) {
                    eye = lead + V{2.12f + .53f * drift, 3.49f, 3.66f};
                    aim = lead + V{0, 1.64f, .31f};
                    fov = 31;
                    break;
                }
                float profile = .38f + .46f * f.stride + .14f * drift;
                eye = lead + V{7.12f * sinf(profile), 2.68f + .34f * drift, 7.12f * cosf(profile)};
                aim = lead + V{0, 1.34f, 0};
                fov = 31;
                break;
            }
            case 10: {
                float extension = std::clamp((leadPosition(f).z + 23.f) / 13.f, 0.f, 1.f);
                eye = {4.4f * drift, 5.1f + .8f * drift - .65f * extension, -12.5f + 10.f * extension};
                aim = {0, 3.8f - 2.55f * extension, -31};
                fov = 41 - 6.f * extension;
                break;
            }
            case 6: // Track across the apron.
                eye = {24 * drift, 8 + 2 * cosf(t * .17f), 39};
                aim = {drift * 3, 9, -9};
                fov = 46;
                break;
            case 7: // Descend from a high stand to floor level.
                eye = {-18 + 8 * drift, 23 + 16 * cosf(t * .19f), 50 + 10 * cosf(t * .19f)};
                aim = {0, 8, -8};
                fov = 44;
                break;
            case 8:
                eye = {-4 + 3 * drift, 8 + 2 * drift, 39 + 17 * cosf(t * .18f)};
                aim = {0, 9, -3};
                fov = 42;
                break;
            case 9: {
                float arc = .91f * sinf(t * .129f);
                eye = {39 * sinf(arc), 14 + 5 * drift, 39 * cosf(arc)};
                aim = {0, 9, -5};
                fov = 46;
                break;
            }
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
        // Warm sodium house look. Let the cover wash into the hooks.
        if (f.circular && (f.screen == 11 || f.palette == 1 || (f.screen == 0 && f.palette == 0))) {
            float mixIn = 0;
            if (f.screen == 0 && f.palette == 0) {
                auto mixFor = [](float cue) {
                    return cue == 4 ? .78f : cue == 2 ? .55f : cue == 3 ? .21f : 0.f;
                };
                mixIn = mixFor(f.previous) * (1 - blend) + mixFor(f.cue) * blend;
            }
            hue = mix(V{1, .44f, .009f}, hue, mixIn);
            accent = mix(V{1, .77f, .085f}, accent, mixIn);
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
    if (f.circular) {
        // The rig belongs to the circular floor. Every other bank fires
        // tangentially, leaving the gap below the suspended display open.
        int look = f.lights >= 1 && f.lights <= 6 ? int(f.lights) - 1 : int(f.cue);
        float power = (.09f + .58f * e + .74f * k + .25f * a) * (1 - .28f * f.soft);
        for (int i = 0; i < ringLamps; i++) {
            float u = i * 2 * pi / ringLamps;
            V start = footLight(i);
            float gate = lights.gate((i * 5) % 8, 8);
            float wave = .5f + .5f * cosf(4 * u - b * 1.58f);
            float sign = i % 2 ? 1.f : -1.f;
            float turn = look == 2   ? .94f * sign
                         : look == 5 ? .84f + .38f * sinf(.68f * b)
                         : look == 4 ? .3f * sign
                                     : .11f * sinf(b * .33f);
            float dist = look == 0 ? 13 : look == 1 ? 37 : look == 3 ? 19 : look == 4 ? 39 : 28;
            float rise = look == 1 ? 8 : look == 3 ? 36 : 16 + 10 * wave;
            V color = mix(wash, secondary, wave) * power * gate * (.27f + .66f * wave);
            if (gate > 0) {
                beam(start, radial(u + turn, dist, rise), .69f + wave * .63f, color, i);
                sprite(start, 1.46f, 1, color * 2.3f, 2, i);
            }
        }
        for (int i = 0; i < 16; i++) {
            float u = i * pi / 8;
            V o = radial(u, 10.9f + 1.4f * sinf(t * .36f + i), 1.47f);
            sprite(o, 5.3f, 2.93f, tint * (.245f + .32f * f.low), 1, i * 5);
            sprite(radial(u, 23, 8 + 2 * sinf(t * .22f + i)), 15, 12, tint * (.065f + .067f * e), 6,
                   52 + i);
            V spill = radial(u, 23.7f, 29.16f);
            sprite(spill, 14.2f, 18.7f, tint * (.171f + .11f * e), 6, 91 + i);
            if (f.roof > .001f) {
                float anchor = roundf(u * 20 / pi) * pi / 20;
                V lamp = radial(anchor, 23.55f, 33.14f);
                V c = mix(white, edge, .7f) * f.roof;
                beam(lamp, radial(u + .44f * sinf(.29f * b + u), 38, 1.3f), 4.6f, c * .56f, i, 4);
                sprite(lamp, 2, 1, c * 1.36f, 2, i);
            }
        }
    } else {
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
                V o{s * (2 + i * 4.5f), 3.1f, (i < 2 ? -34.f : -28.f) + 3 * cosf(t * .22f + i)};
                sprite(o, 10, 5 + i % 3,
                       mix(tint, edge, .23f) * ((i < 3 ? .44f : 1.f) * (.51f + .57f * f.low)), 1,
                       i * 4 + s);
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
        }
    }
    // A single release from the audio timeline, independent of lighting
    // crossfades. Jet quads stay vertical even from the overhead cameras.
    if (f.soft != 0 || f.motion < 2 || f.burstStrength <= 0 || f.burstAge < 0 || f.burstAge >= 2.2f)
        return;
    auto jet = [&](V base, float scale, float seed) {
        float age = f.burstAge - .038f * (1 + cosf(seed * 3.9f));
        if (age <= 0)
            return;
        float force = f.burstStrength * (.91f + .09f * sinf(seed * 16));
        float rise = std::min(1.f, age * 6);
        float burn = rise * std::clamp((.94f - age) * 2.6f, 0.f, 1.f);
        if (burn > 0) {
            V across = normalize(cross(shot.eye - base, V{0, 1, 0}));
            float height = scale * (.35f + .65f * force) * (.22f + .78f * burn);
            auto flame = [&](float x, float y) {
                V p = base + across * x * (scale * .165f) + V{0, height * y, 0};
                return Vertex{p, F{V{3.5f, 1.05f, .085f} * (burn * force), 5}, {x, y, seed, age}};
            };
            out.quad(flame(-1, 0), flame(1, 0), flame(1, 1), flame(-1, 1));
            sprite(base + V{0, .38f, 0}, 2.7f, 1.9f, V{2.7f, .59f, .066f} * (force * burn), 2, seed);
        }
        float tail = rise * std::max(0.f, 1 - age / 2.12f);
        V plume = base + V{age * .57f, scale * (.46f * rise + .5f * age), 0};
        V heat = mix(mix(white, tint, .44f), V{1, .31f, .066f}, burn);
        sprite(plume, 1.25f + age * 1.63f, scale * (.31f + .35f * age), heat * (2.5f * tail * force), 3,
               seed);
    };
    if (f.circular) {
        for (int i = 0; i < 16; i++)
            jet(radial((i + .25f) * pi / 8, 12.67f, .42f), 5.49f, i);
        return;
    }
    for (float side : {-1.f, 1.f})
        for (int i = 0; i < 7; i++)
            jet({side * ((i == 0 ? 3.32f : 5.28f + 5.f * i)), 1.85f, -27.24f}, 7.5f,
                21 + (i + 1) * side);
    for (int i = 0; i < 12; i++) {
        float theta = (i + .5f) * pi / 6;
        jet({6.14f * cosf(theta), 2.31f, 6.14f * sinf(theta)}, 4.64f, float(i));
    }
}
} // namespace live
