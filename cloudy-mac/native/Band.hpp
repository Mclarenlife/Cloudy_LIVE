#pragma once

namespace live {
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
    riser({0, 2, -27.8f}, 3.6f, .39f, 2.34f);
    for (float d : {-1.f, 1.f}) {
        riser({d * 6.45f, 2.12f, -30.3f}, 3.65f, .33f, 2.75f);
        // Backline speaker cabinets with recessed cones.
        for (float x : {4.f, 8.6f}) {
            V amp{x * d, 2.66f, -34};
            box(amp, {1.52f, 1.7f, 1}, ink);
            for (float dy : {-.32f, .32f})
                for (float dx : {-.32f, .32f})
                    shell(amp + V{dx, dy, .50f}, {.295f, .295f, .042f}, leather);
            box(amp + V{0, .72f, .5f}, {1.38f, .09f, .04f}, brass, Musician);
        }
    }
    auto player = [&](V o, float d, bool seated, V cloth) {
        V X{d, 0, 0};
        float seat = seated ? .36f : 0;
        V hip = o + Y * (1.18f - seat), shoulder = hip + Y * .77f + Z * .09f;
        for (float s : {-1.f, 1.f}) {
            V foot = o + X * s * (seated ? .45f : .36f) + Z * (seated ? .52f : s * .20f) + Y * .095f;
            V knee = seated ? foot + Y * .69f : mix(foot, hip, .48f) + X * s * .097f + Z * .085f;
            bar(hip + X * s * .13f, knee, .146f, ink);
            bar(knee, foot, .112f, leather);
            shell(knee, {.133f, .133f, .133f}, ink);
            shell(foot + Z * .067f, {.135f, .11f, .225f}, ink);
        }
        shell(hip, {.305f, .22f, .219f}, ink);
        shell(hip + Y * .397f + Z * .07f, {.363f, .556f, .232f}, cloth);
        shell(shoulder - Y * .073f, {.43f, .218f, .22f}, cloth);
        V head = shoulder + Y * .367f + Z * .092f;
        bar(shoulder, head, .109f, skin);
        F nod{4, 0, 0, o.x};
        shell(head, {.182f, .24f, .204f}, skin, nod);
        shell(head + Y * .095f - Z * .037f, {.203f, .201f, .226f}, ink, nod);
        if (o.x > 0)
            shell(head - Z * .149f, {.218f, .325f, .17f}, ink, nod);
        auto arm = [&](float side, V elbow, V hand, F gesture) {
            V root = shoulder + X * (side * .317f) - Y * .063f;
            shell(root, {.163f, .165f, .16f}, cloth);
            bar(root, elbow, .119f, cloth);
            shell(elbow, {.11f, .11f, .11f}, cloth);
            bar(elbow, hand, .082f, skin, gesture);
            shell(hand, {.10f, .104f, .103f}, skin, gesture);
        };
        if (seated) {
            for (float s : {-1.f, 1.f}) {
                V elbow = shoulder + X * (s * .52f) - Y * .355f + Z * .17f,
                  hand = elbow - X * (s * .15f) + Z * .425f + Y * .156f;
                F stroke{s < 0 ? 1.f : 2.f, elbow.y, elbow.z, 0};
                arm(s, elbow, hand, stroke);
                bar(hand - Z * .09f, hand + Z * .57f + Y * .31f + X * (s * .19f), .023f, ivory, stroke);
            }
        } else if (o.x == 0) {
            V mic = head + Z * .327f - Y * .094f, base = o + Z * .645f;
            shell(base, {.33f, .054f, .33f}, ink);
            bar(base, mic + Z * .16f, .024f, chrome);
            bar(mic, mic + Z * .28f, .048f, ink);
            shell(mic, {.071f, .072f, .083f}, chrome);
            arm(1, shoulder + X * .45f - Y * .253f + Z * .35f, mic + Z * .129f, {});
            arm(-1, shoulder - X * .515f - Y * .342f + Z * .129f, hip - X * .48f + Z * .25f, {});
        } else {
            bool bass = d < 0;
            V body = hip - X * .205f + Z * .337f + Y * .135f;
            V along = normalize(X + Y * (bass ? .47f : .31f)),
              up = normalize(Y - X * (bass ? .47f : .31f));
            float span = bass ? 1.72f : 1.42f;
            V end = body + along * span;
            bar(shoulder + X * .25f + Z * .12f, body, .047f, ink);
            V finish = bass ? V{.87f, .238f, .036f} : V{.68f, .042f, .057f};
            // Double cutaway, raised pickguard, bridge, frets and tuners.
            auto outline = [&](float t) {
                float r = .39f - .094f * cosf(3 * t) + .048f * cosf(5 * t);
                return body + along * (r * cosf(t)) + up * (r * sinf(t) * .79f);
            };
            for (int j = 0; j < 32; j++) {
                V a = outline(j * pi / 16), b = outline((j + 1) * pi / 16);
                face(a, b, b - Z * .119f, a - Z * .119f, finish * .37f, Musician);
                face(body, a, b, body, finish, Musician);
                bar(a, b, .014f, ivory);
            }
            shell(body + along * .054f + Z * .005f, {.221f, .145f, .025f}, bass ? ink : ivory);
            bar(body + along * .16f, end, .077f, ink);
            bar(end, end + along * .30f, .089f, ivory);
            for (int i = 1; i < 16; i++) {
                V f = end - along * (span * .045f * i) + Z * .077f;
                bar(f - up * .062f, f + up * .062f, .006f, chrome);
            }
            int n = bass ? 4 : 6;
            for (int i = 0; i < n; i++) {
                V offset = up * (.11f * (float(i) / (n - 1) - .5f)) + Z * .084f;
                bar(body - along * .166f + offset, end + offset, .0045f, chrome);
                V peg = end + along * (.062f + .09f * (i / 2));
                bar(peg, peg + up * (i % 2 ? .149f : -.149f), .021f, chrome);
            }
            for (float x : {-.16f, .07f, .225f}) {
                V at = body + along * x + Z * .055f;
                bar(at - up * .096f, at + up * .096f, .029f, x < 0 ? chrome : ink);
            }
            arm(1, shoulder + X * .534f - Y * .45f + Z * .15f, body + along * (span * .62f) + Z * .109f,
                {});
            V elbow = shoulder - X * .244f - Y * .33f + Z * .37f;
            arm(-1, elbow, body + Z * .141f, {3, elbow.y, elbow.z, d});
        }
    };
    player({-6.45f, 2.12f, -30.3f}, -1, false, leather);
    player({6.45f, 2.12f, -30.3f}, 1, false, ink);
    player({0, 2, -27.8f}, 1, false, {.46f, .37f, .31f});
    V kit{0, 3.43f, -35.21f};
    player(kit, 1, true, ink);
    auto drum = [&](V o, V axis, float r, float depth) {
        V rim = o + axis * depth * .5f;
        rod(o - axis * depth * .5f, rim, r, {.30f, .025f, .033f}, Musician, {}, 18);
        for (float s : {-1.f, 1.f}) {
            V edge = o + axis * (s * .5f * depth);
            rod(edge - axis * .026f, edge + axis * .026f, r + .024f, chrome, Musician, {}, 18);
        }
        shell(rim, axis == Y ? V{r, .038f, r} : V{r, r, .038f}, ivory);
    };
    drum(kit + V{0, .59f, 1.42f}, Z, .56f, .81f);
    shell(kit + V{.26f, .41f, 1.872f}, {.107f, .107f, .016f}, ink);
    for (float d : {-1.f, 1.f}) {
        drum(kit + V{d * .347f, 1.31f, 1.24f}, Y, .295f, .40f);
        drum(kit + V{d * .909f, .85f, .79f}, Y, .376f, d > 0 ? .27f : .57f);
        for (int j = 0; j < 2; j++) {
            V base = kit + V{d * (1.07f + .53f * j), 0, 1.36f - .89f * j},
              top = base + Y * (1.83f + .18f * d - .38f * j);
            bar(base, top + Y * .13f, .026f, chrome);
            for (int k = 0; k < 3; k++) {
                float t = k * 2 * pi / 3;
                bar(base + Y * .36f, base + V{.36f * cosf(t), 0, .36f * sinf(t)}, .021f, chrome);
            }
            shell(top, {.474f, .041f, .474f}, brass);
            shell(top + Y * .046f, {.104f, .071f, .104f}, brass);
        }
    }
}
} // namespace live
