#pragma once
#include "Arena.hpp"
namespace live {
struct Frame {
    float time, kick, power, beat, low, mid, high, lift;
    float camera, quality, motion, palette;
};

struct Shot {
    V eye, aim, hue;
    float fov;
    Shot(const Frame &f) {
        float t = f.time;
        float drift = f.motion == 2 ? sinf(t * .17f) : 0;
        int cam = int(f.camera);
        if (!cam && f.motion == 2) {
            static const int cut[] = {1, 3, 2, 4, 1, 5, 3, 2};
            cam = cut[int(f.beat / 16) % 8];
        }
        aim = {0, 7, -6};
        fov = 46;
        switch (cam) {
        case 2:
            eye = {-12 + drift * 3, 2.6f, 24};
            aim = {0, 8, 0};
            fov = 49;
            break;
        case 3:
            eye = {37 + drift * 7, 28, 53};
            aim = {0, 4, -4};
            fov = 52;
            break;
        case 4:
            eye = {-12 + drift * 7, 74, 17};
            aim = {0, 0, -5};
            fov = 63;
            break;
        case 5:
            eye = {sinf(t * .116f) * 23, 8 + drift * 3, cosf(t * .116f) * 23};
            aim = {0, 8, 0};
            fov = 52;
            break;
        default:
            eye = {-6 + drift * 7, 13 + 3 * drift, 51 - 3 * drift};
            break;
        }
        V red{1, .025f, .005f}, ice{.11f, .39f, 1}, violet{.68f, .051f, 1};
        switch (int(f.palette)) {
        case 1:
            hue = red;
            break;
        case 2:
            hue = ice;
            break;
        case 3:
            hue = violet;
            break;
        default:
            hue = mix(red, mix(violet, ice, f.high), .5f - .5f * cosf(t * .095f));
            break;
        }
    }
};

// Camera-facing cones have a narrow hot core and a long soft tail. Depth
// testing keeps them behind the sculpture and the near tiers of spectators.
inline void direct(Mesh &out, const Frame &f, const Shot &shot) {
    float t = f.time, k = f.kick, e = f.power;
    V white{.84f, .91f, 1};
    auto sprite = [&](V o, float w, float h, V color, float mode, float seed) {
        V eye = normalize(shot.eye - o), x = normalize(cross(eye, V{0, 1, 0})), y = cross(x, eye);
        auto v = [&](float u, float a) {
            return Vertex{o + x * u * w + y * a * h, F{color, mode}, {u, a, seed, 0}};
        };
        out.quad(v(-1, -1), v(1, -1), v(1, 1), v(-1, 1));
    };
    auto beam = [&](V a, V b, float width, V color, float seed) {
        V n = normalize(cross(b - a, shot.eye - a));
        float base = std::min(.18f, width * .24f);
        auto v = [&](float x, float y) {
            return Vertex{(y ? b : a) + n * x * (y ? width : base), F{color, 0}, {x, y, seed, 0}};
        };
        out.quad(v(-1, 0), v(1, 0), v(1, 1), v(-1, 1));
    };
    float fan = .5f + .5f * cosf(t * .46f);
    // Breathe in groups of four bars. Open the fan on an energy rise.
    float phrase = .5f - .5f * cosf(f.beat * pi / 8);
    float amp = .18f + .38f * e + .51f * k + .18f * phrase;
    float gate = .28f + .72f * phrase;
    for (float s : {-1.f, 1.f}) {
        for (int j = 0; j < 18; j++) {
            float u = j / 17.f;
            V a{s * (15 + u * 20), 2.2f, -29};
            V b{s * (63 * u - 22 + 30 * s * sinf(.43f * t)), 26 + u * 28 + fan * 14, 32 + 15 * u};
            V color = mix(white, shot.hue, .14f + .38f * fan) * amp;
            beam(a, b, 1.1f + u * 1.5f, color * (.29f + .3f * gate), j);
            sprite(a, 1.6f, 1.3f, color * 4, 2, 0);
        }
        for (int j = 0; j < 13; j++) {
            float u = j / 12.f;
            V a{s * 24, 22 - u * 16, -34};
            V b{-s * (50 + u * 21), 8 + u * 34 + 14 * fan, 34 - 16 * fan};
            beam(a, b, 2.1f, white * gate * (.15f + .22f * e + .24f * k), j + 20);
            if (j % 2 == 0)
                beam(a, b + V{0, -5, 0}, .091f, (shot.hue + white * .08f) * (1.4f + f.high * 4), j);
            sprite(a, 1.4f, 1.25f, white * 1.45f, 2, 0);
        }
        for (int j = -13; j <= 13; j++) {
            V a{s * 2.66f, 1.9f, j * 2.f};
            float chase = .5f + .5f * cosf(j * .49f - t * 2.9f);
            V color = mix(shot.hue, trim, .37f);
            beam(a, a + V{s * fan * 2, 3 + chase * (7 + 13 * f.lift), .45f}, .56f,
                 color * (chase * .45f + .14f + k * .53f), j);
            sprite(a, .74f, .64f, color * (chase + 1), 2, 0);
        }
        for (int i = 0; i < 6; i++) {
            V o{s * (6 + i * 5.f), 3, -28 + 2 * cosf(t * .45f + i)};
            sprite(o, 12, 7, (shot.hue + white * .14f) * (.35f + .4f * f.low), 1, i * 6);
        }
        for (int i = 0; i < 4; i++) {
            V o{s * (3 + i * 4.f), 2.65f, -1 + 3 * sinf(t * .31f + i)};
            sprite(o, 11, 4.4f, V{.17f, .14f, .52f} * (.41f + .65f * e), 1, 18 + i * 2);
        }
    }
    for (int i = 0; i < 36; i++) {
        float u = i * pi / 18;
        V a{6.7f * cosf(u), 1.98f, 6.7f * sinf(u)};
        float chase = .5f + .5f * cosf(u * 4 - t * 3);
        beam(a, a + V{cosf(u) * fan * 4, 16 + 8 * fan + 5 * k, sinf(u) * fan * 4}, .67f,
             white * (.11f + chase * .26f + .48f * k), i + 33);
        sprite(a, .92f, .8f, white * (chase + 1), 2, 0);
    }
    for (int j = -5; j <= 5; j++) {
        V a{j * 3.8f, 21 - .028f * j * j * 14, -39};
        beam(a, a + V{j * 4.f, 28 + 10 * sinf(t * .6f + j * .2f), 59}, 2.3f,
             white * (.19f + .31f * k + f.mid * .2f), float(j));
        sprite(a, 1.85f, 1.5f, (shot.hue + white * .34f) * 2, 2, 0);
    }
    V laser{0, 14, .7f};
    V target{56 * sinf(.57f * t), 10 + 6 * sinf(.84f * t), 58};
    beam(laser, target, .062f, trim * (1.25f + f.high), 0);
    sprite(laser, 1.2f, .52f, trim * 2, 2, 0);
}
} // namespace live
