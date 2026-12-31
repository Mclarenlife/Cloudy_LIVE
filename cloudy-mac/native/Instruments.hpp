#pragma once

namespace live {
// Both instruments are right handed. Looking from the house, +X is the
// player's left. Hardware positions are in the plane of the strings.
struct Strings {
    Mesh &m;
    bool bass;
    V origin, along, up;
    float bridge, nut;
    static constexpr V black{.011f, .009f, .013f}, nickel{.53f, .56f, .58f}, maple{.83f, .47f, .19f},
        bone{.86f, .79f, .63f}, Z{0, 0, 1};
    Strings(Mesh &m, bool bass) : m(m), bass(bass) {
        origin = {bass ? -6.58f : 6.34f, bass ? 3.37f : 3.51f, -29.91f};
        along = normalize(V{1, bass ? .39f : .25f, .035f});
        up = normalize(cross(Z, along));
        bridge = bass ? -.281f : -.226f;
        nut = bridge + (bass ? 1.365f : 1.04f);
    }
    V pt(float x, float y, float z) const { return origin + x * along + y * up + z * Z; }
    void plate(float x, float y, float z, float w, float h, V color) {
        V c = pt(x, y, z), u = along * w * .5f, v = up * h * .5f;
        m.face(c - u - v, c + u - v, c + u + v, c - u + v, color, Musician);
    }
    void knob(float x, float y, float z, float r, V color) {
        V c = pt(x, y, z);
        m.rod(c - Z * .012f, c, r, color * .6f, Musician, {}, 10);
        for (int i = 0; i < 10; i++) {
            auto point = [&](float a) { return c + r * (cosf(a) * along + sinf(a) * up); };
            m.face(c, point(i * pi / 5), point((i + 1) * pi / 5), c, color, Musician);
        }
    }
    // Closed cubic contours. Ear clipping keeps the concave horns and
    // offset waists open, unlike triangles fanned from a single center.
    void outline(std::initializer_list<V> knots, float z, V color, bool body = false) {
        std::vector<V> k(knots), v;
        int n = k.size();
        for (int i = 0; i < n; i++) {
            V a = k[(i + n - 1) % n], b = k[i], c = k[(i + 1) % n], d = k[(i + 2) % n];
            for (int j = 0; j < 4; j++) {
                float u = j * .25f;
                v.push_back(b + u * .5f *
                                    ((c - a) + u * ((2.f * a - 5.f * b + 4.f * c - d) +
                                                    u * (3.f * (b - c) + d - a))));
            }
        }
        auto world = [&](V p) { return pt(p.x, p.y, z); };
        auto turn = [](V a, V b, V c) { return cross(b - a, c - a).z; };
        float sign = 0;
        for (size_t i = 0; i < v.size(); i++) {
            V a = v[i], b = v[(i + 1) % v.size()];
            sign += cross(a, b).z;
            if (body || z < 0) {
                V p = world(a), q = world(b), depth = Z * (body ? .094f : .032f);
                m.face(p, q, q - depth, p - depth, color * .32f, Musician);
                m.rod(p, q, body ? .005f : .0025f, body && bass ? black : bone, Musician, {}, 4);
            }
        }
        if (sign < 0)
            std::reverse(v.begin(), v.end());
        auto vertex = [&](V p) {
            F props = body ? F{5, p.x, p.y, float(bass)} : F{};
            return Vertex{world(p), F{color, float(Musician)}, props};
        };
        while (v.size() > 2) {
            const size_t before = v.size();
            for (size_t i = 0; i < v.size(); i++) {
                size_t left = (i + v.size() - 1) % v.size(), right = (i + 1) % v.size();
                V a = v[left], b = v[i], c = v[right];
                if (turn(a, b, c) <= 0)
                    continue;
                bool open = true;
                for (size_t j = 0; j < v.size(); j++) {
                    if (j == left || j == i || j == right)
                        continue;
                    V p = v[j];
                    if (turn(a, b, p) >= 0 && turn(b, c, p) >= 0 && turn(c, a, p) >= 0) {
                        open = false;
                        break;
                    }
                }
                if (!open)
                    continue;
                m.quad(vertex(a), vertex(b), vertex(c), vertex(c));
                if (body || z < 0) {
                    V depth = Z * (body ? .094f : .032f);
                    m.face(world(a) - depth, world(b) - depth, world(c) - depth, world(c) - depth,
                           color * .38f, Musician);
                }
                v.erase(v.begin() + i);
                break;
            }
            if (before == v.size())
                break;
        }
    }
    void build() {
        if (bass) {
            // Fender Jazz Bass: offset shoulders, long upper horn,
            // asymmetric pickguard, split controls and four inline keys.
            outline({{-.38f, 0, 0},
                     {-.35f, .159f, 0},
                     {-.228f, .26f, 0},
                     {-.095f, .262f, 0},
                     {.124f, .183f, 0},
                     {.38f, .225f, 0},
                     {.457f, .212f, 0},
                     {.436f, .169f, 0},
                     {.30f, .129f, 0},
                     {.246f, .068f, 0},
                     {.247f, -.052f, 0},
                     {.15f, -.106f, 0},
                     {.157f, -.156f, 0},
                     {.271f, -.219f, 0},
                     {.205f, -.25f, 0},
                     {.051f, -.216f, 0},
                     {-.081f, -.20f, 0},
                     {-.238f, -.261f, 0},
                     {-.355f, -.176f, 0}},
                    0, {.91f, .294f, .048f}, true);
            outline({{-.09f, .13f, 0},
                     {.068f, .16f, 0},
                     {.328f, .198f, 0},
                     {.234f, .113f, 0},
                     {.194f, .04f, 0},
                     {.12f, -.12f, 0},
                     {.209f, -.212f, 0},
                     {.026f, -.158f, 0},
                     {-.104f, -.136f, 0},
                     {-.056f, -.04f, 0}},
                    .009f, bone);
            outline({{nut, .035f, 0},
                     {nut + .10f, .054f, 0},
                     {nut + .29f, .082f, 0},
                     {nut + .355f, .057f, 0},
                     {nut + .344f, .001f, 0},
                     {nut + .27f, -.008f, 0},
                     {nut + .217f, -.061f, 0},
                     {nut + .119f, -.068f, 0},
                     {nut + .064f, -.036f, 0},
                     {nut, -.035f, 0}},
                    -.005f, maple);
            for (float x : {-.172f, .026f})
                plate(x, 0, .022f, .04f, .164f, black);
            plate(-.165f, -.147f, .012f, .26f, .055f, nickel);
            for (int i = 0; i < 3; i++)
                knob(-.084f - i * .073f, -.147f, .033f, .022f, black);
        } else {
            // PRS Custom 24: sculpted double cut, flame top and 3+3 head.
            outline({{-.34f, .012f, 0},
                     {-.285f, .175f, 0},
                     {-.14f, .251f, 0},
                     {.064f, .194f, 0},
                     {.23f, .235f, 0},
                     {.381f, .159f, 0},
                     {.376f, .128f, 0},
                     {.285f, .141f, 0},
                     {.226f, .086f, 0},
                     {.216f, -.05f, 0},
                     {.162f, -.106f, 0},
                     {.211f, -.151f, 0},
                     {.29f, -.142f, 0},
                     {.238f, -.211f, 0},
                     {.166f, -.22f, 0},
                     {.049f, -.18f, 0},
                     {-.145f, -.253f, 0},
                     {-.29f, -.181f, 0}},
                    0, {.049f, .47f, .55f}, true);
            outline({{nut, .032f, 0},
                     {nut + .057f, .064f, 0},
                     {nut + .225f, .048f, 0},
                     {nut + .25f, .052f, 0},
                     {nut + .218f, 0, 0},
                     {nut + .25f, -.052f, 0},
                     {nut + .057f, -.064f, 0},
                     {nut, -.032f, 0}},
                    -.005f, black);
            for (float x : {-.144f, .104f}) {
                plate(x, 0, .013f, .097f, .158f, bone);
                for (float dx : {-.022f, .022f})
                    plate(x + dx, 0, .018f, .041f, .134f, black);
            }
            for (float x : {-.185f, -.07f})
                knob(x, -.148f, .031f, .025f, maple);
            m.rod(pt(bridge, 0, .044f), pt(-.035f, -.114f, .065f), .005f, nickel, Musician);
        }
        float start = bass ? .21f : .157f;
        m.rod(pt(start, 0, -.021f), pt(nut, 0, -.021f), .043f, maple, Musician, {}, 10);
        m.face(pt(start, -.054f, .026f), pt(nut, -.034f, .026f), pt(nut, .034f, .026f),
               pt(start, .054f, .026f), black, Musician);
        float prior = nut;
        for (int i = 1; i <= (bass ? 20 : 24); i++) {
            float x = bridge + (nut - bridge) * exp2f(-i / 12.f);
            plate(x, 0, .028f, .003f, .067f + .036f * (nut - x) / (nut - start), nickel);
            if (i % 12 == 3 || i % 12 == 5 || i % 12 == 7 || i % 12 == 9 || i % 12 == 0) {
                float c = (prior + x) * .5f;
                if (bass)
                    knob(c, 0, .029f, .008f, bone);
                else
                    m.face(pt(c - .012f, -.024f, .03f), pt(c + .004f, 0, .03f),
                           pt(c - .009f, .021f, .03f), pt(c + .017f, .006f, .03f), bone, Musician);
            }
            prior = x;
        }
        plate(nut, 0, .031f, .013f, .074f, bone);
        plate(bridge, 0, .03f, .071f, .151f, nickel);
        int count = bass ? 4 : 6;
        for (int i = 0; i < count; i++) {
            float side = bass || i >= 3 ? 1.f : -1.f;
            float x = nut + (bass ? .06f + .070f * i : .062f + .063f * (i < 3 ? i : 5 - i));
            float y = side * (bass ? .071f + i * .006f : .056f);
            m.rod(pt(x, 0, -.023f), pt(x, y * 1.43f, -.023f), .009f, nickel, Musician);
            plate(x, y * 1.42f, -.021f, bass ? .043f : .03f, bass ? .029f : .019f, nickel);
            knob(x, y * .51f, .008f, .013f, nickel);
            float u = float(i) / (count - 1) - .5f;
            V a = pt(bridge, u * .103f, .04f), b = pt(nut, u * .053f, .04f);
            m.rod(a, b, bass ? .0029f : .0019f, nickel, Musician, {}, 4);
            m.rod(b, pt(x, y * .51f, .012f), .0019f, nickel, Musician, {}, 4);
        }
    }
};
} // namespace live
