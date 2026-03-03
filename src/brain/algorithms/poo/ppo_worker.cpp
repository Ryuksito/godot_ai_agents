#include "ppo_worker.h"
#include <torch/torch.h>

PPOWorker::PPOWorker(int input_dim, int action_dim) {
    model = std::make_shared<ActorCriticMLP>(input_dim, 128, action_dim);
    
    optimizer = std::make_unique<torch::optim::Adam>(model->parameters(), torch::optim::AdamOptions(1e-4));
}

torch::Tensor PPOWorker::predict(torch::Tensor state) {
    torch::NoGradGuard no_grad;
    auto out = model->forward(state);
    auto logits = out.first;

    auto probs = torch::softmax(logits, -1);
    auto action = torch::multinomial(probs, 1);
    auto log_prob = torch::log_softmax(logits, -1).gather(1, action);

    return action; 
}

void PPOWorker::train_step(torch::Tensor state, torch::Tensor action, float reward, torch::Tensor next_state, bool done) {
    buffer.states.push_back(state);
    buffer.actions.push_back(action);
    buffer.rewards.push_back(reward);
    buffer.next_states.push_back(next_state);
    buffer.dones.push_back(done ? 1.0f : 0.0f);
    
    if (buffer.states.size() >= batch_size) {
        update_policy();
    }
}

void PPOWorker::update_policy() {
    auto states = torch::stack(buffer.states);
    auto actions = torch::stack(buffer.actions);
    auto old_log_probs = torch::stack(buffer.log_probs);
    auto rewards = torch::tensor(buffer.rewards);
    auto dones = torch::tensor(buffer.dones);

    auto values = model->forward(states).second.detach();
    auto next_states_tensor = torch::stack(buffer.next_states);
    auto next_values = model->forward(next_states_tensor).second.detach();
    
    torch::Tensor advantages = torch::zeros_like(rewards);
    float last_gae = 0;
    for (int t = rewards.size(0) - 1; t >= 0; --t) {
        float delta = rewards[t].item<float>() + gamma * next_values[t].item<float>() * (1 - dones[t].item<float>()) - values[t].item<float>();
        advantages[t] = last_gae = delta + gamma * 0.95f * (1 - dones[t].item<float>()) * last_gae;
    }
    auto returns = advantages + values;
    advantages = (advantages - advantages.mean()) / (advantages.std() + 1e-8); // Normalización de ventajas

    for (int epoch = 0; epoch < 10; ++epoch) {
        auto out = model->forward(states);
        auto logits = out.first;
        auto current_values = out.second.squeeze();

        auto log_probs = torch::log_softmax(logits, -1);
        auto probs = torch::softmax(logits, -1);
        auto action_log_probs = log_probs.gather(1, actions);
        
        auto entropy = -(probs * log_probs).sum(-1).mean();

        auto ratio = torch::exp(action_log_probs - old_log_probs);
        auto surr1 = ratio * advantages;
        auto surr2 = torch::clamp(ratio, 1.0 - clip_epsilon, 1.0 + clip_epsilon) * advantages;
        
        auto policy_loss = -torch::min(surr1, surr2).mean();
        auto value_loss = torch::nn::functional::mse_loss(current_values, returns);

        auto loss = policy_loss + 0.5 * value_loss - 0.01 * entropy;

        optimizer->zero_grad();
        loss.backward();
        torch::nn::utils::clip_grad_norm_(model->parameters(), 0.5);
        optimizer->step();
    }
    buffer.clear();
}