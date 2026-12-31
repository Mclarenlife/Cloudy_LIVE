#include "Show.hpp"
#include <cassert>
#include <cmath>
#include <set>

// Test the same mesh builder used by Metal, without opening a window.
int main() {
    using namespace live;
    Mesh stage;
    stage.stage();
    int title = 0, artist = 0;
    int mainVertices = 0, leftVertices = 0, rightVertices = 0;
    for (const auto &v : stage.vertices) {
        if (v.color.w == float(Banner)) {
            if (v.data.z == 0) {
                ++title;
                assert(v.point.y > 24 && std::abs(v.point.x) == 19);
            } else {
                ++artist;
                assert(v.point.y > sideCenter.y + sideHeight * .5f && std::abs(v.point.x) > 19);
            }
        }
        if (v.color.w == float(Screen)) {
            ++mainVertices;
            assert(std::abs(v.point.x) == 19);
        } else if (v.color.w == float(LyricPanel)) {
            bool right = v.point.x > 0;
            assert(v.data.z == float(right));
            assert(v.data.x == 0 || v.data.x == 1);
            assert(v.data.y == 0 || v.data.y == 1);
            assert((v.data.y == 0) == (v.point.y > sideCenter.y));
            if (right)
                ++rightVertices;
            else
                ++leftVertices;
        }
    }
    assert(title == 4 && artist == 8);
    assert(mainVertices == 4 && leftVertices == 4 && rightVertices == 4);
    std::set<int> performers;
    for (const auto &v : stage.vertices) {
        if (v.color.w != float(Musician))
            continue;
        assert(std::isfinite(v.point.x + v.point.y + v.point.z));
        if (v.data.x != 4)
            continue;
        if (v.point.x < -5)
            performers.insert(1);
        if (v.point.x > 5)
            performers.insert(2);
        if (std::abs(v.point.x) < .5f && v.point.z < -34 && v.point.y > 5)
            performers.insert(3);
    }
    assert(performers.size() == 1 && performers.count(3));
    for (bool bass : {true, false}) {
        Strings instrument(stage, bass);
        assert(instrument.along.x > .9f);
        V neck = instrument.pt(instrument.nut, 0, 0);
        assert(neck.x > instrument.origin.x);
    }
    int cloth = 0;
    for (const auto &v : stage.vertices)
        if (v.color.w == float(Musician) && v.data.x == 6)
            cloth++;
    assert(cloth == 2 * 2 * 4); // Two sloped grille panels per stack
    Frame rest{};
    auto fixed = leadPosition(rest);
    assert(fixed.x == 0 && fixed.z > -29);
    Performance bind(rest);
    Frame playing{};
    playing.beat = 5.4f;
    playing.drive = .94f;
    Performance instrumental(playing);
    assert(instrumental.indices == bind.indices);
    int frozen = 0;
    for (size_t k = 0; k < bind.vertices.size(); k++) {
        V v = bind.vertices[k].point;
        if (std::abs(v.x) < 1.5f) {
            assert(length(v - instrumental.vertices[k].point) < .00001f);
            frozen++;
        }
    }
    assert(frozen > 1000);
    // Moving instruments must follow their player's body, even during flight.
    auto center = [](const Mesh &m, bool bass) {
        V sum{};
        float count = 0;
        for (const auto &v : m.vertices)
            if (v.data.x == 5 && bool(v.data.w) == bass) {
                sum += v.point;
                count++;
            }
        assert(count > 40);
        return sum / count;
    };
    playing.motion = 2;
    playing.bassJump = .475f;
    playing.guitarJump = 1;
    Performance airborne(playing);
    assert(center(airborne, true).y > center(instrumental, true).y + .19f);
    assert(center(airborne, false).y < center(instrumental, false).y + .15f);
    playing.distance = 17;
    auto microphone = [&]() {
        Performance pose(playing);
        float highest = 0;
        for (const auto &v : pose.vertices)
            if (std::abs(v.point.x) < 2.4f && v.color.x > .86f)
                highest = std::max(highest, v.point.y);
        return highest;
    };
    float mouth = microphone();
    playing.invite = 1;
    assert(microphone() > mouth + .08f);

    playing.singing = 1;
    float singing = microphone();
    playing.invite = 0;
    assert(std::abs(microphone() - singing) < .0001f && singing > mouth + .47f);
    playing.keys = 1;
    playing.camera = 13;
    Performance piano(playing);
    playing.beat += .55f;
    Performance secondChord(playing);
    assert(piano.indices == bind.indices && secondChord.indices == bind.indices);
    assert(leadPosition(playing).z == -30.1f);
    int depressed = 0;
    for (size_t k = 0; k < piano.vertices.size(); k++) {
        auto v = piano.vertices[k];
        assert(std::isfinite(v.point.x + v.point.y + v.point.z));
        if (std::abs(v.point.x) < 1 && std::abs(v.point.y - 3.17f) < .04f && v.color.x > .7f &&
            std::abs(v.point.y - secondChord.vertices[k].point.y) > .001f)
            depressed++;
    }
    assert(depressed > 0);
    playing.keys = 0;
    playing.singing = 0;
    float loop = runway().distance.back();
    assert(length(runway().at(0) - runway().at(loop)) < .001f);
    for (int i = 1; i <= 160; i++) {
        playing.motion = 2;
        playing.stride = i < 110 ? 1 : 0;
        playing.invite = i >= 120 ? .95f : 0;
        playing.intensity = 1;
        playing.bassJump = i / 160.f;
        playing.guitarJump = 1 - i / 160.f;
        playing.distance = loop * i / 160;
        playing.beat += .142f;
        playing.cycles += .085f;
        playing.run = i < 80 ? 0 : 1;
        V lead = leadPosition(playing);
        assert(lead.z < -9.6f && lead.z > -31.5f);
        assert(std::abs(lead.x) < (lead.z > -28.5f ? 2.1f : 4.25f));
        Performance posed(playing);
        assert(posed.indices == bind.indices && posed.vertices.size() == bind.vertices.size());
        for (const auto &v : posed.vertices)
            assert(std::isfinite(v.point.x + v.point.y + v.point.z));
    }
    Mesh arena;
    arena.roundStage();
    int panels = 0, crown = 0, floor = 0, joins = 0;
    for (const auto &v : arena.vertices) {
        assert(v.color.w != float(Screen) && v.color.w != float(Chrome) && v.color.w != float(Deck));
        if (v.color.w == float(Crown)) {
            ++crown;
            assert(v.data.x >= 0 && v.data.x <= 1.0001f);
            assert(fabsf(hypotf(v.point.x, v.point.z) - crownRadius(v.point.y)) < .001f);
            assert(fabsf(v.point.y - (crownTop - crownHeight * v.data.y)) < .001f);
            if (v.data.x == 0 && v.data.y < .01f)
                ++joins;
        }
        if (v.color.w == float(Disc)) {
            ++floor;
            assert(v.point.y == 4 && hypotf(v.point.x, v.point.z) < 6.56f);
        }
        if (v.color.w != float(Canopy))
            continue;
        ++panels;
        float r = hypotf(v.point.x, v.point.z);
        assert(std::abs(r - (coneFoot + (crownBase - coneLow) * coneSlope * v.data.y)) < .001f);
        assert(std::abs(v.point.y - (coneLow + (crownBase - coneLow) * v.data.y)) < .001f);
        assert(v.data.x >= 0 && v.data.x <= 1 && v.data.y >= 0 && v.data.y <= 1);
    }
    assert(panels == 192 * 16 * 4);
    assert(floor == 192 * 4 && crown == 192 * 4 && joins == 4);
    int sticks = 0;
    for (int i = 0; i < 128; i++) {
        V o = radial(i * pi / 64, 22, 0);
        V in = Mesh::inward(o);
        assert(length(in + o / 22.f) < .0001f);
        for (bool close : {false, true}) {
            Mesh visitor;
            visitor.seed = 721 + i * 513;
            visitor.guest(o, 1.8f, i / 128.f, close, true);
            bool face = false;
            for (const auto &v : visitor.vertices) {
                if (v.color.w == float(LightStick)) {
                    assert(dot(v.point - o, in) > .12f && v.point.y > 1.66f);
                    ++sticks;
                }
                if (v.color.w == float(Person) && v.color.x == .20f) {
                    face = true;
                    assert(dot(v.point - o, in) > .032f);
                }
            }
            assert(face);
        }
    }
    assert(sticks > 100);
    Frame round{};
    round.circular = 1;
    round.motion = 2;
    round.intensity = round.drive = round.stride = round.density = round.fixture = 1;
    round.burstAge = .4f;
    round.burstStrength = 1;
    for (int camera = 0; camera <= 15; camera++) {
        round.camera = camera;
        round.time = camera * 2.42f;
        round.beat = camera * 5.18f;
        round.distance = camera * 2.37f;
        round.roof = camera % 2;
        round.keys = camera % 3 == 0;
        V p = leadPosition(round);
        assert(hypotf(p.x, p.z) <= 5.01f && p.y == 4);
        Performance act(round);
        assert(act.indices == bind.indices);
        Shot angle(round);
        assert(length(angle.eye - angle.aim) > 2);
        Mesh rig;
        direct(rig, round, angle);
        assert(rig.vertices.size() <= maxAirQuads * 4);
        int fire = 0, roof = 0;
        for (const auto &v : rig.vertices) {
            assert(std::isfinite(v.point.x + v.point.y + v.point.z));
            fire += v.color.w == 5;
            roof += v.color.w == 4;
        }
        assert(fire == 16 * 4 && roof == 16 * 4 * round.roof);
    }
    Mesh sculpture;
    sculpture.statue();
    std::set<float> finishes;
    for (const auto &v : sculpture.vertices) {
        if (v.color.w != float(Chrome))
            continue;
        V normal{v.color.x, v.color.y, v.color.z};
        assert(std::abs(dot(normal, normal) - 1.f) < .001f);
        finishes.insert(v.data.x);
    }
    assert(finishes.count(Figure::Onyx) && finishes.count(Figure::Silver) && !finishes.count(3));
    for (auto i : sculpture.indices)
        assert(i < sculpture.vertices.size());
    for (const auto &v : sculpture.vertices) {
        assert(std::isfinite(v.point.x + v.point.y + v.point.z));
        assert(v.point.y >= 2.3f && v.point.y < 17);
    }
    for (float cam : {0.f, 15.f}) {
        for (int i = 1; i <= 9; i++) {
            Frame f{};
            f.camera = cam;
            f.motion = 2;
            f.shotFrom = i;
            f.shotTo = i % 9 + 1;
            f.travel = 1;
            Shot before(f);
            f.shotFrom = f.shotTo;
            f.shotTo = (i + 1) % 9 + 1;
            f.travel = 0;
            Shot after(f);
            assert(length(before.eye - after.eye) < .001f && length(before.aim - after.aim) < .001f);
            assert(fabsf(before.fov - after.fov) < .001f);
        }
    }
    std::set<size_t> counts;
    Frame f{};
    f.motion = 2;
    f.drive = .83f;
    f.kick = 1;
    f.spark = 1;
    f.age = 2;
    f.blend = 1;
    f.time = 12;
    f.cue = f.previous = 5;
    auto jets = [&](Frame state) {
        Mesh m;
        direct(m, state, Shot(state));
        int apron = 0, ring = 0;
        for (size_t i = 0; i < m.vertices.size(); i += 4) {
            const auto &v = m.vertices[i];
            if (v.color.w != 5)
                continue;
            V base = (v.point + m.vertices[i + 1].point) * .5f;
            if (base.z < -26)
                apron++;
            else {
                assert(std::abs(std::hypot(base.x, base.z) - 6.14f) < .001f);
                ring++;
            }
        }
        assert(!apron || (apron == 14 && ring == 12));
        return apron + ring;
    };
    Frame burst = f;
    burst.burstAge = .41f;
    burst.burstStrength = 1;
    assert(jets(f) == 0 && jets(burst) == 26);
    burst.soft = 1;
    assert(jets(burst) == 0);
    burst.soft = 0;
    burst.burstAge = 1.2f;
    assert(jets(burst) == 0);
    auto countsFor = [&](float density, float roof) {
        f.density = density;
        f.roof = roof;
        Mesh rig;
        direct(rig, f, Shot(f));
        int lamps = 0, overhead = 0;
        for (size_t i = 0; i < rig.vertices.size(); i += 4) {
            auto &v = rig.vertices[i];
            if (v.color.w == 4) {
                ++overhead;
                assert(v.point.y > 26 && rig.vertices[i + 2].point.y < 9);
            }
            if (v.color.w == 0)
                ++lamps;
        }
        assert(overhead == (roof > 0 ? 8 : 0));
        return lamps;
    };
    int sparse = countsFor(.1f, 0), full = countsFor(1, 1);
    assert(full > sparse);
    f.cue = f.previous = 2;
    f.cover[0] = 1;
    f.cover[4] = 1;
    Lighting hook(f, Shot(f));
    assert(hook.wash.x == 1 && hook.wash.y == 0);
    f.cover[0] = f.cover[4] = 0;
    for (int level = 0; level < 4; level++) {
        f.fixture = .25f * level;
        for (int cue = 0; cue < 6; cue++) {
            f.cue = f.previous = cue;
            Mesh mesh;
            direct(mesh, f, Shot(f));
            if (level == 2)
                counts.insert(mesh.indices.size());
            for (int prev = 0; prev < 6; prev++) {
                f.previous = prev;
                f.blend = .5;
                for (int cam = 1; cam <= 15; cam++) {
                    f.camera = cam;
                    f.time = 7 * cam;
                    f.beat = prev * 9;
                    f.burstAge = .37f;
                    f.burstStrength = 1;
                    Mesh transition;
                    direct(transition, f, Shot(f));
                    assert(transition.vertices.size() <= maxAirQuads * 4);
                    assert(transition.indices.size() * 2 == transition.vertices.size() * 3);
                    for (auto &v : transition.vertices)
                        for (int i = 0; i < 3; i++)
                            assert(std::isfinite(v.point[i]));
                }
            }
            f.blend = 1;
        }
    }
    assert(counts.size() >= 5);
}
