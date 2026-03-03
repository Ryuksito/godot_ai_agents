#ifndef BASE_ALGORITHM_H
#define BASE_ALGORITHM_H

#include <torch/torch.h>
#include <godot_cpp/variant/string.hpp>

using namespace godot;

class BaseAlgorithm {
public:
    virtual ~BaseAlgorithm() = default;

    // El Agente le pasa el estado (Tensor) y recibe una acción
    virtual torch::Tensor predict(torch::Tensor state) = 0;

    // El Agente le pasa la experiencia para que el algoritmo aprenda
    virtual void train_step(torch::Tensor state, torch::Tensor action, float reward, torch::Tensor next_state, bool done) = 0;

    // Guardar y cargar pesos
    virtual void save(const String &path) = 0;
    virtual void load(const String &path) = 0;
};

#endif