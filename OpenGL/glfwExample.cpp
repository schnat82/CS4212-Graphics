#include <cstdlib>
#include <iostream>
#include <vector>
#include <cstddef>
#include <cmath>
#include <array>

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/matrix_inverse.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "GLSL.h"
#include "OpenGLCamera.h"

#include <png.h>
#include <string>
#include <stdexcept>

#include <fstream>
#include <sstream>
#include <limits>
#include <nlohmann/json.hpp>

struct Vertex {
    GLfloat x, y, z;
    GLfloat nx, ny, nz;
    GLfloat u, v;
};
struct Mesh {
    GLuint vao = 0;
    GLuint vbo = 0;
    GLsizei vertexCount = 0;
};

Mesh createMesh(const std::vector<Vertex>& vertices)
{
    Mesh mesh;

    mesh.vertexCount =
        static_cast<GLsizei>(vertices.size());

    glGenVertexArrays(1, &mesh.vao);
    glGenBuffers(1, &mesh.vbo);

    glBindVertexArray(mesh.vao);
    glBindBuffer(GL_ARRAY_BUFFER, mesh.vbo);

    glBufferData(
        GL_ARRAY_BUFFER,
        vertices.size() * sizeof(Vertex),
        vertices.data(),
        GL_STATIC_DRAW
    );

    glEnableVertexAttribArray(0);

    glVertexAttribPointer(
        0, 3, GL_FLOAT, GL_FALSE,
        sizeof(Vertex),
        reinterpret_cast<void*>(
            offsetof(Vertex, x))
    );

    glEnableVertexAttribArray(1);

    glVertexAttribPointer(
        1, 3, GL_FLOAT, GL_FALSE,
        sizeof(Vertex),
        reinterpret_cast<void*>(
            offsetof(Vertex, nx))
    );

    glEnableVertexAttribArray(2);

    glVertexAttribPointer(
        2, 2, GL_FLOAT, GL_FALSE,
        sizeof(Vertex),
        reinterpret_cast<void*>(
            offsetof(Vertex, u))
    );

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    return mesh;
}

void destroyMesh(Mesh& mesh)
{
    glDeleteBuffers(1, &mesh.vbo);
    glDeleteVertexArrays(1, &mesh.vao);

    mesh = Mesh{};
}

// Each triangle in the challenge contains three XYZ vertices.
std::vector<Vertex> loadTriangleChallenge(const std::string& path)
{
    std::ifstream file(path);
    if (!file) throw std::runtime_error("Cannot open " + path);
    std::vector<glm::vec3> points;
    float xyz[3];
    auto readFloat = [&](float& value) {
        file >> std::ws;
        if (file.peek() == ',') { file.get(); file >> std::ws; }
        return static_cast<bool>(file >> value);
    };
    while (readFloat(xyz[0])) {
        if (!readFloat(xyz[1]) || !readFloat(xyz[2]))
            throw std::runtime_error("Incomplete XYZ vertex");
        if (!std::isfinite(xyz[0]) || !std::isfinite(xyz[1]) || !std::isfinite(xyz[2]))
            throw std::runtime_error("Non-finite vertex");
        points.emplace_back(xyz[0], xyz[1], xyz[2]);
    }
    if (!file.eof() || points.empty() || points.size() % 3 != 0)
        throw std::runtime_error("Invalid triangle list");
    glm::vec3 lo(std::numeric_limits<float>::max());
    glm::vec3 hi(std::numeric_limits<float>::lowest());
    for (const auto& p : points) {
        lo = glm::min(lo, p);
        hi = glm::max(hi, p);
    }
    const glm::vec3 center = (lo + hi) * 0.5f;
    const glm::vec3 extent = hi - lo;
    const float span = glm::max(extent.x, glm::max(extent.y, extent.z));
    if (!(span > 0.0f)) throw std::runtime_error("Empty mesh bounds");
    for (auto& p : points) p = (p - center) * (6.0f / span);
    std::vector<Vertex> vertices;
    vertices.reserve(points.size());
    for (size_t i = 0; i < points.size(); i += 3) {
        const auto a = points[i], b = points[i+1], c = points[i+2];
        glm::vec3 n = glm::cross(b-a, c-a);
        float len = glm::length(n);
        n = len > 0.0f ? n / len : glm::vec3(0,0,1);
        for (const auto& p : {a,b,c})
            vertices.push_back({p.x,p.y,p.z,n.x,n.y,n.z,0,0});
    }
    std::cout << "Triangle challenge: " << vertices.size()/3 << " triangles loaded\n";
    return vertices;
}

std::vector<Vertex> createSquare()
{
    return {
        // Position       Normal          UV

        {-3, -3, 0,       0, 0, 1,       0, 0},
        { 3, -3, 0,       0, 0, 1,       1, 0},
        { 3,  3, 0,       0, 0, 1,       1, 1},

        {-3, -3, 0,       0, 0, 1,       0, 0},
        { 3,  3, 0,       0, 0, 1,       1, 1},
        {-3,  3, 0,       0, 0, 1,       0, 1}
    };
}

std::vector<Vertex> createAtlasMesh()
{
    return {
        // FRONT FACE
        // Normal: +Z
        // Texture: Top-left quadrant

        {-2, -2,  2,  0, 0, 1,  0.0, 0.5},
        { 2, -2,  2,  0, 0, 1,  0.5, 0.5},
        { 2,  2,  2,  0, 0, 1,  0.5, 1.0},

        {-2, -2,  2,  0, 0, 1,  0.0, 0.5},
        { 2,  2,  2,  0, 0, 1,  0.5, 1.0},
        {-2,  2,  2,  0, 0, 1,  0.0, 1.0},

        // RIGHT FACE
        // Normal: +X
        // Texture: Top-right quadrant

        { 2, -2,  2,  1, 0, 0,  0.5, 0.5},
        { 2, -2, -2,  1, 0, 0,  1.0, 0.5},
        { 2,  2, -2,  1, 0, 0,  1.0, 1.0},

        { 2, -2,  2,  1, 0, 0,  0.5, 0.5},
        { 2,  2, -2,  1, 0, 0,  1.0, 1.0},
        { 2,  2,  2,  1, 0, 0,  0.5, 1.0}
    };
}

std::vector<Vertex> createSphere(
    float radius = 3.0f,
    int stacks = 64,
    int sectors = 128)
{
    constexpr float PI = 3.14159265358979323846f;

    std::vector<Vertex> vertices;

    vertices.reserve(
        6 * stacks * sectors
    );

    auto makeVertex = [&](int stack, int sector)
    {
        float t = static_cast<float>(stack)
                  / stacks;

        float u = static_cast<float>(sector)
                  / sectors;

        float theta = PI * t;

        float phi = 2.0f * PI * u - PI;

        float nx =
            std::cos(phi) * std::sin(theta);

        float ny = std::cos(theta);

        float nz =
            std::sin(phi) * std::sin(theta);

        float x = radius * nx;
        float y = radius * ny;
        float z = radius * nz;

        float v = 1.0f - t;

        return Vertex{
            x, y, z,
            nx, ny, nz,
            u, v
        };
    };

    for (int i = 0; i < stacks; ++i)
    {
        for (int j = 0; j < sectors; ++j)
        {
            Vertex a = makeVertex(i, j);

            Vertex b = makeVertex(i + 1, j);

            Vertex c = makeVertex(i + 1, j + 1);

            Vertex d = makeVertex(i, j + 1);

            // Skip degenerate triangles at poles.
            if (i != stacks - 1)
            {
                vertices.push_back(a);
                vertices.push_back(c);
                vertices.push_back(b);
            }

            if (i != 0)
            {
                vertices.push_back(a);
                vertices.push_back(d);
                vertices.push_back(c);
            }
        }
    }

    return vertices;
}

struct ShaderProgram {
    sivelab::GLSLObject shader;
    GLint proj = -1, view = -1, model = -1, normal = -1;
    GLint light = -1, eye = -1, diffuse = -1, specular = -1, exponent = -1;
    GLint texUnitID = -1;
    GLint specTexUnitID = -1;
    GLint useTextureID = -1;
    GLint useSpecularTextureID = -1;

    bool load(const char* fragmentFilename) {
        shader.addShader("vertexShader_PrepForPerFragment.glsl",
                         sivelab::GLSLObject::VERTEX_SHADER);
        shader.addShader(fragmentFilename, sivelab::GLSLObject::FRAGMENT_SHADER);
        if (shader.createProgram() == 0) return false;
        proj = shader.createUniform("projMatrix");
        view = shader.createUniform("viewMatrix");
        model = shader.createUniform("modelMatrix");
        normal = shader.createUniform("normalMatrix");
        light = shader.createUniform("lightPosWorld");
        eye = shader.createUniform("eyePosWorld");
        diffuse = shader.createUniform("diffuseComponent");
        specular = shader.createUniform("specularComponent");
        exponent = shader.createUniform("phongExponent");
        texUnitID =
        shader.createUniform("textureUnit");

    specTexUnitID =
        shader.createUniform("specularTextureUnit");

    useTextureID =
        shader.createUniform("useTexture");

    useSpecularTextureID =
        shader.createUniform("useSpecularTexture");

        return proj >= 0 && view >= 0 && model >= 0 && normal >= 0;
    }

    void setFrame(const glm::mat4& p, const glm::mat4& v,
                  const glm::vec3& eyePos, const glm::vec4& lightPos) {
        shader.activate();
        glUniformMatrix4fv(proj, 1, GL_FALSE, glm::value_ptr(p));
        glUniformMatrix4fv(view, 1, GL_FALSE, glm::value_ptr(v));
        if (light >= 0) glUniform4fv(light, 1, glm::value_ptr(lightPos));
        if (eye >= 0) glUniform3fv(eye, 1, glm::value_ptr(eyePos));
    }

    void setObject(const glm::mat4& m, const glm::vec3& color) {
        const glm::mat4 n = glm::transpose(glm::inverse(m));
        glUniformMatrix4fv(model, 1, GL_FALSE, glm::value_ptr(m));
        glUniformMatrix4fv(normal, 1, GL_FALSE, glm::value_ptr(n));
        if (diffuse >= 0) glUniform3fv(diffuse, 1, glm::value_ptr(color));
        if (specular >= 0) glUniform3f(specular, 0.95f, 0.95f, 0.95f);
        if (exponent >= 0) glUniform1f(exponent, 48.0f);
    }
    void setTextures(GLuint diffuseTexture = 0,
                 GLuint specularTexture = 0)
    {
    if (useTextureID >= 0)
    {
        glUniform1i(
            useTextureID,
            diffuseTexture != 0
        );
    }

    if (useSpecularTextureID >= 0)
    {
        glUniform1i(
            useSpecularTextureID,
            specularTexture != 0
        );
    }

    // Diffuse texture on texture unit 0.
    glActiveTexture(GL_TEXTURE0);

    glBindTexture(
        GL_TEXTURE_2D, diffuseTexture
    );

    if (texUnitID >= 0)
    {
        glUniform1i(texUnitID, 0);
    }

    // Specular texture on texture unit 1.
    glActiveTexture(GL_TEXTURE1);

    glBindTexture(
        GL_TEXTURE_2D, specularTexture
    );

    if (specTexUnitID >= 0)
    {
        glUniform1i(specTexUnitID, 1);
    }

    // Restore the default active texture unit.
    glActiveTexture(GL_TEXTURE0);
}
};

GLuint loadTexture(const std::string& filename)
{
    std::cout << "Reading texture map: "
              << filename << std::endl;

    png_image image{};
    image.version = PNG_IMAGE_VERSION;

    if (!png_image_begin_read_from_file(
            &image, filename.c_str()))
    {
        std::cerr << "Unable to read "
                  << filename << ": "
                  << image.message << std::endl;

        png_image_free(&image);
        return 0;
    }

    image.format = PNG_FORMAT_RGB;

    std::vector<unsigned char> pixels(
        PNG_IMAGE_SIZE(image));

    if (!png_image_finish_read(
            &image, nullptr, pixels.data(),
            0, nullptr))
    {
        std::cerr << "Unable to decode "
                  << filename << std::endl;

        png_image_free(&image);
        return 0;
    }

    int pngWidth = static_cast<int>(image.width);
    int pngHeight = static_cast<int>(image.height);

    std::vector<float> texData(
        static_cast<size_t>(pngWidth) *
        pngHeight * 3);

    size_t idx = 0;

    // Flip the image vertically and normalize
    // RGB values from [0,255] to [0,1].
    for (int row = 0; row < pngHeight; ++row)
    {
        for (int col = 0; col < pngWidth; ++col)
        {
            size_t pixelIndex =
                (static_cast<size_t>(
                    pngHeight - row - 1) *
                    pngWidth + col) * 3;

            texData[idx++] =
                pixels[pixelIndex] / 255.0f;

            texData[idx++] =
                pixels[pixelIndex + 1] / 255.0f;

            texData[idx++] =
                pixels[pixelIndex + 2] / 255.0f;
        }
    }

    png_image_free(&image);

    // Create the texture object on the GPU.
    GLuint texID = 0;

    glGenTextures(1, &texID);
    glBindTexture(GL_TEXTURE_2D, texID);

    glTexParameteri(GL_TEXTURE_2D,
                    GL_TEXTURE_WRAP_S, GL_REPEAT);

    glTexParameteri(GL_TEXTURE_2D,
                    GL_TEXTURE_WRAP_T, GL_REPEAT);

    glTexParameteri(GL_TEXTURE_2D,
                    GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glTexParameteri(GL_TEXTURE_2D,
                    GL_TEXTURE_MIN_FILTER, GL_LINEAR);

    // Transfer texture data from CPU to GPU.
    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_RGB,
        pngWidth,
        pngHeight,
        0,
        GL_RGB,
        GL_FLOAT,
        texData.data()
    );

    glBindTexture(GL_TEXTURE_2D, 0);

    std::cout << "Loaded texture: "
              << pngWidth << " x "
              << pngHeight << std::endl;

    return texID;
}

struct RasterSphere {
    glm::vec3 center;
    float radius;
    glm::vec3 color;
};

struct RasterScene {
    glm::vec3 cameraPosition;
    glm::vec3 cameraDirection;
    glm::vec3 lightPosition;

    float focalLength = 1.0f;
    float imagePlaneWidth = 0.5f;

    std::vector<RasterSphere> spheres;
};

glm::vec3 readSceneVec3(
    const nlohmann::json& value)
{
    if (value.is_array())
    {
        return glm::vec3(
            value.at(0).get<float>(),
            value.at(1).get<float>(),
            value.at(2).get<float>()
        );
    }

    glm::vec3 result(0.0f);

    std::istringstream stream(
        value.get<std::string>()
    );

    if (!(stream >> result.x
                 >> result.y
                 >> result.z))
    {
        throw std::runtime_error(
            "Invalid scene vector"
        );
    }

    return result;
}

RasterScene loadRasterScene(
    const std::string& filename)
{
    std::ifstream file(filename);

    if (!file)
    {
        throw std::runtime_error(
            "Cannot open scene: " + filename
        );
    }

    nlohmann::json data;
    file >> data;

    const auto& scene = data.at("scene");
    const auto& cam = scene.at("camera").at(0);
    const auto& light = scene.at("light").at(0);

    RasterScene result;

    result.cameraPosition =
        readSceneVec3(cam.at("position"));

    result.cameraDirection =
        readSceneVec3(cam.at("viewDir"));

    result.focalLength =
        cam.value("focalLength", 1.0f);

    result.imagePlaneWidth =
        cam.value("imagePlaneWidth", 0.5f);

    result.lightPosition =
        readSceneVec3(light.at("position"));

    for (const auto& shape : scene.at("shape"))
    {
        if (shape.value("_type", "") != "sphere")
            continue;

        RasterSphere sphere;

        sphere.center =
            readSceneVec3(shape.at("center"));

        sphere.radius =
            shape.at("radius").get<float>();

        sphere.color = glm::vec3(1.0f);

        std::string shaderName =
            shape.at("shader")
                 .at("_ref")
                 .get<std::string>();

        for (const auto& material :
             scene.at("shader"))
        {
            if (material.value("_name", "")
                == shaderName)
            {
                sphere.color = readSceneVec3(
                    material.at("diffuse")
                );

                break;
            }
        }

        result.spheres.push_back(sphere);
    }

    return result;
}

int main() {
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW\n";
        return EXIT_FAILURE;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
    glfwWindowHint(GLFW_SAMPLES, 0);
    GLFWwindow* window = glfwCreateWindow(600, 600, "CS4212 - GLSL Shaders Lab", nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create GLFW window\n";
        glfwTerminate();
        return EXIT_FAILURE;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(0);
    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) {
        std::cerr << "Failed to initialize GLEW\n";
        glfwDestroyWindow(window);
        glfwTerminate();
        return EXIT_FAILURE;
    }
    glGetError(); // GLEW may generate a harmless GL_INVALID_ENUM on core profiles.

    std::cout << "OpenGL: " << glGetString(GL_VERSION) << '\n';
    std::cout << "GLSL: " << glGetString(GL_SHADING_LANGUAGE_VERSION) << '\n';
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_MULTISAMPLE);
    glDepthFunc(GL_LESS);
    glClearColor(0.14f, 0.17f, 0.22f, 1.0f);

    // Interleaved position + normal, replacing the earlier position + color VBO.
    // Counterclockwise triangle in the XY plane, facing toward +Z (the camera).
    // Original triangle from previous lab.
const std::vector<Vertex> triangleVertices = {
    {-1.65f, -1.4f, 0.0f,
      0.0f, 0.0f, 1.0f,
      0.0f, 0.0f},

    { 1.65f, -1.4f, 0.0f,
      0.0f, 0.0f, 1.0f,
      1.0f, 0.0f},

    { 0.0f, 1.6f, 0.0f,
      0.0f, 0.0f, 1.0f,
      0.5f, 1.0f}
};

// Initialize geometry.
Mesh triangleMesh = createMesh(triangleVertices);
Mesh challengeMesh;
try {
    challengeMesh = createMesh(loadTriangleChallenge("trilist.dat"));
} catch (const std::exception& e) {
    std::cerr << "Triangle challenge unavailable: " << e.what()
              << "\nInitialize the triangleChallenge submodule and rebuild.\n";
}

Mesh squareMesh = createMesh(createSquare());

Mesh atlasMesh = createMesh(createAtlasMesh());

Mesh sphereMesh = createMesh(createSphere());

Mesh unitSphereMesh =
    createMesh(createSphere(1.0f, 64, 128));

RasterScene comparisonScene;

try
{
    comparisonScene =
        loadRasterScene("oneSphere.json");
}
catch (const std::exception& error)
{
    std::cerr << error.what() << std::endl;
    glfwTerminate();
    return EXIT_FAILURE;
}

// Load textures once, outside the rendering loop.
GLuint squareTexture =
    loadTexture("textureMap.png");

GLuint atlasTexture =
    loadTexture("textureAtlas.png");

GLuint earthDiffuseTexture =
    loadTexture("earth_daymap_2k.png");

GLuint earthSpecularTexture =
    loadTexture("earth_specular_map_2k.png");

if (squareTexture == 0)
{
    std::cerr << "Step 4 texture is missing.\n";
}

if (atlasTexture == 0)
{
    std::cerr << "Step 5 texture is missing.\n";
}

if (earthDiffuseTexture == 0 ||
    earthSpecularTexture == 0)
{
    std::cerr << "Bonus textures are missing.\n";
}

for (GLuint texture : {
    earthDiffuseTexture,
    earthSpecularTexture})
{
    if (texture != 0)
    {
        glBindTexture(GL_TEXTURE_2D, texture);

        glTexParameteri(
            GL_TEXTURE_2D,
            GL_TEXTURE_WRAP_S,
            GL_REPEAT
        );

        glTexParameteri(
            GL_TEXTURE_2D,
            GL_TEXTURE_WRAP_T,
            GL_CLAMP_TO_EDGE
        );
    }
}

glBindTexture(GL_TEXTURE_2D, 0);
 

    std::array<ShaderProgram, 3> shaders;
    const std::array<const char*, 3> fragmentFiles = {{
        "fragmentShader_Lambertian.glsl",
        "fragmentShader_BlinnPhong.glsl",
        "fragmentShader_Normal.glsl"
    }};
    for (std::size_t i = 0; i < shaders.size(); ++i) {
        if (!shaders[i].load(fragmentFiles[i])) {
            std::cerr << "Failed to load shaders for " << fragmentFiles[i] << '\n';
           destroyMesh(triangleMesh);
            destroyMesh(challengeMesh);
            destroyMesh(squareMesh);
            destroyMesh(atlasMesh);
            destroyMesh(sphereMesh);

            glDeleteTextures(1, &squareTexture);
            glDeleteTextures(1, &atlasTexture);
            glDeleteTextures(1, &earthDiffuseTexture);
            glDeleteTextures(1, &earthSpecularTexture);

            glfwDestroyWindow(window);
            glfwTerminate();

            return EXIT_SUCCESS;        
        }
    }

    OpenGLCamera camera(glm::vec3(0.0f, 0.0f, 12.0f),
                        glm::vec3(0.0f, 0.0f, -1.0f));
    // 0 = Lambertian
// 1 = Blinn-Phong
// 2 = Normal visualization
// 3 = Textured square
// 4 = Texture atlas
// 5 = Earth sphere

// FBO setup
GLuint fboID, fboTextureID, fboRBOID;

glGenFramebuffers(1, &fboID);
glBindFramebuffer(GL_FRAMEBUFFER, fboID);

// Color texture attachment
glGenTextures(1, &fboTextureID);
glBindTexture(GL_TEXTURE_2D, fboTextureID);

glTexParameteri(GL_TEXTURE_2D,
                GL_TEXTURE_MIN_FILTER, GL_LINEAR);

glTexParameteri(GL_TEXTURE_2D,
                GL_TEXTURE_MAG_FILTER, GL_LINEAR);

glTexParameteri(GL_TEXTURE_2D,
                GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);

glTexParameteri(GL_TEXTURE_2D,
                GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

glFramebufferTexture2D(
    GL_FRAMEBUFFER,
    GL_COLOR_ATTACHMENT0,
    GL_TEXTURE_2D,
    fboTextureID,
    0
);

// Depth renderbuffer
glGenRenderbuffers(1, &fboRBOID);
glBindRenderbuffer(GL_RENDERBUFFER, fboRBOID);

glFramebufferRenderbuffer(
    GL_FRAMEBUFFER,
    GL_DEPTH_STENCIL_ATTACHMENT,
    GL_RENDERBUFFER,
    fboRBOID
);

glBindRenderbuffer(GL_RENDERBUFFER, 0);
glBindFramebuffer(GL_FRAMEBUFFER, 0);
glBindTexture(GL_TEXTURE_2D, 0);

int fboWidth = 0;
int fboHeight = 0;

// Screen-filling quad
GLuint screenQuadVBO, screenQuadVAO;

std::vector<float> screenQuadVertices = {
    // Position         Texture coordinates
    -1.0f,  1.0f,       0.0f, 1.0f,
    -1.0f, -1.0f,       0.0f, 0.0f,
     1.0f,  1.0f,       1.0f, 1.0f,
     1.0f, -1.0f,       1.0f, 0.0f
};

glGenBuffers(1, &screenQuadVBO);
glBindBuffer(GL_ARRAY_BUFFER, screenQuadVBO);

glBufferData(
    GL_ARRAY_BUFFER,
    screenQuadVertices.size() * sizeof(float),
    screenQuadVertices.data(),
    GL_STATIC_DRAW
);

glGenVertexArrays(1, &screenQuadVAO);
glBindVertexArray(screenQuadVAO);

glBindBuffer(GL_ARRAY_BUFFER, screenQuadVBO);

glEnableVertexAttribArray(0);

glVertexAttribPointer(
    0, 2, GL_FLOAT, GL_FALSE,
    4 * sizeof(float),
    nullptr
);

glEnableVertexAttribArray(1);

glVertexAttribPointer(
    1, 2, GL_FLOAT, GL_FALSE,
    4 * sizeof(float),
    reinterpret_cast<void*>(2 * sizeof(float))
);

glBindVertexArray(0);
glBindBuffer(GL_ARRAY_BUFFER, 0);

// Gamma correction shader
sivelab::GLSLObject gammaShader;

gammaShader.addShader(
    "vertexShader_screenQuad.glsl",
    sivelab::GLSLObject::VERTEX_SHADER
);

gammaShader.addShader(
    "fragmentShader_gammaCorrection.glsl",
    sivelab::GLSLObject::FRAGMENT_SHADER
);

if (gammaShader.createProgram() == 0)
{
    std::cerr << "Failed to create gamma shader\n";
    glfwTerminate();
    return EXIT_FAILURE;
}

GLint gammaTextureID =
    gammaShader.createUniform("fboTexture");

GLint gammaGammaID =
    gammaShader.createUniform("gamma");

float gammaValue = 2.2f;

bool gammaEnabled = true;

bool prevG = false;
bool prevH = false;
bool prevJ = false;

// Gamma correction is handled by our shader.
glDisable(GL_FRAMEBUFFER_SRGB);

    int mode = 3;
    bool usePerspective = false;
    bool showTwoTriangles = true;
    bool animateModel = false;
    float angle = 0.0f;
    float modelScale = 1.0f;
    float offsetX = 0.0f, offsetY = 0.0f;
    double previousTime = glfwGetTime();
    double lastFPSUpdate = glfwGetTime();
    int frameCount = 0;
    bool prevSpace = false, prevR = false, prevB = false;

    std::cout
    << "\nCONTROLS:\n"
    << "1 Lambertian\n"
    << "2 Blinn-Phong\n"
    << "3 Normal visualization\n"
    << "4 Textured square\n"
    << "5 Texture atlas\n"
    << "6 Earth sphere\n"
    << "7 Ray-tracer comparison\n"
    << "8 Creative sphere scene\n"
    << "9 Triangle challenge\n"
    << "B Toggle one/two triangles\n"
    << "O Orthographic | P Perspective\n"
    << "W/A/S/D Move camera\n"
    << "Q/E Move down/up\n"
    << "Arrow keys Translate models\n"
    << "Z/X Scale\n"
    << "SPACE Rotate/pause\n"
    << "G Increase gamma\n"
    << "H Decrease gamma\n"
    << "J Toggle gamma correction\n"
    << "R Reset | ESC Exit\n";

    while (!glfwWindowShouldClose(window)) {
        const double now = glfwGetTime();
        const float dt = glm::clamp(static_cast<float>(now - previousTime), 0.0f, 0.1f);
        previousTime = now;
        glfwPollEvents();
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            glfwSetWindowShouldClose(window, GLFW_TRUE);
        if (glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS) mode = 0;
        if (glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS) mode = 1;
        if (glfwGetKey(window, GLFW_KEY_3) == GLFW_PRESS) mode = 2;
        if (glfwGetKey(window, GLFW_KEY_O) == GLFW_PRESS) usePerspective = false;
        if (glfwGetKey(window, GLFW_KEY_P) == GLFW_PRESS) usePerspective = true;
        if (glfwGetKey(window, GLFW_KEY_4) == GLFW_PRESS) mode = 3;
        if (glfwGetKey(window, GLFW_KEY_5) == GLFW_PRESS) mode = 4;
        if (glfwGetKey(window, GLFW_KEY_6) == GLFW_PRESS) mode = 5;
        if (glfwGetKey(window, GLFW_KEY_7)
    == GLFW_PRESS && mode != 6)
{
    mode = 6;

    camera = OpenGLCamera(
        comparisonScene.cameraPosition,
        comparisonScene.cameraDirection
    );

    usePerspective = true;
    modelScale = 1.0f;
    offsetX = offsetY = 0.0f;
    angle = 0.0f;
    animateModel = false;
}

if (glfwGetKey(window, GLFW_KEY_8)
    == GLFW_PRESS && mode != 7)
{
    mode = 7;

    camera = OpenGLCamera(
        glm::vec3(0.0f, 0.0f, 12.0f),
        glm::vec3(0.0f, 0.0f, -1.0f)
    );

    usePerspective = true;
    modelScale = 1.0f;
    offsetX = offsetY = 0.0f;
    angle = 0.0f;
    animateModel = false;
}

        if (glfwGetKey(window, GLFW_KEY_9) == GLFW_PRESS &&
            mode != 8 && challengeMesh.vertexCount > 0) {
            mode = 8;
            camera = OpenGLCamera(glm::vec3(0,0,12), glm::vec3(0,0,-1));
            usePerspective = true;
            modelScale = 1.0f;
            offsetX = offsetY = angle = 0.0f;
            animateModel = false;
        }

        const bool space = glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS;
        const bool reset = glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS;
        const bool b = glfwGetKey(window, GLFW_KEY_B) == GLFW_PRESS;
        if (space && !prevSpace) animateModel = !animateModel;
        if (b && !prevB) showTwoTriangles = !showTwoTriangles;
        if (reset && !prevR) {
            camera = OpenGLCamera(glm::vec3(0.0f, 0.0f, 12.0f),
                                  glm::vec3(0.0f, 0.0f, -1.0f));
            angle = 0.0f;
            modelScale = 1.0f;
            offsetX = offsetY = 0.0f;
            animateModel = false;
            usePerspective = false;
            showTwoTriangles = true;
        }
        prevSpace = space;
        prevR = reset;
        // Reset comparison mode to its original scene.
        if (reset && mode == 6)
        {
            camera = OpenGLCamera(
                comparisonScene.cameraPosition,
                comparisonScene.cameraDirection
            );
            usePerspective = true;
        }
        prevB = b;

        // Gamma correction controls
const bool g =
    glfwGetKey(window, GLFW_KEY_G) == GLFW_PRESS;

const bool h =
    glfwGetKey(window, GLFW_KEY_H) == GLFW_PRESS;

const bool j =
    glfwGetKey(window, GLFW_KEY_J) == GLFW_PRESS;

if (g && !prevG)
{
    gammaValue = glm::min(5.0f, gammaValue * 1.1f);
    std::cout << "Gamma: " << gammaValue << std::endl;
}

if (h && !prevH)
{
    gammaValue = glm::max(0.1f, gammaValue / 1.1f);
    std::cout << "Gamma: " << gammaValue << std::endl;
}

if (j && !prevJ)
{
    gammaEnabled = !gammaEnabled;

    std::cout << "Gamma correction: "
              << (gammaEnabled ? "On" : "Off")
              << std::endl;
}

prevG = g;
prevH = h;
prevJ = j;

        const float cameraStep = 5.0f * dt;
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) camera.moveForward(cameraStep);
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) camera.moveForward(-cameraStep);
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) camera.moveRight(-cameraStep);
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) camera.moveRight(cameraStep);
        if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS) camera.moveUp(-cameraStep);
        if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS) camera.moveUp(cameraStep);
        const float moveStep = 3.0f * dt;
        if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS) offsetX -= moveStep;
        if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) offsetX += moveStep;
        if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS) offsetY -= moveStep;
        if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS) offsetY += moveStep;
        if (glfwGetKey(window, GLFW_KEY_Z) == GLFW_PRESS)
            modelScale = glm::max(0.1f, modelScale - dt);
        if (glfwGetKey(window, GLFW_KEY_X) == GLFW_PRESS)
            modelScale = glm::min(4.0f, modelScale + dt);
        if (animateModel) angle += glm::radians(35.0f) * dt;

        int width = 0, height = 0;

glfwGetFramebufferSize(window, &width, &height);

if (width <= 0 || height <= 0)
    continue;

// PASS 1: Render scene to the FBO
glBindFramebuffer(GL_FRAMEBUFFER, fboID);

// Allocate or resize the framebuffer attachments.
if (width != fboWidth || height != fboHeight)
{
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, fboTextureID);

    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_RGB8,
        width,
        height,
        0,
        GL_RGB,
        GL_UNSIGNED_BYTE,
        nullptr
    );

    glBindTexture(GL_TEXTURE_2D, 0);

    glBindRenderbuffer(GL_RENDERBUFFER, fboRBOID);

    glRenderbufferStorage(
        GL_RENDERBUFFER,
        GL_DEPTH24_STENCIL8,
        width,
        height
    );

    glBindRenderbuffer(GL_RENDERBUFFER, 0);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER)
        != GL_FRAMEBUFFER_COMPLETE)
    {
        std::cerr << "Framebuffer is not complete!"
                  << std::endl;

        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        break;
    }

    fboWidth = width;
    fboHeight = height;
}

glEnable(GL_DEPTH_TEST);
glViewport(0, 0, width, height);

        const float aspect = static_cast<float>(width) / static_cast<float>(height);
        const glm::mat4 view = camera.viewMatrix();
       glm::mat4 projection = usePerspective
    ? camera.perspectiveMatrix(aspect)
    : camera.orthographicMatrix(aspect);

glm::vec4 lightWorld(
    -3.0f, 5.0f, 10.0f, 1.0f
);

if (mode == 6)
{
    float planeHeight =
        comparisonScene.imagePlaneWidth
        / aspect;

    float fovY = 2.0f * std::atan(
        planeHeight /
        (2.0f * comparisonScene.focalLength)
    );

    if (usePerspective)
    {
        projection = glm::perspective(
            fovY,
            aspect,
            0.1f,
            100.0f
        );
    }

    lightWorld = glm::vec4(
        comparisonScene.lightPosition,
        1.0f
    );

    glClearColor(0.05f, 0.07f, 0.12f, 1.0f);
}
else
{
    glClearColor(0.14f, 0.17f, 0.22f, 1.0f);
}

       glClear(
    GL_COLOR_BUFFER_BIT |
    GL_DEPTH_BUFFER_BIT
);

// Textured objects all use Blinn-Phong.
int shaderIndex = mode < 3 ? mode : 1;

if (mode == 6)
{
    shaderIndex = 0; // Lambertian
}

ShaderProgram& shader =
    shaders[static_cast<size_t>(shaderIndex)];

shader.setFrame(
    projection,
    view,
    camera.position(),
    lightWorld
);

// General-purpose mesh drawing function.
auto drawMesh = [&](
    const Mesh& mesh,
    const glm::vec3& translation,
    const glm::vec3& color,
    GLuint diffuseTexture,
    GLuint specularTexture,
    float baseRotation)
{
    glm::mat4 model(1.0f);

    model = glm::translate(
        model,
        translation +
        glm::vec3(offsetX, offsetY, 0.0f)
    );

    model = glm::rotate(
        model,
        angle + baseRotation,
        glm::vec3(0.0f, 1.0f, 0.0f)
    );

    model = glm::scale(
        model,
        glm::vec3(modelScale)
    );

    shader.setObject(model, color);

    // Shader is already active.
    shader.setTextures(
        diffuseTexture,
        specularTexture
    );

    glBindVertexArray(mesh.vao);

    glDrawArrays(
        GL_TRIANGLES,
        0,
        mesh.vertexCount
    );

    glBindVertexArray(0);
};

// Previous lab shader demonstrations.
if (mode < 3)
{
    if (showTwoTriangles)
    {
        drawMesh(
            triangleMesh,
            glm::vec3(-2.0f, 1.0f, 4.0f),
            glm::vec3(0.12f, 0.35f, 1.0f),
            0, 0, 0.0f
        );

        drawMesh(
            triangleMesh,
            glm::vec3(2.0f, -1.0f, 4.0f),
            glm::vec3(1.0f, 0.12f, 0.12f),
            0, 0, 0.0f
        );
    }
    else
    {
        drawMesh(
            triangleMesh,
            glm::vec3(0.0f, 0.0f, 4.0f),
            glm::vec3(0.15f, 0.62f, 1.0f),
            0, 0, 0.0f
        );
    }
}

// Step 4: Textured square.
else if (mode == 3)
{
    drawMesh(
        squareMesh,
        glm::vec3(0.0f, 0.0f, 4.0f),
        glm::vec3(1.0f),
        squareTexture,
        0,
        0.0f
    );
}

// Step 5: Two faces using a texture atlas.
else if (mode == 4)
{
    // Illuminate both perpendicular faces.
    if (shader.light >= 0)
    {
        glUniform4f(
            shader.light,
            6.0f, 5.0f, 10.0f, 1.0f
        );
    }

    drawMesh(
        atlasMesh,
        glm::vec3(0.0f, 0.0f, 2.0f),
        glm::vec3(1.0f),
        atlasTexture,
        0,
        glm::radians(-35.0f)
    );
}

// Bonus: Earth sphere.
else if (mode == 5)
{
    drawMesh(
        sphereMesh,
        glm::vec3(0.0f, 0.0f, 2.0f),
        glm::vec3(1.0f),
        earthDiffuseTexture,
        earthSpecularTexture,
        0.0f
    );
}

// Silver: JSON ray-tracer comparison.
else if (mode == 6)
{
    for (const RasterSphere& sphere :
         comparisonScene.spheres)
    {
        glm::mat4 model(1.0f);

        model = glm::translate(
            model,
            sphere.center +
            glm::vec3(offsetX, offsetY, 0.0f)
        );

        model = glm::scale(
            model,
            glm::vec3(
                sphere.radius * modelScale
            )
        );

        shader.setObject(model, sphere.color);
        shader.setTextures(0, 0);

        glBindVertexArray(unitSphereMesh.vao);

        glDrawArrays(
            GL_TRIANGLES,
            0,
            unitSphereMesh.vertexCount
        );

        glBindVertexArray(0);
    }
}

// Silver: Creative orbital sphere scene.
else if (mode == 7)
{
    // Central sphere.
    drawMesh(
        sphereMesh,
        glm::vec3(0.0f, 0.0f, 0.0f),
        glm::vec3(0.95f, 0.55f, 0.08f),
        0, 0, 0.0f
    );

    constexpr int sphereCount = 12;
    constexpr float orbitRadius = 4.5f;
    constexpr float PI = 3.14159265f;

    for (int i = 0; i < sphereCount; ++i)
    {
        float theta =
            2.0f * PI * i / sphereCount
            + angle;

        glm::vec3 position(
            orbitRadius * std::cos(theta),
            1.1f * std::sin(2.0f * theta),
            orbitRadius * std::sin(theta)
        );

        glm::vec3 color(
            0.55f + 0.4f * std::cos(theta),
            0.55f + 0.4f *
                std::cos(theta + 2.094f),
            0.55f + 0.4f *
                std::cos(theta + 4.189f)
        );

        glm::mat4 model(1.0f);

        model = glm::translate(
            model,
            position +
            glm::vec3(offsetX, offsetY, 0.0f)
        );

        model = glm::scale(
            model,
            glm::vec3(0.6f * modelScale)
        );

        shader.setObject(model, color);
        shader.setTextures(0, 0);

        glBindVertexArray(unitSphereMesh.vao);

        glDrawArrays(
            GL_TRIANGLES,
            0,
            unitSphereMesh.vertexCount
        );

        glBindVertexArray(0);
    }
}

else if (mode == 8)
{
    drawMesh(challengeMesh, glm::vec3(0.0f),
             glm::vec3(0.65f, 0.78f, 0.95f), 0, 0, 0.0f);
}

// Unbind textures after rendering.
glActiveTexture(GL_TEXTURE1);
glBindTexture(GL_TEXTURE_2D, 0);

glActiveTexture(GL_TEXTURE0);
glBindTexture(GL_TEXTURE_2D, 0);

shader.shader.deactivate();

// PASS 2: Render FBO texture to the back buffer
glBindFramebuffer(GL_FRAMEBUFFER, 0);

glViewport(0, 0, width, height);

glClear(GL_COLOR_BUFFER_BIT);

glDisable(GL_DEPTH_TEST);

gammaShader.activate();

// Bind the rendered scene texture.
glActiveTexture(GL_TEXTURE0);
glBindTexture(GL_TEXTURE_2D, fboTextureID);

glUniform1i(gammaTextureID, 0);

// Gamma of 1.0 leaves the colors unchanged.
glUniform1f(
    gammaGammaID,
    gammaEnabled ? gammaValue : 1.0f
);

// Draw the screen-filling quad.
glBindVertexArray(screenQuadVAO);

glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

glBindVertexArray(0);
glBindTexture(GL_TEXTURE_2D, 0);

gammaShader.deactivate();

glfwSwapBuffers(window);

if (mode == 8)
{
    frameCount++;

    double currentTime = glfwGetTime();
    double elapsed = currentTime - lastFPSUpdate;

    if (elapsed >= 1.0)
    {
        double fps = frameCount / elapsed;
        double frameTime = 1000.0 / fps;

        std::cout << "Resolution: " << width << "x" << height
                  << " | FPS: " << fps
                  << " | Render time: " << frameTime
                  << " ms" << std::endl;

        frameCount = 0;
        lastFPSUpdate = currentTime;
    }
}
else
{
    frameCount = 0;
    lastFPSUpdate = glfwGetTime();
}
}
frameCount++;

double currentTime = glfwGetTime();
double elapsed = currentTime - lastFPSUpdate;

if (elapsed >= 1.0)
{
    double fps = frameCount / elapsed;
    double frameTime = 1000.0 / fps;

    std::cout << "FPS: " << fps
              << " | Frame time: " << frameTime
              << " ms" << std::endl;

    frameCount = 0;
    lastFPSUpdate = currentTime;
}


// Release FBO and screen quad resources.
glDeleteFramebuffers(1, &fboID);
glDeleteTextures(1, &fboTextureID);
glDeleteRenderbuffers(1, &fboRBOID);
glDeleteBuffers(1, &screenQuadVBO);
glDeleteVertexArrays(1, &screenQuadVAO);

// Release all mesh resources.
destroyMesh(triangleMesh);
            destroyMesh(challengeMesh);
destroyMesh(squareMesh);
destroyMesh(atlasMesh);
destroyMesh(sphereMesh);
destroyMesh(unitSphereMesh);

// Release all texture objects.
glDeleteTextures(1, &squareTexture);
glDeleteTextures(1, &atlasTexture);
glDeleteTextures(1, &earthDiffuseTexture);
glDeleteTextures(1, &earthSpecularTexture);

// Destroy the OpenGL context.
glfwDestroyWindow(window);
glfwTerminate();

return EXIT_SUCCESS;

}
