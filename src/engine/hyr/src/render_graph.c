#include "hyr/hyr_render_graph.h"

#include <limits.h>
#include <string.h>

#define RG_MAX_DIMENSION 16384u
#define RG_KNOWN_USAGE (HYR_RG_USAGE_SAMPLED | HYR_RG_USAGE_STORAGE | \
    HYR_RG_USAGE_COLOR_ATTACHMENT | HYR_RG_USAGE_DEPTH_ATTACHMENT | \
    HYR_RG_USAGE_TRANSFER_SRC | HYR_RG_USAGE_TRANSFER_DST)
#define RG_KNOWN_RESOURCE_FLAGS (HYR_RG_RESOURCE_TRANSIENT | \
    HYR_RG_RESOURCE_IMPORTED | HYR_RG_RESOURCE_INITIALIZED | \
    HYR_RG_RESOURCE_EXPORTED)
#define RG_KNOWN_PASS_FLAGS HYR_RG_PASS_ASYNC_COMPUTE
#define RG_KNOWN_CAPABILITIES (HYR_RG_CAP_GRAPHICS | HYR_RG_CAP_COMPUTE | \
    HYR_RG_CAP_TRANSFER | HYR_RG_CAP_ASYNC_COMPUTE | HYR_RG_CAP_HDR | \
    HYR_RG_CAP_MULTIVIEW | HYR_RG_CAP_RAY_TRACING | HYR_RG_CAP_MESH_SHADERS)

typedef struct HyrRenderGraphAliasSlot {
    uint32_t width, height;
    uint16_t format, samples, last_order;
    uint64_t bytes;
} HyrRenderGraphAliasSlot;

static uint64_t pass_mask(size_t count) {
    return count == 64u ? UINT64_MAX : (UINT64_C(1) << count) - UINT64_C(1);
}

static int format_is_depth(uint16_t format) {
    return format == HYR_RG_FORMAT_D24S8 || format == HYR_RG_FORMAT_D32_FLOAT;
}

static uint32_t format_bytes(uint16_t format) {
    switch (format) {
        case HYR_RG_FORMAT_R8: return 1u;
        case HYR_RG_FORMAT_RG8: return 2u;
        case HYR_RG_FORMAT_RGBA8: return 4u;
        case HYR_RG_FORMAT_R16_FLOAT: return 2u;
        case HYR_RG_FORMAT_RG16_FLOAT: return 4u;
        case HYR_RG_FORMAT_RGBA16_FLOAT: return 8u;
        case HYR_RG_FORMAT_R32_FLOAT: return 4u;
        case HYR_RG_FORMAT_D24S8: return 4u;
        case HYR_RG_FORMAT_D32_FLOAT: return 4u;
        default: return 0u;
    }
}

static int samples_valid(uint16_t samples) {
    return samples == 1u || samples == 2u || samples == 4u || samples == 8u;
}

static HyrRenderGraphStatus resource_size(
    const HyrRenderGraphResource *resource, uint64_t *out_bytes) {
    const uint32_t bytes_per_pixel = format_bytes(resource->format);
    uint64_t pixels, bytes;
    if (bytes_per_pixel == 0u || out_bytes == NULL) return HYR_RG_INVALID;
    pixels = (uint64_t)resource->width * (uint64_t)resource->height;
    if (pixels > UINT64_MAX / (uint64_t)bytes_per_pixel) return HYR_RG_OVERFLOW;
    bytes = pixels * (uint64_t)bytes_per_pixel;
    if (bytes > UINT64_MAX / (uint64_t)resource->samples) return HYR_RG_OVERFLOW;
    *out_bytes = bytes * (uint64_t)resource->samples;
    return HYR_RG_OK;
}

static HyrRenderGraphStatus validate_resource(
    const HyrRenderGraphResource *resource, uint64_t *out_bytes) {
    if (resource == NULL || resource->id == 0u ||
        resource->width == 0u || resource->height == 0u ||
        resource->width > RG_MAX_DIMENSION || resource->height > RG_MAX_DIMENSION ||
        resource->format < HYR_RG_FORMAT_R8 ||
        resource->format > HYR_RG_FORMAT_D32_FLOAT ||
        !samples_valid(resource->samples) ||
        resource->usage == 0u || (resource->usage & ~(uint32_t)RG_KNOWN_USAGE) != 0u ||
        (resource->flags & ~(uint32_t)RG_KNOWN_RESOURCE_FLAGS) != 0u) {
        return HYR_RG_INVALID;
    }
    if ((resource->flags & HYR_RG_RESOURCE_IMPORTED) != 0u &&
        ((resource->flags & HYR_RG_RESOURCE_INITIALIZED) == 0u ||
         (resource->flags & HYR_RG_RESOURCE_TRANSIENT) != 0u)) return HYR_RG_INVALID;
    if ((resource->flags & (HYR_RG_RESOURCE_TRANSIENT | HYR_RG_RESOURCE_EXPORTED)) ==
        (HYR_RG_RESOURCE_TRANSIENT | HYR_RG_RESOURCE_EXPORTED)) return HYR_RG_INVALID;
    if (format_is_depth(resource->format)) {
        if ((resource->usage & HYR_RG_USAGE_COLOR_ATTACHMENT) != 0u) return HYR_RG_INVALID;
    } else if ((resource->usage & HYR_RG_USAGE_DEPTH_ATTACHMENT) != 0u) {
        return HYR_RG_INVALID;
    }
    return resource_size(resource, out_bytes);
}

static uint8_t pass_queue(const HyrRenderGraphPass *pass) {
    if ((pass->flags & HYR_RG_PASS_ASYNC_COMPUTE) != 0u) return HYR_RG_QUEUE_ASYNC_COMPUTE;
    switch (pass->kind) {
        case HYR_RG_PASS_GRAPHICS: return HYR_RG_QUEUE_GRAPHICS;
        case HYR_RG_PASS_COMPUTE: return HYR_RG_QUEUE_COMPUTE;
        case HYR_RG_PASS_TRANSFER: return HYR_RG_QUEUE_TRANSFER;
        default: return HYR_RG_QUEUE_EXTERNAL;
    }
}

static uint64_t kind_capability(uint8_t kind) {
    switch (kind) {
        case HYR_RG_PASS_GRAPHICS: return HYR_RG_CAP_GRAPHICS;
        case HYR_RG_PASS_COMPUTE: return HYR_RG_CAP_COMPUTE;
        case HYR_RG_PASS_TRANSFER: return HYR_RG_CAP_TRANSFER;
        default: return 0u;
    }
}

static HyrRenderGraphStatus validate_pass(
    const HyrRenderGraphPass *pass, size_t resource_count, size_t pass_count,
    uint64_t backend_capabilities) {
    const uint64_t valid_resources = pass_mask(resource_count);
    const uint64_t valid_passes = pass_mask(pass_count);
    const uint64_t queue_capability = pass == NULL ? 0u : kind_capability(pass->kind);
    if (pass == NULL || pass->id == 0u || queue_capability == 0u ||
        pass->stage > HYR_RG_STAGE_PRESENT ||
        (pass->flags & (uint16_t)~(uint16_t)RG_KNOWN_PASS_FLAGS) != 0u ||
        ((pass->reads | pass->writes) & ~valid_resources) != 0u ||
        (pass->reads & pass->writes) != 0u ||
        (pass->depends_on & ~valid_passes) != 0u ||
        (pass->required_capabilities & ~(uint64_t)RG_KNOWN_CAPABILITIES) != 0u) {
        return HYR_RG_INVALID;
    }
    if ((backend_capabilities & queue_capability) == 0u ||
        (backend_capabilities & pass->required_capabilities) != pass->required_capabilities) {
        return HYR_RG_UNSUPPORTED;
    }
    if ((pass->flags & HYR_RG_PASS_ASYNC_COMPUTE) != 0u) {
        if (pass->kind != HYR_RG_PASS_COMPUTE) return HYR_RG_INVALID;
        if ((backend_capabilities & HYR_RG_CAP_ASYNC_COMPUTE) == 0u) return HYR_RG_UNSUPPORTED;
    }
    return HYR_RG_OK;
}

static HyrRenderGraphStatus validate_resource_access(
    const HyrRenderGraphPass *pass, const HyrRenderGraphResource *resource,
    int reads, int writes) {
    if (reads) {
        uint32_t required_usage = HYR_RG_USAGE_SAMPLED;
        if (pass->kind == HYR_RG_PASS_TRANSFER) required_usage = HYR_RG_USAGE_TRANSFER_SRC;
        else if (pass->kind == HYR_RG_PASS_COMPUTE) {
            required_usage = HYR_RG_USAGE_SAMPLED | HYR_RG_USAGE_STORAGE;
        }
        if ((resource->usage & required_usage) == 0u) return HYR_RG_INVALID;
    }
    if (writes) {
        uint32_t required_usage;
        if (pass->kind == HYR_RG_PASS_GRAPHICS) {
            required_usage = HYR_RG_USAGE_COLOR_ATTACHMENT | HYR_RG_USAGE_DEPTH_ATTACHMENT;
        } else if (pass->kind == HYR_RG_PASS_COMPUTE) {
            required_usage = HYR_RG_USAGE_STORAGE;
        } else {
            required_usage = HYR_RG_USAGE_TRANSFER_DST;
        }
        if ((resource->usage & required_usage) == 0u) return HYR_RG_INVALID;
    }
    return HYR_RG_OK;
}

static HyrRenderGraphStatus append_barrier(
    HyrRenderGraphPlan *plan, const HyrRenderGraphResource *resource,
    uint16_t source_pass, uint16_t destination_pass,
    uint8_t source_access, uint8_t destination_access,
    uint8_t source_queue, uint8_t destination_queue) {
    HyrRenderGraphBarrier *barrier;
    if (plan->barrier_count >= HYR_RG_MAX_BARRIERS) return HYR_RG_CAPACITY;
    barrier = &plan->barriers[plan->barrier_count++];
    barrier->resource_id = resource->id;
    barrier->source_pass = source_pass;
    barrier->destination_pass = destination_pass;
    barrier->source_access = source_access;
    barrier->destination_access = destination_access;
    barrier->source_queue = source_queue;
    barrier->destination_queue = destination_queue;
    return HYR_RG_OK;
}

static HyrRenderGraphStatus topological_sort(
    size_t pass_count, const uint64_t dependencies[HYR_RG_MAX_PASSES],
    uint16_t out_order[HYR_RG_MAX_PASSES]) {
    uint64_t placed = 0u;
    size_t order_index;
    for (order_index = 0u; order_index < pass_count; ++order_index) {
        size_t pass_index, selected = pass_count;
        for (pass_index = 0u; pass_index < pass_count; ++pass_index) {
            const uint64_t bit = UINT64_C(1) << pass_index;
            if ((placed & bit) == 0u && (dependencies[pass_index] & ~placed) == 0u) {
                selected = pass_index;
                break;
            }
        }
        if (selected == pass_count) return HYR_RG_CYCLE;
        out_order[order_index] = (uint16_t)selected;
        placed |= UINT64_C(1) << selected;
    }
    return HYR_RG_OK;
}

static int alias_compatible(
    const HyrRenderGraphAliasSlot *slot, const HyrRenderGraphResource *resource) {
    return slot->width == resource->width && slot->height == resource->height &&
        slot->format == resource->format && slot->samples == resource->samples;
}

static HyrRenderGraphStatus assign_transient_slots(
    const HyrRenderGraph *graph, HyrRenderGraphPlan *plan) {
    HyrRenderGraphAliasSlot slots[HYR_RG_MAX_RESOURCES];
    uint64_t assigned = 0u;
    size_t slot_count = 0u, processed;
    memset(slots, 0, sizeof slots);
    for (processed = 0u; processed < graph->resource_count; ++processed) {
        size_t candidate = graph->resource_count, index;
        uint16_t earliest = UINT16_MAX;
        for (index = 0u; index < graph->resource_count; ++index) {
            const uint64_t bit = UINT64_C(1) << index;
            const HyrRenderGraphLifetime *life = &plan->resource_lifetimes[index];
            const HyrRenderGraphResource *resource = &graph->resources[index];
            if ((assigned & bit) != 0u ||
                (resource->flags & HYR_RG_RESOURCE_TRANSIENT) == 0u ||
                life->first_order == UINT16_MAX) continue;
            if (candidate == graph->resource_count || life->first_order < earliest) {
                candidate = index;
                earliest = life->first_order;
            }
        }
        if (candidate == graph->resource_count) break;
        assigned |= UINT64_C(1) << candidate;
        {
            const HyrRenderGraphResource *resource = &graph->resources[candidate];
            HyrRenderGraphLifetime *life = &plan->resource_lifetimes[candidate];
            size_t slot_index;
            for (slot_index = 0u; slot_index < slot_count; ++slot_index) {
                if (slots[slot_index].last_order < life->first_order &&
                    alias_compatible(&slots[slot_index], resource)) break;
            }
            if (slot_index == slot_count) {
                if (slot_count >= HYR_RG_MAX_RESOURCES) return HYR_RG_CAPACITY;
                slots[slot_count].width = resource->width;
                slots[slot_count].height = resource->height;
                slots[slot_count].format = resource->format;
                slots[slot_count].samples = resource->samples;
                slots[slot_count].last_order = life->last_order;
                slots[slot_count].bytes = life->bytes;
                if (plan->transient_heap_bytes > UINT64_MAX - life->bytes) return HYR_RG_OVERFLOW;
                plan->transient_heap_bytes += life->bytes;
                ++slot_count;
            } else {
                slots[slot_index].last_order = life->last_order;
            }
            life->alias_slot = (uint16_t)slot_index;
        }
    }
    plan->transient_slot_count = (uint16_t)slot_count;
    return HYR_RG_OK;
}

HyrRenderGraphStatus hyr_render_graph_compile(
    const HyrRenderGraph *graph, uint64_t backend_capabilities,
    HyrRenderGraphPlan *out_plan) {
    HyrRenderGraphPlan candidate;
    uint64_t dependencies[HYR_RG_MAX_PASSES];
    int16_t last_writer[HYR_RG_MAX_RESOURCES];
    uint64_t active_readers[HYR_RG_MAX_RESOURCES];
    uint16_t explicit_order[HYR_RG_MAX_PASSES];
    size_t index;
    HyrRenderGraphStatus status;
    if (graph == NULL || out_plan == NULL || graph->passes == NULL ||
        graph->pass_count == 0u || graph->pass_count > HYR_RG_MAX_PASSES ||
        graph->resource_count > HYR_RG_MAX_RESOURCES ||
        (graph->resource_count != 0u && graph->resources == NULL) ||
        (backend_capabilities & ~(uint64_t)RG_KNOWN_CAPABILITIES) != 0u) return HYR_RG_INVALID;

    memset(&candidate, 0, sizeof candidate);
    memset(dependencies, 0, sizeof dependencies);
    memset(active_readers, 0, sizeof active_readers);
    for (index = 0u; index < HYR_RG_MAX_RESOURCES; ++index) last_writer[index] = -1;
    candidate.pass_count = graph->pass_count;
    candidate.resource_count = graph->resource_count;

    for (index = 0u; index < graph->resource_count; ++index) {
        uint64_t ignored_bytes = 0u;
        size_t other;
        status = validate_resource(&graph->resources[index], &ignored_bytes);
        if (status != HYR_RG_OK) return status;
        for (other = index + 1u; other < graph->resource_count; ++other) {
            if (graph->resources[other].id == graph->resources[index].id) return HYR_RG_INVALID;
        }
    }
    for (index = 0u; index < graph->pass_count; ++index) {
        size_t other;
        status = validate_pass(&graph->passes[index], graph->resource_count,
            graph->pass_count, backend_capabilities);
        if (status != HYR_RG_OK) return status;
        if ((graph->passes[index].depends_on & (UINT64_C(1) << index)) != 0u) return HYR_RG_INVALID;
        dependencies[index] = graph->passes[index].depends_on;
        for (other = index + 1u; other < graph->pass_count; ++other) {
            if (graph->passes[other].id == graph->passes[index].id) return HYR_RG_INVALID;
        }
        for (other = 0u; other < graph->resource_count; ++other) {
            const uint64_t bit = UINT64_C(1) << other;
            const int reads = (graph->passes[index].reads & bit) != 0u;
            const int writes = (graph->passes[index].writes & bit) != 0u;
            if (reads || writes) {
                status = validate_resource_access(&graph->passes[index],
                    &graph->resources[other], reads, writes);
                if (status != HYR_RG_OK) return status;
            }
        }
    }

    status = topological_sort(graph->pass_count, dependencies, explicit_order);
    if (status != HYR_RG_OK) return status;

    for (index = 0u; index < graph->resource_count; ++index) {
        const HyrRenderGraphResource *resource = &graph->resources[index];
        const uint64_t resource_bit = UINT64_C(1) << index;
        size_t order_index;
        int first_access = 1;
        for (order_index = 0u; order_index < graph->pass_count; ++order_index) {
            const uint16_t pass_index = explicit_order[order_index];
            const HyrRenderGraphPass *pass = &graph->passes[pass_index];
            const int reads = (pass->reads & resource_bit) != 0u;
            const int writes = (pass->writes & resource_bit) != 0u;
            if (!reads && !writes) continue;
            if (first_access && (resource->flags & HYR_RG_RESOURCE_INITIALIZED) != 0u) {
                status = append_barrier(&candidate, resource, HYR_RG_NO_PASS,
                    pass_index, 0u,
                    (uint8_t)(reads ? HYR_RG_ACCESS_READ : HYR_RG_ACCESS_WRITE),
                    HYR_RG_QUEUE_EXTERNAL, pass_queue(pass));
                if (status != HYR_RG_OK) return status;
            }
            first_access = 0;
            if (reads) {
                if (last_writer[index] < 0 &&
                    (resource->flags & HYR_RG_RESOURCE_INITIALIZED) == 0u) return HYR_RG_READ_BEFORE_WRITE;
                if (last_writer[index] >= 0) {
                    const uint16_t source = (uint16_t)last_writer[index];
                    dependencies[pass_index] |= UINT64_C(1) << source;
                    status = append_barrier(&candidate, resource, source, pass_index,
                        HYR_RG_ACCESS_WRITE, HYR_RG_ACCESS_READ,
                        pass_queue(&graph->passes[source]), pass_queue(pass));
                    if (status != HYR_RG_OK) return status;
                }
                active_readers[index] |= UINT64_C(1) << pass_index;
            }
            if (writes) {
                if (last_writer[index] >= 0) {
                    const uint16_t source = (uint16_t)last_writer[index];
                    dependencies[pass_index] |= UINT64_C(1) << source;
                    status = append_barrier(&candidate, resource, source, pass_index,
                        HYR_RG_ACCESS_WRITE, HYR_RG_ACCESS_WRITE,
                        pass_queue(&graph->passes[source]), pass_queue(pass));
                    if (status != HYR_RG_OK) return status;
                }
                {
                    uint64_t readers = active_readers[index];
                    while (readers != 0u) {
                        unsigned reader = 0u;
                        while ((readers & (UINT64_C(1) << reader)) == 0u) ++reader;
                        readers &= ~(UINT64_C(1) << reader);
                        dependencies[pass_index] |= UINT64_C(1) << reader;
                        status = append_barrier(&candidate, resource, (uint16_t)reader,
                            pass_index, HYR_RG_ACCESS_READ, HYR_RG_ACCESS_WRITE,
                            pass_queue(&graph->passes[reader]), pass_queue(pass));
                        if (status != HYR_RG_OK) return status;
                    }
                }
                active_readers[index] = 0u;
                last_writer[index] = (int16_t)pass_index;
            }
        }
        if ((resource->flags & HYR_RG_RESOURCE_EXPORTED) != 0u &&
            last_writer[index] < 0) return HYR_RG_INVALID;
    }
    for (index = 0u; index < graph->pass_count; ++index) {
        if ((dependencies[index] & (UINT64_C(1) << index)) != 0u) return HYR_RG_INVALID;
        candidate.dependency_masks[index] = dependencies[index];
    }
    status = topological_sort(graph->pass_count, dependencies, candidate.pass_order);
    if (status != HYR_RG_OK) return status;

    for (index = 0u; index < graph->resource_count; ++index) {
        HyrRenderGraphLifetime *life = &candidate.resource_lifetimes[index];
        uint64_t bytes = 0u;
        size_t order;
        life->resource_id = graph->resources[index].id;
        life->first_order = UINT16_MAX;
        life->last_order = UINT16_MAX;
        life->alias_slot = HYR_RG_NO_ALIAS;
        status = resource_size(&graph->resources[index], &bytes);
        if (status != HYR_RG_OK) return status;
        life->bytes = bytes;
        for (order = 0u; order < graph->pass_count; ++order) {
            const uint16_t pass_index = candidate.pass_order[order];
            const uint64_t mask = UINT64_C(1) << index;
            const HyrRenderGraphPass *pass = &graph->passes[pass_index];
            if (((pass->reads | pass->writes) & mask) == 0u) continue;
            if (life->first_order == UINT16_MAX) life->first_order = (uint16_t)order;
            life->last_order = (uint16_t)order;
        }
    }
    status = assign_transient_slots(graph, &candidate);
    if (status != HYR_RG_OK) return status;
    *out_plan = candidate;
    return HYR_RG_OK;
}

const char *hyr_render_graph_status_string(HyrRenderGraphStatus status) {
    switch (status) {
        case HYR_RG_OK: return "ok";
        case HYR_RG_INVALID: return "invalid render graph";
        case HYR_RG_CAPACITY: return "render graph capacity exceeded";
        case HYR_RG_UNSUPPORTED: return "backend capability unavailable";
        case HYR_RG_CYCLE: return "render graph contains a dependency cycle";
        case HYR_RG_READ_BEFORE_WRITE: return "resource read before first write";
        case HYR_RG_OVERFLOW: return "render resource size overflow";
        default: return "unknown render graph status";
    }
}
