#include "mlp.h"
#include <cmath>

Q_FCImpl::Q_FCImpl(int64_t obs_size, int64_t action_size) {
    fc1 = register_module("fc1", torch::nn::Linear(obs_size + action_size, 256));
    fc2 = register_module("fc2", torch::nn::Linear(256, 256));
    fc3 = register_module("fc3", torch::nn::Linear(256, 1));
}

torch::Tensor Q_FCImpl::forward(torch::Tensor x, torch::Tensor a) {
    auto combined = torch::cat({x, a}, 1);
    auto y = torch::relu(fc1->forward(combined));
    y = torch::relu(fc2->forward(y));
    return fc3->forward(y).view({-1});
}

Pi_FCImpl::Pi_FCImpl(int64_t obs_size, int64_t action_size) {
    fc1 = register_module("fc1", torch::nn::Linear(obs_size, 256));
    fc2 = register_module("fc2", torch::nn::Linear(256, 256));
    mu = register_module("mu", torch::nn::Linear(256, action_size));
    log_sigma = register_module("log_sigma", torch::nn::Linear(256, action_size));
}

std::tuple<torch::Tensor, torch::Tensor> Pi_FCImpl::forward(torch::Tensor x, bool deterministic, bool with_logprob) {
    auto y = torch::relu(fc1->forward(x));
    y = torch::relu(fc2->forward(y));
    auto mu_val = mu->forward(y);

    torch::Tensor action;
    torch::Tensor log_prob = torch::full({}, -1.0);

    if (deterministic) {
        action = torch::tanh(mu_val);
    } else {
        auto l_sigma = log_sigma->forward(y);
        l_sigma = torch::clamp(l_sigma, -20.0, 2.0);
        auto sigma = torch::exp(l_sigma);
        
        auto normal_dist_sample = torch::randn_like(mu_val);
        auto x_t = mu_val + normal_dist_sample * sigma;

        if (with_logprob) {
            auto log_2_pi = std::log(2.0 * M_PI);
            auto pre_sum_log_prob = -0.5 * (torch::pow((x_t - mu_val) / sigma, 2) + 2 * l_sigma + log_2_pi);
            log_prob = pre_sum_log_prob.sum(1);

            auto tanh_correction = (2.0 * (std::log(2.0) - x_t - torch::softplus(-2.0 * x_t))).sum(1);
            log_prob -= tanh_correction;
        }
        action = torch::tanh(x_t);
    }

    return std::make_tuple(action, log_prob);
}