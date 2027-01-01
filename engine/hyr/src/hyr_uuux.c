#include "hyr/hyr_uuux.h"

#include <string.h>

static int node_valid(const HyrUuuxNode *node) {
    return node != NULL && node->node_id != 0u && node->label_id != 0u &&
        node->role >= HYR_UUUX_ROLE_GROUP && node->role <= HYR_UUUX_ROLE_DIALOG &&
        (node->flags & (uint8_t)~(HYR_UUUX_VISIBLE | HYR_UUUX_ENABLED | HYR_UUUX_FOCUSABLE)) == 0u &&
        ((node->flags & HYR_UUUX_FOCUSABLE) == 0u ||
         (node->role != HYR_UUUX_ROLE_GROUP && node->role != HYR_UUUX_ROLE_TEXT));
}

static int node_can_focus(const HyrUuuxNode *node) {
    const uint8_t needed = HYR_UUUX_VISIBLE | HYR_UUUX_ENABLED | HYR_UUUX_FOCUSABLE;
    return (node->flags & needed) == needed;
}

static int find_node_index(const HyrUuuxTree *tree, uint32_t node_id) {
    for (uint32_t i = 0u; i < tree->count; ++i) {
        if (tree->nodes[i].node_id == node_id) return (int)i;
    }
    return -1;
}

HyrUuuxStatus hyr_uuux_tree_init(HyrUuuxTree *tree) {
    if (tree == NULL) return HYR_UUUX_INVALID;
    memset(tree, 0, sizeof(*tree));
    tree->initialized = 1u;
    return HYR_UUUX_OK;
}

HyrUuuxStatus hyr_uuux_add_node(HyrUuuxTree *tree, HyrUuuxNode node) {
    if (tree == NULL || tree->initialized != 1u || !node_valid(&node)) {
        return HYR_UUUX_INVALID;
    }
    if (node.parent_id != 0u && find_node_index(tree, node.parent_id) < 0) {
        return HYR_UUUX_NOT_FOUND;
    }
    if (find_node_index(tree, node.node_id) >= 0) return HYR_UUUX_INVALID;
    if (tree->count >= HYR_UUUX_MAX_NODES) return HYR_UUUX_CAPACITY;
    tree->nodes[tree->count++] = node;
    return HYR_UUUX_OK;
}

static int parent_chain_valid(
    const HyrUuuxTree *tree, uint32_t child_id, uint32_t parent_id) {
    uint32_t traversed = 0u;
    while (parent_id != 0u) {
        if (parent_id == child_id || traversed++ >= tree->count) return 0;
        const int index = find_node_index(tree, parent_id);
        if (index < 0) return 0;
        parent_id = tree->nodes[(uint32_t)index].parent_id;
    }
    return 1;
}

HyrUuuxStatus hyr_uuux_update_node(HyrUuuxTree *tree, HyrUuuxNode node) {
    if (tree == NULL || tree->initialized != 1u || !node_valid(&node)) {
        return HYR_UUUX_INVALID;
    }
    const int index = find_node_index(tree, node.node_id);
    if (index < 0) return HYR_UUUX_NOT_FOUND;
    if (node.parent_id != 0u && find_node_index(tree, node.parent_id) < 0) {
        return HYR_UUUX_NOT_FOUND;
    }
    if (!parent_chain_valid(tree, node.node_id, node.parent_id)) {
        return HYR_UUUX_INVALID;
    }
    tree->nodes[(uint32_t)index] = node;
    if (tree->focused_node_id == node.node_id && !node_can_focus(&node)) {
        tree->focused_node_id = 0u;
    }
    return HYR_UUUX_OK;
}

static int focus_before(const HyrUuuxNode *left, const HyrUuuxNode *right) {
    if (left->tab_index != right->tab_index) return left->tab_index < right->tab_index;
    return left->node_id < right->node_id;
}

HyrUuuxStatus hyr_uuux_focus_first(HyrUuuxTree *tree) {
    if (tree == NULL || tree->initialized != 1u) return HYR_UUUX_INVALID;
    const HyrUuuxNode *best = NULL;
    for (uint32_t i = 0u; i < tree->count; ++i) {
        const HyrUuuxNode *node = &tree->nodes[i];
        if (node_can_focus(node) && (best == NULL || focus_before(node, best))) best = node;
    }
    if (best == NULL) {
        tree->focused_node_id = 0u;
        return HYR_UUUX_NO_FOCUSABLE;
    }
    tree->focused_node_id = best->node_id;
    return HYR_UUUX_OK;
}

HyrUuuxStatus hyr_uuux_move_focus(HyrUuuxTree *tree, int direction) {
    if (tree == NULL || tree->initialized != 1u ||
        (direction != -1 && direction != 1)) return HYR_UUUX_INVALID;
    const int current_index = find_node_index(tree, tree->focused_node_id);
    const HyrUuuxNode *current = current_index >= 0
        ? &tree->nodes[(uint32_t)current_index] : NULL;
    const HyrUuuxNode *best = NULL;
    const HyrUuuxNode *wrap = NULL;

    for (uint32_t i = 0u; i < tree->count; ++i) {
        const HyrUuuxNode *node = &tree->nodes[i];
        if (!node_can_focus(node)) continue;
        if (wrap == NULL || (direction > 0
            ? focus_before(node, wrap) : focus_before(wrap, node))) wrap = node;
        if (current == NULL) continue;
        if (direction > 0 && focus_before(current, node) &&
            (best == NULL || focus_before(node, best))) best = node;
        if (direction < 0 && focus_before(node, current) &&
            (best == NULL || focus_before(best, node))) best = node;
    }
    if (best == NULL) best = wrap;
    if (best == NULL) {
        tree->focused_node_id = 0u;
        return HYR_UUUX_NO_FOCUSABLE;
    }
    tree->focused_node_id = best->node_id;
    return HYR_UUUX_OK;
}

HyrUuuxStatus hyr_uuux_activate(
    const HyrUuuxTree *tree, HyrUuuxActivation *out_activation) {
    if (tree == NULL || tree->initialized != 1u || out_activation == NULL) {
        return HYR_UUUX_INVALID;
    }
    const int index = find_node_index(tree, tree->focused_node_id);
    if (index < 0) return HYR_UUUX_NOT_FOUND;
    const HyrUuuxNode *node = &tree->nodes[(uint32_t)index];
    if (!node_can_focus(node)) return HYR_UUUX_NOT_FOUND;
    out_activation->node_id = node->node_id;
    out_activation->label_id = node->label_id;
    out_activation->role = node->role;
    memset(out_activation->reserved, 0, sizeof(out_activation->reserved));
    return HYR_UUUX_OK;
}
