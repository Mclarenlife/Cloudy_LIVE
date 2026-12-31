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
    // Extruded hardware in the instrument plane. Material 7 is polished
    // metal with narrow reflections from the overhead light bars.
    void block(float x, float y, float z, float w, float h, float depth, V color, bool chrome = false) {
        V c = pt(x, y, z), u = along * (.5f * w), v = up * (.5f * h), d = Z * depth;
        F finish{chrome ? 7.f : 0.f, x, y, 0};
        m.face(c - u - v, c + u - v, c + u + v, c - u + v, color, Musician, finish);
        for (float side : {-1.f, 1.f}) {
            V a = c + side * u, b = c + side * v;
            m.face(a - v, a + v, a + v - d, a - v - d, color * .54f, Musician, finish);
            m.face(b - u, b + u, b + u - d, b - u - d, color * .72f, Musician, finish);
        }
    }
    void control(float x, float y, float r) {
        knob(x, y, .022f, r * 1.19f, bass ? nickel : bone);
        knob(x, y, .033f, r, bass ? black : V{.32f, .105f, .012f});
        knob(x, y, .044f, r * .81f, bass ? black : maple);
        plate(x + .003f, y + r * .55f, .045f, .004f, r * .76f, bone);
    }
    void pickup(float x) {
        int count = bass ? 4 : 6;
        if (!bass) {
            block(x, 0, .016f, .091f, .159f, .017f, bone);
            for (float d : {-1.f, 1.f})
                knob(x, d * .074f, .019f, .004f, black);
        }
        for (int row = 0; row < (bass ? 1 : 2); row++) {
            float sx = x + (bass ? 0.f : (row - .5f) * .039f);
            block(sx, 0, .026f, bass ? .042f : .037f, bass ? .156f : .131f, .019f, black);
            for (int i = 0; i < count; i++) {
                float y = (i / float(count - 1) - .5f) * (.103f - .05f * (x - bridge) / (nut - bridge));
                for (int j = 0; j < (bass ? 2 : 1); j++)
                    plate(sx, y + (bass ? (j - .5f) * .014f : 0.f), .027f, .009f, .009f, nickel);
            }
        }
    }
    // Closed cubic contours. Ear clipping keeps the concave horns and
    // offset waists open, unlike triangles fanned from a single center.
    void outline(std::initializer_list<V> knots, float z, V color, bool body = false) {
        std::vector<V> k(knots), v;
        int n = k.size();
        for (int i = 0; i < n; i++) {
            V a = k[(i + n - 1) % n], b = k[i], c = k[(i + 1) % n], d = k[(i + 2) % n];
            int steps = body ? 7 : 4;
            for (int j = 0; j < steps; j++) {
                float u = j / float(steps);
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
        }
        if (sign < 0)
            std::reverse(v.begin(), v.end());
        // Roll the edge into a carved shoulder, thin binding and dark back.
        // Offset along the contour normal so the cutaways retain their shape.
        auto inset = [&](int i) {
            size_t n = v.size();
            V tangent = v[(i + 1) % n] - v[(i + n - 1) % n];
            V normal = normalize(V{-tangent.y, tangent.x, 0});
            float width = bass ? .012f : .022f;
            return normal * std::min(width, .46f * length(tangent) + .003f);
        };
        auto inner = v;
        for (size_t i = 0; i < v.size(); i++) {
            size_t j = (i + 1) % v.size();
            V p = world(v[i]), q = world(v[j]);
            if (body) {
                V a = inset(i), b = inset(j);
                inner[i] += a;
                V u = world(v[i] + a), w = world(v[j] + b);
                V ledge = Z * (bass ? .011f : .019f), binding = ledge + Z * .007f,
                  depth = Z * (bass ? .074f : .081f);
                V mid = mix(u, p, .64f) - ledge * .26f, next = mix(w, q, .64f) - ledge * .26f;
                V rim = bass ? V{.095f, .013f, .003f} : V{.007f, .093f, .11f};
                m.face(u, w, next, mid, rim, Musician);
                m.face(mid, next, q - ledge, p - ledge, rim * .51f, Musician);
                m.face(p - ledge, q - ledge, q - binding, p - binding, bass ? black : bone, Musician);
                m.face(p - binding, q - binding, q - depth, p - depth,
                       bass ? V{.055f, .008f, .004f} : V{.058f, .018f, .009f}, Musician);
                m.face(p - depth, q - depth, w - depth, u - depth, black, Musician);
            } else if (z < 0) {
                m.face(p, q, q - Z * .032f, p - Z * .032f, color * .44f, Musician);
                m.rod(p, q, .0025f, bone, Musician, {}, 4);
            } else {
                m.face(p, q, q - Z * .008f, p - Z * .008f, black, Musician);
                m.rod(p, q, .0022f, color * .48f, Musician, {}, 4);
            }
        }
        v = std::move(inner);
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
                    V depth = Z * (body ? (bass ? .074f : .081f) : .032f);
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
                     {-.347f, .158f, 0},
                     {-.228f, .26f, 0},
                     {-.095f, .262f, 0},
                     {.102f, .172f, 0},
                     {.363f, .23f, 0},
                     {.449f, .207f, 0},
                     {.409f, .166f, 0},
                     {.30f, .129f, 0},
                     {.246f, .068f, 0},
                     {.247f, -.052f, 0},
                     {.15f, -.106f, 0},
                     {.157f, -.156f, 0},
                     {.266f, -.209f, 0},
                     {.215f, -.237f, 0},
                     {.051f, -.216f, 0},
                     {-.081f, -.20f, 0},
                     {-.205f, -.253f, 0},
                     {-.331f, -.185f, 0}},
                    0, {.91f, .294f, .048f}, true);
            outline({{-.114f, .087f, 0},
                     {.068f, .16f, 0},
                     {.366f, .201f, 0},
                     {.234f, .113f, 0},
                     {.194f, .04f, 0},
                     {.112f, -.123f, 0},
                     {.209f, -.212f, 0},
                     {.026f, -.158f, 0},
                     {-.099f, -.119f, 0},
                     {-.093f, -.019f, 0}},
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
            pickup(-.172f);
            pickup(.026f);
            outline({{-.072f, -.109f, 0},
                     {-.159f, -.117f, 0},
                     {-.294f, -.138f, 0},
                     {-.283f, -.176f, 0},
                     {-.177f, -.18f, 0},
                     {-.066f, -.162f, 0}},
                    .012f, nickel);
            for (int i = 0; i < 3; i++)
                control(-.087f - i * .064f, -.133f - i * .008f, i == 2 ? .016f : .021f);
            knob(-.268f, -.158f, .022f, .015f, black);
            for (V p : {V{-.094f, .079f, 0}, V{.064f, .141f, 0}, V{.32f, .193f, 0}, V{.15f, -.181f, 0},
                        V{-.059f, -.076f, 0}})
                knob(p.x, p.y, .012f, .004f, steel);
        } else {
            // PRS Custom 24: sculpted double cut, flame top and 3+3 head.
            outline({{-.34f, .012f, 0},
                     {-.285f, .175f, 0},
                     {-.14f, .251f, 0},
                     {.064f, .194f, 0},
                     {.223f, .248f, 0},
                     {.364f, .184f, 0},
                     {.365f, .143f, 0},
                     {.267f, .15f, 0},
                     {.176f, .094f, 0},
                     {.169f, -.04f, 0},
                     {.135f, -.096f, 0},
                     {.211f, -.151f, 0},
                     {.275f, -.132f, 0},
                     {.231f, -.211f, 0},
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
            pickup(-.144f);
            pickup(-.025f);
            control(-.188f, -.154f, .025f);
            control(-.064f, -.126f, .024f);
            plate(-.121f, -.193f, .008f, .071f, .007f, black);
            block(-.104f, -.193f, .033f, .014f, .012f, .029f, nickel, true);
            m.rod(pt(bridge, -.059f, .044f), pt(-.038f, -.102f, .079f), .005f, nickel, Musician);
            m.rod(pt(-.038f, -.102f, .079f), pt(.031f, -.104f, .078f), .008f, bone, Musician);
        }
        // All frets must lie on the tapered board, including fret 24.
        float start = bridge + (nut - bridge) * exp2f(-(bass ? 20.f : 24.f) / 12.f) - .012f;
        m.rod(pt(start, 0, -.021f), pt(nut, 0, -.021f), .042f, maple, Musician, {}, 12);
        for (float d : {-1.f, 1.f}) {
            m.face(pt(start, d * .055f, .026f), pt(nut, d * .034f, .026f), pt(nut, d * .034f, -.018f),
                   pt(start, d * .055f, -.018f), maple, Musician);
            m.rod(pt(start, d * .055f, .026f), pt(nut, d * .034f, .026f), .0027f, bone, Musician, {}, 4);
        }
        m.face(pt(start, -.055f, .026f), pt(nut, -.034f, .026f), pt(nut, .034f, .026f),
               pt(start, .055f, .026f), {.035f, .012f, .008f}, Musician);
        float prior = nut;
        for (int i = 1; i <= (bass ? 20 : 24); i++) {
            float x = bridge + (nut - bridge) * exp2f(-i / 12.f);
            plate(x, 0, .028f, .003f, .067f + .036f * (nut - x) / (nut - start), nickel);
            if (i % 12 == 3 || i % 12 == 5 || i % 12 == 7 || i % 12 == 9 || i % 12 == 0) {
                float c = (prior + x) * .5f;
                if (bass && i == 12) {
                    for (float y : {-.023f, .023f})
                        knob(c, y, .029f, .008f, bone);
                } else if (bass)
                    knob(c, 0, .029f, .008f, bone);
                else
                    m.face(pt(c - .012f, -.024f, .03f), pt(c + .004f, 0, .03f),
                           pt(c - .009f, .021f, .03f), pt(c + .017f, .006f, .03f), bone, Musician);
            }
            prior = x;
        }
        plate(nut, 0, .031f, .013f, .074f, bone);
        block(bridge - .012f, 0, .024f, .076f, .149f, .025f, nickel * .62f, true);
        int count = bass ? 4 : 6;
        for (int i = 0; i < count; i++) {
            float side = bass || i >= 3 ? 1.f : -1.f;
            float x = nut + (bass ? .06f + .070f * (3 - i) : .062f + .063f * (i < 3 ? i : 5 - i));
            float y = side * (bass ? .071f + (3 - i) * .006f : .056f);
            m.rod(pt(x, 0, -.023f), pt(x, y * 1.43f, -.023f), .009f, nickel, Musician);
            block(x, y * 1.42f, -.015f, bass ? .031f : .032f, bass ? .025f : .023f, .016f, nickel, true);
            if (bass)
                for (float dx : {-.015f, .015f})
                    knob(x + dx, y * 1.42f, -.014f, .014f, nickel);
            knob(x, y * .51f, .001f, .018f, steel);
            knob(x, y * .51f, .008f, .013f, nickel);
            float u = float(i) / (count - 1) - .5f;
            block(bridge - .006f, u * .103f, .039f, .035f, bass ? .026f : .016f, .016f, nickel, true);
            m.rod(pt(bridge - .048f, u * .103f, .029f), pt(bridge - .009f, u * .103f, .029f), .004f,
                  black, Musician);
            V a = pt(bridge, u * .103f, .04f), b = pt(nut, u * .053f, .04f);
            m.rod(a, b, bass ? .0027f : .0018f, nickel, Musician, {7, 0, 0, 0}, 4);
            m.rod(b, pt(x, y * .51f, .012f), .0019f, nickel, Musician, {}, 4);
        }
    }
};
} // namespace live
