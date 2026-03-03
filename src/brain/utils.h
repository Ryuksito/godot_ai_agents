#ifndef UTILS_H
#define UTILS_H

#include <godot_cpp/variant/variant.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/vector3.hpp>
#include <torch/torch.h>
#include <vector>

using namespace godot;

namespace AI {
    static void _flatten_recursive(const Variant &p_data, std::vector<float> &r_flat) {
        switch (p_data.get_type()) {
            case Variant::FLOAT:
            case Variant::INT:
                r_flat.push_back(static_cast<float>(p_data));
                break;
            case Variant::VECTOR2: {
                Vector2 v = p_data;
                r_flat.push_back(v.x);
                r_flat.push_back(v.y);
            } break;
            case Variant::VECTOR3: {
                Vector3 v = p_data;
                r_flat.push_back(v.x);
                r_flat.push_back(v.y);
                r_flat.push_back(v.z);
            } break;
            case Variant::ARRAY: {
                Array arr = p_data;
                for (int i = 0; i < arr.size(); ++i) {
                    _flatten_recursive(arr[i], r_flat);
                }
            } break;
            case Variant::DICTIONARY: {
                Dictionary dict = p_data;
                Array values = dict.values();
                for (int i = 0; i < values.size(); ++i) {
                    _flatten_recursive(values[i], r_flat);
                }
            } break;
            default:
                break;
        }
    }

    static torch::Tensor flatten_observations(const Dictionary &p_dict) {
        std::vector<float> flat_data;
        _flatten_recursive(p_dict, flat_data);
        
        return torch::from_blob(flat_data.data(), {1, (int64_t)flat_data.size()}, torch::kFloat32).clone();
    }
}
#endif