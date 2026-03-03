#include <godot_cpp/classes/project_settings.hpp>

#include "sound_manager.h"
#include "../ai-agents/enemy.h"

using namespace godot;

SoundManager *SoundManager::singleton = nullptr;

SoundManager *SoundManager::get_singleton() {
    return singleton;
}

void SoundManager::_bind_methods() {
    ClassDB::bind_method(D_METHOD("emit_sound", "position", "intensity", "type", "class_id"), &SoundManager::emit_sound);
}

SoundManager::SoundManager() {
    singleton = this;
}

SoundManager::~SoundManager() {
    singleton = nullptr;
}

void SoundManager::register_listener(AIEnemy *p_enemy) {
    ProjectSettings *ps = ProjectSettings::get_singleton();
    debug_enabled = ps->get_setting("godot_ai_agents/debug/enabled")? true : false;

    if (listeners.find(p_enemy) == -1) {
        listeners.push_back(p_enemy);
        if (debug_enabled) {
            UtilityFunctions::print("[SoundManager] Registered listener: ", p_enemy);
        }
    }
}

void SoundManager::unregister_listener(AIEnemy *p_enemy) {
    listeners.erase(p_enemy);
}   

void SoundManager::emit_sound(Vector3 p_position, float p_intensity, Utils::NoiseClass p_type, Utils::PerceptionClass p_class_id) {
    if (p_intensity < 0.0f || p_intensity > 1.0f) {
        UtilityFunctions::push_warning("[SoundManager] Intensity out of bounds (0-1). Value received: ", p_intensity);
    }
    float validated_intensity = Math::clamp(p_intensity, 0.0f, 1.0f);

    ProjectSettings *ps = ProjectSettings::get_singleton();
    debug_enabled = ps->get_setting("godot_ai_agents/debug/enabled")? true : false;

    if (debug_enabled) {
        UtilityFunctions::print("[SoundManager] Emitting sound at position: ", p_position, " with intensity: ", validated_intensity, " type: ", p_type, " class_id: ", p_class_id);
    }
    for (int i = 0; i < listeners.size(); i++) {
        AIEnemy *enemy = listeners[i];
        if (debug_enabled) {
            UtilityFunctions::print("[SoundManager] Notifying listener: ", enemy);
        }   
        if (enemy) {
            enemy->on_sound_heard(p_position, validated_intensity, p_type, p_class_id);

        }
    }
}