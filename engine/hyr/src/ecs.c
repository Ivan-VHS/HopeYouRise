#include "hyr/hyr_ecs.h"

#include <limits.h>
#include <string.h>

static int is_power_of_two(size_t value) {
    return value != 0u && (value & (value - 1u)) == 0u;
}

static int checked_add(size_t left, size_t right, size_t *out) {
    if (out == NULL || left > SIZE_MAX - right) {
        return 0;
    }
    *out = left + right;
    return 1;
}

static int checked_multiply(size_t left, size_t right, size_t *out) {
    if (out == NULL || (right != 0u && left > SIZE_MAX / right)) {
        return 0;
    }
    *out = left * right;
    return 1;
}

static int align_up(size_t value, size_t alignment, size_t *out) {
    size_t mask;

    if (!is_power_of_two(alignment) || out == NULL) {
        return 0;
    }
    mask = alignment - 1u;
    if (value > SIZE_MAX - mask) {
        return 0;
    }

    *out = (value + mask) & ~mask;
    return 1;
}

static uint64_t registered_component_mask(const HyrEcsWorld *world) {
    uint64_t mask = 0u;

    for (uint32_t id = 0u; id < HYR_ECS_MAX_COMPONENTS; ++id) {
        if (world->component_registered[id] != 0u) {
            mask |= HYR_ECS_COMPONENT_BIT(id);
        }
    }
    return mask;
}

static HyrEcsStatus validate_entity(
    const HyrEcsWorld *world,
    HyrEcsEntity entity,
    const HyrEcsEntitySlot **out_slot) {
    const HyrEcsEntitySlot *slot;
    const HyrEcsChunk *chunk;

    if (world == NULL || entity.world_id == 0u ||
        entity.world_id != world->world_id ||
        entity.index >= HYR_ECS_MAX_ENTITIES ||
        entity.generation == 0u) {
        return HYR_ECS_INVALID;
    }

    slot = &world->entities[entity.index];
    if (slot->active == 0u || slot->generation != entity.generation) {
        return HYR_ECS_STALE;
    }
    if (slot->chunk_index >= HYR_ECS_MAX_CHUNKS ||
        slot->row >= HYR_ECS_MAX_ENTITIES_PER_CHUNK) {
        return HYR_ECS_INVALID;
    }

    chunk = &world->chunks[slot->chunk_index];
    if (chunk->active == 0u ||
        chunk->archetype_index >= world->archetype_count ||
        slot->row >= chunk->count) {
        return HYR_ECS_STALE;
    }

    if (out_slot != NULL) {
        *out_slot = slot;
    }
    return HYR_ECS_OK;
}

static const HyrEcsColumn *find_column(
    const HyrEcsArchetype *archetype,
    uint32_t component_id) {
    for (uint16_t index = 0u; index < archetype->column_count; ++index) {
        if (archetype->columns[index].component_id == component_id) {
            return &archetype->columns[index];
        }
    }
    return NULL;
}

static uint8_t *component_address(
    HyrEcsChunk *chunk,
    const HyrEcsColumn *column,
    uint16_t row) {
    return (uint8_t *)chunk->storage + column->offset +
           (size_t)column->size * row;
}

static const uint8_t *component_address_const(
    const HyrEcsChunk *chunk,
    const HyrEcsColumn *column,
    uint16_t row) {
    return (const uint8_t *)chunk->storage + column->offset +
           (size_t)column->size * row;
}

static HyrEcsStatus build_archetype_layout(
    HyrEcsWorld *world,
    uint64_t component_mask,
    HyrEcsArchetype *out_archetype) {
    if (world == NULL || out_archetype == NULL ||
        (component_mask & ~registered_component_mask(world)) != 0u) {
        return HYR_ECS_INVALID;
    }

    for (uint32_t capacity = HYR_ECS_MAX_ENTITIES_PER_CHUNK;
         capacity > 0u; --capacity) {
        size_t cursor = 0u;
        uint16_t column_count = 0u;
        HyrEcsColumn columns[HYR_ECS_MAX_COMPONENTS];
        int fits = 1;

        for (uint32_t id = 0u; id < HYR_ECS_MAX_COMPONENTS; ++id) {
            const HyrEcsComponentDesc *desc;
            size_t offset;
            size_t bytes;

            if ((component_mask & HYR_ECS_COMPONENT_BIT(id)) == 0u) {
                continue;
            }

            desc = &world->components[id];
            if (!align_up(cursor, desc->alignment, &offset) ||
                !checked_multiply(desc->size, (size_t)capacity, &bytes) ||
                !checked_add(offset, bytes, &cursor) ||
                cursor > HYR_ECS_CHUNK_BYTES) {
                fits = 0;
                break;
            }

            columns[column_count].component_id = id;
            columns[column_count].offset = (uint32_t)offset;
            columns[column_count].size = desc->size;
            columns[column_count].alignment = desc->alignment;
            ++column_count;
        }

        if (fits != 0) {
            memset(out_archetype, 0, sizeof(*out_archetype));
            out_archetype->component_mask = component_mask;
            out_archetype->column_count = column_count;
            out_archetype->chunk_capacity = (uint16_t)capacity;
            memcpy(out_archetype->columns, columns,
                   (size_t)column_count * sizeof(columns[0]));
            return HYR_ECS_OK;
        }
    }

    return HYR_ECS_CAPACITY;
}

static HyrEcsStatus get_or_create_archetype(
    HyrEcsWorld *world,
    uint64_t component_mask,
    uint16_t *out_index) {
    HyrEcsArchetype archetype;
    HyrEcsStatus status;

    for (uint16_t index = 0u; index < world->archetype_count; ++index) {
        if (world->archetypes[index].component_mask == component_mask) {
            *out_index = index;
            return HYR_ECS_OK;
        }
    }

    if (world->archetype_count >= HYR_ECS_MAX_ARCHETYPES) {
        return HYR_ECS_CAPACITY;
    }

    status = build_archetype_layout(world, component_mask, &archetype);
    if (status != HYR_ECS_OK) {
        return status;
    }

    *out_index = world->archetype_count;
    world->archetypes[world->archetype_count] = archetype;
    ++world->archetype_count;
    return HYR_ECS_OK;
}

static HyrEcsStatus get_or_create_chunk(
    HyrEcsWorld *world,
    uint16_t archetype_index,
    uint16_t *out_index) {
    const HyrEcsArchetype *archetype;

    if (archetype_index >= world->archetype_count) {
        return HYR_ECS_INVALID;
    }
    archetype = &world->archetypes[archetype_index];

    for (uint16_t index = 0u; index < HYR_ECS_MAX_CHUNKS; ++index) {
        HyrEcsChunk *chunk = &world->chunks[index];

        if (chunk->active != 0u &&
            chunk->archetype_index == archetype_index &&
            chunk->count < chunk->capacity) {
            *out_index = index;
            return HYR_ECS_OK;
        }
    }

    for (uint16_t index = 0u; index < HYR_ECS_MAX_CHUNKS; ++index) {
        HyrEcsChunk *chunk = &world->chunks[index];

        if (chunk->active == 0u) {
            memset(chunk, 0, sizeof(*chunk));
            chunk->archetype_index = archetype_index;
            chunk->capacity = archetype->chunk_capacity;
            chunk->active = 1u;
            *out_index = index;
            return HYR_ECS_OK;
        }
    }

    return HYR_ECS_CAPACITY;
}

/* Roll back a just-created empty archetype if no chunk can be assigned. */
static HyrEcsStatus get_or_create_storage(
    HyrEcsWorld *world,
    uint64_t component_mask,
    uint16_t *out_archetype_index,
    uint16_t *out_chunk_index) {
    uint16_t previous_archetype_count = world->archetype_count;
    HyrEcsStatus status;

    status = get_or_create_archetype(
        world, component_mask, out_archetype_index);
    if (status != HYR_ECS_OK) {
        return status;
    }

    status = get_or_create_chunk(
        world, *out_archetype_index, out_chunk_index);
    if (status != HYR_ECS_OK &&
        world->archetype_count > previous_archetype_count) {
        --world->archetype_count;
        memset(&world->archetypes[world->archetype_count], 0,
               sizeof(world->archetypes[0]));
    }
    return status;
}

static HyrEcsStatus find_free_entity_slot(
    HyrEcsWorld *world,
    uint32_t *out_index) {
    for (uint32_t index = 0u; index < HYR_ECS_MAX_ENTITIES; ++index) {
        HyrEcsEntitySlot *slot = &world->entities[index];

        if (slot->active == 0u && slot->retired == 0u) {
            if (slot->generation == 0u) {
                slot->generation = 1u;
            }
            *out_index = index;
            return HYR_ECS_OK;
        }
    }
    return HYR_ECS_CAPACITY;
}

static void erase_chunk_row(
    HyrEcsWorld *world,
    uint16_t chunk_index,
    uint16_t row) {
    HyrEcsChunk *chunk = &world->chunks[chunk_index];
    const HyrEcsArchetype *archetype =
        &world->archetypes[chunk->archetype_index];
    uint16_t last_row = (uint16_t)(chunk->count - 1u);

    if (row != last_row) {
        HyrEcsEntity moved_entity = chunk->entities[last_row];

        chunk->entities[row] = moved_entity;
        for (uint16_t index = 0u; index < archetype->column_count; ++index) {
            const HyrEcsColumn *column = &archetype->columns[index];

            memmove(component_address(chunk, column, row),
                    component_address(chunk, column, last_row),
                    column->size);
        }

        if (moved_entity.index < HYR_ECS_MAX_ENTITIES) {
            world->entities[moved_entity.index].chunk_index = chunk_index;
            world->entities[moved_entity.index].row = row;
        }
    }

    memset(&chunk->entities[last_row], 0, sizeof(chunk->entities[last_row]));
    for (uint16_t index = 0u; index < archetype->column_count; ++index) {
        const HyrEcsColumn *column = &archetype->columns[index];
        memset(component_address(chunk, column, last_row), 0, column->size);
    }

    --chunk->count;
    if (chunk->count == 0u) {
        /* Empty chunks return to the shared pool for any archetype. */
        memset(chunk, 0, sizeof(*chunk));
    }
}

HyrEcsStatus hyr_ecs_world_init(HyrEcsWorld *world, uint64_t world_id) {
    if (world == NULL || world_id == 0u) {
        return HYR_ECS_INVALID;
    }

    memset(world, 0, sizeof(*world));
    world->world_id = world_id;
    world->revision = 1u;

    for (uint32_t index = 0u; index < HYR_ECS_MAX_ENTITIES; ++index) {
        world->entities[index].generation = 1u;
    }
    return HYR_ECS_OK;
}

HyrEcsStatus hyr_ecs_component_register(
    HyrEcsWorld *world,
    HyrEcsComponentDesc desc) {
    if (world == NULL || world->world_id == 0u ||
        desc.id >= HYR_ECS_MAX_COMPONENTS ||
        desc.size == 0u || desc.size > HYR_ECS_CHUNK_BYTES ||
        !is_power_of_two(desc.alignment) ||
        desc.alignment > alignof(max_align_t)) {
        return HYR_ECS_INVALID;
    }

    if (world->archetype_count != 0u || world->revision != 1u) {
        return HYR_ECS_BUSY;
    }
    if (world->component_registered[desc.id] != 0u) {
        return HYR_ECS_BUSY;
    }

    world->components[desc.id] = desc;
    world->component_registered[desc.id] = 1u;
    return HYR_ECS_OK;
}

HyrEcsStatus hyr_ecs_entity_create(
    HyrEcsWorld *world,
    uint64_t component_mask,
    HyrEcsEntity *out_entity) {
    HyrEcsStatus status;
    uint32_t entity_index;
    uint16_t archetype_index;
    uint16_t chunk_index;
    HyrEcsChunk *chunk;
    const HyrEcsArchetype *archetype;

    if (world == NULL || out_entity == NULL || world->world_id == 0u ||
        (component_mask & ~registered_component_mask(world)) != 0u) {
        return HYR_ECS_INVALID;
    }
    if (world->revision == UINT64_MAX) {
        return HYR_ECS_OVERFLOW;
    }

    status = find_free_entity_slot(world, &entity_index);
    if (status != HYR_ECS_OK) {
        return status;
    }
    status = get_or_create_storage(
        world, component_mask, &archetype_index, &chunk_index);
    if (status != HYR_ECS_OK) {
        return status;
    }

    chunk = &world->chunks[chunk_index];
    archetype = &world->archetypes[archetype_index];

    {
        uint16_t row = chunk->count;
        HyrEcsEntity entity = {
            world->world_id,
            entity_index,
            world->entities[entity_index].generation
        };

        chunk->entities[row] = entity;
        for (uint16_t index = 0u; index < archetype->column_count; ++index) {
            memset(component_address(chunk, &archetype->columns[index], row),
                   0, archetype->columns[index].size);
        }

        ++chunk->count;
        world->entities[entity_index].chunk_index = chunk_index;
        world->entities[entity_index].row = row;
        world->entities[entity_index].active = 1u;
        *out_entity = entity;
    }

    ++world->revision;
    return HYR_ECS_OK;
}

HyrEcsStatus hyr_ecs_entity_destroy(
    HyrEcsWorld *world,
    HyrEcsEntity entity) {
    const HyrEcsEntitySlot *validated_slot;
    HyrEcsEntitySlot *slot;
    HyrEcsStatus status;
    uint16_t chunk_index;
    uint16_t row;

    if (world == NULL) {
        return HYR_ECS_INVALID;
    }
    if (world->revision == UINT64_MAX) {
        return HYR_ECS_OVERFLOW;
    }

    status = validate_entity(world, entity, &validated_slot);
    if (status != HYR_ECS_OK) {
        return status;
    }

    chunk_index = validated_slot->chunk_index;
    row = validated_slot->row;
    slot = &world->entities[entity.index];

    erase_chunk_row(world, chunk_index, row);
    slot->active = 0u;
    if (slot->generation == UINT32_MAX) {
        slot->retired = 1u;
    } else {
        ++slot->generation;
    }

    ++world->revision;
    return HYR_ECS_OK;
}

HyrEcsStatus hyr_ecs_entity_has(
    const HyrEcsWorld *world,
    HyrEcsEntity entity,
    uint32_t component_id,
    int *out_has) {
    const HyrEcsEntitySlot *slot;
    const HyrEcsArchetype *archetype;
    HyrEcsStatus status;

    if (out_has == NULL || component_id >= HYR_ECS_MAX_COMPONENTS) {
        return HYR_ECS_INVALID;
    }

    status = validate_entity(world, entity, &slot);
    if (status != HYR_ECS_OK) {
        return status;
    }

    archetype = &world->archetypes[
        world->chunks[slot->chunk_index].archetype_index];
    *out_has = (archetype->component_mask &
                HYR_ECS_COMPONENT_BIT(component_id)) != 0u;
    return HYR_ECS_OK;
}

HyrEcsStatus hyr_ecs_component_write(
    HyrEcsWorld *world,
    HyrEcsEntity entity,
    uint32_t component_id,
    const void *data,
    size_t data_size) {
    const HyrEcsEntitySlot *slot;
    HyrEcsChunk *chunk;
    const HyrEcsColumn *column;
    HyrEcsStatus status;

    if (world == NULL || data == NULL ||
        component_id >= HYR_ECS_MAX_COMPONENTS) {
        return HYR_ECS_INVALID;
    }
    if (world->revision == UINT64_MAX) {
        return HYR_ECS_OVERFLOW;
    }

    status = validate_entity(world, entity, &slot);
    if (status != HYR_ECS_OK) {
        return status;
    }

    chunk = &world->chunks[slot->chunk_index];
    column = find_column(
        &world->archetypes[chunk->archetype_index], component_id);
    if (column == NULL) {
        return HYR_ECS_NOT_FOUND;
    }
    if (data_size != column->size) {
        return HYR_ECS_INVALID;
    }

    memcpy(component_address(chunk, column, slot->row), data, data_size);
    ++world->revision;
    return HYR_ECS_OK;
}

HyrEcsStatus hyr_ecs_component_read(
    const HyrEcsWorld *world,
    HyrEcsEntity entity,
    uint32_t component_id,
    void *out_data,
    size_t out_capacity,
    size_t *out_size) {
    const HyrEcsEntitySlot *slot;
    const HyrEcsChunk *chunk;
    const HyrEcsColumn *column;
    HyrEcsStatus status;

    if (world == NULL || out_size == NULL ||
        component_id >= HYR_ECS_MAX_COMPONENTS) {
        return HYR_ECS_INVALID;
    }

    status = validate_entity(world, entity, &slot);
    if (status != HYR_ECS_OK) {
        return status;
    }

    chunk = &world->chunks[slot->chunk_index];
    column = find_column(
        &world->archetypes[chunk->archetype_index], component_id);
    if (column == NULL) {
        return HYR_ECS_NOT_FOUND;
    }

    *out_size = column->size;
    if (out_data == NULL || out_capacity < column->size) {
        return HYR_ECS_BUFFER_SMALL;
    }

    memcpy(out_data,
           component_address_const(chunk, column, slot->row),
           column->size);
    return HYR_ECS_OK;
}

static HyrEcsStatus migrate_entity(
    HyrEcsWorld *world,
    HyrEcsEntity entity,
    uint64_t next_component_mask) {
    const HyrEcsEntitySlot *slot;
    HyrEcsChunk *old_chunk;
    HyrEcsChunk *new_chunk;
    const HyrEcsArchetype *old_archetype;
    const HyrEcsArchetype *new_archetype;
    HyrEcsStatus status;
    uint16_t old_chunk_index;
    uint16_t old_row;
    uint16_t new_archetype_index;
    uint16_t new_chunk_index;
    uint16_t new_row;

    if (world == NULL ||
        (next_component_mask & ~registered_component_mask(world)) != 0u) {
        return HYR_ECS_INVALID;
    }
    if (world->revision == UINT64_MAX) {
        return HYR_ECS_OVERFLOW;
    }

    status = validate_entity(world, entity, &slot);
    if (status != HYR_ECS_OK) {
        return status;
    }

    old_chunk_index = slot->chunk_index;
    old_row = slot->row;
    old_chunk = &world->chunks[old_chunk_index];
    old_archetype = &world->archetypes[old_chunk->archetype_index];

    if (old_archetype->component_mask == next_component_mask) {
        return HYR_ECS_OK;
    }

    status = get_or_create_storage(
        world, next_component_mask,
        &new_archetype_index, &new_chunk_index);
    if (status != HYR_ECS_OK) {
        return status;
    }

    new_chunk = &world->chunks[new_chunk_index];
    new_archetype = &world->archetypes[new_archetype_index];
    new_row = new_chunk->count;
    new_chunk->entities[new_row] = entity;

    for (uint16_t index = 0u; index < new_archetype->column_count; ++index) {
        const HyrEcsColumn *new_column = &new_archetype->columns[index];
        const HyrEcsColumn *old_column =
            find_column(old_archetype, new_column->component_id);
        uint8_t *destination =
            component_address(new_chunk, new_column, new_row);

        if (old_column != NULL) {
            memcpy(destination,
                   component_address(old_chunk, old_column, old_row),
                   new_column->size);
        } else {
            memset(destination, 0, new_column->size);
        }
    }

    ++new_chunk->count;
    erase_chunk_row(world, old_chunk_index, old_row);
    world->entities[entity.index].chunk_index = new_chunk_index;
    world->entities[entity.index].row = new_row;
    ++world->revision;
    return HYR_ECS_OK;
}

HyrEcsStatus hyr_ecs_component_add(
    HyrEcsWorld *world,
    HyrEcsEntity entity,
    uint32_t component_id) {
    const HyrEcsEntitySlot *slot;
    HyrEcsStatus status;
    uint64_t current_mask;

    if (world == NULL || component_id >= HYR_ECS_MAX_COMPONENTS ||
        world->component_registered[component_id] == 0u) {
        return HYR_ECS_INVALID;
    }

    status = validate_entity(world, entity, &slot);
    if (status != HYR_ECS_OK) {
        return status;
    }

    current_mask = world->archetypes[
        world->chunks[slot->chunk_index].archetype_index].component_mask;
    if ((current_mask & HYR_ECS_COMPONENT_BIT(component_id)) != 0u) {
        return HYR_ECS_BUSY;
    }

    return migrate_entity(
        world, entity, current_mask | HYR_ECS_COMPONENT_BIT(component_id));
}

HyrEcsStatus hyr_ecs_component_remove(
    HyrEcsWorld *world,
    HyrEcsEntity entity,
    uint32_t component_id) {
    const HyrEcsEntitySlot *slot;
    HyrEcsStatus status;
    uint64_t current_mask;

    if (world == NULL || component_id >= HYR_ECS_MAX_COMPONENTS ||
        world->component_registered[component_id] == 0u) {
        return HYR_ECS_INVALID;
    }

    status = validate_entity(world, entity, &slot);
    if (status != HYR_ECS_OK) {
        return status;
    }

    current_mask = world->archetypes[
        world->chunks[slot->chunk_index].archetype_index].component_mask;
    if ((current_mask & HYR_ECS_COMPONENT_BIT(component_id)) == 0u) {
        return HYR_ECS_NOT_FOUND;
    }

    return migrate_entity(
        world, entity, current_mask & ~HYR_ECS_COMPONENT_BIT(component_id));
}

HyrEcsStatus hyr_ecs_query_begin(
    const HyrEcsWorld *world,
    uint64_t required_mask,
    HyrEcsQuery *out_query) {
    if (world == NULL || out_query == NULL || world->world_id == 0u ||
        (required_mask & ~registered_component_mask(world)) != 0u) {
        return HYR_ECS_INVALID;
    }

    memset(out_query, 0, sizeof(*out_query));
    out_query->world_id = world->world_id;
    out_query->world_revision = world->revision;
    out_query->required_mask = required_mask;
    return HYR_ECS_OK;
}

HyrEcsStatus hyr_ecs_query_next(
    const HyrEcsWorld *world,
    HyrEcsQuery *query,
    HyrEcsEntity *out_entity,
    int *out_found) {
    if (world == NULL || query == NULL ||
        out_entity == NULL || out_found == NULL) {
        return HYR_ECS_INVALID;
    }
    if (query->world_id != world->world_id ||
        query->world_revision != world->revision) {
        return HYR_ECS_BUSY;
    }
    if (query->finished != 0u) {
        *out_found = 0;
        return HYR_ECS_OK;
    }

    while (query->archetype_index < world->archetype_count) {
        const HyrEcsArchetype *archetype =
            &world->archetypes[query->archetype_index];

        if ((archetype->component_mask & query->required_mask) !=
            query->required_mask) {
            ++query->archetype_index;
            query->chunk_index = 0u;
            query->row = 0u;
            continue;
        }

        while (query->chunk_index < HYR_ECS_MAX_CHUNKS) {
            const HyrEcsChunk *chunk = &world->chunks[query->chunk_index];

            if (chunk->active == 0u ||
                chunk->archetype_index != query->archetype_index) {
                ++query->chunk_index;
                query->row = 0u;
                continue;
            }

            if (query->row < chunk->count) {
                *out_entity = chunk->entities[query->row];
                ++query->row;
                *out_found = 1;
                query->started = 1u;
                return HYR_ECS_OK;
            }

            ++query->chunk_index;
            query->row = 0u;
        }

        ++query->archetype_index;
        query->chunk_index = 0u;
        query->row = 0u;
    }

    query->finished = 1u;
    *out_found = 0;
    return HYR_ECS_OK;
}
