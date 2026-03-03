#include "agent.h"
#include <godot_cpp/core/class_db.hpp>

using namespace godot;

void AIAgent::_bind_methods() {
    ClassDB::bind_method(D_METHOD("jump"), &AIAgent::jump);
    
    ClassDB::bind_method(D_METHOD("get_jump_force"), &AIAgent::get_jump_force);
    ClassDB::bind_method(D_METHOD("set_jump_force", "p_force"), &AIAgent::set_jump_force);
    
    // Esto hace que aparezca en el Inspector de Godot
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "jump_force"), "set_jump_force", "get_jump_force");
}

AIAgent::AIAgent() {}
AIAgent::~AIAgent() {}

void AIAgent::jump() {
    Vector3 velocity = get_velocity();
    velocity.y = jump_force;
    set_velocity(velocity);
}

void AIAgent::_physics_process(double delta) {
    // Aquí irá tu loop de RL después, por ahora solo física básica si quieres
}

void AIAgent::set_jump_force(const double p_force) { jump_force = p_force; }
double AIAgent::get_jump_force() const { return jump_force; }