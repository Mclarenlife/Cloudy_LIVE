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
    void playHands(const Frame &f, bool bass) {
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
    // Instruments and hands share one moving reference frame. Reuse the
    // carved bodies and fretwork rather than triangulating them every tick.
    static Mesh instrument(bool bass) {
        Mesh m;
        Strings(m, bass).build();
        return m;
    }
    static float ease(float u) {
        u = std::clamp(u, 0.f, 1.f);
        return u * u * (3 - 2 * u);
    }
    static V pitch(V v, float a) {
        return {v.x, v.y * cosf(a) - v.z * sinf(a), v.y * sinf(a) + v.z * cosf(a)};
    }
    static V roll(V v, float a) {
        return {v.x * cosf(a) - v.y * sinf(a), v.x * sinf(a) + v.y * cosf(a), v.z};
    }
    static V turn(V v, float a) {
        return {v.x * cosf(a) + v.z * sinf(a), v.y, v.z * cosf(a) - v.x * sinf(a)};
    }
    void strings(const Frame &f, bool bass) {
        static const Mesh four = instrument(true), six = instrument(false);
        const auto &model = bass ? four : six;
        float side = bass ? -1.f : 1.f, beat = f.beat, active = f.motion == 2 ? 1.f : 0.f;
        float heat = f.intensity * active, age = bass ? f.bassJump : f.guitarJump;
        float groove = (.29f + .38f * f.power + .33f * f.drive) * active;
        float pulse = cosf(beat * pi * 2 + (bass ? .09f : .42f));
        float sway = sinf(beat * pi * (bass ? .25f : .5f) + side * .56f);
        float toss = cosf(beat * pi + (bass ? 0.f : .58f));
        // Compress for 200 ms, travel along a ballistic arc, then absorb the landing.
        float flight = std::clamp((age - .2f) / .55f, 0.f, 1.f);
        float air = 4 * flight * (1 - flight) * active;
        float squat = (sinf(pi * std::clamp(age / .2f, 0.f, 1.f)) +
                       .87f * sinf(pi * std::clamp((age - .75f) / .25f, 0.f, 1.f))) *
                      active;
        float settle = ease(age / .15f) * (1 - ease((age - .76f) / .24f)) * active;
        V base{6.45f * side, 2.12f, -30.3f};
        // Stagger the feet by one beat and plant each foot between steps.
        // Both paths fit inside the riser, with the guitar crossing later.
        float bar = beat + (bass ? 0 : 5.73f);
        auto mark = [&](int i) {
            static constexpr float route[] = {0, -.54f, -.73f, .09f, .66f, .32f};
            float x = route[(i % 6 + 6) % 6];
            return V{x * side, 0, .31f * sinf(i * pi / 3)};
        };
        V feet[2];
        for (int k = 0; k < 2; k++) {
            float d = k ? 1.f : -1.f;
            int n = int(floorf(bar / 5));
            // Always step out with the foot on the travel side. The
            // trailing foot follows without crossing through the ankle.
            float delay = (mark(n + 1).x - mark(n).x) * d > 0 ? 0.f : .69f;
            float u = std::clamp((bar - n * 5 - delay) / 1.44f, 0.f, 1.f);
            V step = mix(mark(n), mark(n + 1), ease(u)) * active;
            float lift = .166f * sinf(u * pi) * (1 - settle) * active;
            feet[k] = base + step +
                      V{d * (.32f + .10f * air), .096f + lift + (.52f + .12f * d * side) * air,
                        d * .14f + air * (d * side * .19f - .106f)};
        }
        V planted = (feet[0] + feet[1]) * .5f;
        V hip{planted.x + .136f * sway * groove,
              base.y + 1.151f + .38f * air - .17f * squat - groove * (.04f + .044f * pulse) -
                  heat * (.045f + .045f * toss),
              planted.z + .065f * air};
        for (int k = 0; k < 2; k++) {
            float d = k ? 1.f : -1.f;
            V root = hip + X * (.12f * d), ankle = feet[k];
            V knee = bend(root, ankle, Z + X * d * (.36f + .49f * air), .594f, .564f);
            limb(root, knee, .122f, .088f, ink);
            limb(knee, ankle, .09f, .064f, ink);
            capsule(knee, {.094f, .102f, .093f}, ink);
            limb(mix(knee, ankle, .06f), mix(knee, ankle, .119f), .093f, .091f,
                 bass ? skin * .42f : ink * 2);
            capsule(ankle + Z * .06f, {.11f, .102f, .204f}, ink);
            capsule(ankle + Z * .067f - Y * .056f, {.112f, .04f, .21f}, white);
        }
        V pivot = base + Y * (bass ? 1.18f : 1.138f);
        V shoulder = pivot + Y * .77f + Z * .09f, head = shoulder + Y * .327f + Z * .063f;
        float lean = .062f * groove + .119f * heat * (1 + toss) + .13f * squat - .104f * air;
        float yaw = -side * .093f + groove * .19f * sinf(.39f * beat + side);
        float tilt = sway * (.121f * groove + .038f * heat) + side * .132f * air;
        size_t torso = vertices.size();
        Artist player{*this, bass ? Role::Bass : Role::Guitar, X, Z};
        player.outfit(pivot, shoulder);
        capsule(pivot, {.247f, .157f, .156f}, ink);
        V button = Strings(*this, bass).pt(.24f, .176f, .008f);
        V anchor = shoulder + V{.207f, .007f, .113f};
        face(anchor, anchor + X * .09f, button + X * .08f, button, ink, Musician);
        limb(shoulder + V{-.253f, -.056f, .10f}, Strings(*this, bass).pt(-.33f, .01f, 0), .034f, .034f,
             ink);
        size_t start = vertices.size();
        vertices.insert(vertices.end(), model.vertices.begin(), model.vertices.end());
        for (auto index : model.indices)
            indices.push_back(uint32_t(start) + index);
        playHands(f, bass);
        limb(shoulder, head, .087f, .081f, skin);
        size_t neck = vertices.size();
        player.head(head);
        float nod = groove * (.073f + .138f * pulse) +
                    heat * (.14f + .43f * cosf(pi * beat + side * .41f)) - .16f * air;
        float look = .139f * sinf(beat * .42f + side) * groove;
        for (size_t j = torso; j < vertices.size(); j++) {
            V &p = vertices[j].point;
            if (j >= neck) {
                V throat = head - Y * .13f;
                p = throat + turn(roll(pitch(p - throat, nod), -tilt * .55f), look);
            }
            p = hip + turn(roll(pitch(p - pivot, lean), tilt), yaw);
        }
    }
    void singer(const Frame &f) {
        const bool vocal = f.distance > 0;
        float stride = vocal ? f.stride : 0, run = f.run * stride, offer = vocal ? f.invite : 0;
        V base = leadPosition(f);
        V path = runway().at(f.distance + .42f) - runway().at(f.distance - .42f);
        // Turn towards the audience while planting both feet. Keep the
        // return-leg yaw on one side of pi through a stop.
        float angle = atan2f(path.x, path.z);
        if (path.z < 0 && base.x < 0 && angle > 0)
            angle -= 2 * pi;
        float groove = vocal ? (1 - stride) * (.54f + .46f * f.drive) : 0;
        float facing = angle * stride + .33f * groove * sinf(f.beat * .49f);
        V front{sinf(facing), 0, cosf(facing)}, side = cross(Y, front);
        float phase = f.cycles * 2 * pi, sway = stride * sinf(phase);
        float bounce = stride * (.034f + .045f * run) * cosf(phase * 2);
        float shift = .064f * groove * sinf(f.beat * 1.57f);
        V hips = base +
                 Y * (1.231f - .063f * stride + bounce - .046f * run -
                      .023f * groove * (1 + cosf(pi * f.beat))) +
                 side * (.051f * sway + shift);
        for (float d : {-1.f, 1.f}) {
            float t = f.cycles + (d > 0 ? .5f : 0);
            t -= floorf(t);
            float stance = .595f - .23f * run;
            float swing = std::clamp((t - stance) / (1 - stance), 0.f, 1.f);
            float lift = sinf(pi * swing);
            float step = (stance * .5f - t + swing * swing * (3 - 2 * swing)) * (1.82f + .96f * run);
            V foot = mix(base + side * d * .127f + front * (d * .13f), runway().at(f.distance + step),
                         stride);
            foot += side * (.122f * d) + Y * (.087f + stride * (.165f + .245f * run) * lift);
            if (!vocal)
                foot.y -= d * .009f;
            V hip = hips + side * (.123f * d);
            V knee = bend(hip, foot, front + side * (d * .052f), .59f, .588f);
            limb(hip, knee, .122f, .083f, ink);
            capsule(knee, {.09f, .097f, .092f}, ink);
            limb(knee, foot, .092f, .069f, ink);
            capsule(foot + front * .069f, {.093f, .093f, .193f}, ink, side, front);
            capsule(foot + front * .075f - Y * .047f, {.095f, .037f, .192f}, white, side, front);
        }
        V upper = hips + Y * .758f +
                  front * (.06f + .12f * run + .075f * groove * (.5f + .5f * cosf(pi * f.beat)) +
                           .073f * offer) +
                  side * shift;
        V head = upper + Y * .304f + front * .069f;
        capsule(hips, {.226f, .158f, .164f}, ink, side, front);
        Artist artist{*this, Role::Singer, side, front};
        artist.outfit(hips, upper);
        limb(upper, head, .086f, .085f, skin);
        artist.head(head);
        V mic =
            vocal ? head + front * .217f - Y * .101f : hips + front * .25f + Y * .253f - side * .354f;
        V low = vocal ? front * .254f - Y * .167f - side * .094f : front * .05f - Y * .273f;
        // Lift away from the face, extend the grille toward the stands,
        // and sweep across the crowd before returning to the mouth.
        V reach = front * .72f + Y * (.49f + .126f * cosf(f.beat * 1.4f)) -
                  side * (.29f + .177f * sinf(f.beat * .73f));
        mic = mix(mic, upper + reach, offer) + Y * (.085f * sinf(offer * pi));
        V end = mic + normalize(mix(low, -normalize(reach + side * .29f) * .308f, offer)) * .308f;
        limb(mic, end, .031f, .027f, ink);
        capsule(mic, {.057f, .058f, .059f}, white);
        V grip = mix(mic, end, .65f), root = upper - side * .293f;
        V wrist = grip - side * .084f - Y * .063f;
        hand(root, bend(root, wrist, -side - Y, .387f, .356f), wrist, grip, skin, .88f);
        V other = upper + side * .293f;
        V elbow = other + side * .104f - Y * .353f + front * (.19f * sway);
        V swing = elbow + front * (.17f + run * .175f + .14f * sway) - Y * (.278f - .239f * run);
        float open = offer + .35f * groove * (1 - offer) * (.5f + .5f * sinf(f.beat * .98f));
        swing = mix(swing, other + side * .393f + front * .343f + Y * .404f, open);
        elbow = mix(elbow, bend(other, swing, side - Y, .387f, .356f), open);
        hand(other, elbow, swing, swing + front * .069f + Y * (.15f * open - .064f), skin, .88f);
    }
    explicit Performance(const Frame &f) {
        vertices.reserve(37000);
        indices.reserve(56000);
        strings(f, true);
        strings(f, false);
        singer(f);
    }
};
} // namespace live
