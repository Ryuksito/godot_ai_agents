#ifndef AI_SOUND_MANAGER_H
#define AI_SOUND_MANAGER_H

#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/vector3.hpp>
#include <godot_cpp/templates/vector.hpp>

# include "../core/utils.h"

namespace godot {

class AIEnemy; // Forward declaration to avoid circular dependencies

class SoundManager : public Object {
    GDCLASS(SoundManager, Object)

private:
    static SoundManager *singleton;
    
    Vector<AIEnemy *> listeners; // List of registered enemies who are actively "listening"

    // DEBUG
   bool debug_enabled = false;

protected:
    static void _bind_methods();

public:
    static SoundManager *get_singleton();

    SoundManager();
    ~SoundManager();

    // Agent Registration
    void register_listener(AIEnemy *p_enemy);
    void unregister_listener(AIEnemy *p_enemy);

    // Emission of disturbance/noise
    void emit_sound(Vector3 p_position, float p_intensity, Utils::NoiseClass p_type = Utils::NONE, Utils::PerceptionClass p_class_id = Utils::CLASS_NONE);
};

}

#endif