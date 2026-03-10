#include <iostream>
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <random>
#include <vector>


/*
{}
[]
*/

struct Atom {
    int p, n, e;    
    double mass;
    std::vector<std::vector<float>> electronShells;
};

struct Color {
    float r, g, b, a;
};

class AtomEngine {
    private:
        std::string title;
        int width, height;
        GLFWwindow* window;
        GLuint shaderProgram, VAO, VBO;
        std::mt19937 rng;

        float partical_width, ring_base_radius, shell_scale;

        void draw_proton(float x, float y);
        void draw_nuetron(float x, float y);
        void draw_electron(float x, float y);

        void draw_nucleus(float x, float y, int p, int n);
        void draw_electron_ring(float x, float y, int shellIndex);


    public:
        AtomEngine(std::string title, int width, int height, float particleWidth = 0.02f, float ringBaseRadius = 0.15f, float shellScale = 1.0f);
        
        void setup_shaders();
        
        void start_frame();
        void end_frame();
        void draw_circle(float x, float y, float radius, Color color, int segments = 32, bool outline = false);
        bool should_close();

        void draw_atom(float x, float y, Atom& atom);
        
        float get_particle_width();
        void set_particle_width(float width);
        float get_ring_base_radius();
        void set_ring_base_radius(float radius);
        float get_shell_scale();
        void set_shell_scale(float scale);
};