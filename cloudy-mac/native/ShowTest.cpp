#include "Show.hpp"
#include <cassert>
#include <cmath>
#include <set>

// Test the same mesh builder used by Metal, without opening a window.
int main() {
    using namespace live;
    std::set<size_t> counts;
    Frame f{};
    f.motion = 2;
    f.drive = .83f;
    f.kick = 1;
    f.spark = 1;
    f.age = 2;
    f.blend = 1;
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
                for (int cam = 1; cam <= 6; cam++) {
                    f.camera = cam;
                    f.time = 7 * cam;
                    f.beat = prev * 9;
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
