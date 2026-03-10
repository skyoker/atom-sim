#include "atom_engine.hpp"


/*
{}
[]
*/

int main() {
    AtomEngine ae("Atom Sim", 800, 600, 0.02f, 0.15f, 0.5f);
    ae.set_particle_width(0.01f);
    ae.set_shell_scale(0.5);


    Atom a;

    a.p = 6;
    a.n = 6;
    a.e = 6;

    a.mass = 12.0f;


    while (!ae.should_close()) {
        ae.start_frame();
        ae.draw_atom(0.0f, 0.0f, a);
        ae.end_frame();
    }
    return 0;
}
