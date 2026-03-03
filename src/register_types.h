#ifndef AI_AGENTS_REGISTER_TYPES_H
#define AI_AGENTS_REGISTER_TYPES_H

#include <godot_cpp/core/class_db.hpp>

using namespace godot;

void initialize_ai_agents_module(ModuleInitializationLevel p_level);
void uninitialize_ai_agents_module(ModuleInitializationLevel p_level);

#endif // AI_AGENTS_REGISTER_TYPES_H