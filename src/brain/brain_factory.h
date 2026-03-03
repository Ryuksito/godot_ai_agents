#ifndef BRAIN_FACTORY_H
#define BRAIN_FACTORY_H

#include "base_algorithm.h"
#include "algorithms/poo/ppo_worker.h"
#include "algorithms/sac/sac_worker.h"`

#include <memory>

class BrainFactory {
public:
    enum AlgorithmType {
        PPO,
        NEAT,
        SAC
    };

    static std::unique_ptr<BaseAlgorithm> create_brain(AlgorithmType type, int input_dim, int action_dim) {
        switch (type) {
            case PPO:
                return std::make_unique<PPOWorker>(input_dim, action_dim);
            case SAC:
                return std::make_unique<SACWorker>(input_dim, action_dim);
            default:
                return nullptr;
        }
    }
};

#endif