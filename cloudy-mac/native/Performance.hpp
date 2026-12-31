#pragma once
#include <array>
namespace live {
// A closed, arc-length parameterized loop crosses the apron, travels out
// along one side of the runway, and returns on the other. Units are metres.
struct Runway {
    static constexpr V knots[] = {{0, 0, -30},         {2.95f, 0, -30.75f},  {3.84f, 0, -29.88f},
                                  {2.67f, 0, -29.05f}, {1.1f, 0, -28.45f},   {.94f, 0, -25},
                                  {.91f, 0, -16},      {.91f, 0, -11.66f},   {.67f, 0, -10.35f},
                                  {0, 0, -10.03f},     {-.7f, 0, -10.4f},    {-.94f, 0, -11.66f},
                                  {-.9f, 0, -17},      {-.95f, 0, -25},      {-1.15f, 0, -28.4f},
                                  {-2.9f, 0, -29.08f}, {-3.82f, 0, -30.15f}, {-3.16f, 0, -30.74f}};
    static constexpr int count = sizeof(knots) / sizeof(V), samples = count * 24;
    std::array<float, samples + 1> distance{};
    std::array<V, samples + 1> points;
    Runway() {
        for (int j = 0; j <= samples; j++) {
            int i = j / 24;
            V a = knots[(i + count - 1) % count], b = knots[i % count], c = knots[(i + 1) % count],
              d = knots[(i + 2) % count];
            float t = (j % 24) / 24.f;
            V p = b +
                  .5f * t *
                      ((c - a) + t * ((2.f * a - 5.f * b + 4.f * c - d) + t * (3.f * (b - c) + d - a)));
            p.y = 1.8f - .16f * std::clamp((p.z + 28.6f) / 2.3f, 0.f, 1.f);
            points[j] = p;
            if (j)
                distance[j] = distance[j - 1] + length(points[j] - points[j - 1]);
        }
    }
    V at(float s) const {
        s = fmodf(s, distance.back());
        if (s < 0)
            s += distance.back();
        int i = std::clamp(int(std::lower_bound(distance.begin(), distance.end(), s) - distance.begin()),
                           1, samples);
        return mix(points[i - 1], points[i], (s - distance[i - 1]) / (distance[i] - distance[i - 1]));
    }
};
inline const Runway &runway() {
    static const Runway path;
    return path;
}
inline V leadPosition(const Frame &f) {
    return f.distance > 0 ? runway().at(f.distance) : V{0, 1.749f, -27.7f};
}

// Only this small, fixed-topology mesh streams each frame. Every joint
// uses the same endpoints as its adjoining bones and instrument grips.
struct Performance : Mesh {
    static constexpr V ink{.013f, .012f, .022f}, skin{.49f, .243f, .139f}, white{.88f, .82f, .72f},
        X{1, 0, 0}, Y{0, 1, 0}, Z{0, 0, 1};
    void capsule(V center, V size, V color, V side = X, V front = Z) {
        auto v = [&](int j, int k) {
            float angle = k * pi / 4, t = j * pi / 5 - pi * .5f;
            return center + Y * (sinf(t) * size.y) +
                   (side * (cosf(angle) * size.x) + front * (sinf(angle) * size.z)) * cosf(t);
        };
        for (int j = 0; j < 5; j++)
            for (int k = 0; k < 8; k++)
                face(v(j, k), v(j, k + 1), v(j + 1, k + 1), v(j + 1, k), color, Musician);
    }
    void limb(V a, V b, float r, float end, V color) {
        V axis = normalize(b - a);
        V u = normalize(cross(axis, fabsf(axis.z) > .9f ? X : Z)), v = cross(axis, u);
        V prev = u;
        for (int j = 1; j <= 9; j++) {
            V next = u * cosf(j * 2 * pi / 9) + v * sinf(j * 2 * pi / 9);
            face(a + r * prev, a + r * next, b + end * next, b + end * prev, color, Musician);
            prev = next;
        }
    }
    static V bend(V a, V b, V pole, float upper, float lower) {
        V line = b - a;
        float dist = std::max(length(line), .001f);
        V axis = line / dist;
        float u = (upper * upper - lower * lower + dist * dist) / (2 * dist);
        return a + axis * u +
               normalize(pole - axis * dot(pole, axis)) * sqrtf(std::max(.001f, upper * upper - u * u));
    }
    void hand(V joint, V elbow, V wrist, V grip, V shirt, float scale = 1) {
        capsule(joint, V{.116f, .12f, .124f} * scale, shirt);
        limb(joint, elbow, .111f * scale, .079f * scale, shirt);
        limb(mix(joint, elbow, .51f), mix(joint, elbow, .578f), .102f * scale, .099f * scale, ink);
        limb(mix(joint, elbow, .608f), mix(joint, elbow, .636f), .098f * scale, .098f * scale, ink);
        capsule(elbow, V{.086f, .09f, .087f} * scale, skin);
        limb(elbow, wrist, .088f * scale, .052f * scale, skin);
        limb(mix(elbow, wrist, .82f), wrist, .066f * scale, .06f * scale, ink);
        limb(wrist, grip, .055f * scale, .064f * scale, skin);
        capsule(grip, V{.069f, .083f, .063f} * scale, skin);
    }
    void strings(const Frame &f, bool bass) {
        Strings g(*this, bass);
        V shoulder{bass ? -6.45f : 6.45f, bass ? 4.007f : 3.965f, -30.21f};
        V shirt = bass ? skin : Artist::rust;
        // Bass uses a short fingerstroke. Guitar sweeps across the strings
        // in the plane of the top, flexing the wrist on the return stroke.
        float phase = f.beat * 2 * pi;
        float amplitude = bass ? .024f : .068f + .055f * f.drive;
        float y = amplitude * sinf(phase + (bass ? .78f : 0.f));
        V pick = g.pt(bass ? -.064f : -.092f, y, .094f + .008f * cosf(phase));
        V wrist = pick - g.along * .103f + g.up * (.086f - y * .53f) + Z * .027f;
        V root = shoulder - X * .307f;
        V elbow = bend(root, wrist, {-.88f, -.83f, .20f}, .425f, .383f);
        hand(root, elbow, wrist, pick, shirt);
        for (float finger : {-1.f, 1.f}) {
            V tip = pick + g.along * (.023f * finger) - g.up * (.054f + .014f * finger * cosf(phase)) -
                    Z * .046f;
            limb(pick + g.along * (.023f * finger), tip, .021f, .014f, skin);
        }
        float pos = (bass ? .609f : .516f) + .079f * sinf(.79f * f.beat) + .038f * sinf(.35f * f.beat);
        V fret = g.pt(pos, -.012f, .05f);
        V left = g.pt(pos - .037f, -.135f, -.008f);
        V other = shoulder + X * .307f;
        hand(other, bend(other, left, {.29f, -1, -.13f}, .408f, .391f), left, fret, shirt);
        for (int i = 0; i < 3; i++) {
            V p = fret + g.along * ((i - 1) * .033f);
            limb(p - g.up * .041f + Z * .032f, p + g.up * .062f, .018f, .012f, skin);
        }
    }
    void singer(const Frame &f) {
        bool moving = f.distance > 0;
        float run = moving ? f.run : 0;
        V base = leadPosition(f);
        V front =
            moving ? normalize(runway().at(f.distance + .42f) - runway().at(f.distance - .42f)) : Z;
        front = normalize(V{front.x, 0, front.z});
        V side = cross(Y, front);
        float phase = f.cycles * 2 * pi, sway = moving ? sinf(phase) : 0;
        float bounce = moving ? (.034f + .045f * run) * cosf(phase * 2) : 0;
        V hips = base + Y * ((moving ? 1.168f : 1.231f) + bounce - .046f * run) + side * (.051f * sway);
        for (float d : {-1.f, 1.f}) {
            float t = f.cycles + (d > 0 ? .5f : 0);
            t -= floorf(t);
            float stance = .595f - .23f * run;
            float swing = std::clamp((t - stance) / (1 - stance), 0.f, 1.f);
            float lift = sinf(pi * swing);
            float step = (stance * .5f - t + swing * swing * (3 - 2 * swing)) * (1.82f + .96f * run);
            V foot =
                moving ? runway().at(f.distance + step) : base + side * d * .127f + front * (d * .13f);
            foot += side * (.122f * d) + Y * (.087f + (moving ? (.165f + .245f * run) * lift : 0));
            if (!moving)
                foot.y -= d * .009f;
            V hip = hips + side * (.123f * d);
            V knee = bend(hip, foot, front + side * (d * .052f), .59f, .588f);
            limb(hip, knee, .122f, .083f, ink);
            capsule(knee, {.09f, .097f, .092f}, ink);
            limb(knee, foot, .092f, .069f, ink);
            capsule(foot + front * .069f, {.093f, .093f, .193f}, ink, side, front);
            capsule(foot + front * .075f - Y * .047f, {.095f, .037f, .192f}, white, side, front);
        }
        V upper = hips + Y * .758f + front * (.06f + .12f * run);
        V head = upper + Y * .304f + front * .069f;
        capsule(hips, {.226f, .158f, .164f}, ink, side, front);
        Artist artist{*this, Role::Singer, side, front};
        artist.outfit(hips, upper);
        limb(upper, head, .086f, .085f, skin);
        artist.head(head);
        V mic =
            moving ? head + front * .217f - Y * .101f : hips + front * .25f + Y * .253f - side * .354f;
        V end = moving ? mic + front * .254f - Y * .167f - side * .094f : mic + front * .05f - Y * .273f;
        limb(mic, end, .031f, .027f, ink);
        capsule(mic, {.057f, .058f, .059f}, white);
        V grip = mix(mic, end, .65f), root = upper - side * .293f;
        V wrist = grip - side * .084f - Y * .063f;
        hand(root, bend(root, wrist, -side - Y, .387f, .356f), wrist, grip, skin, .88f);
        V other = upper + side * .293f;
        V elbow = other + side * .104f - Y * .353f + front * (.19f * sway);
        V swing = elbow + front * (.17f + run * .175f + .14f * sway) - Y * (.278f - .239f * run);
        hand(other, elbow, swing, swing + front * .069f - Y * .064f, skin, .88f);
    }
    explicit Performance(const Frame &f) {
        vertices.reserve(10300);
        indices.reserve(15450);
        strings(f, true);
        strings(f, false);
        singer(f);
    }
};
} // namespace live
