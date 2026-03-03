#include "register_types.h"
#include "ai-agents/agent.h"
#include "ai-agents/enemy.h"
#include "core/sound_manager.h"

#include <gdextension_interface.h>
#include <godot_cpp/core/defs.hpp>
#include <godot_cpp/godot.hpp>
#include <godot_cpp/classes/engine.hpp>

using namespace godot;

void initialize_ai_agents_module(ModuleInitializationLevel p_level) {
    if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) {
        return;
    }
    ClassDB::register_class<AIAgent>();
    ClassDB::register_class<AIEnemy>();
    ClassDB::register_class<SoundManager>();

    SoundManager *sound_manager = memnew(SoundManager);
    Engine::get_singleton()->register_singleton("SoundManager", sound_manager);
}

void uninitialize_ai_agents_module(ModuleInitializationLevel p_level) {
    if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) {
        return;
    }

    SoundManager *sound_manager = SoundManager::get_singleton();
    if (sound_manager) {
        Engine::get_singleton()->unregister_singleton("SoundManager");
        memdelete(sound_manager);
    }
}

extern "C" {
GDExtensionBool GDE_EXPORT ai_agents_library_init(GDExtensionInterfaceGetProcAddress p_get_proc_address, const GDExtensionClassLibraryPtr p_library, GDExtensionInitialization *r_initialization) {
    godot::GDExtensionBinding::InitObject init_obj(p_get_proc_address, p_library, r_initialization);

    init_obj.register_initializer(initialize_ai_agents_module);
    init_obj.register_terminator(uninitialize_ai_agents_module);
    init_obj.set_minimum_library_initialization_level(MODULE_INITIALIZATION_LEVEL_SCENE);

    return init_obj.init();
}
}