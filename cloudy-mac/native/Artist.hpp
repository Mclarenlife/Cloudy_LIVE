#pragma once
namespace live {
enum class Role { Singer, Bass, Guitar, Drums };

// A local frame shared by the static backline players and moving vocalist.
// The faces, hair, cuts of the shirts and accessories are original designs.
struct Artist {
    Mesh &m;
    Role role;
    V side, front;
    static constexpr V Y{0, 1, 0}, black{.012f, .009f, .017f}, steel{.58f, .59f, .61f},
        bone{.85f, .81f, .71f}, skin{.49f, .243f, .139f}, rust{.29f, .024f, .026f};
    struct Ring {
        float y, w, d, z;
    };
    V local(float x, float y, float z) const { return x * side + y * Y + z * front; }
    void loft(V o, std::initializer_list<Ring> shape, V color, F motion = {}) {
        auto pt = [&](Ring r, int i) {
            float a = i * pi / 7;
            return o + local(r.w * sinf(a), r.y, r.z + r.d * cosf(a));
        };
        auto prev = *shape.begin();
        for (auto r : shape) {
            if (prev.y != r.y)
                for (int i = 0; i < 14; i++)
                    m.face(pt(prev, i), pt(prev, i + 1), pt(r, i + 1), pt(r, i), color, Musician,
                           motion);
            prev = r;
        }
    }
    void head(V o, F motion = {}) {
        bool lead = role == Role::Singer, bass = role == Role::Bass, guitar = role == Role::Guitar;
        V hair = lead     ? V{.025f, .016f, .017f}
                 : bass   ? V{.466f, .394f, .321f}
                 : guitar ? V{.04f, .021f, .02f}
                          : V{.249f, .066f, .025f};
        V flesh = skin * (bass ? .88f : guitar ? 1.08f : 1.f);
        auto p = [&](float x, float y, float z) { return o + local(x, y, z); };
        auto line = [&](V a, V b, float r, V c) { m.rod(a, b, r, c, Musician, motion); };
        auto face = [&](V a, V b, V c, V d, V paint) { m.face(a, b, c, d, paint, Musician, motion); };
        loft(o,
             {{-.202f, .037f, .042f, .089f},
              {-.177f, .076f, .104f, .052f},
              {-.125f, .12f, .14f, .025f},
              {-.041f, .154f, .17f, .002f},
              {.061f, .158f, .18f, -.006f},
              {.147f, .14f, .16f, -.021f},
              {.208f, .087f, .108f, -.026f},
              {.229f, .001f, .001f, 0}},
             flesh, motion);
        for (float s : {-1.f, 1.f}) {
            V ear = p(s * .154f, -.033f, -.008f);
            line(ear - Y * .041f, ear + Y * .049f, .023f, flesh);
            line(ear - Y * .018f, ear + Y * .024f, .026f, black);
            line(ear - Y * .062f, ear - Y * .042f, .013f, steel);
            if (bass) {
                V lens = p(s * .072f, 0, .178f);
                V last = lens + side * .069f;
                for (int j = 1; j <= 12; j++) {
                    float a = pi * j / 6;
                    V next = lens + side * .069f * cosf(a) + Y * .044f * sinf(a);
                    face(lens, last, next, lens, {.021f, .024f, .037f});
                    line(last, next, .0032f, steel);
                    last = next;
                }
                line(p(s * .142f, 0, .178f), ear, .005f, black);
                line(lens, lens - side * (s * .071f), .004f, black);
            } else {
                V inner = p(s * .029f, .03f, .181f), arch = p(s * .076f, .041f, .168f),
                  outer = p(s * .11f, .034f, .142f);
                line(inner, arch, .006f, black);
                line(arch, outer, .0048f, black);
                V a = p(s * .033f, -.002f, .177f), b = p(s * .099f, .004f, .148f);
                face(a, b, b - Y * .009f, a - Y * .014f, {.57f, .42f, .32f});
                line(a, b, .0048f, black);
                line(p(.065f * s, -.012f, .169f), p(.065f * s, .001f, .169f), .007f, black);
            }
            line(p(s * .078f, -.114f, .131f), p(s * .044f, -.164f, .14f), .002f, flesh * .69f);
        }
        V nose = p(0, -.069f, .205f);
        face(p(0, .01f, .175f), p(-.026f, -.08f, .17f), nose, nose, flesh * .73f);
        face(p(0, .01f, .175f), nose, p(.027f, -.08f, .17f), p(.027f, -.08f, .17f), flesh * 1.08f);
        line(p(-.038f, -.113f, .162f), p(.038f, -.113f, .162f), lead ? .011f : .005f,
             {.106f, .026f, .023f});
        loft(o,
             {{.087f, .171f, .192f, -.016f},
              {.157f, .159f, .188f, -.02f},
              {.224f, .11f, .134f, -.028f},
              {.253f, .01f, .019f, -.04f}},
             hair, motion);
        // Solid nape under the longer layers.
        if (guitar || lead) {
            for (int j = 0; j < 16; j++) {
                auto nape = [&](int k, float low) {
                    float angle = 1.13f + 4.02f * k / 16;
                    float r = .174f + low * (guitar ? .034f : 0);
                    return o + local(r * sinf(angle), .137f - low * (guitar ? .45f : .262f),
                                     r * cosf(angle) - .018f);
                };
                face(nape(j, 0), nape(j + 1, 0), nape(j + 1, 1), nape(j, 1), hair * .69f);
            }
        }
        // Each lock has a ridge, root volume and a tapered tip.
        auto lock = [&](V a, V b, V c, V width, V normal, V paint) {
            V root = a, l = a - width * .52f, r = a + width * .52f;
            for (int j = 1; j <= 4; j++) {
                float t = j * .25f;
                V q = mix(mix(root, b, t), mix(b, c, t), t);
                V w = width * ((1 - t) * (.58f + t * 2.12f));
                V mid = q + normal * (1 - t);
                face(l, a, mid, q - w, paint * .79f);
                face(a, r, q + w, mid, paint);
                a = mid;
                l = q - w;
                r = q + w;
            }
        };
        for (int i = 0; i < 23; i++) {
            float angle = i * 2 * pi / 23;
            V radial = side * sinf(angle) + front * cosf(angle),
              tangent = side * cosf(angle) - front * sinf(angle);
            float n = .5f + .5f * sinf(i * 31.8f), fringe = std::max(0.f, cosf(angle));
            float drop = guitar ? .45f : .165f;
            float y = fringe > .64f ? .031f + .062f * n : -drop * (.61f + n * .4f);
            if (bass)
                y += .043f;
            float sweep = bass ? .124f : lead ? -.088f : .037f;
            V root = o + Y * .216f + radial * .086f;
            V bend = o + radial * (.222f + n * .033f) + Y * (.102f + .055f * n) + side * sweep * .57f;
            V tip = o + radial * (guitar ? .207f : .168f) + Y * y + side * sweep * fringe +
                    tangent * (.035f * n);
            if (guitar && fringe > .64f)
                tip += side * (sinf(angle) > 0 ? .095f : -.095f);
            lock(root, bend, tip, tangent * .064f, radial * .027f, hair * (.57f + .62f * n));
        }
        for (int i = 0; i < 11; i++) {
            float u = (i - 5) * .024f, n = sinf(i * 2.3f);
            float dx = bass ? .11f : lead ? -.061f : guitar ? .021f : .047f;
            lock(p(u, .19f, -.12f), p(u + dx, (guitar ? .262f : .289f) + .039f * n, .007f),
                 p(u + dx, .139f + .052f * n, .165f), side * .041f, Y * .025f,
                 hair * (1.04f + .26f * n));
        }
    }
    void outfit(V hip, V shoulders) {
        bool lead = role == Role::Singer, guitar = role == Role::Guitar, bass = role == Role::Bass;
        float w = lead ? .91f : bass ? 1.06f : 1.f;
        float lean = dot(shoulders - hip, front);
        V color = lead ? bone : guitar ? rust : bass ? V{.024f, .036f, .043f} : V{.39f, .401f, .42f};
        loft(hip,
             {{-.136f, .253f * w, .167f, 0},
              {.046f, .224f * w, .16f, 0},
              {.238f, .219f * w, .153f, lean * .23f},
              {.491f, .264f * w, .183f, lean * .61f},
              {.657f, .309f * w, .153f, lean * .84f},
              {.739f, .305f * w, .133f, lean},
              {.787f, .157f, .116f, lean},
              {.798f, .102f, .099f, lean}},
             color);
        // Open overshirt and contrast hems, with a silver chain.
        auto at = [&](float x, float y, float depth) {
            return hip + local(x * w, y, depth + lean * std::clamp(y / .79f, 0.f, 1.f));
        };
        auto bar = [&](V a, V b, float r, V c) { m.rod(a, b, r, c, Musician, {}, 5); };
        if (lead || guitar) {
            V lapel = lead ? black : rust * .49f;
            for (float d : {-1.f, 1.f}) {
                V lower = at(d * .134f, -.178f, .163f), mid = at(d * .112f, .47f, .182f),
                  collar = at(d * .116f, .78f, .116f);
                V outer = at(d * .283f, -.212f, .04f), waist = at(d * .238f, .426f, .057f),
                  seam = at(d * .318f, .732f, .027f);
                m.face(lower, outer, waist, mid, lapel, Musician);
                m.face(mid, waist, seam, collar, lapel, Musician);
                m.face(collar, at(d * .207f, .807f, .126f), at(d * .181f, .66f, .147f), mid, lapel * 2.f,
                       Musician);
                bar(mid, lower, .005f, steel);
            }
            if (guitar) {
                m.face(at(-.136f, -.12f, .174f), at(.136f, -.12f, .174f), at(.111f, .5f, .193f),
                       at(-.111f, .5f, .193f), black, Musician);
                m.face(at(-.111f, .5f, .193f), at(.111f, .5f, .193f), at(.108f, .778f, .142f),
                       at(-.108f, .778f, .142f), black, Musician);
            }
        }
        for (float d : {-1.f, 1.f})
            bar(at(d * .119f, .791f, .113f), at(0, .53f, .206f), .008f, steel);
        bar(at(0, .53f, .206f), at(0, .462f, .208f), .016f, steel);
        if (bass) {
            for (int j = 0; j < 3; j++) {
                float h = .431f + j * .052f;
                bar(at(-.13f, h, .16f), at(.05f, h + .065f, .194f), .009f, j ? steel : rust);
            }
        }
    }
};
} // namespace live
