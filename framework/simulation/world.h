#pragma once

#include "framework/simulation/entity.h"
#include "framework/simulation/input_command.h"

#include <vector>
#include <unordered_map>
#include <cstdint>
#include <algorithm>
#include <cmath>

namespace zephyr::simulation {

constexpr float kPlayerRadius     = 0.45f;
constexpr float kMaxSpeed         = 8.0f;
constexpr float kAcceleration     = 30.0f;
constexpr float kDeceleration     = 40.0f;
constexpr float kFixedDeltaTime   = 1.0f / 60.0f;

struct PlayerInputState {
    std::uint16_t last_received_sequence = 0;
    std::uint16_t last_processed_sequence = 0;
    InputCommand  last_valid_input{};
    bool          has_input = false;
    std::uint8_t  consecutive_misses = 0;
};

class World {
public:
    struct Config {
        float max_speed      = kMaxSpeed;
        float acceleration   = kAcceleration;
        float deceleration   = kDeceleration;
        float player_radius  = kPlayerRadius;
    };

    World() = default;
    explicit World(const Config& cfg) : config_(cfg) {}

    EntityId spawn_player() {
        EntityId id = next_id_++;
        Entity e{};
        e.id = id;
        e.active = true;
        entities_[id] = e;
        inputs_[id] = PlayerInputState{};
        return id;
    }

    void remove_entity(EntityId id) {
        entities_.erase(id);
        inputs_.erase(id);
    }

    Entity* get_entity(EntityId id) {
        auto it = entities_.find(id);
        return it != entities_.end() ? &it->second : nullptr;
    }

    void apply_input(EntityId player_id, const InputCommand& cmd) {
        auto it = inputs_.find(player_id);
        if (it == inputs_.end()) return;

        auto& state = it->second;
        if (state.has_input &&
            !sequence_more_recent(cmd.input_sequence, state.last_received_sequence)) {
            return;  // duplicate or old
        }
        state.last_received_sequence = cmd.input_sequence;
        state.last_valid_input = cmd;
        state.has_input = true;
        state.consecutive_misses = 0;
    }

    void simulate_tick() {
        for (auto& [id, entity] : entities_) {
            if (!entity.active) continue;

            auto it = inputs_.find(id);
            if (it == inputs_.end()) continue;

            auto& input_state = it->second;
            InputCommand input{};
            bool use_input = false;

            if (input_state.has_input) {
                input = input_state.last_valid_input;
                use_input = true;
                input_state.last_processed_sequence = input_state.last_received_sequence;
            } else if (input_state.consecutive_misses < 10) {
                // Reuse last valid input briefly
                input = input_state.last_valid_input;
                use_input = true;
            }

            if (use_input && input_state.consecutive_misses < 60) {
                apply_movement_input(entity, input);
                if (!input_state.has_input) {
                    ++input_state.consecutive_misses;
                }
            } else {
                apply_deceleration(entity);
            }

            // Mark input consumed for this tick
            input_state.has_input = false;
        }
    }

    [[nodiscard]] const std::unordered_map<EntityId, Entity>& entities() const noexcept {
        return entities_;
    }

    [[nodiscard]] std::size_t entity_count() const noexcept { return entities_.size(); }

private:
    static bool sequence_more_recent(std::uint16_t a, std::uint16_t b) noexcept {
        return static_cast<std::int16_t>(a - b) > 0;
    }

    void apply_movement_input(Entity& entity, const InputCommand& input) {
        float input_x = static_cast<float>(input.move_x) / 127.0f;
        float input_y = static_cast<float>(input.move_y) / 127.0f;
        float mag_sq = input_x * input_x + input_y * input_y;

        Vector2 desired_velocity{};
        if (mag_sq > 0.0f) {
            float mag = std::sqrt(mag_sq);
            if (mag > 1.0f) { input_x /= mag; input_y /= mag; }
            desired_velocity = {input_x * config_.max_speed, input_y * config_.max_speed};
        }

        entity.velocity = move_toward(entity.velocity, desired_velocity,
                                      config_.acceleration * kFixedDeltaTime, config_.max_speed);
        entity.position += entity.velocity * kFixedDeltaTime;
        entity.rotation = static_cast<float>(input.aim_angle) * (360.0f / 65536.0f);
    }

    void apply_deceleration(Entity& entity) {
        Vector2 zero{};
        entity.velocity = move_toward(entity.velocity, zero,
                                      config_.deceleration * kFixedDeltaTime, config_.max_speed);
        entity.position += entity.velocity * kFixedDeltaTime;
    }

    static Vector2 move_toward(Vector2 current, Vector2 target, float max_delta, float) {
        Vector2 diff = target - current;
        float len_sq = diff.length_sq();
        if (len_sq <= max_delta * max_delta) return target;
        float len = std::sqrt(len_sq);
        return current + diff * (max_delta / len);
    }

    Config config_;
    std::unordered_map<EntityId, Entity> entities_;
    std::unordered_map<EntityId, PlayerInputState> inputs_;
    EntityId next_id_ = 1;
};

}  // namespace zephyr::simulation
