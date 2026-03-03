#ifndef AI_UTILS_H
#define AI_UTILS_H

#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/core/method_bind.hpp>

namespace godot {
    namespace Utils {
        enum PerceptionClass {
            CLASS_NONE = 0,
            CLASS_PLAYER = 1,
            CLASS_OBSTACLE = 2,
            CLASS_OTHER = 3,
            PERCEPTION_COUNT
        };

        enum NoiseClass {
            NONE = 0,
            ROCK = 1,
            WALK = 2,
            RUN = 3,
            NOISE_COUNT
        };
        
        inline PerceptionClass get_perception_class(Node* p_node) {
            if (!p_node) return CLASS_NONE;
            if (p_node->is_in_group("player")) return CLASS_PLAYER;
            if (p_node->is_in_group("obstacle")) return CLASS_OBSTACLE;
            return CLASS_OTHER;
        }
    }
}

VARIANT_ENUM_CAST(godot::Utils::PerceptionClass);
VARIANT_ENUM_CAST(godot::Utils::NoiseClass);

#endif