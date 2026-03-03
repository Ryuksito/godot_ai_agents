#include "sac_worker.h"
#include <torch/torch.h>


SACWorker::SACWorker(int input_dim, int action_dim) 
    : device(torch::cuda::is_available() ? torch::kCUDA : torch::kCPU) {
    
    actor = Pi_FC(input_dim, action_dim);
    critic1 = Q_FC(input_dim, action_dim);
    critic2 = Q_FC(input_dim, action_dim);
    
    actor->to(device);
    critic1->to(device);
    critic2->to(device);

    critic_target1 = std::dynamic_pointer_cast<Q_FCImpl>(critic1->clone());
    critic_target2 = std::dynamic_pointer_cast<Q_FCImpl>(critic2->clone());
    
    target_entropy = -static_cast<float>(action_dim);
    log_alpha = torch::tensor(std::log(0.2), torch::TensorOptions().device(device).requires_grad(true).dtype(torch::kFloat32));

    actor_opt.reset(new torch::optim::Adam(actor->parameters(), torch::optim::AdamOptions(3e-4)));
    critic_opt1.reset(new torch::optim::Adam(critic1->parameters(), torch::optim::AdamOptions(3e-4)));
    critic_opt2.reset(new torch::optim::Adam(critic2->parameters(), torch::optim::AdamOptions(3e-4)));

    std::vector<torch::Tensor> alpha_params = {log_alpha};
    alpha_opt.reset(new torch::optim::Adam(alpha_params, torch::optim::AdamOptions(3e-4)));

    replay_buffer = std::make_unique<AI::ReplayBuffer>(1000000, input_dim, action_dim, device);
}

torch::Tensor SACWorker::predict(torch::Tensor state) {
    torch::NoGradGuard no_grad;
    auto out = actor->forward(state.to(device).unsqueeze(0), true, false);
    return std::get<0>(out).cpu();
}

void SACWorker::train_step(torch::Tensor state, torch::Tensor action, float reward, torch::Tensor next_state, bool done) {
    replay_buffer->push(state, action, reward, next_state, done);

    WorkerThreadPool *wtp = WorkerThreadPool::get_singleton();
    
    bool is_working = (task_id != -1 && !wtp->is_task_completed(task_id));

    if (should_learn && !is_working) {
        
        task_id = wtp->add_native_task(
            [](void *userdata) {
                SACWorker *worker = static_cast<SACWorker*>(userdata);
                worker->update_parameters();
            }, 
            this,
            true
        );
        
        should_learn = false; 
    }
}

void SACWorker::update_parameters() {
    auto [O, A, R, O_1, D] = replay_buffer->sample(batch_size);

    {
        torch::Tensor expected_q;
        {
            torch::NoGradGuard no_grad;
            auto [A_1, logp_A_1] = actor->forward(O_1, false, true);
            auto target_q1 = critic_target1->forward(O_1, A_1);
            auto target_q2 = critic_target2->forward(O_1, A_1);
            auto target_q = torch::min(target_q1, target_q2);
            expected_q = R + gamma * (1.0 - D) * (target_q - torch::exp(log_alpha) * logp_A_1);
        }

        auto q1 = critic1->forward(O, A);
        auto q2 = critic2->forward(O, A);
        
        auto loss1 = torch::mse_loss(q1, expected_q);
        auto loss2 = torch::mse_loss(q2, expected_q);

        critic_opt1->zero_grad();
        loss1.backward();
        critic_opt1->step();

        critic_opt2->zero_grad();
        loss2.backward();
        critic_opt2->step();
    }

    {
        for (auto& p : critic1->parameters()) p.set_requires_grad(false);
        for (auto& p : critic2->parameters()) p.set_requires_grad(false);

        auto [A_pi, logp_A_pi] = actor->forward(O, false, true);
        auto q_pi = torch::min(critic1->forward(O, A_pi), critic2->forward(O, A_pi));
        
        auto actor_loss = -(q_pi - torch::exp(log_alpha).detach() * logp_A_pi).mean();

        actor_opt->zero_grad();
        actor_loss.backward();
        actor_opt->step();

        for (auto& p : critic1->parameters()) p.set_requires_grad(true);
        for (auto& p : critic2->parameters()) p.set_requires_grad(true);
    }

    {
        auto [_, logp_A_pi] = actor->forward(O, false, true);
        auto alpha_loss = (torch::exp(log_alpha) * (-logp_A_pi - target_entropy).detach()).mean();

        alpha_opt->zero_grad();
        alpha_loss.backward();
        alpha_opt->step();
    }

    soft_update(*critic_target1, *critic1, tau);
    soft_update(*critic_target2, *critic2, tau);
}

void SACWorker::soft_update(torch::nn::Module& target, torch::nn::Module& source, float tau_val) {
    torch::NoGradGuard no_grad;
    auto target_params = target.parameters();
    auto source_params = source.parameters();
    
    for (size_t i = 0; i < target_params.size(); ++i) {
        target_params[i].copy_(tau_val * source_params[i] + (1.0 - tau_val) * target_params[i]);
    }
}