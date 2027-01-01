#ifndef HYR_UUUX_H
#define HYR_UUUX_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HYR_UUUX_MAX_NODES 128u

typedef enum HyrUuuxStatus {
    HYR_UUUX_OK = 0,
    HYR_UUUX_INVALID,
    HYR_UUUX_CAPACITY,
    HYR_UUUX_NOT_FOUND,
    HYR_UUUX_NO_FOCUSABLE
} HyrUuuxStatus;

typedef enum HyrUuuxRole {
    HYR_UUUX_ROLE_GROUP = 1,
    HYR_UUUX_ROLE_BUTTON,
    HYR_UUUX_ROLE_TOGGLE,
    HYR_UUUX_ROLE_SLIDER,
    HYR_UUUX_ROLE_TEXT,
    HYR_UUUX_ROLE_MENU_ITEM,
    HYR_UUUX_ROLE_DIALOG
} HyrUuuxRole;

#define HYR_UUUX_VISIBLE   UINT8_C(0x01)
#define HYR_UUUX_ENABLED   UINT8_C(0x02)
#define HYR_UUUX_FOCUSABLE UINT8_C(0x04)

typedef struct HyrUuuxNode {
    uint32_t node_id;
    uint32_t parent_id; /* zero marks a root node. */
    uint32_t label_id;  /* stable localization/accessibility string key. */
    uint16_t tab_index;
    uint8_t role;
    uint8_t flags;
} HyrUuuxNode;

typedef struct HyrUuuxTree {
    HyrUuuxNode nodes[HYR_UUUX_MAX_NODES];
    uint32_t count;
    uint32_t focused_node_id;
    uint32_t initialized;
} HyrUuuxTree;

typedef struct HyrUuuxActivation {
    uint32_t node_id;
    uint32_t label_id;
    uint8_t role;
    uint8_t reserved[3];
} HyrUuuxActivation;

HyrUuuxStatus hyr_uuux_tree_init(HyrUuuxTree *tree);
HyrUuuxStatus hyr_uuux_add_node(HyrUuuxTree *tree, HyrUuuxNode node);
HyrUuuxStatus hyr_uuux_update_node(HyrUuuxTree *tree, HyrUuuxNode node);
HyrUuuxStatus hyr_uuux_focus_first(HyrUuuxTree *tree);
HyrUuuxStatus hyr_uuux_move_focus(HyrUuuxTree *tree, int direction);
HyrUuuxStatus hyr_uuux_activate(
    const HyrUuuxTree *tree, HyrUuuxActivation *out_activation);

#ifdef __cplusplus
}
#endif
#endif
