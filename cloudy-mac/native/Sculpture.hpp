#pragma once
// Included after Mesh. Dimensions are in hundredths of the figure's height.
// The raised foot crosses in front of the load-bearing leg, in positive Z.
namespace live {
struct Figure {
    Mesh &mesh;
    static constexpr float unit = .132f, base = 3.56f;
    enum Finish { Silver = 1, Onyx = 2, Seam = 4 };
    struct Profile {
        float y, x, z, w, d;
    };
    // Counter-rotate pelvis and collar around the weight-bearing leg. Apply
    // this before deriving surface normals, including the visor laser anchor.
    static V world(V p) {
        float hips = expf(-sq((p.y - 63) / 10));
        float shoulders = expf(-sq((p.y - 83) / 8));
        float twist = .115f * hips - .088f * shoulders;
        float x = p.x * cosf(twist) - p.z * sinf(twist);
        float z = p.z * cosf(twist) + p.x * sinf(twist);
        return V{x + .64f * hips - .28f * shoulders, p.y + .071f * hips * x - .055f * shoulders * x,
                 z + .28f * hips} *
                   unit +
               V{0, base, 0};
    }

    // Use one shared vertex per grid sample. Central differences include the
    // bend of the section axis as well as changes in width and surface relief.
    template <class Eval>
    void surface(int rows, int sides, Finish finish, Eval eval, bool closed = true) {
        int stride = closed ? sides : sides + 1;
        uint32_t start = mesh.vertices.size();
        auto idx = [&](int y, int x) { return start + uint32_t(y * stride + (x + stride) % stride); };
        for (int y = 0; y <= rows; y++)
            for (int x = 0; x < stride; x++)
                mesh.vertices.push_back(
                    {world(eval(float(y) / rows, float(x) / sides)), {}, F{float(finish), 0, 0, 0}});
        auto at = [&](int y, int x) {
            return mesh.vertices[idx(std::clamp(y, 0, rows), closed ? x : std::clamp(x, 0, sides))]
                .point;
        };
        for (int y = 0; y <= rows; y++)
            for (int x = 0; x < stride; x++) {
                V n = cross(at(y, x + 1) - at(y, x - 1), at(y + 1, x) - at(y - 1, x));
                mesh.vertices[idx(y, x)].color =
                    F{dot(n, n) > 1e-20f ? normalize(n) : V{0, 1, 0}, float(Chrome)};
                if (y == rows || x == sides)
                    continue;
                auto a = idx(y, x), b = idx(y, x + 1), c = idx(y + 1, x + 1), d = idx(y + 1, x);
                mesh.indices.insert(mesh.indices.end(), {a, b, c, a, c, d});
            }
    }
    // Cubic profile interpolation keeps chrome highlights continuous across
    // adjoining sections. Caps and joint rings use linear bevels.
    template <class Shape>
    void loft(std::initializer_list<Profile> profile, int sides, int steps, Finish finish, Shape shape) {
        int count = int(profile.size()) - 1;
        surface(count * steps, sides, finish, [&](float u, float v) {
            float k = u * count;
            int i = std::min(int(k), count - 1);
            auto p = profile.begin();
            float t = k - i;
            auto sample = [&](float Profile::*field) {
                float a = p[std::max(i - 1, 0)].*field, b = p[i].*field, c = p[i + 1].*field,
                      d = p[std::min(i + 2, count)].*field;
                if (steps == 1)
                    return b + (c - b) * t;
                return b +
                       .5f * t * (c - a + t * (2 * a - 5 * b + 4 * c - d + t * (3 * (b - c) + d - a)));
            };
            float angle = v * 2 * pi;
            V pt{sample(&Profile::x) + std::max(.012f, sample(&Profile::w)) * sinf(angle),
                 sample(&Profile::y),
                 sample(&Profile::z) + std::max(.012f, sample(&Profile::d)) * cosf(angle)};
            return shape(pt, angle);
        });
    }
    void part(std::initializer_list<Profile> cuts, Finish finish = Silver, int sides = 24,
              int steps = 3) {
        loft(cuts, sides, steps, finish, [](V p, float) { return p; });
    }
    void tube(V a, V b, float r, float end, Finish finish, int sides = 12) {
        V dir = normalize(b - a), x = normalize(cross(dir, abs(dir.z) < .85f ? V{0, 0, 1} : V{0, 1, 0})),
          z = cross(dir, x);
        surface(4, sides, finish, [&](float u, float v) {
            constexpr float along[] = {0, .055f, .50f, .945f, 1}, scale[] = {.78f, 1, 1, 1, .78f};
            int i = int(u * 4);
            return a + (b - a) * along[i] +
                   (x * cosf(v * 2 * pi) + z * sinf(v * 2 * pi)) * ((1 - u) * r + u * end) * scale[i];
        });
    }
    static float sq(float x) { return x * x; }
    static V head(V v) {
        // Lower the chin, turn slightly left and tilt the ear axis.
        float z = v.z * .9f + v.y * .436f, y = v.y * .9f - v.z * .436f;
        float x = v.x * .972f - z * .235f;
        return {x * .897f - y * .442f - 2.96f, x * .442f + y * .897f + 94.4f,
                z * .972f + v.x * .235f + 1.69f};
    }
    void helmet() {
        for (int i = 0; i < 5; ++i) {
            float y = 86.3f + i * .92f, x = -.83f - i * .19f, z = .17f * i;
            float r = 2.78f - .13f * i;
            part({{y, x, z, r - .25f, r},
                  {y + .24f, x, z, r, r + .24f},
                  {y + .82f, x - .15f, z + .15f, r, r + .24f},
                  {y + 1, x - .15f, z + .15f, r - .22f, r}},
                 Silver, 32, 1);
        }
        loft({{-5.25f, 0, 2.38f, .3f, .38f},
              {-4.94f, 0, 2.3f, 1.56f, 1.23f},
              {-4.1f, 0, 1.29f, 2.6f, 2.61f},
              {-2.3f, 0, .26f, 3.49f, 3.92f},
              {-.35f, 0, 0, 4.19f, 4.5f},
              {1.66f, 0, -.21f, 4.13f, 4.48f},
              {3.61f, 0, -.33f, 3.39f, 3.67f},
              {4.94f, 0, -.44f, 2, 2.16f},
              {5.51f, 0, -.5f, .04f, .04f}},
             48, 5, Silver, [](V p, float a) {
                 float nose = .62f * expf(-sq(p.x / .53f) - sq((p.y + 1.97f) / .84f));
                 float lips = .27f * expf(-sq(p.x / 1.12f) - sq((p.y + 3.19f) / .46f));
                 p.z += std::max(0.f, cosf(a)) * (nose + lips);
                 return head(p);
             });
        surface(
            6, 42, Onyx,
            [](float u, float v) {
                float a = (v - .5f) * 2.54f;
                return head(
                    {4.39f * sinf(a), -.63f + (u - .5f) * 1.05f + .2f * cosf(a), 4.81f * cosf(a)});
            },
            false);
        for (float s : {-1.f, 1.f}) {
            tube(head({s * 3.66f, -.75f, 0}), head({s * 5.64f, -.7f, 0}), 1.51f, .42f, Silver, 24);
            tube(head({s * 5.24f, -.7f, 0}), head({s * 9.9f, -.4f, -.4f}), .43f, .035f, Silver);
            tube(head({0, -3.24f, 4.35f}), head({s * 1.16f, -3.14f, 4.01f}), .052f, .028f, Seam);
        }
    }
    // Separate, rolled stamped shells meet a shallow recess in the trunk.
    void breastplate(float side) {
        auto plate = [](float u, float v, float s) {
            float a = v * 2 * pi;
            float x = 3.77f + 3.36f * u * cosf(a);
            float y = 80.9f + 2.45f * u * sinf(a) - .26f * (x - 3.77f);
            float z = 4.64f + 2.67f * sqrtf(std::max(0.f, 1 - u * u)) - .41f * (x - 3.75f) -
                      .18f * (y - 80.9f);
            return V{s * x - .48f, y - .07f * s * x, z};
        };
        surface(14, 52, Silver,
                [&](float t, float v) { return plate(.003f + .996f * sinf(t * pi * .5f), v, side); });
        surface(5, 52, Silver, [&](float t, float v) {
            V p = plate(.999f, v, side);
            return p + V{-side * .54f * t, -.17f * t, -1.95f * t};
        });
        surface(2, 52, Seam, [&](float t, float v) {
            V p = plate(.999f, v, side);
            return p + V{-side * .06f * t, 0, -.13f * t + .045f};
        });
    }
    void body() {
        breastplate(-1);
        breastplate(1);
        loft({{59, 0, .1f, .8f, 1.5f},
              {60.6f, 0, 0, 4.38f, 3.83f},
              {63.4f, .37f, -.38f, 7.91f, 5.27f},
              {66, .55f, -.34f, 7.96f, 5.11f},
              {69.4f, .55f, 0, 6.27f, 4.31f},
              {72.1f, .47f, -.16f, 5.54f, 3.94f},
              {75.49f, .14f, -.48f, 6.56f, 4.27f},
              {79.7f, -.28f, -.28f, 7.53f, 4.61f},
              {82.3f, -.61f, 0, 7.84f, 4.12f},
              {84.77f, -.78f, 0, 7.94f, 3.41f},
              {85.73f, -.81f, 0, 6.23f, 3.11f},
              {87.34f, -.93f, 0, 2.64f, 2.86f}},
             80, 7, Silver, [](V p, float a) {
                 float x = p.x + .52f, y = p.y + .09f * x;
                 float front = std::max(0.f, cosf(a)), back = std::max(0.f, -cosf(a));
                 float chest = expf(-sq((abs(x) - 3.85f) / 2.96f) - sq((y - 80.46f) / 2.31f));
                 p.z += front * (.64f * chest + .38f * expf(-sq(p.x / 2.95f) - sq((p.y - 68) / 3.32f)));
                 p.z -= front * (.23f * expf(-sq((p.x - .48f) / .39f) - sq((p.y - 68.3f) / .56f)) +
                                 .14f * expf(-sq(p.x / 1.44f) - sq((p.y - 73.f) / 3.7f)));
                 p.z += back * (.6f * expf(-sq(p.x / 1.34f)) -
                                .66f * expf(-sq((abs(x) - 4) / 2.26f) - sq((y - 82) / 3.1f)));
                 p.y -= .026f * x;
                 return p;
             });
    }
    void arm(float s) {
        bool bent = s > 0;
        float x = s * 8.56f - .58f, e = s * 9.04f - .21f, w = bent ? 13.08f : -11.88f;
        float y = bent ? 64.47f : 60.61f, z = bent ? 6.14f : 3.02f;
        part({{71.2f, e, -.66f, 1.65f, 1.71f},
              {73.44f, e, -.39f, 1.76f, 1.91f},
              {79.88f, x + s * .46f, 0, 2.17f, 2.21f},
              {81.86f, x, 0, 1.97f, 2.1f}});
        part({{79.84f, x + s * .48f, 0, 2.19f, 2.26f}, {80.08f, x + s * .48f, 0, 2.19f, 2.26f}}, Seam,
             24, 1);
        part({{80.09f, x + s * .46f, 0, 2.22f, 2.29f},
              {82.67f, x, 0, 2.36f, 2.51f},
              {84.7f, x - s * .21f, 0, 1.86f, 1.98f},
              {85.97f, x - s * .43f, 0, .25f, .44f}});
        part({{70.78f, e, -.7f, 1.56f, 1.76f}, {71.75f, e, -.69f, 1.69f, 1.77f}}, Seam, 20, 1);
        // Tilt the forearm sections perpendicular to the elbow-to-wrist axis.
        V wrist{w, y, z}, elbow{e, 71.42f, -.62f};
        V axis = normalize(elbow - wrist), right = normalize(cross(axis, V{0, 0, 1})),
          out = cross(right, axis);
        surface(24, 32, Silver, [&](float u, float v) {
            float a = 2 * pi * v;
            float r = 1.03f + .82f * u + .62f * expf(-sq((u - .74f) / .24f)) -
                      .46f * expf(-sq((u - 1) / .09f));
            return mix(wrist, elbow, u) + (right * sinf(a) + out * cosf(a) * 1.07f) * r;
        });
        tube(elbow - axis * .56f, elbow + axis * .54f, 1.67f, 1.55f, Silver, 24);
        part({{y - .31f, w, z, 1.11f, 1.3f}, {y + .04f, w, z, 1.16f, 1.32f}}, Silver, 20, 1);
        float palm = w + s * (bent ? 1.14f : .09f);
        part({{y - 3.74f, palm, z + .86f, 1.2f, 1.06f},
              {y - 2.98f, palm, z + .75f, 1.39f, 1.26f},
              {y - 1.28f, w + s * .09f, z + .29f, 1.13f, 1.09f},
              {y - .22f, w, z, .89f, 1}});
        for (int j = 0; j < 4; j++) {
            float u = j - 1.5f, h = 1 - .084f * abs(u);
            V a{palm + .48f * u, y - 3.44f, z + .94f + s * u * .53f};
            V b = a + V{-.28f * s, -h * 1.85f, .33f},
              c = b + V{-s * (bent ? 1.63f : .73f), -h * 1.24f, .22f};
            V d = c + V{-s * .88f, bent ? .79f : -.62f, -.29f};
            tube(a, b, .37f, .31f, Silver, 8);
            tube(b, c, .315f, .276f, Silver, 8);
            tube(c, d, .28f, .19f, Silver, 8);
        }
        V a{palm - s * .93f, y - 1.56f, z + 1.1f}, b = a + V{-s * .94f, -1.29f, .93f};
        tube(a, b, .55f, .44f, Silver);
        tube(b, b + V{-.68f * s, -1.31f, .18f}, .43f, .26f, Silver);
    }
    void leg(bool raised) {
        float x = raised ? .95f : 1.43f, y = raised ? 47.76f : 40.85f, z = raised ? 7.45f : -3.16f;
        float s = raised ? -1 : 1;
        part({{y, x, z, 2.56f, 2.67f},
              {y + 3.3f, x + s * 1.22f, z - .84f, 3.57f, 3.52f},
              {55, s * 3.22f, raised ? 5.08f : -2.11f, 4.13f, 4.56f},
              {59, s * 4.33f, raised ? 3.24f : -1.43f, 4.72f, 5.04f},
              {63.1f, s * 4.29f, raised ? 1.24f : -.62f, 4.59f, 4.91f},
              {66.4f, s * 4.26f, -.16f, 3.13f, 3.65f},
              {68, s * 3.99f, 0, 1.2f, 1.22f}},
             Silver, 32, 4);
        part({{y - 1.5f, x, z - .24f, 2.35f, 2.45f},
              {y, x, z, 2.54f, 2.62f},
              {y + .34f, x, z, 2.49f, 2.6f}},
             Seam);
        part({{y - 1.7f, x, z + 1.13f, 1.51f, 1.11f},
              {y, x, z + 1.7f, 2.15f, 1.43f},
              {y + 1.64f, x, z + 1.17f, 1.59f, 1.26f}});
        // Separate slats follow the kneecap across the flexion joint.
        for (int j = -2; j <= 2; j++) {
            float dx = j * .68f;
            tube({x + dx, y - .82f, z + 2.98f - .16f * j * j},
                 {x + dx, y + .92f, z + 2.95f - .16f * j * j}, .33f, .34f, Silver, 10);
        }
        float a = raised ? -1.55f : -.52f, b = raised ? 14.51f : 8.14f, c = raised ? .03f : -5.43f;
        part({{b, a, c, 1.77f, 1.93f},
              {b + 2.1f, a, c - .15f, 1.68f, 1.94f},
              {y - 11.5f, x - .49f, z - 3.64f, 2.86f, 3.18f},
              {y - 7.07f, x - .07f, z - 2.04f, 3.05f, 3.51f},
              {y - 2.14f, x, z - .35f, 2.54f, 2.53f},
              {y - .38f, x, z, 2.38f, 2.46f}},
             Silver, 32, 4);
        part(
            {{b - .96f, a, c, 1.87f, 2.02f}, {b - .35f, a, c, 2, 2.22f}, {b + .57f, a, c, 1.91f, 2.11f}},
            Silver, 24, 1);
        part({{b - 7.25f, a, c + 3.24f, 2.08f, 1.38f},
              {b - 6.1f, a, c + 2.89f, 2.41f, 1.69f},
              {b - 3.38f, a, c + 1.29f, 1.94f, 2.12f},
              {b - 1.8f, a, c, 1.88f, 2.39f},
              {b - .61f, a, c, 1.68f, 1.82f}});
        for (int i = 0; i < 5; ++i) {
            float u = i - 2.f;
            V tip{a + u * .87f, b - 8.14f + .09f * abs(u), c + 4.07f - .12f * u * u};
            tube(tip + V{0, 1.49f, -.58f}, tip, .48f, .4f, Silver, 10);
        }
    }
    void build() {
        part({{-9.47f, 0, 0, 12.93f, 12.93f},
              {-9.07f, 0, 0, 12.93f, 12.93f},
              {-.22f, 0, 0, 8.44f, 8.44f},
              {0, 0, 0, 8.21f, 8.21f},
              {0, 0, 0, .02f, .02f}},
             Silver, 64, 1);
        body();
        helmet();
        arm(-1);
        arm(1);
        leg(true);
        leg(false);
    }
};
inline void Mesh::statue() { Figure{*this}.build(); }
} // namespace live
