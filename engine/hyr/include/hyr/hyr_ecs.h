#ifndef HYR_ECS_H
#define HYR_ECS_H
#include <stddef.h>
#include <stdint.h>
#include <stdalign.h>
#ifdef __cplusplus
extern "C" {
#endif
#define HYR_ECS_MAX_COMPONENTS 32u
#define HYR_ECS_MAX_ENTITIES 256u
#define HYR_ECS_MAX_ARCHETYPES 32u
#define HYR_ECS_MAX_CHUNKS 64u
#define HYR_ECS_MAX_ENTITIES_PER_CHUNK 64u
#define HYR_ECS_CHUNK_BYTES 4096u
#define HYR_ECS_COMPONENT_BIT(id) (UINT64_C(1) << (id))
typedef enum HyrEcsStatus { HYR_ECS_OK=0, HYR_ECS_INVALID, HYR_ECS_CAPACITY, HYR_ECS_NOT_FOUND, HYR_ECS_STALE, HYR_ECS_BUFFER_SMALL, HYR_ECS_BUSY, HYR_ECS_OVERFLOW } HyrEcsStatus;
typedef struct HyrEcsEntity { uint64_t world_id; uint32_t index; uint32_t generation; } HyrEcsEntity;
typedef struct HyrEcsComponentDesc { uint32_t id; uint32_t size; uint32_t alignment; } HyrEcsComponentDesc;
typedef struct HyrEcsColumn { uint32_t component_id; uint32_t offset; uint32_t size; uint32_t alignment; } HyrEcsColumn;
typedef struct HyrEcsArchetype { uint64_t component_mask; uint16_t column_count; uint16_t chunk_capacity; HyrEcsColumn columns[HYR_ECS_MAX_COMPONENTS]; } HyrEcsArchetype;
typedef struct HyrEcsChunk {
    uint16_t archetype_index, count, capacity, active;
    HyrEcsEntity entities[HYR_ECS_MAX_ENTITIES_PER_CHUNK];
    max_align_t storage[(HYR_ECS_CHUNK_BYTES + sizeof(max_align_t) - 1u) / sizeof(max_align_t)];
} HyrEcsChunk;
typedef struct HyrEcsEntitySlot { uint32_t generation; uint16_t chunk_index, row; uint8_t active, retired, reserved[2]; } HyrEcsEntitySlot;
typedef struct HyrEcsWorld {
    uint64_t world_id, revision;
    HyrEcsComponentDesc components[HYR_ECS_MAX_COMPONENTS];
    uint8_t component_registered[HYR_ECS_MAX_COMPONENTS];
    HyrEcsArchetype archetypes[HYR_ECS_MAX_ARCHETYPES];
    uint16_t archetype_count;
    HyrEcsChunk chunks[HYR_ECS_MAX_CHUNKS];
    HyrEcsEntitySlot entities[HYR_ECS_MAX_ENTITIES];
} HyrEcsWorld;
typedef struct HyrEcsQuery {
    uint64_t world_id, world_revision, required_mask;
    uint16_t archetype_index, chunk_index, row;
    uint8_t started, finished;
} HyrEcsQuery;
/* Fixed-capacity SoA chunks; component registry freezes after first entity creation.
 * Calls on one world are serialized by the owner. IDs are stable values 0..31. */
HyrEcsStatus hyr_ecs_world_init(HyrEcsWorld *world, uint64_t world_id);
HyrEcsStatus hyr_ecs_component_register(HyrEcsWorld *world, HyrEcsComponentDesc desc);
HyrEcsStatus hyr_ecs_entity_create(HyrEcsWorld *world, uint64_t component_mask, HyrEcsEntity *out_entity);
HyrEcsStatus hyr_ecs_entity_destroy(HyrEcsWorld *world, HyrEcsEntity entity);
HyrEcsStatus hyr_ecs_entity_has(const HyrEcsWorld *world, HyrEcsEntity entity, uint32_t component_id, int *out_has);
HyrEcsStatus hyr_ecs_component_write(HyrEcsWorld *world, HyrEcsEntity entity, uint32_t component_id, const void *data, size_t data_size);
HyrEcsStatus hyr_ecs_component_read(const HyrEcsWorld *world, HyrEcsEntity entity, uint32_t component_id, void *out_data, size_t out_capacity, size_t *out_size);
HyrEcsStatus hyr_ecs_component_add(HyrEcsWorld *world, HyrEcsEntity entity, uint32_t component_id);
HyrEcsStatus hyr_ecs_component_remove(HyrEcsWorld *world, HyrEcsEntity entity, uint32_t component_id);
HyrEcsStatus hyr_ecs_query_begin(const HyrEcsWorld *world, uint64_t required_mask, HyrEcsQuery *out_query);
HyrEcsStatus hyr_ecs_query_next(const HyrEcsWorld *world, HyrEcsQuery *query, HyrEcsEntity *out_entity, int *out_found);
#ifdef __cplusplus
}
#endif
#endif
