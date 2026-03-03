#include "replay_buffer.h"

namespace AI {

ReplayBuffer::ReplayBuffer(int64_t capacity, int64_t obs_dim, int64_t action_dim, torch::Device device)
    : capacity(capacity), device(device), ptr(0), size(0) {
    
    auto options = torch::TensorOptions().dtype(torch::kFloat32).device(device);

    states = torch::empty({capacity, obs_dim}, options);
    actions = torch::empty({capacity, action_dim}, options);
    rewards = torch::empty({capacity, 1}, options);
    next_states = torch::empty({capacity, obs_dim}, options);
    dones = torch::empty({capacity, 1}, options);
}

void ReplayBuffer::push(torch::Tensor o, torch::Tensor a, double r, torch::Tensor o_1, bool done) {
    torch::NoGradGuard no_grad;

    states[ptr] = o.to(device).detach();
    actions[ptr] = a.to(device).detach();
    rewards[ptr] = torch::tensor({r}, torch::TensorOptions().dtype(torch::kFloat32).device(device));
    next_states[ptr] = o_1.to(device).detach();
    dones[ptr] = torch::tensor({done ? 1.0 : 0.0}, torch::TensorOptions().dtype(torch::kFloat32).device(device));

    ptr = (ptr + 1) % capacity;
    size = std::min(size + 1, capacity);
}

std::tuple<torch::Tensor, torch::Tensor, torch::Tensor, torch::Tensor, torch::Tensor> 
ReplayBuffer::sample(int64_t batch_size) {
    torch::Tensor idxs = torch::randint(0, size, {batch_size}, torch::kInt64).to(device);

    return std::make_tuple(
        states.index_select(0, idxs),
        actions.index_select(0, idxs),
        rewards.index_select(0, idxs).view({-1}),
        next_states.index_select(0, idxs),
        dones.index_select(0, idxs).view({-1})
    );
}

}