#ifndef SAC_WORKER_H
#define SAC_WORKER_H

#include "../../base_algorithm.h"
#include "../../models/mlp.h"
#include "../../../core/replay_buffer.h"
#include <godot_cpp/classes/worker_thread_pool.hpp>
#include <memory>

class SACWorker : public BaseAlgorithm {
private:
    bool should_learn = false;
    int64_t task_id = -1;

    Pi_FC actor;
    Q_FC critic1, critic2;
    Q_FC critic_target1, critic_target2;

    std::unique_ptr<torch::optim::Adam> actor_opt;
    std::unique_ptr<torch::optim::Adam> critic_opt1;
    std::unique_ptr<torch::optim::Adam> critic_opt2;
    std::unique_ptr<torch::optim::Adam> alpha_opt;

    torch::Tensor log_alpha;
    float target_entropy;

    std::unique_ptr<AI::ReplayBuffer> replay_buffer;
    torch::Device device;

    float gamma = 0.99f;
    float tau = 0.005f;
    int batch_size = 256;
    int replay_fill = 1000;

public:
    void set_should_learn(bool p_learn) { should_learn = p_learn; }
    void _async_update();

    SACWorker(int input_dim, int action_dim);
    
    torch::Tensor predict(torch::Tensor state) override;
    void train_step(torch::Tensor state, torch::Tensor action, float reward, torch::Tensor next_state, bool done) override;
    
    void update_parameters();
    void soft_update(torch::nn::Module& target, torch::nn::Module& source, float tau_val);

    void save(const String &path) override;
    void load(const String &path) override;
};

#endif