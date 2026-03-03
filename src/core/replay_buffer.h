#ifndef REPLAY_BUFFER_H
#define REPLAY_BUFFER_H

#include <torch/torch.h>
#include <tuple>

namespace AI {

class ReplayBuffer {
public:
    ReplayBuffer(int64_t capacity, int64_t obs_dim, int64_t action_dim, torch::Device device);

    void push(torch::Tensor o, torch::Tensor a, double r, torch::Tensor o_1, bool done);

    std::tuple<torch::Tensor, torch::Tensor, torch::Tensor, torch::Tensor, torch::Tensor> 
    sample(int64_t batch_size);

    int64_t get_size() const { return size; }
    bool is_ready(int64_t min_size) const { return size >= min_size; }

private:
    int64_t capacity;
    int64_t ptr;
    int64_t size;
    torch::Device device;

    torch::Tensor states;
    torch::Tensor actions;
    torch::Tensor rewards;
    torch::Tensor next_states;
    torch::Tensor dones;
};

}

#endif