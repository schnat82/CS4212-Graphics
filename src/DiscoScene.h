#ifndef CS4212_DISCO_SCENE_H
#define CS4212_DISCO_SCENE_H

#include "bvh.h"
#include "shader.h"
#include "sphere.h"
#include "triangle.h"
#include <vector>
#include <memory>

namespace disco {

struct Settings {
    int rows = 20;                 // Latitude rings on the disco ball
    int volumeSteps = 72;          // Minimum samples across a full room ray
    double haze = 0.065;           // Extinction coefficient, per world unit
    double rotation = 0.0;        // Ball rotation, degrees
    bool caustics = true;
    bool volume = true;
    bool glass = true;
};

// The existing Shape/BVH API carries a Shader pointer in each HitRecord.
// We use this derived shader to store the new material properties. The
// disco renderer handles their recursive shading and light transport.
enum class Kind { Diffuse, Mirror, Glass, Emissive };
struct Material : Shader {
    Kind kind;
    vec3 color;
    vec3 emission;
    double ior;
    Material(Kind k, vec3 c, vec3 e = vec3(), double index = 1.5)
        : kind(k), color(c), emission(e), ior(index) {}
    vec3 rayColor(const HitRecord&) const override { return color; }
};
using Mat = std::shared_ptr<Material>;

struct Spotlight {
    point position;
    vec3 direction;
    vec3 color;
    double intensity, innerCos, outerCos;
    double falloff(const point& p) const;
};

struct MirrorTile {
    point center;
    vec3 normal;
    double area;
};

// One deterministic photon bundle represents the light intercepted by a
// mirror tile. Its central ray is reflected and traced to the next surface.
struct PhotonBeam {
    point start, end;
    vec3 direction, power, endNormal;
    double length, startRadius, endRadius;
};

class DiscoScene {
public:
    explicit DiscoScene(const Settings& settings);
    vec3 trace(const ray& r, int depth) const;
    size_t mirrorCount() const { return mirrors.size(); }
    size_t beamCount() const { return beams.size(); }
    size_t shapeCount() const { return objects.size(); }

private:
    Settings options;
    std::vector<std::shared_ptr<Shape>> objects;
    std::shared_ptr<BVHNode> root;
    std::vector<Spotlight> lights;
    std::vector<MirrorTile> mirrors;
    std::vector<PhotonBeam> beams;
    struct FloorLight { point position; vec3 color; };
    std::vector<FloorLight> floorLights;

    // Uniform spatial grid for beam queries. It is built once and then
    // only read by the parallel rendering threads.
    static constexpr double cellSize = 0.5;
    static constexpr int gridX = 32, gridY = 18, gridZ = 32;
    std::vector<std::vector<int>> cells;
    int cellIndex(const point& p) const;
    void buildGrid();
    void buildRoom();
    void buildBall();
    void buildFloor();
    void buildLights();
    void buildBeams();
    void triangle(point a, point b, point c, const Mat& m);
    void quad(point c, vec3 u, vec3 v, const Mat& m);
    void box(point lo, point hi, const Mat& m);
    void sphere(point c, double radius, const Mat& m);
    bool hit(const ray& r, double maxT, HitRecord& h) const;
    bool visible(point p, point target) const;
    vec3 direct(point p, vec3 n) const;
    vec3 caustic(point p, vec3 n) const;
    vec3 volume(const ray& r, double distance) const;
    vec3 traceImpl(const ray& r, int depth, const Material* inside) const;
};

} // namespace disco
#endif
