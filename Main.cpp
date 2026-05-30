// SISTEMA SOLAR - FELIPE CRUZ //
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include <iostream>
#include <vector>
#include <string>
#include <cmath>
#include <cstdlib>   // srand, rand
#include <algorithm> // std::min

const float PI = 3.14159265359f;
const int   SPHERE_SEGS = 64;

// ============================================================
//  CAMARA ORBITAL
// ============================================================
struct Camera {
    float yaw = 0.0f;
    float pitch = 25.0f;
    float distance = 60.0f;
    glm::vec3 target = glm::vec3(0.0f);
    bool  dragging = false;
    float lastX = 0, lastY = 0;
    const float SENSITIVITY = 0.25f;

    glm::mat4 view() const {
        float py = glm::radians(pitch);
        float ya = glm::radians(yaw);
        glm::vec3 eye = target + distance * glm::vec3(
            cosf(py) * sinf(ya), sinf(py), cosf(py) * cosf(ya));
        return glm::lookAt(eye, target, glm::vec3(0, 1, 0));
    }
    glm::vec3 pos() const {
        float py = glm::radians(pitch);
        float ya = glm::radians(yaw);
        return target + distance * glm::vec3(
            cosf(py) * sinf(ya), sinf(py), cosf(py) * cosf(ya));
    }
} cam;

float fov = 45.0f;
int   winW = 1280, winH = 720;
int   focusTarget = -1;

// ============================================================
//  CALLBACKS
// ============================================================
void mouse_button_cb(GLFWwindow*, int b, int a, int) {
    if (b == GLFW_MOUSE_BUTTON_LEFT) cam.dragging = (a == GLFW_PRESS);
}
void cursor_pos_cb(GLFWwindow*, double x, double y) {
    if (cam.dragging) {
        cam.yaw -= ((float)x - cam.lastX) * cam.SENSITIVITY;
        cam.pitch += ((float)y - cam.lastY) * cam.SENSITIVITY;
        cam.pitch = glm::clamp(cam.pitch, -89.0f, 89.0f);
    }
    cam.lastX = (float)x; cam.lastY = (float)y;
}
void scroll_cb(GLFWwindow*, double, double yo) {
    cam.distance -= (float)yo * cam.distance * 0.08f;
    cam.distance = glm::clamp(cam.distance, 1.0f, 400.0f);
}
void framebuffer_size_cb(GLFWwindow*, int w, int h) {
    winW = w; winH = h; glViewport(0, 0, w, h);
}

// ============================================================
//  GEOMETRIA: ESFERA UV
// ============================================================
struct Mesh { GLuint VAO, VBO, EBO; GLsizei indexCount; };

Mesh buildSphere(int segs) {
    std::vector<float> verts;
    std::vector<unsigned int> idx;
    for (int y = 0; y <= segs; ++y) {
        float yS = (float)y / segs;
        for (int x = 0; x <= segs; ++x) {
            float xS = (float)x / segs;
            float px = cosf(xS * 2 * PI) * sinf(yS * PI);
            float py = cosf(yS * PI);
            float pz = sinf(xS * 2 * PI) * sinf(yS * PI);
            verts.insert(verts.end(), { px,py,pz, xS,yS, px,py,pz });
        }
    }
    for (int y = 0; y < segs; ++y)
        for (int x = 0; x < segs; ++x) {
            int r = segs + 1;
            idx.push_back((y + 1) * r + x);   idx.push_back(y * r + x);     idx.push_back(y * r + x + 1);
            idx.push_back((y + 1) * r + x);   idx.push_back(y * r + x + 1);   idx.push_back((y + 1) * r + x + 1);
        }
    Mesh m;
    glGenVertexArrays(1, &m.VAO); glGenBuffers(1, &m.VBO); glGenBuffers(1, &m.EBO);
    glBindVertexArray(m.VAO);
    glBindBuffer(GL_ARRAY_BUFFER, m.VBO);
    glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(float), verts.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m.EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, idx.size() * sizeof(unsigned int), idx.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);                   glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));   glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(5 * sizeof(float)));   glEnableVertexAttribArray(2);
    m.indexCount = (GLsizei)idx.size();
    return m;
}

// ============================================================
//  GEOMETRIA: DISCO DE ANILLO
// ============================================================
Mesh buildRingDisk(float innerR, float outerR, int segs = 256) {
    std::vector<float> verts;
    std::vector<unsigned int> idx;
    for (int i = 0; i <= segs; ++i) {
        float a = (float)i / segs * 2 * PI;
        float u = (float)i / segs;
        verts.insert(verts.end(), { innerR * cosf(a), 0.f, innerR * sinf(a),  u, 0.f,  0,1,0 });
        verts.insert(verts.end(), { outerR * cosf(a), 0.f, outerR * sinf(a),  u, 1.f,  0,1,0 });
    }
    for (int i = 0; i < segs; ++i) {
        int b = i * 2;
        idx.push_back(b);   idx.push_back(b + 1); idx.push_back(b + 2);
        idx.push_back(b + 1); idx.push_back(b + 3); idx.push_back(b + 2);
    }
    Mesh m;
    glGenVertexArrays(1, &m.VAO); glGenBuffers(1, &m.VBO); glGenBuffers(1, &m.EBO);
    glBindVertexArray(m.VAO);
    glBindBuffer(GL_ARRAY_BUFFER, m.VBO);
    glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(float), verts.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m.EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, idx.size() * sizeof(unsigned int), idx.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);                   glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));   glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(5 * sizeof(float)));   glEnableVertexAttribArray(2);
    m.indexCount = (GLsizei)idx.size();
    return m;
}

// ============================================================
//  GEOMETRIA: CAMPO DE ESTRELLAS
// ============================================================
struct StarField { GLuint VAO, VBO; int count; };

StarField buildStarField(int numStars = 4000, float radius = 500.f) {
    // Cada vértice: posición (vec3) + brillo (float) = 4 floats
    std::vector<float> data;
    data.reserve(numStars * 4);

    srand(42); // semilla fija para reproducibilidad
    auto randf = [] { return (float)rand() / (float)RAND_MAX; };

    for (int i = 0; i < numStars; ++i) {
        // Distribución uniforme en esfera por método de rechazo
        float x, y, z, len;
        do {
            x = randf() * 2.f - 1.f;
            y = randf() * 2.f - 1.f;
            z = randf() * 2.f - 1.f;
            len = sqrtf(x * x + y * y + z * z);
        } while (len < 0.001f || len > 1.f);
        x /= len; y /= len; z /= len; // proyectar a la superficie

        // Brillo no uniforme: más estrellas tenues que brillantes
        float brightness = powf(randf(), 2.0f) * 0.85f + 0.15f;

        data.push_back(x * radius);
        data.push_back(y * radius);
        data.push_back(z * radius);
        data.push_back(brightness);
    }

    StarField sf; sf.count = numStars;
    glGenVertexArrays(1, &sf.VAO); glGenBuffers(1, &sf.VBO);
    glBindVertexArray(sf.VAO);
    glBindBuffer(GL_ARRAY_BUFFER, sf.VBO);
    glBufferData(GL_ARRAY_BUFFER, data.size() * sizeof(float), data.data(), GL_STATIC_DRAW);
    // aPos (location 0)
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    // aBrightness (location 1)
    glVertexAttribPointer(1, 1, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    return sf;
}

// ============================================================
//  TEXTURAS
// ============================================================
GLuint loadTexture(const char* path) {
    GLuint id; glGenTextures(1, &id);
    int w, h, ch;
    stbi_set_flip_vertically_on_load(true);
    unsigned char* data = stbi_load(path, &w, &h, &ch, 0);
    if (data) {
        GLenum fmt = (ch == 4) ? GL_RGBA : GL_RGB;
        glBindTexture(GL_TEXTURE_2D, id);
        glTexImage2D(GL_TEXTURE_2D, 0, fmt, w, h, 0, fmt, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        stbi_image_free(data);
    }
    else {
        std::cerr << "ERROR textura: " << path << std::endl;
        unsigned char px[4] = { 255,0,255,255 };
        glBindTexture(GL_TEXTURE_2D, id);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, px);
    }
    return id;
}

// ============================================================
//  SHADERS
// ============================================================
GLuint compileShader(GLenum type, const char* src) {
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, nullptr); glCompileShader(s);
    GLint ok; glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) { char log[1024]; glGetShaderInfoLog(s, 1024, nullptr, log); std::cerr << log; }
    return s;
}
GLuint buildProgram(const char* vs, const char* fs) {
    GLuint v = compileShader(GL_VERTEX_SHADER, vs);
    GLuint f = compileShader(GL_FRAGMENT_SHADER, fs);
    GLuint p = glCreateProgram();
    glAttachShader(p, v); glAttachShader(p, f); glLinkProgram(p);
    GLint ok; glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) { char log[1024]; glGetProgramInfoLog(p, 1024, nullptr, log); std::cerr << log; }
    glDeleteShader(v); glDeleteShader(f);
    return p;
}

// ---- Shader: Planeta ----
const char* VS_PLANET = R"glsl(
#version 330 core
layout(location=0) in vec3 aPos;
layout(location=1) in vec2 aTex;
layout(location=2) in vec3 aNorm;
out vec2 vTex; out vec3 vNorm; out vec3 vFragPos;
uniform mat4 uModel, uView, uProj;
uniform mat3 uNormalMat;
void main(){
    vec4 world  = uModel * vec4(aPos,1.0);
    vFragPos    = world.xyz;
    vNorm       = normalize(uNormalMat * aNorm);
    vTex        = vec2(aTex.x, 1.0 - aTex.y);
    gl_Position = uProj * uView * world;
}
)glsl";

const char* FS_PLANET = R"glsl(
#version 330 core
in vec2 vTex; in vec3 vNorm; in vec3 vFragPos;
out vec4 FragColor;
uniform sampler2D uTex;
uniform vec3 uLightPos, uViewPos;
uniform float uAmbient;
void main(){
    vec3 col   = texture(uTex, vTex).rgb;
    vec3 norm  = normalize(vNorm);
    vec3 lDir  = normalize(uLightPos - vFragPos);
    float diff = max(dot(norm, lDir), 0.0);
    vec3 hDir  = normalize(lDir + normalize(uViewPos - vFragPos));
    float spec = pow(max(dot(norm,hDir),0.0), 64.0) * 0.3;
    vec3 res   = (uAmbient + (1.0-uAmbient)*(diff+spec)) * col;
    FragColor  = vec4(res, 1.0);
}
)glsl";

// ---- SHADER ANILLO ----
const char* VS_RING = R"glsl(
#version 330 core
layout(location=0) in vec3 aPos;
layout(location=1) in vec2 aTex;
out vec2 vTex;
uniform mat4 uModel, uView, uProj;
void main(){ vTex=vec2(aTex.x, 1.0-aTex.y); gl_Position=uProj*uView*uModel*vec4(aPos,1.0); }
)glsl";

const char* FS_RING = R"glsl(
#version 330 core
in vec2 vTex; out vec4 FragColor;
uniform sampler2D uTex;
uniform float uAlpha;
void main(){
    vec4 c = texture(uTex, vTex);
    FragColor = vec4(c.rgb, c.a * uAlpha);
}
)glsl";

// ---- SHADER ORBITA ----
const char* VS_ORBIT = R"glsl(
#version 330 core
layout(location=0) in vec3 aPos;
uniform mat4 uVP;
void main(){ gl_Position = uVP * vec4(aPos,1.0); }
)glsl";

const char* FS_ORBIT = R"glsl(
#version 330 core
out vec4 FragColor;
uniform vec4 uColor;
void main(){ FragColor = uColor; }
)glsl";

// ---- SHADER ESTRELLAS ----
const char* VS_STARS = R"glsl(
#version 330 core
layout(location=0) in vec3  aPos;
layout(location=1) in float aBrightness;
out float vBrightness;
uniform mat4  uVP;
uniform float uTime;
void main(){
    vBrightness = aBrightness;
    gl_Position = uVP * vec4(aPos, 1.0);

    // Parpadeo suave: cada estrella tiene su propio ritmo basado en su posición
    float twinkle = 0.80 + 0.20 * sin(uTime * 1.8 + aPos.x * 13.7 + aPos.y * 7.3 + aPos.z * 5.1);
    gl_PointSize  = aBrightness * 3.5 * twinkle;
}
)glsl";

const char* FS_STARS = R"glsl(
#version 330 core
in  float vBrightness;
out vec4  FragColor;
void main(){
    // Forma circular suave para el punto
    vec2  coord = gl_PointCoord - vec2(0.5);
    float dist  = length(coord);
    if (dist > 0.5) discard;

    float alpha = smoothstep(0.5, 0.0, dist) * vBrightness;

    // Tinte sutil: la mayoría blancas/azuladas, algunas cálidas
    float tint  = fract(sin(vBrightness * 127.1 + 43.7) * 43758.5);
    vec3  color = mix(vec3(0.82, 0.90, 1.00),   // azul frío
                      vec3(1.00, 0.95, 0.80),    // blanco cálido
                      tint);
    FragColor = vec4(color, alpha);
}
)glsl";

// ============================================================
//  DATOS DE PLANETAS
// ============================================================
struct RingDef { float innerR, outerR, tiltDeg, alpha; };

struct PlanetDef {
    std::string name;
    std::string texFile;
    float radius;
    float orbitRadius;
    float orbitSpeed;
    float selfRotSpeed;
    float axialTilt;
    bool  hasRing = false;
    RingDef ring = {};
};

const std::vector<PlanetDef> PLANETS = {
    { "Mercurio", "mercurio.jpg",  0.35f,  8.0f,  1.607f,  0.017f,   2.0f },
    { "Venus",    "venus.jpg",     0.87f, 12.5f,  1.174f, -0.004f, 177.4f },
    { "Tierra",   "tierra.jpg",    0.92f, 18.0f,  1.000f,  0.410f,  23.4f },
    { "Marte",    "marte.jpg",     0.53f, 24.0f,  0.802f,  0.410f,  25.2f },
    { "Jupiter",  "jupiter.jpg",   2.50f, 36.0f,  0.434f,  1.760f,   3.1f },
    { "Saturno",  "saturno.jpg",   2.10f, 50.0f,  0.323f,  1.630f,  26.7f,
      true, {2.8f, 5.0f, 26.7f, 0.7f} },
    { "Urano",    "urano.jpg",     1.60f, 64.0f,  0.228f, -0.930f,  97.8f,
      true, {2.2f, 3.2f, 97.8f, 0.5f} },
    { "Neptuno",  "neptuno.jpg",   1.55f, 78.0f,  0.182f,  0.970f,  28.3f },
};

const int EARTH_IDX = 2;

// ============================================================
//  LINEA DE ORBITA
// ============================================================
struct OrbitLine { GLuint VAO, VBO; int count; };

OrbitLine buildOrbitLine(float r, int segs = 256) {
    std::vector<float> pts;
    for (int i = 0; i <= segs; ++i) {
        float a = (float)i / segs * 2 * PI;
        pts.push_back(r * cosf(a)); pts.push_back(0.f); pts.push_back(r * sinf(a));
    }
    OrbitLine ol; ol.count = segs + 1;
    glGenVertexArrays(1, &ol.VAO); glGenBuffers(1, &ol.VBO);
    glBindVertexArray(ol.VAO);
    glBindBuffer(GL_ARRAY_BUFFER, ol.VBO);
    glBufferData(GL_ARRAY_BUFFER, pts.size() * sizeof(float), pts.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    return ol;
}

// ============================================================
//  MAIN
// ============================================================
int main() {
    if (!glfwInit()) { std::cerr << "glfwInit fallo\n"; return -1; }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, 4);

    GLFWwindow* win = glfwCreateWindow(winW, winH, "Sistema Solar", nullptr, nullptr);
    if (!win) { std::cerr << "glfwCreateWindow fallo\n"; glfwTerminate(); return -1; }
    glfwMakeContextCurrent(win);
    glfwSwapInterval(1);
    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) { std::cerr << "glewInit fallo\n"; return -1; }

    glfwSetMouseButtonCallback(win, mouse_button_cb);
    glfwSetCursorPosCallback(win, cursor_pos_cb);
    glfwSetScrollCallback(win, scroll_cb);
    glfwSetFramebufferSizeCallback(win, framebuffer_size_cb);
    glfwSetKeyCallback(win, [](GLFWwindow*, int key, int, int action, int) {
        if (action != GLFW_PRESS) return;
        if (key == GLFW_KEY_R) {
            cam.yaw = 0; cam.pitch = 25; cam.distance = 60;
            cam.target = {}; focusTarget = -1;
        }
        if (key == GLFW_KEY_0) focusTarget = -1;
        if (key >= GLFW_KEY_1 && key <= GLFW_KEY_8) focusTarget = key - GLFW_KEY_1;
        });

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_PROGRAM_POINT_SIZE); // necesario para gl_PointSize en el shader

    // ---- Shaders ----
    GLuint progPlanet = buildProgram(VS_PLANET, FS_PLANET);
    GLuint progRing = buildProgram(VS_RING, FS_RING);
    GLuint progOrbit = buildProgram(VS_ORBIT, FS_ORBIT);
    GLuint progStars = buildProgram(VS_STARS, FS_STARS);

    // Uniforms: planeta
    GLint pModel = glGetUniformLocation(progPlanet, "uModel");
    GLint pView = glGetUniformLocation(progPlanet, "uView");
    GLint pProj = glGetUniformLocation(progPlanet, "uProj");
    GLint pNorm = glGetUniformLocation(progPlanet, "uNormalMat");
    GLint pTex = glGetUniformLocation(progPlanet, "uTex");
    GLint pLight = glGetUniformLocation(progPlanet, "uLightPos");
    GLint pVPos = glGetUniformLocation(progPlanet, "uViewPos");
    GLint pAmb = glGetUniformLocation(progPlanet, "uAmbient");

    // Uniforms: anillo
    GLint rModel = glGetUniformLocation(progRing, "uModel");
    GLint rView = glGetUniformLocation(progRing, "uView");
    GLint rProj = glGetUniformLocation(progRing, "uProj");
    GLint rTex = glGetUniformLocation(progRing, "uTex");
    GLint rAlpha = glGetUniformLocation(progRing, "uAlpha");

    // Uniforms: órbita
    GLint oVP = glGetUniformLocation(progOrbit, "uVP");
    GLint oColor = glGetUniformLocation(progOrbit, "uColor");

    // Uniforms: estrellas
    GLint sVP = glGetUniformLocation(progStars, "uVP");
    GLint sTime = glGetUniformLocation(progStars, "uTime");

    // ---- GEOMETRIA  ----
    Mesh sphere = buildSphere(SPHERE_SEGS);
    Mesh saturnRing = buildRingDisk(PLANETS[5].ring.innerR, PLANETS[5].ring.outerR);
    Mesh uranusRing = buildRingDisk(PLANETS[6].ring.innerR, PLANETS[6].ring.outerR);
    StarField stars = buildStarField(4000, 500.f);

    // ---- TEXTURAS ----
    GLuint texSun = loadTexture("sol.jpg");
    GLuint texMoon = loadTexture("luna.jpg");
    GLuint texSaturnRing = loadTexture("anillo_saturno.png");
    GLuint texUranusRing = loadTexture("anillo_urano.png");

    std::vector<GLuint> texPlanets;
    for (auto& p : PLANETS)
        texPlanets.push_back(loadTexture(p.texFile.c_str()));

    // ---- LIENAS DE ORBITA ----
    std::vector<OrbitLine> orbits;
    for (auto& p : PLANETS) orbits.push_back(buildOrbitLine(p.orbitRadius));
    OrbitLine moonOrbitLine = buildOrbitLine(2.2f);

    // ---- ESTADO DE ANIMACION ----
    std::vector<float> orbitAngle(PLANETS.size(), 0.0f);
    std::vector<float> selfRot(PLANETS.size(), 0.0f);
    for (int i = 0; i < (int)PLANETS.size(); ++i)
        orbitAngle[i] = (float)i * (2 * PI / PLANETS.size());
    float moonAngle = 0.0f;

    double prevTime = glfwGetTime();

    // ============================================================
    //  LOOP PRINCIPAL
    // ============================================================
    while (!glfwWindowShouldClose(win)) {
        double now = glfwGetTime();
        float  dt = std::min((float)(now - prevTime), 0.05f); // cap dt
        prevTime = now;

        // ACTUALIZAR ANGULOS
        for (int i = 0; i < (int)PLANETS.size(); ++i) {
            orbitAngle[i] += PLANETS[i].orbitSpeed * dt * 0.25f;
            selfRot[i] += PLANETS[i].selfRotSpeed * dt;
        }
        moonAngle += 2.5f * dt * 0.25f;

        // POSICIONES EN EL MUNDO
        std::vector<glm::vec3> planetPos(PLANETS.size());
        for (int i = 0; i < (int)PLANETS.size(); ++i)
            planetPos[i] = glm::vec3(
                PLANETS[i].orbitRadius * cosf(orbitAngle[i]), 0.f,
                PLANETS[i].orbitRadius * sinf(orbitAngle[i]));

        glm::vec3 earthPos = planetPos[EARTH_IDX];
        glm::vec3 moonPos = earthPos + glm::vec3(
            2.2f * cosf(moonAngle), 0.f, 2.2f * sinf(moonAngle));

        //  FOCO DE CAMARA
        if (focusTarget >= 0 && focusTarget < (int)PLANETS.size()) {
            cam.target = glm::mix(cam.target, planetPos[focusTarget], 5.f * dt);
            cam.distance = glm::mix(cam.distance, PLANETS[focusTarget].radius * 8.f, 3.f * dt);
        }
        else {
            cam.target = glm::mix(cam.target, glm::vec3(0.f), 3.f * dt);
            cam.distance = glm::mix(cam.distance, 60.f, 1.5f * dt);
        }

        // ---- MATRICES DE CAMARA ----
        glm::mat4 view = cam.view();
        glm::mat4 proj = glm::perspective(glm::radians(fov), (float)winW / winH, 0.05f, 1000.f);
        glm::vec3 vpos = cam.pos();
        glm::mat4 VP = proj * view;
        const glm::vec3 sunPos(0.f);

        // ---- RENDER ----
        glClearColor(0.f, 0.f, 0.01f, 1.f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // ============================================================
        //  1. FONDO DE ESTRELLAS
        //     Se dibuja primero, sin escribir en el depth buffer,
        //     y con la parte de traslación de la cámara eliminada
        //     para que parezcan infinitamente lejanas.
        // ============================================================
        glDepthMask(GL_FALSE);
        glUseProgram(progStars);

        // Eliminar traslación: solo rotación de la cámara afecta a las estrellas
        glm::mat4 viewNoTranslation = glm::mat4(glm::mat3(view));
        glm::mat4 VP_stars = proj * viewNoTranslation;

        glUniformMatrix4fv(sVP, 1, GL_FALSE, glm::value_ptr(VP_stars));
        glUniform1f(sTime, (float)now);

        glBindVertexArray(stars.VAO);
        glDrawArrays(GL_POINTS, 0, stars.count);

        glDepthMask(GL_TRUE);
        // ============================================================

        // ---- 2. ORBITAS PLANETARIAS ----
        glUseProgram(progOrbit);
        glUniformMatrix4fv(oVP, 1, GL_FALSE, glm::value_ptr(VP));
        glUniform4f(oColor, 1.f, 1.f, 1.f, 0.07f);
        for (auto& ol : orbits) {
            glBindVertexArray(ol.VAO);
            glDrawArrays(GL_LINE_STRIP, 0, ol.count);
        }

        // ORBITA DE LA LUNA (centrada en la Tierra)
        glm::mat4 moonOrbitMat = glm::translate(glm::mat4(1.f), earthPos);
        glUniformMatrix4fv(oVP, 1, GL_FALSE, glm::value_ptr(VP * moonOrbitMat));
        glUniform4f(oColor, 0.8f, 0.8f, 0.8f, 0.15f);
        glBindVertexArray(moonOrbitLine.VAO);
        glDrawArrays(GL_LINE_STRIP, 0, moonOrbitLine.count);

        // ---- 3. PLANETAS + SOL ----
        glUseProgram(progPlanet);
        glUniformMatrix4fv(pView, 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(pProj, 1, GL_FALSE, glm::value_ptr(proj));
        glUniform3fv(pLight, 1, glm::value_ptr(sunPos));
        glUniform3fv(pVPos, 1, glm::value_ptr(vpos));
        glUniform1i(pTex, 0);
        glActiveTexture(GL_TEXTURE0);
        glBindVertexArray(sphere.VAO);

        // SOL
        glUniform1f(pAmb, 1.0f);
        {
            glm::mat4 mSun = glm::scale(
                glm::rotate(glm::mat4(1.f), (float)now * 0.05f, { 0,1,0 }),
                glm::vec3(3.5f));
            glm::mat3 nm(1.f);
            glUniformMatrix4fv(pModel, 1, GL_FALSE, glm::value_ptr(mSun));
            glUniformMatrix3fv(pNorm, 1, GL_FALSE, glm::value_ptr(nm));
            glBindTexture(GL_TEXTURE_2D, texSun);
            glDrawElements(GL_TRIANGLES, sphere.indexCount, GL_UNSIGNED_INT, 0);
        }

        glUniform1f(pAmb, 0.04f);

        // 8 PLANETAS
        for (int i = 0; i < (int)PLANETS.size(); ++i) {
            auto& pd = PLANETS[i];

            glm::mat4 mP = glm::translate(glm::mat4(1.f), planetPos[i]);
            mP = glm::rotate(mP, glm::radians(pd.axialTilt), { 0.f,0.f,1.f });
            mP = glm::rotate(mP, selfRot[i], { 0.f,1.f,0.f });
            mP = glm::scale(mP, glm::vec3(pd.radius));

            glm::mat3 nm = glm::transpose(glm::inverse(glm::mat3(mP)));
            glUniformMatrix4fv(pModel, 1, GL_FALSE, glm::value_ptr(mP));
            glUniformMatrix3fv(pNorm, 1, GL_FALSE, glm::value_ptr(nm));
            glBindTexture(GL_TEXTURE_2D, texPlanets[i]);
            glDrawElements(GL_TRIANGLES, sphere.indexCount, GL_UNSIGNED_INT, 0);

            // ANILLOS (Saturno idx=5, Urano idx=6)
            if (pd.hasRing) {
                glUseProgram(progRing);
                glUniformMatrix4fv(rView, 1, GL_FALSE, glm::value_ptr(view));
                glUniformMatrix4fv(rProj, 1, GL_FALSE, glm::value_ptr(proj));
                glUniform1i(rTex, 0);
                glUniform1f(rAlpha, pd.ring.alpha);

                glm::mat4 mR = glm::translate(glm::mat4(1.f), planetPos[i]);
                mR = glm::rotate(mR, glm::radians(pd.ring.tiltDeg), { 0.f,0.f,1.f });
                glUniformMatrix4fv(rModel, 1, GL_FALSE, glm::value_ptr(mR));

                Mesh& ringMesh = (i == 5) ? saturnRing : uranusRing;
                GLuint  ringTex = (i == 5) ? texSaturnRing : texUranusRing;
                glBindTexture(GL_TEXTURE_2D, ringTex);
                glDisable(GL_CULL_FACE);
                glBindVertexArray(ringMesh.VAO);
                glDrawElements(GL_TRIANGLES, ringMesh.indexCount, GL_UNSIGNED_INT, 0);
                glEnable(GL_CULL_FACE);

                // Volver al shader de planeta
                glUseProgram(progPlanet);
                glUniformMatrix4fv(pView, 1, GL_FALSE, glm::value_ptr(view));
                glUniformMatrix4fv(pProj, 1, GL_FALSE, glm::value_ptr(proj));
                glUniform1i(pTex, 0);
                glActiveTexture(GL_TEXTURE0);
                glBindVertexArray(sphere.VAO);
            }
        }

        // LUNA
        {
            glm::mat4 mM = glm::translate(glm::mat4(1.f), moonPos);
            mM = glm::scale(mM, glm::vec3(0.25f));
            glm::mat3 nm = glm::transpose(glm::inverse(glm::mat3(mM)));
            glUniformMatrix4fv(pModel, 1, GL_FALSE, glm::value_ptr(mM));
            glUniformMatrix3fv(pNorm, 1, GL_FALSE, glm::value_ptr(nm));
            glBindTexture(GL_TEXTURE_2D, texMoon);
            glDrawElements(GL_TRIANGLES, sphere.indexCount, GL_UNSIGNED_INT, 0);
        }

        glfwSwapBuffers(win);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}