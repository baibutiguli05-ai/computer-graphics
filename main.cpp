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

bool gOrbit = false;
bool gWireframe = false;

unsigned int texture = 0;
std::string texPath;

GLint wrapMode = GL_REPEAT;
bool magNearest = false;
bool minMipmap = true;
bool badMag = false;
bool genMipmap = true;
bool anisoOn = false;
float maxAniso = 1.0f;

float uvScale = 1.0f;
bool tintOn = false;
bool flowOn = false;
bool floorOn = false;

const char* wrapName(GLint m) {
    switch (m) {
        case GL_REPEAT: return "REPEAT";
        case GL_MIRRORED_REPEAT: return "MIRRORED_REPEAT";
        case GL_CLAMP_TO_EDGE: return "CLAMP_TO_EDGE";
        case GL_CLAMP_TO_BORDER: return "CLAMP_TO_BORDER";
    }
    return "?";
}

void applyTextureParams() {
    glBindTexture(GL_TEXTURE_2D, texture);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrapMode);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrapMode);
    float border[] = { 1.0f, 0.0f, 0.0f, 1.0f };
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, border);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
                    minMipmap ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);

    if (badMag) {
        while (glGetError() != GL_NO_ERROR) {}
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        GLenum err = glGetError();
        std::printf("MAG = GL_LINEAR_MIPMAP_LINEAR -> glGetError() = 0x%04X%s\n",
                    err, err == GL_INVALID_ENUM ? " (GL_INVALID_ENUM)" : "");
    } else {
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, magNearest ? GL_NEAREST : GL_LINEAR);
    }

    if (GLAD_GL_EXT_texture_filter_anisotropic || GLAD_GL_ARB_texture_filter_anisotropic)
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY, anisoOn ? maxAniso : 1.0f);
}

unsigned int loadTexture(const char* path, bool mipmap) {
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
        if (mipmap) glGenerateMipmap(GL_TEXTURE_2D);
        std::cout << path << " " << w << "x" << h
                  << " арна: " << n << std::endl;
    } else {
        std::cerr << "Сурет жүктелмеді: " << path << std::endl;
    }
    stbi_image_free(data);
    return id;
}

void reloadTexture() {
    glDeleteTextures(1, &texture);
    texture = loadTexture(texPath.c_str(), genMipmap);
    applyTextureParams();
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
    if (key == GLFW_KEY_O) gOrbit = !gOrbit;
    if (key == GLFW_KEY_TAB) {
        gWireframe = !gWireframe;
        glPolygonMode(GL_FRONT_AND_BACK, gWireframe ? GL_LINE : GL_FILL);
    }

    bool texChanged = true;
    if      (key == GLFW_KEY_1) wrapMode = GL_REPEAT;
    else if (key == GLFW_KEY_2) wrapMode = GL_MIRRORED_REPEAT;
    else if (key == GLFW_KEY_3) wrapMode = GL_CLAMP_TO_EDGE;
    else if (key == GLFW_KEY_4) wrapMode = GL_CLAMP_TO_BORDER;
    else if (key == GLFW_KEY_N) magNearest = !magNearest;
    else if (key == GLFW_KEY_M) minMipmap = !minMipmap;
    else if (key == GLFW_KEY_B) badMag = !badMag;
    else if (key == GLFW_KEY_X) anisoOn = !anisoOn;
    else texChanged = false;
    if (texChanged) applyTextureParams();

    if (key == GLFW_KEY_K) {
        genMipmap = !genMipmap;
        reloadTexture();
    }
    if (key == GLFW_KEY_T) tintOn = !tintOn;
    if (key == GLFW_KEY_F) flowOn = !flowOn;
    if (key == GLFW_KEY_L) floorOn = !floorOn;
}

void printState() {
    std::printf("camPos   = (%.2f, %.2f, %.2f)\n", camPos.x, camPos.y, camPos.z);
    std::printf("camFront = (%.2f, %.2f, %.2f)\n", camFront.x, camFront.y, camFront.z);
    std::printf("yaw = %.1f   pitch = %.1f   fov = %.1f\n", yaw, pitch, fov);
    std::printf("wrap = %s   MAG = %s   MIN = %s   mipmaps = %s   uvScale = %.2f\n",
                wrapName(wrapMode), badMag ? "LINEAR_MIPMAP_LINEAR (!)" : (magNearest ? "NEAREST" : "LINEAR"),
                minMipmap ? "LINEAR_MIPMAP_LINEAR" : "LINEAR", genMipmap ? "on" : "off", uvScale);
    std::cout << "length = " << glm::length(camFront) << std::endl;
}

void resetCamera() {
    camPos = glm::vec3(0.0f, 0.0f, 3.0f);
    yaw = -90.0f;
    pitch = 0.0f;
    fov = 45.0f;
    uvScale = 1.0f;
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

    if (glfwGetKey(window, GLFW_KEY_RIGHT_BRACKET) == GLFW_PRESS) uvScale += 2.0f * dt;
    if (glfwGetKey(window, GLFW_KEY_LEFT_BRACKET) == GLFW_PRESS)  uvScale -= 2.0f * dt;
    if (uvScale < 0.5f) uvScale = 0.5f;
    if (uvScale > 8.0f) uvScale = 8.0f;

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

const char* vertexSrc = R"(#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec2 aTexCoord;

out vec2 vTexCoord;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main() {
    gl_Position = projection * view * model * vec4(aPos, 1.0);
    vTexCoord = aTexCoord;
}
)";

const char* fragmentSrc = R"(#version 330 core
in vec2 vTexCoord;
out vec4 FragColor;

uniform sampler2D ourTexture;
uniform float uvScale;
uniform vec3 tint;
uniform float time;

void main() {
    vec2 uv = vTexCoord * uvScale + vec2(0.0, time * 0.1);
    FragColor = texture(ourTexture, uv) * vec4(tint, 1.0);
}
)";

unsigned int compileShader(GLenum type, const char* src) {
    unsigned int s = glCreateShader(type);
    glShaderSource(s, 1, &src, nullptr);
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

unsigned int createProgram() {
    unsigned int vs = compileShader(GL_VERTEX_SHADER, vertexSrc);
    unsigned int fs = compileShader(GL_FRAGMENT_SHADER, fragmentSrc);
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

int main(int argc, char** argv) {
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

    GLFWwindow* window = glfwCreateWindow(gWidth, gHeight, "Week 11", nullptr, nullptr);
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

    unsigned int program = createProgram();

    float vertices[] = {
         0.5f, -0.5f, -0.5f,  0.0f, 0.0f,
        -0.5f, -0.5f, -0.5f,  1.0f, 0.0f,
        -0.5f,  0.5f, -0.5f,  1.0f, 1.0f,
        -0.5f,  0.5f, -0.5f,  1.0f, 1.0f,
         0.5f,  0.5f, -0.5f,  0.0f, 1.0f,
         0.5f, -0.5f, -0.5f,  0.0f, 0.0f,

        -0.5f, -0.5f,  0.5f,  0.0f, 0.0f,
         0.5f, -0.5f,  0.5f,  1.0f, 0.0f,
         0.5f,  0.5f,  0.5f,  1.0f, 1.0f,
         0.5f,  0.5f,  0.5f,  1.0f, 1.0f,
        -0.5f,  0.5f,  0.5f,  0.0f, 1.0f,
        -0.5f, -0.5f,  0.5f,  0.0f, 0.0f,

        -0.5f, -0.5f, -0.5f,  0.0f, 0.0f,
        -0.5f, -0.5f,  0.5f,  1.0f, 0.0f,
        -0.5f,  0.5f,  0.5f,  1.0f, 1.0f,
        -0.5f,  0.5f,  0.5f,  1.0f, 1.0f,
        -0.5f,  0.5f, -0.5f,  0.0f, 1.0f,
        -0.5f, -0.5f, -0.5f,  0.0f, 0.0f,

         0.5f, -0.5f,  0.5f,  0.0f, 0.0f,
         0.5f, -0.5f, -0.5f,  1.0f, 0.0f,
         0.5f,  0.5f, -0.5f,  1.0f, 1.0f,
         0.5f,  0.5f, -0.5f,  1.0f, 1.0f,
         0.5f,  0.5f,  0.5f,  0.0f, 1.0f,
         0.5f, -0.5f,  0.5f,  0.0f, 0.0f,

        -0.5f, -0.5f, -0.5f,  0.0f, 0.0f,
         0.5f, -0.5f, -0.5f,  1.0f, 0.0f,
         0.5f, -0.5f,  0.5f,  1.0f, 1.0f,
         0.5f, -0.5f,  0.5f,  1.0f, 1.0f,
        -0.5f, -0.5f,  0.5f,  0.0f, 1.0f,
        -0.5f, -0.5f, -0.5f,  0.0f, 0.0f,

        -0.5f,  0.5f,  0.5f,  0.0f, 0.0f,
         0.5f,  0.5f,  0.5f,  1.0f, 0.0f,
         0.5f,  0.5f, -0.5f,  1.0f, 1.0f,
         0.5f,  0.5f, -0.5f,  1.0f, 1.0f,
        -0.5f,  0.5f, -0.5f,  0.0f, 1.0f,
        -0.5f,  0.5f,  0.5f,  0.0f, 0.0f,
    };

    unsigned int vao, vbo;
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);

    if (GLAD_GL_EXT_texture_filter_anisotropic || GLAD_GL_ARB_texture_filter_anisotropic) {
        glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY, &maxAniso);
        std::cout << "max anisotropy: " << maxAniso << std::endl;
    } else {
        std::cout << "anisotropic filtering жоқ" << std::endl;
    }

    texPath = std::string(ASSET_DIR) + "/" + (argc > 1 ? argv[1] : "container.png");
    texture = loadTexture(texPath.c_str(), genMipmap);
    applyTextureParams();

    int locModel   = glGetUniformLocation(program, "model");
    int locView    = glGetUniformLocation(program, "view");
    int locProj    = glGetUniformLocation(program, "projection");
    int locTex     = glGetUniformLocation(program, "ourTexture");
    int locUvScale = glGetUniformLocation(program, "uvScale");
    int locTint    = glGetUniformLocation(program, "tint");
    int locTime    = glGetUniformLocation(program, "time");

    glEnable(GL_DEPTH_TEST);

    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);

    glm::vec3 cubePositions[] = {
        glm::vec3( 0.0f,  0.0f,   0.0f),
        glm::vec3( 2.0f,  0.5f,  -2.0f),
        glm::vec3(-1.8f, -0.3f,  -1.0f),
        glm::vec3( 1.2f, -0.8f,  -3.5f),
        glm::vec3(-2.2f,  1.0f,  -4.0f),
        glm::vec3(-6.0f,  0.0f, -40.0f),
        glm::vec3(-3.0f,  2.0f, -42.0f),
        glm::vec3( 0.0f, -1.0f, -38.0f),
        glm::vec3( 3.0f,  1.0f, -41.0f),
        glm::vec3( 6.0f, -2.0f, -39.0f),
        glm::vec3( 0.0f,  3.0f, -44.0f)
    };
    int cubeCount = sizeof(cubePositions) / sizeof(cubePositions[0]);

    float lastTime = (float)glfwGetTime();

    while (!glfwWindowShouldClose(window)) {
        float now = (float)glfwGetTime();
        float dt = now - lastTime;
        lastTime = now;

        processInput(window, dt);

        char buf[256];
        snprintf(buf, sizeof(buf), "fov=%.1f | %s | MAG %s | MIN %s%s | uv x%.2f%s%s%s",
                 fov, wrapName(wrapMode),
                 badMag ? "MIPMAP(!)" : (magNearest ? "NEAREST" : "LINEAR"),
                 minMipmap ? "MIPMAP" : "LINEAR",
                 genMipmap ? "" : " (no mipmaps)",
                 uvScale,
                 anisoOn ? " | aniso" : "",
                 tintOn ? " | tint" : "",
                 flowOn ? " | flow" : "");
        glfwSetWindowTitle(window, buf);

        glClearColor(0.1f, 0.1f, 0.15f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glUseProgram(program);
        glUniform1i(locTex, 0);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, texture);

        if (gHeight == 0) gHeight = 1;
        float aspect = (float)gWidth / (float)gHeight;

        glm::mat4 projection = glm::perspective(glm::radians(fov), aspect, 0.1f, 100.0f);

        glm::mat4 view;
        if (gOrbit) view = glm::lookAt(camPos, glm::vec3(0.0f), camUp);
        else        view = glm::lookAt(camPos, camPos + camFront, camUp);

        glUniformMatrix4fv(locProj, 1, GL_FALSE, glm::value_ptr(projection));
        glUniformMatrix4fv(locView, 1, GL_FALSE, glm::value_ptr(view));

        glm::vec3 tint(1.0f);
        if (tintOn) tint = glm::vec3(0.6f + 0.4f * sin(now),
                                     0.6f + 0.4f * sin(now + 2.094f),
                                     0.6f + 0.4f * sin(now + 4.189f));
        glUniform3fv(locTint, 1, glm::value_ptr(tint));
        glUniform1f(locTime, flowOn ? now : 0.0f);

        glBindVertexArray(vao);

        glUniform1f(locUvScale, uvScale);
        for (int i = 0; i < cubeCount; i++) {
            glm::mat4 model = glm::mat4(1.0f);
            model = glm::translate(model, cubePositions[i]);
            model = glm::rotate(model, now * (0.5f + (i % 5) * 0.3f), glm::vec3(0.3f, 1.0f, 0.0f));
            glUniformMatrix4fv(locModel, 1, GL_FALSE, glm::value_ptr(model));
            glDrawArrays(GL_TRIANGLES, 0, 36);
        }

        if (floorOn) {
            glm::mat4 model = glm::mat4(1.0f);
            model = glm::translate(model, glm::vec3(0.0f, -3.0f, -20.0f));
            model = glm::scale(model, glm::vec3(40.0f, 0.1f, 80.0f));
            glUniformMatrix4fv(locModel, 1, GL_FALSE, glm::value_ptr(model));
            glUniform1f(locUvScale, uvScale * 20.0f);
            glDrawArrays(GL_TRIANGLES, 0, 36);
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteTextures(1, &texture);
    glDeleteVertexArrays(1, &vao);
    glDeleteBuffers(1, &vbo);
    glDeleteProgram(program);
    glfwTerminate();
    return 0;
}
