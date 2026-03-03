#ifndef AI_AGENT_H
#define AI_AGENT_H

#include <godot_cpp/classes/character_body3d.hpp>

namespace godot {

class AIAgent : public CharacterBody3D {
    GDCLASS(AIAgent, CharacterBody3D)

private:
    double jump_force = 5.0;

protected:
    static void _bind_methods();

public:
    AIAgent();
    ~AIAgent();

    void _physics_process(double delta) override;
    void jump();
    
    void set_jump_force(const double p_force);
    double get_jump_force() const;
};

}

#endif