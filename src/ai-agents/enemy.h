#ifndef AI_ENEMY_H
#define AI_ENEMY_H

#include <godot_cpp/classes/character_body3d.hpp>
#include <godot_cpp/classes/physics_ray_query_parameters3d.hpp>
#include <godot_cpp/classes/physics_direct_space_state3d.hpp>
#include <godot_cpp/classes/world3d.hpp>
#include <vector>

#include "../core/utils.h"
#include "../brain/base_algorithm.h"

//DEBUG
#include <godot_cpp/classes/mesh_instance3d.hpp>
#include <godot_cpp/classes/immediate_mesh.hpp>
#include <godot_cpp/classes/standard_material3d.hpp>


namespace godot {

struct RayHitData {
    Vector3 vector = Vector3(0,0,0);
    float distance;
    Utils::PerceptionClass class_id;
};

struct Ability {
    float current_timer = 0.0f;
    float max_cooldown = 0.0f;
};

struct NoiseHeardData {
    Vector3 vector = Vector3(0,0,0);
    float distance;
    float intensity;
    Utils::NoiseClass type;
    Utils::PerceptionClass class_id;
};

class AIEnemy : public CharacterBody3D {
    GDCLASS(AIEnemy, CharacterBody3D)

private:
    torch::Tensor last_state = torch::zeros({1, 1});
    torch::Tensor last_action = torch::zeros({1, 1});
    std::unique_ptr<BaseAlgorithm> brain = nullptr;
    float speed = 5.0f; // meters per second
    float jump_velocity = 10.0f; // meters per second
    float health = 100.0f;
    float max_health = 100.0f;
    bool is_dead = false;
    int n_rays = 0;
    float ray_density = 2.0f;
    float fov_x = 45.0f; // degrees
    float fov_y = 45.0f; // degrees
    float max_velocity = 10.0f; // meters per second
    float max_view_distance = 20.0; // meters
    float max_hear_distance = 30.0; //meters
    Vector3 eye_offset = Vector3(0, 0, 0);
    float gravity_multiplier = 1.0f;
    Vector3 custom_gravity = Vector3(0, 0, 0);
    bool use_custom_gravity = false;
    float noise_forget_timer = 0.0f;
    float noise_memory_duration = 5.0f;
    std::vector<Ability> abilities;

    std::vector<RayHitData> spatial_data;
    NoiseHeardData noise_spatial_data;

    Transform3D last_transform;
    double time_since_last_update = 0.0;
    bool has_heard_noise = false;

   // DEBUG
    bool debug_enabled = false;
    MeshInstance3D* debug_mesh_instance = nullptr;
    Ref<ImmediateMesh> debug_mesh;
    Ref<StandardMaterial3D> debug_material;

    void _setup_debug_render();
    void _notification(int p_what);

protected:
    static void _bind_methods();
    void _execute_brain_action(torch::Tensor action);
    float _calculate_reward();


public:
    AIEnemy();
    ~AIEnemy();

    void _physics_process(double delta) override;  

    void set_health(float p_health);
    float get_health() const { return health; }

    void set_max_health(float p_max_health);
    float get_max_health() const { return max_health; }

    void modify_health(float p_amount);
    void take_damage(float p_damage);

    bool is_enemy_dead() const { return is_dead; }

    void set_ray_density(float p_density);
    float get_ray_density() const { return ray_density; }

    int get_n_rays() const { return n_rays; }

    void set_eye_offset(Vector3 p_offset) { eye_offset = p_offset; }
    Vector3 get_eye_offset() const { return eye_offset; }

    void set_max_velocity(float p_max_velocity) { max_velocity = p_max_velocity; }
    float get_max_velocity() const { return max_velocity; }

    void set_fov_x(float p_fov_x);
    float get_fov_x() const { return fov_x; }
    void set_fov_y(float p_fov_y);
    float get_fov_y() const { return fov_y; }

    void set_max_view_distance(float p_distance){max_view_distance = p_distance; }
    float get_max_view_distance() const {return max_view_distance; }
    void set_max_hear_distance(float p_distance){max_hear_distance = p_distance; }
    float get_max_hear_distance() const {return max_hear_distance; }

    void gravity(double delta);
    void set_gravity_multiplier(float p_multiplier) { gravity_multiplier = p_multiplier; }
    float get_gravity_multiplier() const { return gravity_multiplier; }
    void set_custom_gravity(Vector3 p_gravity) { custom_gravity = p_gravity; use_custom_gravity = true; }
    Vector3 get_custom_gravity() const { return custom_gravity; }

    void set_noise_forget_timer(float p_timer) { noise_forget_timer = p_timer; }
    float get_noise_forget_timer() const { return noise_forget_timer; }
    void set_noise_memory_duration(float p_duration) { noise_memory_duration = p_duration; }
    float get_noise_memory_duration() const { return noise_memory_duration; }

    void setup_abilities(TypedArray<float> p_cooldowns);
    bool use_ability(int p_index);


    Dictionary get_norm_data();
    void update_vision();
    void update_n_rays_calculation();
    void on_sound_heard(Vector3 p_position, float p_intensity, Utils::NoiseClass p_type, Utils::PerceptionClass p_class_id);

    // DEBUG
    Dictionary get_telemetry_data();

};
}

#endif