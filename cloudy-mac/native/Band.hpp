#pragma once
#include "Instruments.hpp"
#include "Artist.hpp"

namespace live {
inline void backlineLetter(Mesh &mesh, int label, float from, float to, float top, float bottom) {
    bool bass = label == 0, head = label == 2;
    float width = bass ? .57f : head ? .81f : .86f;
    auto point = [&](float u, float v) {
        float y = (bass ? 1.263f : head ? 2.32f : 1.245f) + width * (.5f - v) * .345f;
        float depth = head ? .315f : bass ? .433f : .433f - .21f * ((y - .19f) / 1.59f - .46f);
        return V{(bass ? -8.58f : 8.32f) + width * (u - .5f), 1.8f + y, -32.45f + depth + .001f};
    };
    V a = point(from, top), b = point(to, top), c = point(to, bottom), d = point(from, bottom);
    V rise{0, 0, .017f}, shadow{.008f, -.012f, .004f};
    mesh.face(a + shadow, b + shadow, c + shadow, d + shadow, night * .21f, Musician);
    mesh.face(a + rise, b + rise, c + rise, d + rise, {1.46f, 1.32f, 1.11f}, Musician);
    mesh.face(a, d, d + rise, a + rise, steel, Musician);
    mesh.face(b, c, c + rise, b + rise, steel, Musician);
    mesh.face(c, d, d + rise, c + rise, steel, Musician);
    mesh.face(a, b, b + rise, a + rise, {.34f, .33f, .32f}, Musician);
}

// Built once into the arena. The fourth vertex channel stores a local
// performance phase; xy/z identify the gesture and its elbow pivot.
inline void Mesh::band() {
    const V ink{.014f, .013f, .024f}, leather{.044f, .046f, .074f}, chrome{.64f, .69f, .77f},
        brass{1.22f, .64f, .16f}, skin{.31f, .156f, .095f}, ivory{.88f, .81f, .68f};
    const V Y{0, 1, 0}, Z{0, 0, 1};
    auto bar = [&](V a, V b, float r, V color, F anim = F{}) { rod(a, b, r, color, Musician, anim, 8); };
    // Closed lathed profiles. Local Z faces the audience.
    auto shell = [&](V o, V scale, V color, F anim = F{}) {
        auto point = [&](int i, int j) {
            float a = i * pi / 12, t = j * pi / 5;
            return o + scale * V{cosf(a) * cosf(t), sinf(a), cosf(a) * sinf(t)};
        };
        for (int i = -6; i < 6; i += 2)
            for (int j = 0; j < 10; j++)
                face(point(i, j), point(i, j + 1), point(i + 2, j + 1), point(i + 2, j), color, Musician,
                     anim);
    };
    auto riser = [&](V o, float w, float h, float depth) {
        box(o - Y * h * .5f, {w, h, depth}, leather);
        for (float y : {.065f, h - .065f})
            box(o - Y * y + Z * depth * .5f, {w, .036f, .047f}, trim, Ribbon);
    };
    riser({0, 3.43f, -34.5f}, 5.4f, 1.64f, 4.3f);
    // Unbroken ramp onto the runway for the lead singer.
    face({-2.39f, 1.81f, -28.6f}, {2.39f, 1.81f, -28.6f}, {2.39f, 1.65f, -26.3f},
         {-2.39f, 1.65f, -26.3f}, steel, Deck);
    for (float d : {-1.f, 1.f}) {
        riser({d * 6.45f, 2.12f, -30.3f}, 3.65f, .33f, 2.75f);
        const bool bass = d < 0;
        Strings(*this, bass).build();
        // Left DB 751 / DB 410, right JCM800 / slanted 1960A.
        V base{8.32f * d, 1.8f, -32.45f};
        float w = bass ? 1.45f : 1.72f, h = bass ? 1.42f : 1.73f;
        auto unit = [&](float x, float y, float z, float width, float height, float depth, V color) {
            box(base + V{x, y, z}, {width, height, depth}, color, Musician);
        };
        for (float side : {-1.f, 1.f}) {
            unit(side * w * .38f, .064f, 0, .144f, .128f, .52f, ink);
            unit(side * w * .38f, h + .16f, 0, .13f, .08f, .4f, ink);
        }
        unit(0, .12f + h * .5f, -.09f, w, h, .76f, ink);
        auto grille = [&](float u, float v) {
            float setback = bass ? 0 : .21f * std::max(0.f, v - .46f);
            return Vertex{base + V{(w - .134f) * (u - .5f), .19f + (h - .14f) * v, .433f - setback},
                          F{bass ? leather * 1.8f : leather, float(Musician)},
                          {6, u, v, float(bass)}};
        };
        for (float v : {0.f, .46f}) {
            float end = v == 0 ? .46f : 1.f;
            V a = grille(0, v).point, b = grille(1, v).point, c = grille(1, end).point,
              e = grille(0, end).point;
            quad(grille(0, v), grille(1, v), grille(1, end), grille(0, end));
            for (float side : {-1.f, 1.f}) {
                V f = side < 0 ? a : b, g = side < 0 ? e : c;
                V lip{side * .067f, 0, 0};
                face(f, g, g + lip, f + lip, ink, Musician);
                face(f + lip, g + lip, g + lip - Z * .16f, f + lip - Z * .16f, ink, Musician);
                bar(f, g, .012f, bass ? chrome : ivory);
            }
            if (v == 0)
                bar(a, b, .012f, ivory);
            else
                bar(c, e, .012f, ivory);
        }
        for (float v : {0.f, 1.f}) {
            V a = grille(0, v).point, b = grille(1, v).point, lip = Y * (v == 0 ? -.068f : .068f);
            face(a, b, b + lip, a + lip, ink, Musician);
            face(a + lip, b + lip, b + lip - Z * .16f, a + lip - Z * .16f, ink, Musician);
        }
        float top = h + .2f, hw = bass ? 1.19f : 1.67f, hh = bass ? .34f : .59f;
        unit(0, top + hh * .5f, -.045f, hw, hh, .72f, ink);
        unit(0, top + hh + .047f, 0, .47f, .076f, .11f, ink);
        unit(0, top + .133f, .322f, hw - .085f, bass ? .251f : .163f, .03f,
             bass ? chrome * .73f : brass * .67f);
        if (!bass) {
            unit(0, top + .239f, .324f, hw - .04f, .017f, .022f, ivory);
        }
        for (int i = 0; i < (bass ? 8 : 6); i++) {
            float x = bass ? -.348f + i * .1f : -.285f + i * .146f;
            shell(base + V{x, top + .13f, .365f}, {.037f, .04f, .048f}, bass ? ink : brass);
            unit(x, top + .154f, .413f, .009f, .021f, .006f, ivory);
        }
        for (float side : {-1.f, 1.f}) {
            unit(side * (hw * .5f - .121f), top + .138f, .353f, .068f, .096f, .035f, ink);
            if (bass)
                unit(side * w * .45f, .16f, .441f, .113f, .064f, .046f, chrome);
        }
        unit(-hw * .5f + .119f, top + .162f, .373f, .038f, .035f, .019f, {2, .055f, .008f});
    }
    const V mapleStick{.99f, .551f, .199f};
    auto player = [&](V o, float d, bool seated, V cloth) {
        V X{d, 0, 0};
        float seat = seated ? .36f : d > 0 ? .042f : 0;
        V hip = o + Y * (1.18f - seat), shoulder = hip + Y * .77f + Z * .09f;
        for (float s : {-1.f, 1.f}) {
            V foot = o + X * s * (seated ? .45f : .36f) + Z * (seated ? .52f : s * .20f) + Y * .095f;
            V knee = seated ? foot + Y * .69f : mix(foot, hip, .48f) + X * s * .097f + Z * .085f;
            bar(hip + X * s * .13f, knee, .116f, ink);
            bar(knee, foot, .088f, ink);
            bar(mix(knee, foot, .07f), mix(knee, foot, .125f), .094f, d > 0 ? leather : skin * .37f);
            shell(knee, {.106f, .109f, .105f}, ink);
            shell(foot + Z * .067f, {.113f, .104f, .204f}, ink);
            shell(foot + Z * .068f - Y * .058f, {.112f, .037f, .211f}, ivory);
        }
        shell(hip, {.253f, .161f, .162f}, ink);
        Artist player{*this, seated ? Role::Drums : d < 0 ? Role::Bass : Role::Guitar, {1, 0, 0}, Z};
        player.outfit(hip, shoulder);
        if (!seated) {
            V button = Strings(*this, d < 0).pt(.24f, .176f, .008f);
            V anchor = shoulder + V{.207f, .007f, .113f};
            face(anchor, anchor + V{.09f, 0, 0}, button + V{.08f, 0, 0}, button, ink, Musician);
            bar(shoulder + V{-.253f, -.056f, .1f}, Strings(*this, d < 0).pt(-.33f, .01f, 0), .034f, ink);
        }
        V head = shoulder + Y * .327f + Z * .063f;
        bar(shoulder, head, .089f, skin);
        F nod{4, 0, 0, o.x};
        player.head(head, nod);
        if (seated) {
            for (float s : {-1.f, 1.f})
                shell(head + V{s * .17f, -.018f, 0}, {.063f, .104f, .086f}, ink, nod);
        }
        auto arm = [&](float side, V elbow, V hand, F gesture) {
            V root = shoulder + X * (side * .317f) - Y * .063f;
            shell(root, {.119f, .117f, .126f}, skin);
            bar(root, elbow, .094f, skin);
            shell(elbow, {.089f, .09f, .093f}, skin);
            bar(elbow, hand, .066f, skin, gesture);
            bar(mix(elbow, hand, .62f), mix(elbow, hand, .81f), .072f, cloth, gesture);
            shell(hand, {.10f, .104f, .103f}, skin, gesture);
        };
        if (seated) {
            for (float s : {-1.f, 1.f}) {
                V elbow = shoulder + X * (s * .52f) - Y * .32f + Z * .135f,
                  hand = elbow - X * (s * .15f) + Z * .394f + Y * .293f;
                F stroke{s < 0 ? 1.f : 2.f, elbow.y, elbow.z, 0};
                arm(s, elbow, hand, stroke);
                bar(hand - Z * .09f, hand + Z * .472f + Y * .531f - X * (s * .034f), .017f, mapleStick,
                    stroke);
            }
        }
    };
    player({-6.45f, 2.12f, -30.3f}, -1, false, {.03f, .107f, .13f});
    player({6.45f, 2.12f, -30.3f}, 1, false, ink);
    V kit{0, 3.43f, -35.21f};
    player(kit, 1, true, {.17f, .038f, .026f});
    auto drum = [&](V o, V axis, float r, float depth) {
        V rim = o + axis * depth * .5f;
        rod(o - axis * depth * .5f, rim, r, {.30f, .025f, .033f}, Musician, {}, 18);
        for (float s : {-1.f, 1.f}) {
            V edge = o + axis * (s * .5f * depth);
            rod(edge - axis * .026f, edge + axis * .026f, r + .024f, chrome, Musician, {}, 18);
        }
        shell(rim, axis == Y ? V{r, .011f, r} : V{r, r, .011f}, axis == Y ? ivory * .58f : leather);
        for (int i = 0; i < 10; i++) {
            float angle = 2 * pi * i / 10.f;
            V dir = V{1, 0, 0} * cosf(angle) + (axis == Y ? Z : Y) * sinf(angle);
            V lug = o + dir * (r + .017f);
            bar(lug - axis * (depth * .5f), lug + axis * (depth * .5f), .012f, chrome * .75f);
            for (float sign : {-1.f, 1.f}) {
                V washer = lug + axis * (depth * sign * .39f);
                bar(washer, washer + axis * (depth * sign * .115f), .024f, chrome);
            }
        }
    };
    drum(kit + V{0, .59f, 1.42f}, Z, .56f, .81f);
    shell(kit + V{.26f, .41f, 1.847f}, {.127f, .127f, .009f}, chrome * .6f);
    shell(kit + V{.26f, .41f, 1.859f}, {.111f, .111f, .012f}, ink);
    bar(kit, kit + Y * .68f, .039f, chrome);
    shell(kit + Y * .64f, {.304f, .084f, .274f}, ink);
    for (int i = 0; i < 3; i++) {
        float t = i * 2 * pi / 3;
        bar(kit + Y * .265f, kit + V{.29f * cosf(t), 0, .29f * sinf(t)}, .02f, chrome);
    }
    for (float d : {-1.f, 1.f}) {
        drum(kit + V{d * .347f, 1.31f, 1.24f}, Y, .295f, .40f);
        drum(kit + V{d * .909f, .85f, .79f}, Y, .376f, d > 0 ? .27f : .57f);
        bar(kit + V{.13f * d, 1.065f, 1.23f}, kit + V{.347f * d, 1.186f, 1.24f}, .031f, chrome);
        bar(kit + V{.47f * d, .33f, 1.57f}, kit + V{.60f * d, .025f, 1.67f}, .027f, chrome);
        V stand = kit + V{d * .909f, 0, .79f};
        bar(stand, stand + Y * .79f, .025f, chrome);
        for (int k = 0; k < 3; k++) {
            float t = k * 2 * pi / 3;
            V foot = stand + V{.313f * cosf(t), .015f, .313f * sinf(t)};
            bar(stand + Y * .324f, foot, .017f, chrome);
            shell(foot, {.048f, .032f, .048f}, ink);
        }
        for (int j = 0; j < 2; j++) {
            V base = kit + V{d * (1.07f + .53f * j), 0, 1.36f - .89f * j},
              top = base + Y * (1.83f + .18f * d - .38f * j);
            bar(base, top + Y * .13f, .026f, chrome);
            for (int k = 0; k < 3; k++) {
                float t = k * 2 * pi / 3;
                bar(base + Y * .36f, base + V{.36f * cosf(t), 0, .36f * sinf(t)}, .021f, chrome);
            }
            for (int k = 0; k < 24; k++) {
                auto edge = [&](int l, float r) {
                    float t = 2 * pi * l / 24;
                    return top + V{r * cosf(t), .07f - .16f * r, r * sinf(t)};
                };
                face(edge(k, .076f), edge(k, .474f), edge(k + 1, .474f), edge(k + 1, .076f),
                     brass * (.53f + .26f * cosf(k * pi / 6)), Musician);
            }
            shell(top + Y * .125f, {.037f, .029f, .037f}, ink);
            shell(top + Y * .046f, {.104f, .071f, .104f}, brass);
        }
    }
}
} // namespace live
