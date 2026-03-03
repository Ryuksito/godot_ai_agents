#include "enemy.h"
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <godot_cpp/classes/project_settings.hpp>
#include <godot_cpp/classes/engine.hpp>

#include "../core/utils.h"
#include "../core/sound_manager.h"
#include "../brain/brain_factory.h"
#include "../brain/base_algorithm.h"
#include "../brain/utils.h"

using namespace godot;

void AIEnemy::_bind_methods() { 
    ClassDB::bind_method(D_METHOD("get_health"), &AIEnemy::get_health);
    ClassDB::bind_method(D_METHOD("set_health", "p_health"), &AIEnemy::set_health);
    ClassDB::bind_method(D_METHOD("get_max_health"), &AIEnemy::get_max_health);
    ClassDB::bind_method(D_METHOD("set_max_health", "p_max_health"), &AIEnemy::set_max_health);
    ClassDB::bind_method(D_METHOD("modify_health", "p_amount"), &AIEnemy::modify_health);
    ClassDB::bind_method(D_METHOD("take_damage", "p_damage"), &AIEnemy::take_damage);
    ClassDB::bind_method(D_METHOD("get_ray_density"), &AIEnemy::get_ray_density);
    ClassDB::bind_method(D_METHOD("get_n_rays"), &AIEnemy::get_n_rays);
    ClassDB::bind_method(D_METHOD("set_ray_density", "p_density"), &AIEnemy::set_ray_density);
    ClassDB::bind_method(D_METHOD("get_eye_offset"), &AIEnemy::get_eye_offset);
    ClassDB::bind_method(D_METHOD("set_eye_offset", "p_offset"), &AIEnemy::set_eye_offset);
    ClassDB::bind_method(D_METHOD("get_fov_x"), &AIEnemy::get_fov_x);
    ClassDB::bind_method(D_METHOD("set_fov_x", "p_fov_x"), &AIEnemy::set_fov_x);
    ClassDB::bind_method(D_METHOD("get_fov_y"), &AIEnemy::get_fov_y);
    ClassDB::bind_method(D_METHOD("set_fov_y", "p_fov_y"), &AIEnemy::set_fov_y);
    ClassDB::bind_method(D_METHOD("get_max_view_distance"), &AIEnemy::get_max_view_distance);
    ClassDB::bind_method(D_METHOD("set_max_view_distance", "p_max_view_distance"), &AIEnemy::set_max_view_distance);
    ClassDB::bind_method(D_METHOD("get_max_hear_distance"), &AIEnemy::get_max_hear_distance);
    ClassDB::bind_method(D_METHOD("set_max_hear_distance", "p_max_hear_distance"), &AIEnemy::set_max_hear_distance);
    ClassDB::bind_method(D_METHOD("get_gravity_multiplier"), &AIEnemy::get_gravity_multiplier);
    ClassDB::bind_method(D_METHOD("set_gravity_multiplier", "p_multiplier"), &AIEnemy::set_gravity_multiplier);
    ClassDB::bind_method(D_METHOD("get_custom_gravity"), &AIEnemy::get_custom_gravity);
    ClassDB::bind_method(D_METHOD("set_custom_gravity", "p_gravity"), &AIEnemy::set_custom_gravity);
    ClassDB::bind_method(D_METHOD("get_noise_memory_duration"), &AIEnemy::get_noise_memory_duration);
    ClassDB::bind_method(D_METHOD("set_noise_memory_duration", "p_duration"), &AIEnemy::set_noise_memory_duration);
    ClassDB::bind_method(D_METHOD("get_telemetry_data"), &AIEnemy::get_telemetry_data);
    ClassDB::bind_method(D_METHOD("set_max_velocity", "p_max_velocity"), &AIEnemy::set_max_velocity);
    ClassDB::bind_method(D_METHOD("get_max_velocity"), &AIEnemy::get_max_velocity);
    ClassDB::bind_method(D_METHOD("get_norm_data"), &AIEnemy::get_norm_data);

    ADD_GROUP("Stats", "stats_");
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "stats_health"), "set_health", "get_health");
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "stats_max_health"), "set_max_health", "get_max_health");
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "stats_max_velocity"), "set_max_velocity", "get_max_velocity");
    ADD_SIGNAL(MethodInfo("health_changed", PropertyInfo(Variant::FLOAT, "current_health")));
    ADD_SIGNAL(MethodInfo("died"));
    
    ADD_GROUP("Perception", "sensor_"); 
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "sensor_fov_x"), "set_fov_x", "get_fov_x");
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "sensor_fov_y"), "set_fov_y", "get_fov_y");
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "sensor_ray_density"), "set_ray_density", "get_ray_density");
    ADD_PROPERTY(PropertyInfo(Variant::INT, "sensor_n_rays", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_EDITOR | PROPERTY_USAGE_READ_ONLY), "", "get_n_rays");
    ADD_PROPERTY(PropertyInfo(Variant::VECTOR3, "sensor_eye_offset"), "set_eye_offset", "get_eye_offset");
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "sensor_max_view_dist"), "set_max_view_distance", "get_max_view_distance");
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "sensor_max_hear_dist"), "set_max_hear_distance", "get_max_hear_distance");

    ADD_GROUP("Physics", "physics_");
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "physics_gravity_multiplier"), "set_gravity_multiplier", "get_gravity_multiplier");
    ADD_PROPERTY(PropertyInfo(Variant::VECTOR3, "physics_custom_gravity"), "set_custom_gravity", "get_custom_gravity");

    ADD_GROUP("AI Memory", "memory_");
    ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "memory_noise_duration"), "set_noise_memory_duration", "get_noise_memory_duration");
}

AIEnemy::AIEnemy() {
    update_n_rays_calculation();
    last_transform = Transform3D();   
}
AIEnemy::~AIEnemy() {}


// DEBUG START
void AIEnemy::_setup_debug_render() {
    if (!debug_mesh_instance) {
        debug_mesh_instance = memnew(MeshInstance3D);
        debug_mesh.instantiate();
        debug_material.instantiate();
        
        debug_mesh_instance->set_mesh(debug_mesh);
        debug_material->set_shading_mode(StandardMaterial3D::SHADING_MODE_UNSHADED);
        debug_material->set_flag(StandardMaterial3D::FLAG_ALBEDO_FROM_VERTEX_COLOR, true);
        debug_mesh_instance->set_material_override(debug_material);
        
        // Lo añadimos al árbol para que sea visible
        add_child(debug_mesh_instance);
    }
}

Dictionary AIEnemy::get_telemetry_data() {
    Dictionary data;

    // ---- Self Perception ----
    Dictionary self_data;
    self_data["health"] = health;
    self_data["max_health"] = max_health;
    
    Array cd_array;
    for (const auto& hab : abilities) {
        cd_array.append(hab.current_timer);
    }
    self_data["cooldowns"] = cd_array;
    data["self"] = self_data;

    // ---- Listening ----
    Dictionary audio_data;
    audio_data["has_heard_noise"] = has_heard_noise;
    audio_data["intensity"] = noise_spatial_data.intensity;
    audio_data["distance"] = noise_spatial_data.distance * max_hear_distance;
    data["audio"] = audio_data;

    // ---- Vision ----
    Array vision_rays;
    for (const auto& ray : spatial_data) {
        Dictionary ray_info;
        ray_info["pos"] = ray.vector; // Ya está en local
        ray_info["dist"] = ray.distance * max_view_distance;
        ray_info["class"] = ray.class_id;
        vision_rays.append(ray_info);   
    }
    data["vision"] = vision_rays;

    return data;
}
// DEBUG END

// Abilities
void AIEnemy::setup_abilities(TypedArray<float> p_cooldowns) {
    abilities.clear();
    for (int i = 0; i < p_cooldowns.size(); i++) {
        Ability new_ability;
        new_ability.max_cooldown = p_cooldowns[i];
        new_ability.current_timer = 0.0f;
        abilities.push_back(new_ability);
    }
}

bool AIEnemy::use_ability(int p_index) {
    if (p_index < 0 || p_index >= abilities.size()) return false;

    // If it's already on cooldown, we ignore the request
    if (abilities[p_index].current_timer > 0.0f) {
        return false; 
    }

    // activate the cooldown
    abilities[p_index].current_timer = abilities[p_index].max_cooldown;
    return true; // confirm to the client that the action was valid
}

// SELF PERCEPTION FUNCTIONS
void AIEnemy::set_health(float p_health) {
    health = Math::clamp(p_health, 0.0f, max_health);
    emit_signal("health_changed", health);
    
    if (health <= 0 && !is_dead) {
        is_dead = true;
        emit_signal("died");
    }
}

void AIEnemy::set_max_health(float p_max_health) {
    max_health = p_max_health;
    if (health > max_health) {
        set_health(max_health);
    }
}

void AIEnemy::modify_health(float p_amount) {
    set_health(health + p_amount);
}

void AIEnemy::take_damage(float p_damage) {
    if (is_dead) return;
    
    modify_health(-p_damage);
    
    if (debug_enabled) {
        UtilityFunctions::print("[AI LOG] Damage received: ", p_damage, " | Remaining life: ", health);
    }
}

// VISION&LISTENING FUNCTIONS
void AIEnemy::set_ray_density(float p_density) { 
    ray_density = p_density; 
    update_n_rays_calculation(); 
    notify_property_list_changed(); 
}

void AIEnemy::set_fov_x(float p_fov_x) {
    fov_x = p_fov_x;
    update_n_rays_calculation();
    notify_property_list_changed();
}
void AIEnemy::set_fov_y(float p_fov_y) {
    fov_y = p_fov_y;
    update_n_rays_calculation();
    notify_property_list_changed();
}

void AIEnemy::on_sound_heard(Vector3 p_position, float p_intensity, Utils::NoiseClass p_type, Utils::PerceptionClass p_class_id) {
    Basis system_basis = get_global_transform().basis;
    Vector3 origin = get_global_position() + system_basis.xform(eye_offset);
    
    float dist = origin.distance_to(p_position);

    if (dist <= max_hear_distance) {
        has_heard_noise = true; // Flag to activate update_vision in the next frame

        // CALCULATION OF PERCEIVED INTENSITY (Linear Attenuation)
        float attenuation = 1.0f - (dist / max_hear_distance);
        float perceived_intensity = p_intensity * attenuation;

        noise_spatial_data.class_id = p_class_id;
        noise_spatial_data.distance = dist / max_hear_distance; // Normalized 0.0 to 1.0
        noise_spatial_data.intensity = perceived_intensity;
        noise_spatial_data.type = p_type;
        
        // We converted the position to LOCAL SPACE so that the AI ​​knows which way to turn
        noise_spatial_data.vector = to_local(p_position); 
        
        if (debug_enabled) {
            UtilityFunctions::print("[AUDIO] Escuchado tipo: ", p_type, 
                                    " | Intensidad perc: ", perceived_intensity, 
                                    " | Pos Local: ", noise_spatial_data.vector);
        }
    } else {
        if (debug_enabled) {
            UtilityFunctions::print("[AUDIO] Sonido ignorado por distancia: ", dist);
        }
    }
}

void AIEnemy::update_n_rays_calculation() {
    // We calculate n_rays: density * angle (e.g., 2.0 rays * 45 degrees = 90 rays)
    int side = static_cast<int>(ray_density);
    if (side < 1) side = 1;

    n_rays = side * side;
    
    if (spatial_data.size() != n_rays) {
        spatial_data.resize(n_rays);
    }
}

void AIEnemy::update_vision() {
    bool is_editor = Engine::get_singleton()->is_editor_hint();

    PhysicsDirectSpaceState3D *space_state = get_world_3d()->get_direct_space_state();
    if (!space_state) return;

    // calculate epicenter and local direction
    Basis system_basis = get_global_transform().basis;
    Vector3 forward = -system_basis.get_column(2).normalized(); 
    // apply the enemy's rotation to the offset so that the eyes are always "in the face"
    Vector3 origin = get_global_position() + system_basis.xform(eye_offset);

    int side = static_cast<int>(ray_density);
    int players_detected = 0;

    if (debug_enabled) {
        _setup_debug_render();
        debug_mesh->clear_surfaces();
        debug_mesh->surface_begin(Mesh::PRIMITIVE_LINES);
    }

    Dictionary player = Dictionary();

    for (int row = 0; row < side; row++) {
        for (int col = 0; col < side; col++) {
            int i = row * side + col;

            float norm_x = (side > 1) ? (static_cast<float>(col) / (side - 1) * 2.0f - 1.0f) : 0.0f;
            float norm_y = (side > 1) ? (static_cast<float>(row) / (side - 1) * 2.0f - 1.0f) : 0.0f;

            float angle_x = norm_x * Math::deg_to_rad(fov_x * 0.5f);
            float angle_y = norm_y * Math::deg_to_rad(fov_y * 0.5f);

            Vector3 direction = forward;
            direction = direction.rotated(system_basis.get_column(1), -angle_x); // Horizontal
            direction = direction.rotated(system_basis.get_column(0), angle_y);  // Vertical

            Ref<PhysicsRayQueryParameters3D> query =
            PhysicsRayQueryParameters3D::create(
                origin,
                origin + direction * max_view_distance);

            query->set_exclude({ get_rid() });

            Dictionary result = Dictionary();
            if(!is_editor) {
                result = space_state->intersect_ray(query);
            }

            
            
            // default
            spatial_data[i].distance = .0f;
            spatial_data[i].class_id = Utils::CLASS_NONE;
            spatial_data[i].vector = Vector3(0, 0, 0);


            if (!result.is_empty() && !is_editor) {
                Vector3 hit_pos = result["position"];
                float dist = origin.distance_to(hit_pos);
                
                spatial_data[i].distance = dist / max_view_distance;
                spatial_data[i].class_id = Utils::get_perception_class(Object::cast_to<Node>(result["collider"]));
                spatial_data[i].vector = to_local(hit_pos);

                if (spatial_data[i].class_id == Utils::CLASS_PLAYER) {
                    players_detected++;
                    player = result;
                }
            }

            if (debug_enabled) {
                Color ray_color = Color(1, 1, 1, 0.2); // Blanco tenue por defecto (no hit)
                Vector3 hit_point = origin + direction * max_view_distance;

                if (!result.is_empty()) {
                    hit_point = result["position"];
                    switch (spatial_data[i].class_id) {
                        case Utils::CLASS_PLAYER:   ray_color = Color(0, 1, 0); break; // Green
                        case Utils::CLASS_OBSTACLE: ray_color = Color(1, 0, 0); break; // Red
                        case Utils::CLASS_OTHER:    ray_color = Color(1, 0.5, 0); break; // Orange
                        default:                    ray_color = Color(1, 1, 0); break; // Yellow
                    }
                }

                Vector3 local_origin = to_local(origin);
                Vector3 local_hit = to_local(hit_point);

                debug_mesh->surface_set_color(ray_color);
                debug_mesh->surface_add_vertex(local_origin);
                debug_mesh->surface_add_vertex(local_hit);
            }
        }
    }

    if (debug_enabled) {
        UtilityFunctions::print("-------------------------------------------------------");
        if (players_detected > 0) {
            UtilityFunctions::print("[AI LOG] Player detected by ", players_detected, " rays.");
            UtilityFunctions::print("player pos: ", player["position"], " | player dist: ", origin.distance_to(player["position"]), " | player id: ", player["collider_id"]);
            Vector3 velocity = get_velocity();
            
        }

        // UtilityFunctions::print("rays number: ", spatial_data.size());
        // for (int i = 0; i < spatial_data.size(); i++) {
        //     const auto& row = spatial_data[i];
        //     UtilityFunctions::print(
        //         "Ray ", i,
        //         " - Vector: ", row.vector,
        //         " - Distance: ", row.distance,
        //         " Tag: ", row.class_id
        //     );
        // }

        UtilityFunctions::print("-------------------------------------------------------");
    }

    if (debug_enabled) {
        debug_mesh->surface_end();
    }
}

// NODE FUNCTIONS
Dictionary AIEnemy::get_norm_data() {
    Dictionary norm_data;
    
    // ---- Self Perception (Física y Estado) ----
    Dictionary self_data;
    self_data["health"] = health / max_health;
    
    Vector3 vel = get_velocity();
    self_data["velocity"] = vel / max_velocity;
    self_data["is_on_floor"] = static_cast<float>(is_on_floor()) ?1.0f : 0.0f;

    Array cd_array;
    for (const auto& hab : abilities) {
        cd_array.append(hab.current_timer / hab.max_cooldown);
    }
    self_data["cooldowns"] = cd_array;
    norm_data["self"] = self_data;

    // ---- Listening ----
    Dictionary audio_data;
    audio_data["has_heard_noise"] = static_cast<float>(has_heard_noise) ? 1.0f : 0.0f;
    audio_data["intensity"] = noise_spatial_data.intensity; // 0-1
    audio_data["vector"] = noise_spatial_data.vector.normalized();
    audio_data["distance"] = noise_spatial_data.distance;
    audio_data["class"] = static_cast<float>(noise_spatial_data.class_id) / static_cast<float>(Utils::NoiseClass::NOISE_COUNT - 1);
    norm_data["audio"] = audio_data;
    
    // ---- Vision ----
    Array vision_rays;
    for (const auto& ray : spatial_data) {
        Dictionary ray_info;
        ray_info["dir"] = ray.vector.normalized(); 
        ray_info["dist"] = ray.distance;
        ray_info["class"] = static_cast<float>(ray.class_id) / static_cast<float>(Utils::PerceptionClass::PERCEPTION_COUNT -1);
        vision_rays.append(ray_info);
    }
    norm_data["vision"] = vision_rays;

    return norm_data;
}

void AIEnemy::gravity(double delta) {
    if (!is_on_floor()) {
        Vector3 velocity = get_velocity();
        velocity += get_gravity() * gravity_multiplier * delta;
        set_velocity(velocity);
    }
}

float AIEnemy::_calculate_reward() {
    float r = 0.0f;

    return r;
}

void AIEnemy::_execute_brain_action(torch::Tensor action) {
    auto data = action.accessor<float, 2>(); 

    Vector3 target_direction(data[0][0], data[0][1], data[0][2]);
    
    if (target_direction.length() > 1.0f) {
        target_direction.normalize();
    }

    Vector3 current_velocity = get_velocity();
    current_velocity.x = target_direction.x * speed;
    current_velocity.z = target_direction.z * speed;

    if (data[0][3] > 0.5f && is_on_floor()) {
        current_velocity.y = jump_velocity;
        
        if (debug_enabled) {
            UtilityFunctions::print("[AI ACTION] Jump triggered");
        }
    }

    set_velocity(current_velocity);

    for (int i = 0; i < (int)abilities.size(); ++i) {
        float ability_trigger = data[0][4 + i];
        
        if (ability_trigger > 0.7f) {
            use_ability(i);
            
            if (debug_enabled) {
                UtilityFunctions::print("[AI ACTION] Using Ability: ", i);
            }
        }
    }
}

void AIEnemy::_physics_process(double delta) {

    gravity(delta);


    // MOVEMENT
    Transform3D current_transform = get_global_transform();
    bool is_moving = !current_transform.is_equal_approx(last_transform);
    
    time_since_last_update += delta;

    // ACTIVATION LOGIC
    // Updates if:
    // - The enemy is moving (needs to see where they are going).
    // - They have heard a noise (we will use a 'has_heard_noise' flag later).
    // - A significant amount of time has passed (e.g., 1 second) even if they are stationary and silent.
    if (is_moving || has_heard_noise || time_since_last_update >= 10.0) {
        if (debug_enabled){
            UtilityFunctions::print("[AI LOG] Updating vision. Moving: ", is_moving, " Heard Noise: ", has_heard_noise, " Time since last update: ", time_since_last_update);
        }

        // update debug variable
        ProjectSettings *ps = ProjectSettings::get_singleton();
        debug_enabled = ps->get_setting("godot_ai_agents/debug/enabled")? true : false;


        update_vision();
        
        // reset
        last_transform = current_transform;
        time_since_last_update = 0.0;
    }

    // LISTENING
    if (has_heard_noise) {
        noise_forget_timer = noise_memory_duration;
        has_heard_noise = false;
    }

    if (noise_forget_timer > 0) {
        noise_forget_timer -= delta;
        if (noise_forget_timer <= 0) {
            noise_spatial_data.vector = Vector3(0, 0, 0);
            noise_spatial_data.distance = 0.0f;
            noise_spatial_data.intensity = 0.0f;
            noise_spatial_data.type = Utils::NONE;
            noise_spatial_data.class_id = Utils::CLASS_NONE;
            
            if (debug_enabled) {
                UtilityFunctions::print("[AI] Sound forgotten by time.");
            }
        }
    }

    for (Ability &ability : abilities) {
        if (ability.current_timer > 0.0f) {
            ability.current_timer -= static_cast<float>(delta);
            
            // prevent negative timers
            if (ability.current_timer < 0.0f) {
                ability.current_timer = 0.0f;
            }
        }
    }

    if (brain) {
        Dictionary norm_data = get_norm_data();
        torch::Tensor current_state = AI::flatten_observations(norm_data);

        torch::Tensor action_tensor = brain->predict(current_state);
        
        _execute_brain_action(action_tensor);


        float reward = _calculate_reward(); 
        
        brain->train_step(last_state, last_action, reward, current_state, false);

        last_state = current_state;
        last_action = action_tensor;
    }

    move_and_slide();
}

void AIEnemy::_notification(int p_what) {
    switch (p_what) {
        case NOTIFICATION_READY: {
            ProjectSettings *ps = ProjectSettings::get_singleton();
            debug_enabled = ps->get_setting("godot_ai_agents/debug/enabled")? true : false;
            SoundManager *sm = SoundManager::get_singleton();
            if (sm) {
                sm->register_listener(this);
            }

            Dictionary norm_data = get_norm_data();
            torch::Tensor state = AI::flatten_observations(norm_data);
            int64_t input_dim = state.size(1);
            int64_t action_dim = 3 + 1 + abilities.size(); // xyz, jump, abilities 
            brain = BrainFactory::create_brain(BrainFactory::AlgorithmType::SAC, input_dim, action_dim);

            if (brain) {
                UtilityFunctions::print("Cerebro SAC instanciado con input_dim: ", input_dim);
            }
        } break;

        case NOTIFICATION_EXIT_TREE: {
            SoundManager *sm = SoundManager::get_singleton();
            if (sm) {
                sm->unregister_listener(this);
            }
        } break;
    }

    CharacterBody3D::_notification(p_what);
}