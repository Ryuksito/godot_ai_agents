#ifndef MLP_H
#define MLP_H

#include <torch/torch.h>

struct ActorCriticMLP : torch::nn::Module {
    torch::nn::Linear fc1{nullptr}, fc2{nullptr};
    torch::nn::LayerNorm ln1{nullptr}, ln2{nullptr};
    torch::nn::Linear actor{nullptr}, critic{nullptr};

    ActorCriticMLP(int64_t input_dim, int64_t hidden_dim, int64_t action_dim) {
        fc1 = register_module("fc1", torch::nn::Linear(input_dim, hidden_dim));
        ln1 = register_module("ln1", torch::nn::LayerNorm(torch::nn::LayerNormOptions({hidden_dim})));
        
        fc2 = register_module("fc2", torch::nn::Linear(hidden_dim, hidden_dim));
        ln2 = register_module("ln2", torch::nn::LayerNorm(torch::nn::LayerNormOptions({hidden_dim})));

        actor = register_module("actor", torch::nn::Linear(hidden_dim, action_dim));
        critic = register_module("critic", torch::nn::Linear(hidden_dim, 1));
    }

    std::pair<torch::Tensor, torch::Tensor> forward(torch::Tensor x) {
        x = torch::relu(ln1->forward(fc1->forward(x)));
        x = torch::relu(ln2->forward(fc2->forward(x)));
        
        return {actor->forward(x), critic->forward(x)};
    }
};

class Q_FCImpl : public torch::nn::Module {
public:
    Q_FCImpl(int64_t obs_size, int64_t action_size);
    torch::Tensor forward(torch::Tensor x, torch::Tensor a);

private:
    torch::nn::Linear fc1{nullptr}, fc2{nullptr}, fc3{nullptr};
};
TORCH_MODULE(Q_FC);

class Pi_FCImpl : public torch::nn::Module {
public:
    Pi_FCImpl(int64_t obs_size, int64_t action_size);
    std::tuple<torch::Tensor, torch::Tensor> forward(torch::Tensor x, bool deterministic = false, bool with_logprob = false);

private:
    torch::nn::Linear fc1{nullptr}, fc2{nullptr}, mu{nullptr}, log_sigma{nullptr};
};
TORCH_MODULE(Pi_FC);

#endif