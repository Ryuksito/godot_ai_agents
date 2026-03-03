#ifndef PPO_WORKER_H
#define PPO_WORKER_H

#include "../../base_algorithm.h"
#include "../../models/mlp.h"
#include <vector>
#include <memory>

struct PPOBuffer {
    std::vector<torch::Tensor> states;
    std::vector<torch::Tensor> actions;
    std::vector<torch::Tensor> next_states;
    std::vector<torch::Tensor> log_probs;
    std::vector<float> rewards;
    std::vector<float> dones;

    void clear() {
        states.clear(); actions.clear(); next_states.clear();
        log_probs.clear(); rewards.clear(); dones.clear();
    }
};

class PPOWorker : public BaseAlgorithm {
private:
    PPOBuffer buffer;
    float gae_lambda = 0.95f;
    int batch_size = 2048;
    std::shared_ptr<ActorCriticMLP> model;
    std::unique_ptr<torch::optim::Adam> optimizer;
    float gamma = 0.99f;
    float clip_epsilon = 0.2f;

    struct Experience {
        torch::Tensor state;
        torch::Tensor action;
        float reward;
        torch::Tensor next_state;
        bool done;
    };
    std::vector<Experience> memory;

public:
    PPOWorker(int input_dim, int action_dim);
    
    torch::Tensor predict(torch::Tensor state) override;
    void train_step(torch::Tensor state, torch::Tensor action, float reward, torch::Tensor next_state, bool done) override;
    void save(const String &path) override;
    void load(const String &path) override;
    void update_policy();
};

#endif