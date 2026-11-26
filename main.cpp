#include <glad/gl.h>
#include <GLFW/glfw3.h>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <cmath>
#include <cstdio>
#include <iostream>
#include <string>

#ifndef ASSET_DIR
#define ASSET_DIR "assets"
#endif

int gWidth = 800, gHeight = 600;

glm::vec3 camPos   = glm::vec3(0.0f, 0.0f, 3.0f);
glm::vec3 camFront = glm::vec3(0.0f, 0.0f, -1.0f);
glm::vec3 camUp    = glm::vec3(0.0f, 1.0f, 0.0f);

float yaw   = -90.0f;
float pitch =   0.0f;
float lastX = 400.0f;
float lastY = 300.0f;
bool firstMouse = true;
float fov = 45.0f;

bool invertY = false;
bool iPressedLast = false;
bool pPressedLast = false;
bool rPressedLast = false;

bool gWireframe = false;

float ambientStrength = 0.1f;
glm::vec3 lightBase(1.2f, 1.0f, 2.0f);
bool lightOrbit = false;
bool useMax = true;
bool rightNormal = true;
bool stretchedCube = false;
bool gouraud = false;
bool frozen = false;
bool showLamp = true;
bool directional = false;
bool colorLight = false;
bool twoLights = false;

unsigned int loadTexture(const char* path) {
    unsigned int id;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    stbi_set_flip_vertically_on_load(true);

    int w, h, n;
    unsigned char* data = stbi_load(path, &w, &h, &n, 0);
    if (data) {
        GLenum fmt = (n == 4) ? GL_RGBA : GL_RGB;
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, fmt, w, h, 0, fmt, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
        std::cout << path << " " << w << "x" << h
                  << " арна: " << n << std::endl;
    } else {
        std::cerr << "Сурет жүктелмеді: " << path << std::endl;
    }
    stbi_image_free(data);
    return id;
}

void updateFront() {
    glm::vec3 dir;
    dir.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
    dir.y = sin(glm::radians(pitch));
    dir.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
    camFront = glm::normalize(dir);
}

void framebuffer_size_callback(GLFWwindow*, int width, int height) {
    gWidth = width;
    gHeight = height;
    glViewport(0, 0, width, height);
}

void mouse_callback(GLFWwindow* window, double xpos, double ypos) {
    if (firstMouse) {
        lastX = (float)xpos;
        lastY = (float)ypos;
        firstMouse = false;
    }

    float xoffset = (float)xpos - lastX;
    float yoffset = lastY - (float)ypos;
    if (invertY) yoffset = -yoffset;
    lastX = (float)xpos;
    lastY = (float)ypos;

    const float sensitivity = 0.1f;
    yaw   += xoffset * sensitivity;
    pitch += yoffset * sensitivity;

    if (pitch > 89.0f) pitch = 89.0f;
    if (pitch < -89.0f) pitch = -89.0f;

    if (yaw > 360.0f) yaw -= 360.0f;
    if (yaw < -360.0f) yaw += 360.0f;

    updateFront();
}

void scroll_callback(GLFWwindow* window, double xoffset, double yoffset) {
    fov -= (float)yoffset;
    if (fov < 1.0f) fov = 1.0f;
    if (fov > 90.0f) fov = 90.0f;
}

void key_callback(GLFWwindow* window, int key, int, int action, int) {
    if (action != GLFW_PRESS) return;
    if (key == GLFW_KEY_ESCAPE) glfwSetWindowShouldClose(window, true);
    if (key == GLFW_KEY_TAB) {
        gWireframe = !gWireframe;
        glPolygonMode(GL_FRONT_AND_BACK, gWireframe ? GL_LINE : GL_FILL);
    }
    if (key == GLFW_KEY_1) { lightBase = glm::vec3(1.2f, 1.0f, 2.0f); lightOrbit = false; }
    if (key == GLFW_KEY_2) { lightBase = glm::vec3(0.0f, 0.0f, 1.2f); lightOrbit = false; }
    if (key == GLFW_KEY_3) { lightBase = glm::vec3(0.0f, 0.0f, 0.8f); lightOrbit = false; }
    if (key == GLFW_KEY_M) lightOrbit = !lightOrbit;
    if (key == GLFW_KEY_X) useMax = !useMax;
    if (key == GLFW_KEY_N) rightNormal = !rightNormal;
    if (key == GLFW_KEY_T) stretchedCube = !stretchedCube;
    if (key == GLFW_KEY_G) gouraud = !gouraud;
    if (key == GLFW_KEY_Z) frozen = !frozen;
    if (key == GLFW_KEY_V) showLamp = !showLamp;
    if (key == GLFW_KEY_J) directional = !directional;
    if (key == GLFW_KEY_C) colorLight = !colorLight;
    if (key == GLFW_KEY_H) twoLights = !twoLights;
}

void printState() {
    std::printf("camPos   = (%.2f, %.2f, %.2f)\n", camPos.x, camPos.y, camPos.z);
    std::printf("camFront = (%.2f, %.2f, %.2f)\n", camFront.x, camFront.y, camFront.z);
    std::printf("yaw = %.1f   pitch = %.1f   fov = %.1f\n", yaw, pitch, fov);
    std::printf("ambient = %.2f   max = %s   normal = %s   %s\n", ambientStrength,
                useMax ? "on" : "off", rightNormal ? "transpose(inverse)" : "mat3(model)",
                gouraud ? "Gouraud" : "Phong");
    std::cout << "length = " << glm::length(camFront) << std::endl;
}

void resetCamera() {
    camPos = glm::vec3(0.0f, 0.0f, 3.0f);
    yaw = -90.0f;
    pitch = 0.0f;
    fov = 45.0f;
    firstMouse = true;
    updateFront();
}

void processInput(GLFWwindow* window, float dt) {
    float camSpeed = 2.5f * dt;
    if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) camSpeed *= 2.0f;

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) camPos += camSpeed * camFront;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) camPos -= camSpeed * camFront;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        camPos -= glm::normalize(glm::cross(camFront, camUp)) * camSpeed;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        camPos += glm::normalize(glm::cross(camFront, camUp)) * camSpeed;

    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS)
        camPos += camSpeed * glm::vec3(0.0f, 1.0f, 0.0f);
    if (glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS)
        camPos -= camSpeed * glm::vec3(0.0f, 1.0f, 0.0f);

    if (glm::length(camPos) > 20.0f) camPos = glm::normalize(camPos) * 20.0f;

    if (glfwGetKey(window, GLFW_KEY_O) == GLFW_PRESS) ambientStrength += 0.3f * dt;
    if (glfwGetKey(window, GLFW_KEY_L) == GLFW_PRESS) ambientStrength -= 0.3f * dt;
    if (ambientStrength < 0.0f) ambientStrength = 0.0f;
    if (ambientStrength > 0.5f) ambientStrength = 0.5f;

    bool iNow = glfwGetKey(window, GLFW_KEY_I) == GLFW_PRESS;
    if (iNow && !iPressedLast) invertY = !invertY;
    iPressedLast = iNow;

    bool pNow = glfwGetKey(window, GLFW_KEY_P) == GLFW_PRESS;
    if (pNow && !pPressedLast) printState();
    pPressedLast = pNow;

    bool rNow = glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS;
    if (rNow && !rPressedLast) resetCamera();
    rPressedLast = rNow;
}

const char* lightingSrc = R"(
uniform vec3 lightPos;
uniform vec3 lightColor;
uniform vec3 light2Pos;
uniform vec3 light2Color;
uniform bool twoLights;
uniform bool directional;
uniform vec3 lightDirection;
uniform float ambientStrength;
uniform bool useMax;

vec3 lighting(vec3 norm, vec3 pos) {
    vec3 ambient = ambientStrength * lightColor;

    vec3 lightDir = directional ? normalize(-lightDirection)
                                : normalize(lightPos - pos);
    float d = dot(norm, lightDir);
    if (useMax) d = max(d, 0.0);
    vec3 result = ambient + d * lightColor;

    if (twoLights) {
        float d2 = dot(norm, normalize(light2Pos - pos));
        if (useMax) d2 = max(d2, 0.0);
        result += ambientStrength * light2Color + d2 * light2Color;
    }
    return result;
}
)";

const char* vertexMain = R"(
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec2 aTexCoord;
layout (location = 2) in vec3 aNormal;

out vec3 FragPos;
out vec3 Normal;
out vec2 vTexCoord;
out vec3 LightResult;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform mat3 normalMatrix;

void main() {
    FragPos   = vec3(model * vec4(aPos, 1.0));
    Normal    = normalMatrix * aNormal;
    vTexCoord = aTexCoord;
    LightResult = lighting(normalize(Normal), FragPos);
    gl_Position = projection * view * vec4(FragPos, 1.0);
}
)";

const char* fragmentMain = R"(
in vec3 FragPos;
in vec3 Normal;
in vec2 vTexCoord;
in vec3 LightResult;

out vec4 FragColor;

uniform sampler2D ourTexture;
uniform bool gouraud;

void main() {
    vec3 light;
    if (gouraud) {
        light = LightResult;
    } else {
        vec3 norm = normalize(Normal);
        light = lighting(norm, FragPos);
    }
    FragColor = vec4(light, 1.0) * texture(ourTexture, vTexCoord);
}
)";

const char* lampVertexSrc = R"(#version 330 core
layout (location = 0) in vec3 aPos;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main() {
    gl_Position = projection * view * model * vec4(aPos, 1.0);
}
)";

const char* lampFragmentSrc = R"(#version 330 core
out vec4 FragColor;

uniform vec3 lampColor;

void main() {
    FragColor = vec4(lampColor, 1.0);
}
)";

unsigned int compileShader(GLenum type, const char* const* parts, int count) {
    unsigned int s = glCreateShader(type);
    glShaderSource(s, count, parts, nullptr);
    glCompileShader(s);
    int ok;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetShaderInfoLog(s, sizeof(log), nullptr, log);
        std::fprintf(stderr, "Шейдер қатесі:\n%s\n", log);
    }
    return s;
}

unsigned int linkProgram(unsigned int vs, unsigned int fs) {
    unsigned int prog = glCreateProgram();
    glAttachShader(prog, vs);
    glAttachShader(prog, fs);
    glLinkProgram(prog);
    int ok;
    glGetProgramiv(prog, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetProgramInfoLog(prog, sizeof(log), nullptr, log);
        std::fprintf(stderr, "Байланыстыру қатесі:\n%s\n", log);
    }
    glDeleteShader(vs);
    glDeleteShader(fs);
    return prog;
}

unsigned int createProgram() {
    const char* header = "#version 330 core\n";
    const char* vParts[] = { header, lightingSrc, vertexMain };
    const char* fParts[] = { header, lightingSrc, fragmentMain };
    return linkProgram(compileShader(GL_VERTEX_SHADER, vParts, 3),
                       compileShader(GL_FRAGMENT_SHADER, fParts, 3));
}

unsigned int createLampProgram() {
    return linkProgram(compileShader(GL_VERTEX_SHADER, &lampVertexSrc, 1),
                       compileShader(GL_FRAGMENT_SHADER, &lampFragmentSrc, 1));
}

int main() {
    if (!glfwInit()) {
        std::fprintf(stderr, "GLFW іске қосылмады\n");
        return -1;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_DEPTH_BITS, 24);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
#endif

    GLFWwindow* window = glfwCreateWindow(gWidth, gHeight, "Week 13", nullptr, nullptr);
    if (!window) {
        std::fprintf(stderr, "Терезе ашылмады\n");
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    if (!gladLoadGL(glfwGetProcAddress)) {
        std::fprintf(stderr, "glad жүктелмеді\n");
        return -1;
    }

    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetKeyCallback(window, key_callback);

    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);

    glfwGetFramebufferSize(window, &gWidth, &gHeight);
    glViewport(0, 0, gWidth, gHeight);

    unsigned int shader = createProgram();
    unsigned int lampShader = createLampProgram();

    float vertices[] = {
         0.5f, -0.5f, -0.5f,  0.0f, 0.0f,   0.0f,  0.0f, -1.0f,
        -0.5f, -0.5f, -0.5f,  1.0f, 0.0f,   0.0f,  0.0f, -1.0f,
        -0.5f,  0.5f, -0.5f,  1.0f, 1.0f,   0.0f,  0.0f, -1.0f,
        -0.5f,  0.5f, -0.5f,  1.0f, 1.0f,   0.0f,  0.0f, -1.0f,
         0.5f,  0.5f, -0.5f,  0.0f, 1.0f,   0.0f,  0.0f, -1.0f,
         0.5f, -0.5f, -0.5f,  0.0f, 0.0f,   0.0f,  0.0f, -1.0f,

        -0.5f, -0.5f,  0.5f,  0.0f, 0.0f,   0.0f,  0.0f,  1.0f,
         0.5f, -0.5f,  0.5f,  1.0f, 0.0f,   0.0f,  0.0f,  1.0f,
         0.5f,  0.5f,  0.5f,  1.0f, 1.0f,   0.0f,  0.0f,  1.0f,
         0.5f,  0.5f,  0.5f,  1.0f, 1.0f,   0.0f,  0.0f,  1.0f,
        -0.5f,  0.5f,  0.5f,  0.0f, 1.0f,   0.0f,  0.0f,  1.0f,
        -0.5f, -0.5f,  0.5f,  0.0f, 0.0f,   0.0f,  0.0f,  1.0f,

        -0.5f, -0.5f, -0.5f,  0.0f, 0.0f,  -1.0f,  0.0f,  0.0f,
        -0.5f, -0.5f,  0.5f,  1.0f, 0.0f,  -1.0f,  0.0f,  0.0f,
        -0.5f,  0.5f,  0.5f,  1.0f, 1.0f,  -1.0f,  0.0f,  0.0f,
        -0.5f,  0.5f,  0.5f,  1.0f, 1.0f,  -1.0f,  0.0f,  0.0f,
        -0.5f,  0.5f, -0.5f,  0.0f, 1.0f,  -1.0f,  0.0f,  0.0f,
        -0.5f, -0.5f, -0.5f,  0.0f, 0.0f,  -1.0f,  0.0f,  0.0f,

         0.5f, -0.5f,  0.5f,  0.0f, 0.0f,   1.0f,  0.0f,  0.0f,
         0.5f, -0.5f, -0.5f,  1.0f, 0.0f,   1.0f,  0.0f,  0.0f,
         0.5f,  0.5f, -0.5f,  1.0f, 1.0f,   1.0f,  0.0f,  0.0f,
         0.5f,  0.5f, -0.5f,  1.0f, 1.0f,   1.0f,  0.0f,  0.0f,
         0.5f,  0.5f,  0.5f,  0.0f, 1.0f,   1.0f,  0.0f,  0.0f,
         0.5f, -0.5f,  0.5f,  0.0f, 0.0f,   1.0f,  0.0f,  0.0f,

        -0.5f, -0.5f, -0.5f,  0.0f, 0.0f,   0.0f, -1.0f,  0.0f,
         0.5f, -0.5f, -0.5f,  1.0f, 0.0f,   0.0f, -1.0f,  0.0f,
         0.5f, -0.5f,  0.5f,  1.0f, 1.0f,   0.0f, -1.0f,  0.0f,
         0.5f, -0.5f,  0.5f,  1.0f, 1.0f,   0.0f, -1.0f,  0.0f,
        -0.5f, -0.5f,  0.5f,  0.0f, 1.0f,   0.0f, -1.0f,  0.0f,
        -0.5f, -0.5f, -0.5f,  0.0f, 0.0f,   0.0f, -1.0f,  0.0f,

        -0.5f,  0.5f,  0.5f,  0.0f, 0.0f,   0.0f,  1.0f,  0.0f,
         0.5f,  0.5f,  0.5f,  1.0f, 0.0f,   0.0f,  1.0f,  0.0f,
         0.5f,  0.5f, -0.5f,  1.0f, 1.0f,   0.0f,  1.0f,  0.0f,
         0.5f,  0.5f, -0.5f,  1.0f, 1.0f,   0.0f,  1.0f,  0.0f,
        -0.5f,  0.5f, -0.5f,  0.0f, 1.0f,   0.0f,  1.0f,  0.0f,
        -0.5f,  0.5f,  0.5f,  0.0f, 0.0f,   0.0f,  1.0f,  0.0f,
    };

    unsigned int vao, vbo;
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(5 * sizeof(float)));
    glEnableVertexAttribArray(2);

    glBindVertexArray(0);

    std::string p1 = std::string(ASSET_DIR) + "/container.png";
    unsigned int texture = loadTexture(p1.c_str());

    glUseProgram(shader);
    glUniform1i(glGetUniformLocation(shader, "ourTexture"), 0);
    glUniform3f(glGetUniformLocation(shader, "lightDirection"), -0.2f, -1.0f, -0.3f);

    int locModel     = glGetUniformLocation(shader, "model");
    int locView      = glGetUniformLocation(shader, "view");
    int locProj      = glGetUniformLocation(shader, "projection");
    int locNormalMat = glGetUniformLocation(shader, "normalMatrix");
    int locLightPos  = glGetUniformLocation(shader, "lightPos");
    int locLightCol  = glGetUniformLocation(shader, "lightColor");
    int locLight2Pos = glGetUniformLocation(shader, "light2Pos");
    int locLight2Col = glGetUniformLocation(shader, "light2Color");
    int locTwo       = glGetUniformLocation(shader, "twoLights");
    int locDir       = glGetUniformLocation(shader, "directional");
    int locAmbient   = glGetUniformLocation(shader, "ambientStrength");
    int locUseMax    = glGetUniformLocation(shader, "useMax");
    int locGouraud   = glGetUniformLocation(shader, "gouraud");

    int lampModel = glGetUniformLocation(lampShader, "model");
    int lampView  = glGetUniformLocation(lampShader, "view");
    int lampProj  = glGetUniformLocation(lampShader, "projection");
    int lampColor = glGetUniformLocation(lampShader, "lampColor");

    glEnable(GL_DEPTH_TEST);

    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);

    glm::vec3 cubePositions[] = {
        glm::vec3( 0.0f,  0.0f,  0.0f),
        glm::vec3( 2.0f,  0.5f, -2.0f),
        glm::vec3(-1.8f, -0.3f, -1.0f),
        glm::vec3( 1.2f, -0.8f, -3.5f),
        glm::vec3(-2.2f,  1.0f, -4.0f)
    };

    float lastTime = (float)glfwGetTime();
    float animTime = 0.0f;

    while (!glfwWindowShouldClose(window)) {
        float now = (float)glfwGetTime();
        float dt = now - lastTime;
        lastTime = now;
        if (frozen) animTime = 0.0f;
        else        animTime += dt;

        processInput(window, dt);

        glm::vec3 lightPos = lightBase;
        if (lightOrbit) {
            lightPos = glm::vec3(1.5f * sin(now), 1.0f, 1.5f * cos(now));
        }

        glm::vec3 lightColor(1.0f, 1.0f, 1.0f);
        glm::vec3 light2Color(0.0f);
        glm::vec3 light2Pos(-1.5f, -0.5f, -1.5f);
        if (twoLights) {
            lightColor  = glm::vec3(1.0f, 0.15f, 0.15f);
            light2Color = glm::vec3(0.15f, 0.3f, 1.0f);
        }
        if (colorLight) {
            lightColor = glm::vec3(sin(now * 2.0f) * 0.5f + 0.5f,
                                   sin(now * 0.7f) * 0.5f + 0.5f,
                                   sin(now * 1.3f) * 0.5f + 0.5f);
        }

        char buf[256];
        snprintf(buf, sizeof(buf), "ambient=%.2f | %s | %s%s%s%s%s%s%s%s",
                 ambientStrength,
                 gouraud ? "Gouraud" : "Phong",
                 rightNormal ? "transpose(inverse(model))" : "mat3(model)",
                 useMax ? "" : " | NO max",
                 stretchedCube ? " | stretched" : "",
                 lightOrbit ? " | orbit" : "",
                 frozen ? " | frozen" : "",
                 directional ? " | sun" : "",
                 colorLight ? " | color" : "",
                 twoLights ? " | 2 lights" : "");
        glfwSetWindowTitle(window, buf);

        glClearColor(0.1f, 0.1f, 0.15f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        if (gHeight == 0) gHeight = 1;
        float aspect = (float)gWidth / (float)gHeight;

        glm::mat4 projection = glm::perspective(glm::radians(fov), aspect, 0.1f, 100.0f);
        glm::mat4 view = glm::lookAt(camPos, camPos + camFront, camUp);

        glUseProgram(shader);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, texture);

        glUniformMatrix4fv(locProj, 1, GL_FALSE, glm::value_ptr(projection));
        glUniformMatrix4fv(locView, 1, GL_FALSE, glm::value_ptr(view));
        glUniform3fv(locLightPos, 1, glm::value_ptr(lightPos));
        glUniform3fv(locLightCol, 1, glm::value_ptr(lightColor));
        glUniform3fv(locLight2Pos, 1, glm::value_ptr(light2Pos));
        glUniform3fv(locLight2Col, 1, glm::value_ptr(light2Color));
        glUniform1i(locTwo, twoLights ? 1 : 0);
        glUniform1i(locDir, directional ? 1 : 0);
        glUniform1f(locAmbient, ambientStrength);
        glUniform1i(locUseMax, useMax ? 1 : 0);
        glUniform1i(locGouraud, gouraud ? 1 : 0);

        glBindVertexArray(vao);

        for (int i = 0; i < 5; i++) {
            glm::mat4 model = glm::mat4(1.0f);
            model = glm::translate(model, cubePositions[i]);
            if (i == 0 && stretchedCube) {
                model = glm::scale (model, glm::vec3(1.0f, 2.5f, 1.0f));
                model = glm::rotate(model, glm::radians(45.0f), glm::vec3(0.0f, 0.0f, 1.0f));
            } else {
                model = glm::rotate(model, animTime * (0.5f + i * 0.3f), glm::vec3(0.3f, 1.0f, 0.0f));
            }

            glm::mat3 normalMatrix = rightNormal
                ? glm::transpose(glm::inverse(glm::mat3(model)))
                : glm::mat3(model);

            glUniformMatrix4fv(locModel, 1, GL_FALSE, glm::value_ptr(model));
            glUniformMatrix3fv(locNormalMat, 1, GL_FALSE, glm::value_ptr(normalMatrix));
            glDrawArrays(GL_TRIANGLES, 0, 36);
        }

        if (showLamp && !directional) {
            glUseProgram(lampShader);
            glUniformMatrix4fv(lampProj, 1, GL_FALSE, glm::value_ptr(projection));
            glUniformMatrix4fv(lampView, 1, GL_FALSE, glm::value_ptr(view));

            glm::mat4 lampM = glm::translate(glm::mat4(1.0f), lightPos);
            lampM = glm::scale(lampM, glm::vec3(0.1f));
            glUniformMatrix4fv(lampModel, 1, GL_FALSE, glm::value_ptr(lampM));
            glUniform3fv(lampColor, 1, glm::value_ptr(lightColor));
            glDrawArrays(GL_TRIANGLES, 0, 36);

            if (twoLights) {
                lampM = glm::translate(glm::mat4(1.0f), light2Pos);
                lampM = glm::scale(lampM, glm::vec3(0.1f));
                glUniformMatrix4fv(lampModel, 1, GL_FALSE, glm::value_ptr(lampM));
                glUniform3fv(lampColor, 1, glm::value_ptr(light2Color));
                glDrawArrays(GL_TRIANGLES, 0, 36);
            }
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteTextures(1, &texture);
    glDeleteVertexArrays(1, &vao);
    glDeleteBuffers(1, &vbo);
    glDeleteProgram(shader);
    glDeleteProgram(lampShader);
    glfwTerminate();
    return 0;
}
