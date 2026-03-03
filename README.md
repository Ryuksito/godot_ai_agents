# 🤖 godot_ai_agents Framework

A highly optimized Reinforcement Learning (RL) framework for **Godot 4**, developed natively in **C++** using **GDExtension**. The goal is to provide high-performance execution for intelligent agents, similar to `godot-rl-agents` but with native execution.

---

## 🛠️ Required Configuration (Project Settings)

For the framework to function correctly, it is **mandatory** to register a global variable in the engine that controls the debugging system for all agents.

### 1. Registering the Global Debug
1. Go to **Project > Project Settings > General**.

2. Ensure that **Advanced Settings** are enabled (top right).

3. In the search field, type: `godot_ai_agents/debug/enabled`.

4. Change the type to **Bool**, click the **+ Add** button, and make sure the box is checked if you want to visualize the sensors.

### 2. Physics Configuration
* The use of **Jolt Physics** is highly recommended for large-scale AI simulations.

* Gravity is automatically obtained from the project settings (`physics/3d/default_gravity`), ensuring that the agents' `gravity(delta)` method is consistent with the real world.

---

## 🏗️ System Architecture

### 👂 SoundManager (Native Singleton)
The system uses a Singleton registered in the engine to manage sound propagation using the **Observer** pattern.

* **Listener Registration**: `AIEnemy` nodes are automatically registered upon entering the scene tree using `NOTIFICATION_READY`.

* * **Sound Emission**: Can be called from C++ or GDScript:

``gdscript

SoundManager.emit_sound(position, intensity, sound_type, class_id)