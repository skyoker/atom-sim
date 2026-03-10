#include "atom_engine.hpp"
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <cmath>
#include <vector>
#include <random>
#include <algorithm>
/*
{}
[]
*/
static const char* vertexShaderSrc = R"( 
#version 330 core
layout(location = 0) in vec2 aPos;
layout(location = 1) in vec3 aColor;
uniform vec3 uColor;
out vec3 vColor;
void main() {
    // Use per-vertex color if provided, otherwise use uniform color
    vColor = aColor != vec3(0.0) ? aColor : uColor;
    gl_Position = vec4(aPos, 0.0, 1.0);
}
)";

// runs ones per pixel inside the shape
static const char* fragmentShaderSrc = R"(
#version 330 core
in vec3 vColor;
uniform float uAlpha;
out vec4 FragColor;

void main() {
    FragColor = vec4(vColor, uAlpha);
}
)";

static float vertices[] = {
    -0.5f, -0.5f, 0.0f,
     0.5f, -0.5f, 0.0f,
     0.0f,  0.5f, 0.0f
};


AtomEngine::AtomEngine(std::string title, int width, int height, float particleWidth, float ringBaseRadius, float shellScale) : width(width), height(height), title(title), partical_width(particleWidth), ring_base_radius(ringBaseRadius), shell_scale(shellScale), rng(42) {
    glfwInit();

    glfwWindowHintString(GLFW_WAYLAND_APP_ID, "engine2d");

    window = glfwCreateWindow(width, height, title.c_str(), NULL, NULL);

    glfwMakeContextCurrent(window);

    glewInit();

    glViewport(0, 0, width, height);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glfwSetFramebufferSizeCallback(window, [](GLFWwindow* /*win*/, int w, int h) {
        glViewport(0, 0, w, h);
    });

    setup_shaders();

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

void AtomEngine::setup_shaders() {
    GLuint vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSrc, NULL);
    glCompileShader(vertexShader);

    GLuint fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSrc, NULL);
    glCompileShader(fragmentShader);

    shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
}

void AtomEngine::start_frame() {
    glClear(GL_COLOR_BUFFER_BIT);
}

void AtomEngine::end_frame() {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    }
    glfwSwapBuffers(window);
    glfwPollEvents();
}

bool AtomEngine::should_close() {
    return glfwWindowShouldClose(window);
}

void AtomEngine::draw_circle(float x, float y, float radius, Color color, int segments, bool outline) {
    float vertices[(segments + 2) * 3];
    
    if (outline) {
        for (int i = 0; i < segments; i++) {
            float angle = 2.0f * 3.14159f * i / segments;
            vertices[i * 3] = x + radius * cos(angle);
            vertices[i * 3 + 1] = y + radius * sin(angle);
            vertices[i * 3 + 2] = 0.0f;
        }
    } else {
        vertices[0] = x;
        vertices[1] = y;
        vertices[2] = 0.0f;
        
        for (int i = 0; i <= segments; i++) {
            float angle = 2.0f * 3.14159f * i / segments;
            vertices[(i + 1) * 3] = x + radius * cos(angle);
            vertices[(i + 1) * 3 + 1] = y + radius * sin(angle);
            vertices[(i + 1) * 3 + 2] = 0.0f;
        }
    }
    
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_DYNAMIC_DRAW);
    
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    
    glUseProgram(shaderProgram);
    
    GLint colorLoc = glGetUniformLocation(shaderProgram, "uColor");
    glUniform3f(colorLoc, color.r, color.g, color.b);
    
    GLint alphaLoc = glGetUniformLocation(shaderProgram, "uAlpha");
    glUniform1f(alphaLoc, color.a);
    
    glBindVertexArray(VAO);
    if (outline) {
        glDrawArrays(GL_LINE_LOOP, 0, segments);
    } else {
        glDrawArrays(GL_TRIANGLE_FAN, 0, segments + 2);
    }
}

void AtomEngine::draw_proton(float x, float y) {
    this->draw_circle(x, y, partical_width, {0.9f, 0.1f, 0.1f, 1.0f});
}

void AtomEngine::draw_nuetron(float x, float y) {
    this->draw_circle(x, y, partical_width, {0.5f, 0.1f, 0.5f, 1.0f});
}

void AtomEngine::draw_electron(float x, float y) {
    this->draw_circle(x, y, partical_width, {0.1f, 0.1f, 0.9f, 1.0f});
}

void AtomEngine::draw_nucleus(float x, float y, int p, int n) {
    int total = p + n;
    if (total == 0) return;
    
    struct Particle {
        float px, py;
        bool isProton;
    };
    
    std::vector<Particle> particles;
    particles.reserve(total);
    for (int i = 0; i < p; i++) particles.push_back({0, 0, true});
    for (int i = 0; i < n; i++) particles.push_back({0, 0, false});
    
    rng.seed(42);
    std::shuffle(particles.begin(), particles.end(), rng);
    
    float diameter = partical_width * 2.0f;
    
    particles[0].px = x;
    particles[0].py = y;
    
    if (total == 1) {
        if (particles[0].isProton) draw_proton(x, y);
        else draw_nuetron(x, y);
        return;
    }
    
    particles[1].px = x + diameter;
    particles[1].py = y;
    
    for (int i = 2; i < total; i++) {
        float bestX = x, bestY = y;
        bool found = false;
        
        for (int iter = 0; iter < 100 && !found; iter++) {
            int a = rng() % i;
            int b = (a + 1 + rng() % (i - 1)) % i;
            
            float ax = particles[a].px, ay = particles[a].py;
            float bx = particles[b].px, by = particles[b].py;
            
            float d = sqrt((bx-ax)*(bx-ax) + (by-ay)*(by-ay));
            if (d < diameter * 0.1f || d > diameter * 2.1f) continue;
            
            float mx = (ax + bx) / 2;
            float my = (ay + by) / 2;
            float h = sqrt(std::max(0.0f, diameter * diameter - d * d / 4));
            
            float nx = -(by - ay) / d;
            float ny = (bx - ax) / d;
            
            for (int side = 0; side < 2; side++) {
                float newX = mx + (side == 0 ? h : -h) * nx;
                float newY = my + (side == 0 ? h : -h) * ny;
                
                bool valid = true;
                for (int k = 0; k < i; k++) {
                    float dx = newX - particles[k].px;
                    float dy = newY - particles[k].py;
                    float dist = sqrt(dx*dx + dy*dy);
                    if (dist < diameter * 0.95f) {
                        valid = false;
                        break;
                    }
                }
                
                if (valid) {
                    bestX = newX;
                    bestY = newY;
                    found = true;
                    break;
                }
            }
        }
        
        if (!found) {
            float angle = (i - 1) * 2.0f * 3.14159f;
            bestX = x + diameter * cos(angle);
            bestY = y + diameter * sin(angle);
        }
        
        particles[i].px = bestX;
        particles[i].py = bestY;
    }
    
    for (const auto& p : particles) {
        if (p.isProton) {
            draw_proton(p.px, p.py);
        } else {
            draw_nuetron(p.px, p.py);
        }
    }
}

void AtomEngine::draw_electron_ring(float x, float y, int shellIndex) {
    float n = shellIndex + 1.0f;
    float radius = ring_base_radius * n * n * shell_scale;
    draw_circle(x, y, radius, {1.0f, 1.0f, 1.0f, 1.0f}, 64, true);
}

void AtomEngine::draw_atom(float x, float y, Atom& atom) {
    int shell = 0;
    int electronsRemaining = atom.e;
    
    if (atom.electronShells.empty()) {
        while (electronsRemaining > 0) {
            int maxInShell = 2 * (shell + 1) * (shell + 1);
            int inThisShell = std::min(electronsRemaining, maxInShell);
            std::vector<float> angles(inThisShell);
            for (int i = 0; i < inThisShell; i++) {
                angles[i] = i * 2.0f * 3.14159f / inThisShell;
            }
            atom.electronShells.push_back(angles);
            electronsRemaining -= inThisShell;
            shell++;
        }
    }
    
    float time = glfwGetTime();
    
    for (size_t s = 0; s < atom.electronShells.size(); s++) {
        float n = s + 1.0f;
        float radius = ring_base_radius * n * n * shell_scale;
        
        draw_electron_ring(x, y, s);
        
        float speed = 2.0f / n;
        
        for (size_t i = 0; i < atom.electronShells[s].size(); i++) {
            float angle = atom.electronShells[s][i] + time * speed;
            float ex = x + radius * cos(angle);
            float ey = y + radius * sin(angle);
            draw_electron(ex, ey);
        }
    }
    
    draw_nucleus(x, y, atom.p, atom.n);
}

float AtomEngine::get_particle_width() {
    return partical_width;
}

void AtomEngine::set_particle_width(float width) {
    partical_width = width;
}

float AtomEngine::get_ring_base_radius() {
    return ring_base_radius;
}

void AtomEngine::set_ring_base_radius(float radius) {
    ring_base_radius = radius;
}

float AtomEngine::get_shell_scale() {
    return shell_scale;
}

void AtomEngine::set_shell_scale(float scale) {
    shell_scale = scale;
}