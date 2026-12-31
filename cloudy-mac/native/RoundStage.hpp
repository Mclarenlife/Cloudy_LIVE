#pragma once
namespace live {
inline V radial(float angle, float radius, float height) {
    return {sinf(angle) * radius, height, cosf(angle) * radius};
}
constexpr float coneFoot = 6.1f, coneLip = 21.5f, coneLow = 9.4f, coneHigh = 32.f;
constexpr int ringLamps = 32;
// Keep the strip continuous over the structural joints. The middle of a
// title/artist pair faces each of the four principal viewing directions.
constexpr float crownHeight = 2.24f, crownTop = coneHigh + .48f;
constexpr float crownBase = crownTop - crownHeight;
constexpr float coneSlope = (coneLip - coneFoot) / (coneHigh - coneLow);
inline float crownRadius(float y) { return coneLip + (y - coneHigh) * coneSlope + .065f; }
inline V footLight(int i) { return radial(i * 2 * pi / ringLamps, 12.86f, .76f); }
inline void Mesh::roundStage() {
    constexpr V up{0, 1, 0}, iron{.021f, .019f, .018f}, rail{.075f, .066f, .051f};
    band(true);
    // The sloped LED apron meets the flat performance disc at a dark lip.
    constexpr int steps = 192;
    for (int i = 0; i < steps; i++) {
        float a = i * 2 * pi / steps, b = (i + 1) * 2 * pi / steps;
        auto arc = [&](float r, float y, float w, V c, int type = Rigging) {
            rod(radial(a, r, y), radial(b, r, y), w, c, type, {}, 6);
        };
        auto surface = [&](float r, float y, float R, float Y, int type) {
            auto v = [&](float t, float x, float h, float k) {
                return Vertex{radial(t, x, h), F{iron, float(type)}, F{t, k, 0, 0}};
            };
            quad(v(a, r, y, 0), v(b, r, y, 0), v(b, R, Y, 1), v(a, R, Y, 1));
        };
        surface(12.58f, .21f, 6.55f, 3.76f, Skirt);
        surface(6.55f, 3.76f, 6.55f, 4.f, Rigging);
        face({0, 4, 0}, radial(a, 6.55f, 4), radial(b, 6.55f, 4), {0, 4, 0}, iron, Disc);
        arc(6.53f, 4, .037f, trim, Ribbon);
        arc(12.58f, .22f, .094f, iron);
        arc(13.36f, 1.16f, .042f, rail);
        if (i % 3 == 0)
            rod(radial(a, 13.36f, 0), radial(a, 13.36f, 1.16f), .038f, iron, Rigging);
        // Four curved suspended panels. Small structural gaps remain at
        // each quarter. Extra rows prevent UV shear across the large taper.
        constexpr int quarter = steps / 4;
        const float gap = .0085f;
        float start = a + (i % quarter == 0 ? gap : 0), end = b - ((i + 1) % quarter == 0 ? gap : 0);
        auto panel = [&](float t, float y) {
            float height = coneLow + (crownBase - coneLow) * y;
            return radial(t, coneFoot + (height - coneLow) * coneSlope, height);
        };
        for (int row = 0; row < 16; row++) {
            auto v = [&](float t, int j) {
                float y = j / 16.f, u = t * 2 / pi - int(i / quarter);
                return Vertex{panel(t, y), F{iron, float(Canopy)}, F{u, y, float(i / quarter % 2), t}};
            };
            quad(v(start, row), v(end, row), v(end, row + 1), v(start, row + 1));
        }
        for (float u : {0.f, 1.f})
            rod(panel(start, u), panel(end, u), u ? .17f : .079f, iron, Rigging);
        if (i % quarter == 0)
            for (float sign : {-1.f, 1.f})
                rod(panel(a + gap * sign, 0), panel(a + gap * sign, 1), .072f, iron, Rigging);
        float u = float((i + quarter / 2) % quarter) / quarter;
        auto lip = [&](float angle, float s, float y) {
            V at = radial(angle, crownRadius(y), y);
            return Vertex{at, F{iron, float(Crown)}, F{s, (crownTop - y) / crownHeight, 0, 0}};
        };
        float v = u + 1.f / quarter;
        quad(lip(a, u, crownBase), lip(b, v, crownBase), lip(b, v, crownTop), lip(a, u, crownTop));
        arc(crownRadius(crownTop), crownTop, .093f, iron);
        if (i % 8 == 0)
            rod(radial(a, crownRadius(crownTop) - .23f, crownTop), radial(a, 23.4f, 36), .051f, rail,
                Rigging);
    }
    for (int i = 0; i < ringLamps; i++) {
        V p = footLight(i);
        box(p - up * .26f, {.52f, .52f, .52f}, iron, Rigging);
        rod(p - up * .18f, p, .239f, rail, Rigging, {}, 10);
    }
    // Suspended box truss, cross bracing and radial roof beams.
    for (int i = 0; i < 80; i++) {
        float a = i * pi / 40, b = (i + 1) * pi / 40;
        for (float r : {22.9f, 24.1f}) {
            V p = radial(a, r, 34), q = radial(b, r, 34), h = up * 1.48f;
            rod(p, q, .127f, iron, Rigging);
            rod(p + h, q + h, .115f, iron, Rigging);
            rod(p, q + h, .071f, rail, Rigging);
            rod(p + h, q, .071f, rail, Rigging);
            if (i % 2 == 0)
                rod(p, p + h, .096f, iron, Rigging);
        }
        rod(radial(a, 22.9f, 34), radial(b, 24.1f, 34), .079f, iron, Rigging);
        // The high roof catches light spilling above the video wall.
        face(radial(a, 64, 36), radial(b, 64, 36), radial(b, 6, 38), radial(a, 6, 38), rail * .28f,
             Rigging);
        if (i % 5 == 0) {
            rod(radial(a, 5, 37), radial(a, 58, 34), .285f, iron, Rigging);
            rod(radial(a, 24, 35.48f), radial(a, 35, 48), .065f, iron, Rigging);
        }
        if (i % 2 == 0)
            box(radial(a, 23.55f, 33.6f), {.92f, .83f, .88f}, iron, Rigging);
    }
    // J-curved line arrays, chain motors, bridles and cable loops. The
    // individual cabinets tilt progressively towards the inner rows.
    for (int quadrant = 0; quadrant < 4; quadrant++)
        for (float side : {-1.f, 1.f}) {
            float t = quadrant * pi * .5f + side * .51f;
            V out = radial(t, 1, 0), across = radial(t + pi * .5f, 1, 0);
            V anchor = out * 23.47f;
            auto cabinet = [&](V c, V x, V y, V z, V color) {
                for (float d : {-1.f, 1.f}) {
                    V a = c + x * d, b = c + y * d, g = c + z * d;
                    face(a - y - z, a - y + z, a + y + z, a + y - z, color * .56f, Rigging);
                    face(b - x - z, b + x - z, b + x + z, b - x + z, color * .86f, Rigging);
                    face(g - x - y, g + x - y, g + x + y, g - x + y, color, Rigging);
                }
            };
            for (float s : {-1.f, 1.f}) {
                V top = anchor + across * s * .69f + up * 34;
                rod(top, top - up * 13.76f, .039f, iron, Rigging);
                rod(top - up * 9.75f, top - up * 13.76f - out * .63f, .039f, iron, Rigging);
                cabinet(top - up * 11.5f, across * .32f, up * .38f, out * .27f, iron);
                rod(top - up * 11.5f, top - up * 11.5f + across * .5f, .123f, rail, Rigging);
            }
            V joint = anchor + up * 20.45f;
            for (int j = 0; j < 13; j++) {
                float a = .08f + 1.27f * powf(j / 12.f, 2.3f);
                V down = -up * cosf(a) - out * sinf(a), front = out * cosf(a) - up * sinf(a);
                V c = joint + down * .353f;
                cabinet(c, across * 1.09f, down * .343f, front * .62f, iron * .72f);
                cabinet(c + front * .621f, across * 1.035f, down * .307f, front * .026f, night * .3f);
                for (float s : {-1.f, 1.f})
                    rod(c + s * across * 1.092f - down * .35f, c + s * across * 1.092f + down * .35f,
                        .047f, rail, Rigging);
                joint += down * .707f;
            }
            for (int j = 0; j < 3; j++) {
                V prev = joint + across * (.65f - .31f * j);
                for (int k = 1; k <= 20; k++) {
                    float u = k / 20.f;
                    V p = joint + across * (.65f - .31f * j - u * .78f) -
                          up * ((1.13f + j * .59f) * sinf(pi * u)) + out * .35f * u;
                    rod(prev, p, .026f, iron, Rigging, {}, 4);
                    prev = p;
                }
            }
        }
}
} // namespace live
