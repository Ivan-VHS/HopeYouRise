#include <Jolt/Jolt.h>

#include "hyr/hyr_physics3d.h"

#include <Jolt/Core/Factory.h>
#include <Jolt/Core/JobSystemThreadPool.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Body/BodyInterface.h>
#include <Jolt/Physics/Body/BodyLock.h>
#include <Jolt/Physics/Collision/BroadPhase/BroadPhaseLayer.h>
#include <Jolt/Physics/Collision/RayCast.h>
#include <Jolt/Physics/Collision/CastResult.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/CapsuleShape.h>
#include <Jolt/Physics/Collision/Shape/ConvexHullShape.h>
#include <Jolt/Physics/Collision/Shape/SphereShape.h>
#include <Jolt/Physics/Constraints/Constraint.h>
#include <Jolt/Physics/Constraints/FixedConstraint.h>
#include <Jolt/Physics/Constraints/HingeConstraint.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/Physics/StateRecorder.h>
#include <Jolt/RegisterTypes.h>

#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <new>
#include <vector>

using namespace JPH;

namespace {

constexpr ObjectLayer kStaticLayer = 0;
constexpr ObjectLayer kMovingLayer = 1;
constexpr uint32_t kMaxJobs = 2048;
constexpr uint32_t kMaxBarriers = 8;
constexpr float kVectorLimit = 1.0e7f;

std::once_flag g_jolt_once;
std::atomic<uint64_t> g_next_world_identity{1u};

uint64_t allocate_world_identity() {
    uint64_t current = g_next_world_identity.load(std::memory_order_relaxed);
    while (current != 0u && current != UINT64_MAX) {
        if (g_next_world_identity.compare_exchange_weak(
                current, current + 1u,
                std::memory_order_relaxed, std::memory_order_relaxed)) {
            return current;
        }
    }
    return 0u;
}

void initialize_jolt() {
    RegisterDefaultAllocator();
    Factory::sInstance = new Factory();
    RegisterTypes();
}

class HyrBroadPhaseLayers final : public BroadPhaseLayerInterface {
public:
    uint GetNumBroadPhaseLayers() const override { return 2; }
    BroadPhaseLayer GetBroadPhaseLayer(ObjectLayer layer) const override {
        return layer == kStaticLayer ? BroadPhaseLayer(0) : BroadPhaseLayer(1);
    }
#if defined(JPH_EXTERNAL_PROFILE) || defined(JPH_PROFILE_ENABLED)
    const char *GetBroadPhaseLayerName(BroadPhaseLayer layer) const override {
        return layer == BroadPhaseLayer(0) ? "STATIC" : "MOVING";
    }
#endif
};

class HyrObjectVsBroadPhase final : public ObjectVsBroadPhaseLayerFilter {
public:
    bool ShouldCollide(ObjectLayer object_layer, BroadPhaseLayer broad_layer) const override {
        if (object_layer == kStaticLayer) return broad_layer == BroadPhaseLayer(1);
        return true;
    }
};

class HyrObjectLayerPair final : public ObjectLayerPairFilter {
public:
    bool ShouldCollide(ObjectLayer a, ObjectLayer b) const override {
        return a == kMovingLayer || b == kMovingLayer;
    }
};

bool finite3(const float v[3]) {
    return v != nullptr && std::isfinite(v[0]) && std::isfinite(v[1]) &&
        std::isfinite(v[2]) && std::fabs(v[0]) <= kVectorLimit &&
        std::fabs(v[1]) <= kVectorLimit && std::fabs(v[2]) <= kVectorLimit;
}
bool finite4(const float v[4]) {
    if (v == nullptr || !std::isfinite(v[0]) || !std::isfinite(v[1]) ||
        !std::isfinite(v[2]) || !std::isfinite(v[3])) return false;
    const float length_sq = v[0] * v[0] + v[1] * v[1] + v[2] * v[2] + v[3] * v[3];
    return std::isfinite(length_sq) && length_sq > 1.0e-8f;
}
Vec3 vec3(const float v[3]) { return Vec3(v[0], v[1], v[2]); }
Quat quat4(const float v[4]) {
    Quat q(v[0], v[1], v[2], v[3]);
    return q.Normalized();
}
bool valid_handle(HyrPhysics3DBodyHandle h) { return h.index != 0 && h.generation != 0; }
bool valid_handle(HyrPhysics3DConstraintHandle h) { return h.index != 0 && h.generation != 0; }

constexpr uint32_t kJoltVersionMajor = 5u;
constexpr uint32_t kJoltVersionMinor = 6u;
constexpr uint32_t kJoltVersionPatch = 0u;
constexpr size_t kSnapshotCrcOffset = HYR_PHYSICS3D_SNAPSHOT_HEADER_BYTES - 4u;

class HyrSnapshotRecorder final : public StateRecorder {
public:
    HyrSnapshotRecorder(uint8_t *data, size_t capacity, bool reading)
        : data_(data), capacity_(capacity), reading_(reading) {}

    void WriteBytes(const void *input, size_t byte_count) override {
        if (reading_ || failed_) {
            failed_ = true;
            return;
        }
        if (byte_count > capacity_ - position_ ||
            (byte_count != 0u && input == nullptr)) {
            failed_ = true;
            return;
        }
        if (data_ != nullptr && byte_count != 0u) {
            std::memcpy(data_ + position_, input, byte_count);
        }
        position_ += byte_count;
    }

    void ReadBytes(void *output, size_t byte_count) override {
        if (!reading_ || failed_) {
            failed_ = true;
            eof_ = true;
            return;
        }
        if (byte_count > capacity_ - position_ ||
            (byte_count != 0u && (data_ == nullptr || output == nullptr))) {
            failed_ = true;
            eof_ = true;
            return;
        }
        if (byte_count != 0u) {
            std::memcpy(output, data_ + position_, byte_count);
        }
        position_ += byte_count;
    }

    bool IsEOF() const override { return eof_; }
    bool IsFailed() const override { return failed_; }
    size_t position() const { return position_; }

private:
    uint8_t *data_ = nullptr;
    size_t capacity_ = 0u;
    size_t position_ = 0u;
    bool reading_ = false;
    bool failed_ = false;
    bool eof_ = false;
};

void write_u32_le(uint8_t *output, uint32_t value) {
    output[0] = static_cast<uint8_t>(value);
    output[1] = static_cast<uint8_t>(value >> 8u);
    output[2] = static_cast<uint8_t>(value >> 16u);
    output[3] = static_cast<uint8_t>(value >> 24u);
}

void write_u64_le(uint8_t *output, uint64_t value) {
    write_u32_le(output, static_cast<uint32_t>(value));
    write_u32_le(output + 4u, static_cast<uint32_t>(value >> 32u));
}

uint32_t read_u32_le(const uint8_t *input) {
    return static_cast<uint32_t>(input[0]) |
        (static_cast<uint32_t>(input[1]) << 8u) |
        (static_cast<uint32_t>(input[2]) << 16u) |
        (static_cast<uint32_t>(input[3]) << 24u);
}

uint64_t read_u64_le(const uint8_t *input) {
    return static_cast<uint64_t>(read_u32_le(input)) |
        (static_cast<uint64_t>(read_u32_le(input + 4u)) << 32u);
}

uint32_t update_crc32(uint32_t crc, const uint8_t *data, size_t size) {
    for (size_t index = 0u; index < size; ++index) {
        crc ^= data[index];
        for (uint32_t bit = 0u; bit < 8u; ++bit) {
            const uint32_t mask = static_cast<uint32_t>(-
                static_cast<int32_t>(crc & 1u));
            crc = (crc >> 1u) ^ (UINT32_C(0xedb88320) & mask);
        }
    }
    return crc;
}

uint32_t snapshot_crc32(const uint8_t *snapshot, size_t payload_size) {
    uint32_t crc = UINT32_C(0xffffffff);
    crc = update_crc32(crc, snapshot, kSnapshotCrcOffset);
    crc = update_crc32(crc,
        snapshot + HYR_PHYSICS3D_SNAPSHOT_HEADER_BYTES, payload_size);
    return ~crc;
}

bool ranges_overlap(
    const void *left, size_t left_size,
    const void *right, size_t right_size) {
    const uintptr_t left_begin = reinterpret_cast<uintptr_t>(left);
    const uintptr_t right_begin = reinterpret_cast<uintptr_t>(right);
    if (left_size > UINTPTR_MAX - left_begin ||
        right_size > UINTPTR_MAX - right_begin) return true;
    return left_begin < right_begin + right_size &&
        right_begin < left_begin + left_size;
}

} // namespace

struct HyrPhysics3D {
    struct BodySlot {
        BodyID id;
        uint32_t generation = 1;
        uint8_t alive = 0;
    };
    struct ConstraintSlot {
        Ref<Constraint> constraint;
        HyrPhysics3DBodyHandle a{};
        HyrPhysics3DBodyHandle b{};
        uint32_t generation = 1;
        uint8_t alive = 0;
    };

    HyrBroadPhaseLayers broad_phase_layers;
    HyrObjectVsBroadPhase object_vs_broad_phase;
    HyrObjectLayerPair object_layer_pair;
    PhysicsSystem system;
    JobSystemThreadPool jobs;
    TempAllocatorImpl temporary_allocator;
    BodySlot *bodies = nullptr;
    ConstraintSlot constraints[HYR_PHYSICS3D_CONSTRAINT_CAPACITY]{};
    uint32_t body_capacity = 0;
    uint64_t world_identity = 0u;
    uint64_t topology_generation = 1u;

    HyrPhysics3D(uint32_t max_bodies, uint32_t max_pairs, uint32_t max_contacts, uint32_t workers)
        : jobs(static_cast<int>(kMaxJobs), static_cast<int>(kMaxBarriers),
               workers == 0 ? -1 : static_cast<int>(workers)),
          temporary_allocator(16u * 1024u * 1024u),
          body_capacity(max_bodies) {
        bodies = new (std::nothrow) BodySlot[body_capacity];
        if (bodies == nullptr) return;
        system.Init(max_bodies, 0, max_pairs, max_contacts,
                    broad_phase_layers, object_vs_broad_phase, object_layer_pair);
    }

    ~HyrPhysics3D() {
        for (ConstraintSlot &slot : constraints) {
            if (slot.alive != 0) {
                system.RemoveConstraint(slot.constraint.GetPtr());
                slot.constraint = nullptr;
                slot.alive = 0;
            }
        }
        if (bodies != nullptr) {
            BodyInterface &body_interface = system.GetBodyInterface();
            for (uint32_t i = 0; i < body_capacity; ++i) {
                if (bodies[i].alive != 0) {
                    body_interface.RemoveBody(bodies[i].id);
                    body_interface.DestroyBody(bodies[i].id);
                }
            }
            delete[] bodies;
            bodies = nullptr;
        }
    }

    BodySlot *body_slot(HyrPhysics3DBodyHandle handle) {
        if (!valid_handle(handle) || handle.index > body_capacity) return nullptr;
        BodySlot &slot = bodies[handle.index - 1u];
        return slot.alive != 0 && slot.generation == handle.generation ? &slot : nullptr;
    }
    const BodySlot *body_slot(HyrPhysics3DBodyHandle handle) const {
        if (!valid_handle(handle) || handle.index > body_capacity) return nullptr;
        const BodySlot &slot = bodies[handle.index - 1u];
        return slot.alive != 0 && slot.generation == handle.generation ? &slot : nullptr;
    }
    ConstraintSlot *constraint_slot(HyrPhysics3DConstraintHandle handle) {
        if (!valid_handle(handle) || handle.index > HYR_PHYSICS3D_CONSTRAINT_CAPACITY) return nullptr;
        ConstraintSlot &slot = constraints[handle.index - 1u];
        return slot.alive != 0 && slot.generation == handle.generation ? &slot : nullptr;
    }
};

namespace {

void advance_topology_generation(HyrPhysics3D *world) {
    ++world->topology_generation;
    if (world->topology_generation == 0u) world->topology_generation = 1u;
}

uint32_t count_active_bodies(const HyrPhysics3D *world) {
    uint32_t count = 0u;
    for (uint32_t index = 0u; index < world->body_capacity; ++index) {
        if (world->bodies[index].alive != 0u) ++count;
    }
    return count;
}

uint32_t count_active_constraints(const HyrPhysics3D *world) {
    uint32_t count = 0u;
    for (const HyrPhysics3D::ConstraintSlot &slot : world->constraints) {
        if (slot.alive != 0u) ++count;
    }
    return count;
}

HyrPhysics3DStatus measure_jolt_state(
    HyrPhysics3D *world, size_t *out_size) {
    HyrSnapshotRecorder recorder(nullptr,
        HYR_PHYSICS3D_SNAPSHOT_MAX_BYTES - HYR_PHYSICS3D_SNAPSHOT_HEADER_BYTES,
        false);
    world->system.SaveState(recorder);
    if (recorder.IsFailed() ||
        recorder.position() >
            HYR_PHYSICS3D_SNAPSHOT_MAX_BYTES - HYR_PHYSICS3D_SNAPSHOT_HEADER_BYTES) {
        return HYR_PHYSICS3D_CAPACITY;
    }
    *out_size = recorder.position();
    return HYR_PHYSICS3D_OK;
}

bool restore_jolt_state(
    HyrPhysics3D *world, const uint8_t *payload, size_t payload_size) {
    HyrSnapshotRecorder recorder(
        const_cast<uint8_t *>(payload), payload_size, true);
    const bool restored = world->system.RestoreState(recorder);
    return restored && !recorder.IsFailed() &&
        recorder.position() == payload_size;
}

} // namespace

extern "C" {

HyrPhysics3D *hyr_physics3d_create(const HyrPhysics3DConfig *config) {
    HyrPhysics3DConfig defaults{};
    if (config == nullptr) {
        defaults.max_bodies = 4096u;
        defaults.max_body_pairs = 16384u;
        defaults.max_contact_constraints = 8192u;
        defaults.worker_threads = 0u;
        defaults.gravity[1] = -9.81f;
        config = &defaults;
    }
    if (config->max_bodies == 0u || config->max_bodies > 65536u ||
        config->max_body_pairs == 0u || config->max_contact_constraints == 0u ||
        !finite3(config->gravity)) return nullptr;

    std::call_once(g_jolt_once, initialize_jolt);
    HyrPhysics3D *world = new (std::nothrow) HyrPhysics3D(
        config->max_bodies, config->max_body_pairs,
        config->max_contact_constraints, config->worker_threads);
    if (world == nullptr || world->bodies == nullptr) {
        delete world;
        return nullptr;
    }
    world->world_identity = allocate_world_identity();
    if (world->world_identity == 0u) {
        delete world;
        return nullptr;
    }
    world->system.SetGravity(vec3(config->gravity));
    return world;
}

void hyr_physics3d_destroy(HyrPhysics3D *world) {
    delete world;
}

HyrPhysics3DStatus hyr_physics3d_step(
    HyrPhysics3D *world, float delta_seconds, uint32_t collision_steps) {
    if (world == nullptr || !std::isfinite(delta_seconds) ||
        delta_seconds <= 0.0f || delta_seconds > 0.25f ||
        collision_steps == 0u || collision_steps > 16u) return HYR_PHYSICS3D_INVALID;
    const EPhysicsUpdateError status = world->system.Update(
        delta_seconds, static_cast<int>(collision_steps),
        &world->temporary_allocator, &world->jobs);
    return status == EPhysicsUpdateError::None ? HYR_PHYSICS3D_OK : HYR_PHYSICS3D_BACKEND_ERROR;
}

HyrPhysics3DStatus hyr_physics3d_create_body(
    HyrPhysics3D *world, const HyrPhysics3DBodyDesc *desc,
    HyrPhysics3DBodyHandle *out_handle) {
    if (world == nullptr || desc == nullptr || out_handle == nullptr ||
        !finite3(desc->position) || !finite4(desc->rotation_xyzw) ||
        !finite3(desc->linear_velocity) || !finite3(desc->angular_velocity) ||
        !std::isfinite(desc->friction) || desc->friction < 0.0f ||
        !std::isfinite(desc->restitution) || desc->restitution < 0.0f ||
        !std::isfinite(desc->linear_damping) || desc->linear_damping < 0.0f ||
        !std::isfinite(desc->angular_damping) || desc->angular_damping < 0.0f ||
        desc->motion < HYR_PHYSICS3D_MOTION_STATIC ||
        desc->motion > HYR_PHYSICS3D_MOTION_DYNAMIC) return HYR_PHYSICS3D_INVALID;

    uint32_t slot_index = world->body_capacity;
    for (uint32_t i = 0; i < world->body_capacity; ++i) {
        if (world->bodies[i].alive == 0) { slot_index = i; break; }
    }
    if (slot_index == world->body_capacity) return HYR_PHYSICS3D_CAPACITY;

    Ref<Shape> shape;
    if (desc->shape == HYR_PHYSICS3D_SHAPE_BOX) {
        if (!finite3(desc->half_extents) || desc->half_extents[0] <= 0.0f ||
            desc->half_extents[1] <= 0.0f || desc->half_extents[2] <= 0.0f) return HYR_PHYSICS3D_INVALID;
        shape = new BoxShape(vec3(desc->half_extents), 0.02f);
    } else if (desc->shape == HYR_PHYSICS3D_SHAPE_SPHERE) {
        if (!std::isfinite(desc->radius) || desc->radius <= 0.0f) return HYR_PHYSICS3D_INVALID;
        shape = new SphereShape(desc->radius);
    } else if (desc->shape == HYR_PHYSICS3D_SHAPE_CAPSULE) {
        if (!std::isfinite(desc->radius) || !std::isfinite(desc->half_height) ||
            desc->radius <= 0.0f || desc->half_height < 0.0f) return HYR_PHYSICS3D_INVALID;
        shape = new CapsuleShape(desc->half_height, desc->radius);
    } else if (desc->shape == HYR_PHYSICS3D_SHAPE_CONVEX_HULL) {
        if (desc->hull_points_xyz == nullptr || desc->hull_point_count < 4u ||
            desc->hull_point_count > HYR_PHYSICS3D_MAX_HULL_POINTS) return HYR_PHYSICS3D_INVALID;
        Array<Vec3> points;
        points.reserve(static_cast<Size>(desc->hull_point_count));
        for (uint32_t i = 0; i < desc->hull_point_count; ++i) {
            const float *p = desc->hull_points_xyz + static_cast<size_t>(i) * 3u;
            if (!finite3(p)) return HYR_PHYSICS3D_INVALID;
            points.push_back(vec3(p));
        }
        ConvexHullShapeSettings settings(points, 0.02f);
        ShapeSettings::ShapeResult result = settings.Create();
        if (result.HasError()) return HYR_PHYSICS3D_BACKEND_ERROR;
        shape = result.Get();
    } else {
        return HYR_PHYSICS3D_INVALID;
    }

    const EMotionType motion = desc->motion == HYR_PHYSICS3D_MOTION_STATIC
        ? EMotionType::Static
        : (desc->motion == HYR_PHYSICS3D_MOTION_KINEMATIC
            ? EMotionType::Kinematic : EMotionType::Dynamic);
    const ObjectLayer layer = desc->motion == HYR_PHYSICS3D_MOTION_STATIC
        ? kStaticLayer : kMovingLayer;
    BodyCreationSettings settings(shape.GetPtr(), RVec3(
        desc->position[0], desc->position[1], desc->position[2]),
        quat4(desc->rotation_xyzw), motion, layer);
    settings.mLinearVelocity = vec3(desc->linear_velocity);
    settings.mAngularVelocity = vec3(desc->angular_velocity);
    settings.mFriction = desc->friction;
    settings.mRestitution = desc->restitution;
    settings.mLinearDamping = desc->linear_damping;
    settings.mAngularDamping = desc->angular_damping;
    settings.mAllowSleeping = desc->allow_sleeping != 0;
    settings.mMotionQuality = desc->continuous_collision != 0 && motion == EMotionType::Dynamic
        ? EMotionQuality::LinearCast : EMotionQuality::Discrete;

    BodyInterface &body_interface = world->system.GetBodyInterface();
    const BodyID id = body_interface.CreateAndAddBody(settings, EActivation::Activate);
    if (id.IsInvalid()) return HYR_PHYSICS3D_CAPACITY;

    HyrPhysics3D::BodySlot &slot = world->bodies[slot_index];
    slot.id = id;
    slot.alive = 1;
    out_handle->index = slot_index + 1u;
    out_handle->generation = slot.generation;
    advance_topology_generation(world);
    return HYR_PHYSICS3D_OK;
}

HyrPhysics3DStatus hyr_physics3d_destroy_joint(
    HyrPhysics3D *world, HyrPhysics3DConstraintHandle handle) {
    if (world == nullptr || !valid_handle(handle) ||
        handle.index > HYR_PHYSICS3D_CONSTRAINT_CAPACITY) return HYR_PHYSICS3D_INVALID;
    HyrPhysics3D::ConstraintSlot &slot = world->constraints[handle.index - 1u];
    if (slot.alive == 0 || slot.generation != handle.generation) return HYR_PHYSICS3D_NOT_FOUND;
    world->system.RemoveConstraint(slot.constraint.GetPtr());
    slot.constraint = nullptr;
    slot.alive = 0;
    ++slot.generation;
    if (slot.generation == 0u) slot.generation = 1u;
    advance_topology_generation(world);
    return HYR_PHYSICS3D_OK;
}

HyrPhysics3DStatus hyr_physics3d_destroy_body(HyrPhysics3D *world, HyrPhysics3DBodyHandle handle) {
    if (world == nullptr) return HYR_PHYSICS3D_INVALID;
    HyrPhysics3D::BodySlot *slot = world->body_slot(handle);
    if (slot == nullptr) return HYR_PHYSICS3D_NOT_FOUND;

    for (uint32_t i = 0; i < HYR_PHYSICS3D_CONSTRAINT_CAPACITY; ++i) {
        HyrPhysics3D::ConstraintSlot &constraint = world->constraints[i];
        if (constraint.alive != 0 &&
            ((constraint.a.index == handle.index && constraint.a.generation == handle.generation) ||
             (constraint.b.index == handle.index && constraint.b.generation == handle.generation))) {
            (void)hyr_physics3d_destroy_joint(world, {i + 1u, constraint.generation});
        }
    }
    BodyInterface &body_interface = world->system.GetBodyInterface();
    body_interface.RemoveBody(slot->id);
    body_interface.DestroyBody(slot->id);
    slot->alive = 0;
    ++slot->generation;
    if (slot->generation == 0u) slot->generation = 1u;
    advance_topology_generation(world);
    return HYR_PHYSICS3D_OK;
}

HyrPhysics3DStatus hyr_physics3d_get_body_state(
    HyrPhysics3D *world, HyrPhysics3DBodyHandle handle,
    HyrPhysics3DBodyState *out_state) {
    if (world == nullptr || out_state == nullptr) return HYR_PHYSICS3D_INVALID;
    const HyrPhysics3D::BodySlot *slot = world->body_slot(handle);
    if (slot == nullptr) return HYR_PHYSICS3D_NOT_FOUND;
    RVec3 position;
    Quat rotation;
    Vec3 linear, angular;
    const BodyInterface &body_interface = world->system.GetBodyInterface();
    body_interface.GetPositionAndRotation(slot->id, position, rotation);
    body_interface.GetLinearAndAngularVelocity(slot->id, linear, angular);
    out_state->position[0] = static_cast<float>(position.GetX());
    out_state->position[1] = static_cast<float>(position.GetY());
    out_state->position[2] = static_cast<float>(position.GetZ());
    out_state->rotation_xyzw[0] = rotation.GetX();
    out_state->rotation_xyzw[1] = rotation.GetY();
    out_state->rotation_xyzw[2] = rotation.GetZ();
    out_state->rotation_xyzw[3] = rotation.GetW();
    out_state->linear_velocity[0] = linear.GetX();
    out_state->linear_velocity[1] = linear.GetY();
    out_state->linear_velocity[2] = linear.GetZ();
    out_state->angular_velocity[0] = angular.GetX();
    out_state->angular_velocity[1] = angular.GetY();
    out_state->angular_velocity[2] = angular.GetZ();
    out_state->active = static_cast<uint8_t>(body_interface.IsActive(slot->id));
    return HYR_PHYSICS3D_OK;
}

HyrPhysics3DStatus hyr_physics3d_set_transform(
    HyrPhysics3D *world, HyrPhysics3DBodyHandle handle,
    const float position[3], const float rotation_xyzw[4], int activate) {
    if (world == nullptr || !finite3(position) || !finite4(rotation_xyzw)) return HYR_PHYSICS3D_INVALID;
    const HyrPhysics3D::BodySlot *slot = world->body_slot(handle);
    if (slot == nullptr) return HYR_PHYSICS3D_NOT_FOUND;
    world->system.GetBodyInterface().SetPositionAndRotation(
        slot->id, RVec3(position[0], position[1], position[2]), quat4(rotation_xyzw),
        activate != 0 ? EActivation::Activate : EActivation::DontActivate);
    return HYR_PHYSICS3D_OK;
}

HyrPhysics3DStatus hyr_physics3d_set_velocity(
    HyrPhysics3D *world, HyrPhysics3DBodyHandle handle,
    const float linear_velocity[3], const float angular_velocity[3]) {
    if (world == nullptr || !finite3(linear_velocity) || !finite3(angular_velocity)) return HYR_PHYSICS3D_INVALID;
    const HyrPhysics3D::BodySlot *slot = world->body_slot(handle);
    if (slot == nullptr) return HYR_PHYSICS3D_NOT_FOUND;
    world->system.GetBodyInterface().SetLinearAndAngularVelocity(
        slot->id, vec3(linear_velocity), vec3(angular_velocity));
    return HYR_PHYSICS3D_OK;
}

HyrPhysics3DStatus hyr_physics3d_add_force(
    HyrPhysics3D *world, HyrPhysics3DBodyHandle handle, const float force[3]) {
    if (world == nullptr || !finite3(force)) return HYR_PHYSICS3D_INVALID;
    const HyrPhysics3D::BodySlot *slot = world->body_slot(handle);
    if (slot == nullptr) return HYR_PHYSICS3D_NOT_FOUND;
    world->system.GetBodyInterface().AddForce(slot->id, vec3(force));
    return HYR_PHYSICS3D_OK;
}

HyrPhysics3DStatus hyr_physics3d_add_impulse(
    HyrPhysics3D *world, HyrPhysics3DBodyHandle handle, const float impulse[3]) {
    if (world == nullptr || !finite3(impulse)) return HYR_PHYSICS3D_INVALID;
    const HyrPhysics3D::BodySlot *slot = world->body_slot(handle);
    if (slot == nullptr) return HYR_PHYSICS3D_NOT_FOUND;
    world->system.GetBodyInterface().AddImpulse(slot->id, vec3(impulse));
    return HYR_PHYSICS3D_OK;
}

HyrPhysics3DStatus hyr_physics3d_create_fixed_joint(
    HyrPhysics3D *world, HyrPhysics3DBodyHandle a, HyrPhysics3DBodyHandle b,
    HyrPhysics3DConstraintHandle *out_handle) {
    if (world == nullptr || out_handle == nullptr || a.index == b.index) return HYR_PHYSICS3D_INVALID;
    HyrPhysics3D::BodySlot *body_a = world->body_slot(a);
    HyrPhysics3D::BodySlot *body_b = world->body_slot(b);
    if (body_a == nullptr || body_b == nullptr) return HYR_PHYSICS3D_NOT_FOUND;
    uint32_t index = HYR_PHYSICS3D_CONSTRAINT_CAPACITY;
    for (uint32_t i = 0; i < HYR_PHYSICS3D_CONSTRAINT_CAPACITY; ++i) {
        if (world->constraints[i].alive == 0) { index = i; break; }
    }
    if (index == HYR_PHYSICS3D_CONSTRAINT_CAPACITY) return HYR_PHYSICS3D_CAPACITY;

    BodyLockWrite lock_a(world->system.GetBodyLockInterface(), body_a->id);
    if (!lock_a.Succeeded()) return HYR_PHYSICS3D_NOT_FOUND;
    BodyLockWrite lock_b(world->system.GetBodyLockInterface(), body_b->id);
    if (!lock_b.Succeeded()) return HYR_PHYSICS3D_NOT_FOUND;
    FixedConstraintSettings settings;
    settings.mAutoDetectPoint = true;
    Ref<Constraint> constraint = settings.Create(*lock_a.GetBody(), *lock_b.GetBody());
    if (constraint == nullptr) return HYR_PHYSICS3D_BACKEND_ERROR;
    world->system.AddConstraint(constraint.GetPtr());
    HyrPhysics3D::ConstraintSlot &slot = world->constraints[index];
    slot.constraint = constraint;
    slot.a = a;
    slot.b = b;
    slot.alive = 1;
    out_handle->index = index + 1u;
    out_handle->generation = slot.generation;
    advance_topology_generation(world);
    return HYR_PHYSICS3D_OK;
}

HyrPhysics3DStatus hyr_physics3d_create_hinge_joint(
    HyrPhysics3D *world, HyrPhysics3DBodyHandle a, HyrPhysics3DBodyHandle b,
    const float anchor[3], const float axis[3],
    float min_angle, float max_angle, HyrPhysics3DConstraintHandle *out_handle) {
    if (world == nullptr || out_handle == nullptr || a.index == b.index ||
        !finite3(anchor) || !finite3(axis) || !std::isfinite(min_angle) ||
        !std::isfinite(max_angle) || min_angle < -3.141593f ||
        max_angle > 3.141593f || min_angle > max_angle) return HYR_PHYSICS3D_INVALID;
    const float axis_length = std::sqrt(axis[0] * axis[0] + axis[1] * axis[1] + axis[2] * axis[2]);
    if (axis_length < 1.0e-5f) return HYR_PHYSICS3D_INVALID;
    HyrPhysics3D::BodySlot *body_a = world->body_slot(a);
    HyrPhysics3D::BodySlot *body_b = world->body_slot(b);
    if (body_a == nullptr || body_b == nullptr) return HYR_PHYSICS3D_NOT_FOUND;
    uint32_t index = HYR_PHYSICS3D_CONSTRAINT_CAPACITY;
    for (uint32_t i = 0; i < HYR_PHYSICS3D_CONSTRAINT_CAPACITY; ++i) {
        if (world->constraints[i].alive == 0) { index = i; break; }
    }
    if (index == HYR_PHYSICS3D_CONSTRAINT_CAPACITY) return HYR_PHYSICS3D_CAPACITY;

    BodyLockWrite lock_a(world->system.GetBodyLockInterface(), body_a->id);
    if (!lock_a.Succeeded()) return HYR_PHYSICS3D_NOT_FOUND;
    BodyLockWrite lock_b(world->system.GetBodyLockInterface(), body_b->id);
    if (!lock_b.Succeeded()) return HYR_PHYSICS3D_NOT_FOUND;
    const Vec3 hinge_axis(axis[0] / axis_length, axis[1] / axis_length, axis[2] / axis_length);
    Vec3 normal = hinge_axis.Cross(Vec3::sAxisX());
    if (normal.LengthSq() < 1.0e-4f) normal = hinge_axis.Cross(Vec3::sAxisZ());
    normal = normal.Normalized();
    HingeConstraintSettings settings;
    settings.mAutoDetectPoint = false;
    settings.mPoint1 = RVec3(anchor[0], anchor[1], anchor[2]);
    settings.mPoint2 = settings.mPoint1;
    settings.mHingeAxis1 = hinge_axis;
    settings.mHingeAxis2 = hinge_axis;
    settings.mNormalAxis1 = normal;
    settings.mNormalAxis2 = normal;
    settings.mLimitsMin = min_angle;
    settings.mLimitsMax = max_angle;
    Ref<Constraint> constraint = settings.Create(*lock_a.GetBody(), *lock_b.GetBody());
    if (constraint == nullptr) return HYR_PHYSICS3D_BACKEND_ERROR;
    world->system.AddConstraint(constraint.GetPtr());
    HyrPhysics3D::ConstraintSlot &slot = world->constraints[index];
    slot.constraint = constraint;
    slot.a = a;
    slot.b = b;
    slot.alive = 1;
    out_handle->index = index + 1u;
    out_handle->generation = slot.generation;
    advance_topology_generation(world);
    return HYR_PHYSICS3D_OK;
}

HyrPhysics3DStatus hyr_physics3d_raycast(
    HyrPhysics3D *world, const float origin[3], const float direction[3],
    float max_distance, HyrPhysics3DRayHit *out_hit, int *out_hit_found) {
    if (world == nullptr || out_hit == nullptr || out_hit_found == nullptr ||
        !finite3(origin) || !finite3(direction) || !std::isfinite(max_distance) ||
        max_distance <= 0.0f || max_distance > kVectorLimit) return HYR_PHYSICS3D_INVALID;
    const float length = std::sqrt(direction[0] * direction[0] +
        direction[1] * direction[1] + direction[2] * direction[2]);
    if (length < 1.0e-6f) return HYR_PHYSICS3D_INVALID;
    const Vec3 ray_direction(direction[0] * max_distance / length,
        direction[1] * max_distance / length, direction[2] * max_distance / length);
    const RRayCast ray(RVec3(origin[0], origin[1], origin[2]), ray_direction);
    RayCastResult hit;
    *out_hit_found = world->system.GetNarrowPhaseQuery().CastRay(ray, hit) ? 1 : 0;
    if (*out_hit_found == 0) return HYR_PHYSICS3D_OK;

    out_hit->fraction = hit.mFraction;
    const RVec3 point = ray.GetPointOnRay(hit.mFraction);
    out_hit->point[0] = static_cast<float>(point.GetX());
    out_hit->point[1] = static_cast<float>(point.GetY());
    out_hit->point[2] = static_cast<float>(point.GetZ());
    out_hit->body = {0u, 0u};
    for (uint32_t i = 0; i < world->body_capacity; ++i) {
        if (world->bodies[i].alive != 0 && world->bodies[i].id == hit.mBodyID) {
            out_hit->body.index = i + 1u;
            out_hit->body.generation = world->bodies[i].generation;
            break;
        }
    }
    return HYR_PHYSICS3D_OK;
}

HyrPhysics3DStatus hyr_physics3d_state_save(
    HyrPhysics3D *world, uint8_t *output,
    size_t output_capacity, size_t *out_required_bytes) {
    if (world == nullptr || out_required_bytes == nullptr ||
        ranges_overlap(world, sizeof(*world),
            out_required_bytes, sizeof(*out_required_bytes)) ||
        ranges_overlap(world->bodies,
            static_cast<size_t>(world->body_capacity) * sizeof(HyrPhysics3D::BodySlot),
            out_required_bytes, sizeof(*out_required_bytes))) {
        return HYR_PHYSICS3D_INVALID;
    }

    size_t payload_size = 0u;
    const HyrPhysics3DStatus measure_status = measure_jolt_state(world, &payload_size);
    if (measure_status != HYR_PHYSICS3D_OK) return measure_status;
    const size_t required = HYR_PHYSICS3D_SNAPSHOT_HEADER_BYTES + payload_size;
    if (output != nullptr && output_capacity >= required &&
        (ranges_overlap(world, sizeof(*world), output, required) ||
         ranges_overlap(world->bodies,
            static_cast<size_t>(world->body_capacity) * sizeof(HyrPhysics3D::BodySlot),
            output, required) ||
         ranges_overlap(output, required,
            out_required_bytes, sizeof(*out_required_bytes)))) {
        return HYR_PHYSICS3D_INVALID;
    }
    *out_required_bytes = required;
    if (output == nullptr || output_capacity < required) {
        return HYR_PHYSICS3D_BUFFER_SMALL;
    }

    HyrSnapshotRecorder recorder(
        output + HYR_PHYSICS3D_SNAPSHOT_HEADER_BYTES, payload_size, false);
    world->system.SaveState(recorder);
    if (recorder.IsFailed() || recorder.position() != payload_size) {
        return HYR_PHYSICS3D_BACKEND_ERROR;
    }

    std::memcpy(output, "HYRJPS1\0", 8u);
    write_u32_le(output + 8u, HYR_PHYSICS3D_SNAPSHOT_VERSION);
    write_u32_le(output + 12u, HYR_PHYSICS3D_SNAPSHOT_HEADER_BYTES);
    write_u32_le(output + 16u, kJoltVersionMajor);
    write_u32_le(output + 20u, kJoltVersionMinor);
    write_u32_le(output + 24u, kJoltVersionPatch);
    write_u64_le(output + 28u, world->world_identity);
    write_u64_le(output + 36u, world->topology_generation);
    write_u32_le(output + 44u, world->body_capacity);
    write_u32_le(output + 48u, count_active_bodies(world));
    write_u32_le(output + 52u, count_active_constraints(world));
    write_u32_le(output + 56u, static_cast<uint32_t>(payload_size));
    write_u32_le(output + kSnapshotCrcOffset,
        snapshot_crc32(output, payload_size));
    return HYR_PHYSICS3D_OK;
}

HyrPhysics3DStatus hyr_physics3d_state_restore(
    HyrPhysics3D *world, const uint8_t *snapshot, size_t snapshot_bytes) {
    if (world == nullptr || snapshot == nullptr ||
        snapshot_bytes < HYR_PHYSICS3D_SNAPSHOT_HEADER_BYTES ||
        snapshot_bytes > HYR_PHYSICS3D_SNAPSHOT_MAX_BYTES ||
        ranges_overlap(world, sizeof(*world), snapshot, snapshot_bytes) ||
        ranges_overlap(world->bodies,
            static_cast<size_t>(world->body_capacity) * sizeof(HyrPhysics3D::BodySlot),
            snapshot, snapshot_bytes)) {
        return HYR_PHYSICS3D_INVALID;
    }
    if (std::memcmp(snapshot, "HYRJPS1\0", 8u) != 0 ||
        read_u32_le(snapshot + 8u) != HYR_PHYSICS3D_SNAPSHOT_VERSION ||
        read_u32_le(snapshot + 12u) != HYR_PHYSICS3D_SNAPSHOT_HEADER_BYTES) {
        return HYR_PHYSICS3D_CORRUPT;
    }
    if (read_u32_le(snapshot + 16u) != kJoltVersionMajor ||
        read_u32_le(snapshot + 20u) != kJoltVersionMinor ||
        read_u32_le(snapshot + 24u) != kJoltVersionPatch) {
        return HYR_PHYSICS3D_STALE;
    }

    const uint64_t saved_world_identity = read_u64_le(snapshot + 28u);
    const uint64_t saved_topology = read_u64_le(snapshot + 36u);
    const uint32_t saved_capacity = read_u32_le(snapshot + 44u);
    const uint32_t saved_body_count = read_u32_le(snapshot + 48u);
    const uint32_t saved_constraint_count = read_u32_le(snapshot + 52u);
    const uint32_t payload_size = read_u32_le(snapshot + 56u);
    if (static_cast<size_t>(payload_size) +
            HYR_PHYSICS3D_SNAPSHOT_HEADER_BYTES != snapshot_bytes) {
        return HYR_PHYSICS3D_CORRUPT;
    }
    if (saved_world_identity != world->world_identity ||
        saved_topology != world->topology_generation ||
        saved_capacity != world->body_capacity ||
        saved_body_count != count_active_bodies(world) ||
        saved_constraint_count != count_active_constraints(world)) {
        return HYR_PHYSICS3D_STALE;
    }
    if (read_u32_le(snapshot + kSnapshotCrcOffset) !=
        snapshot_crc32(snapshot, payload_size)) {
        return HYR_PHYSICS3D_CORRUPT;
    }

    /* Keep a bounded rollback copy so a malformed Jolt stream cannot leave
     * this world half-restored if the backend rejects the payload. */
    size_t backup_size = 0u;
    const HyrPhysics3DStatus measure_status =
        measure_jolt_state(world, &backup_size);
    if (measure_status != HYR_PHYSICS3D_OK) return measure_status;

    std::vector<uint8_t> backup;
    try {
        backup.resize(backup_size);
    } catch (const std::bad_alloc &) {
        return HYR_PHYSICS3D_CAPACITY;
    }
    HyrSnapshotRecorder backup_writer(
        backup.empty() ? nullptr : backup.data(), backup_size, false);
    world->system.SaveState(backup_writer);
    if (backup_writer.IsFailed() || backup_writer.position() != backup_size) {
        return HYR_PHYSICS3D_BACKEND_ERROR;
    }

    if (restore_jolt_state(world,
            snapshot + HYR_PHYSICS3D_SNAPSHOT_HEADER_BYTES, payload_size)) {
        return HYR_PHYSICS3D_OK;
    }

    const bool rolled_back = restore_jolt_state(
        world, backup.empty() ? nullptr : backup.data(), backup_size);
    return rolled_back ? HYR_PHYSICS3D_CORRUPT : HYR_PHYSICS3D_BACKEND_ERROR;
}

} // extern "C"
