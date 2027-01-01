#include "hyr/hyr.h"

#include <inttypes.h>
#include <stdio.h>

int main(void)
{
    HyrWorld world;
    HyrHandle player;
    HyrReport report;
    HyrDrawCommand commands[4];
    HyrSurface surface;
    HyrCamera camera = {0, 0, HYR_Q16_ONE};
    uint32_t pixels[64u * 64u];
    size_t command_count = 0u;
    size_t visible_pixels = 0u;
    size_t index;
    uint64_t state_hash = 0u;

    if (hyr_world_init(&world, UINT64_C(1), 60u) != HYR_OK) {
        fputs("HYR: world initialization failed\n", stderr);
        return 1;
    }
    if (hyr_entity_create(&world, &player) != HYR_OK ||
        hyr_transform_set(&world, player, (HyrTransform){
            16 * HYR_Q16_ONE, 16 * HYR_Q16_ONE,
            HYR_Q16_ONE, HYR_Q16_ONE
        }) != HYR_OK ||
        hyr_velocity_set(&world, player, 60 * HYR_Q16_ONE, 0) != HYR_OK ||
        hyr_sprite_set(&world, player, (HyrSprite){
            UINT32_C(0xffffd400), 8, 8, 0,
            0u, 0u, 0u, 0u, 0u, 0u
        }) != HYR_OK) {
        fputs("HYR: player setup failed\n", stderr);
        return 1;
    }

    if (hyr_advance(&world, UINT64_C(16666667), 4u, &report) != HYR_OK ||
        report.steps != 1u || report.tick != 1u) {
        fputs("HYR: fixed-step simulation failed\n", stderr);
        return 1;
    }

    if (hyr_build_draw_list(&world, camera, commands, 4u, &command_count) != HYR_OK ||
        command_count != 1u || commands[0].entity_generation != player.generation) {
        fputs("HYR: draw-list contract failed\n", stderr);
        return 1;
    }

    surface = (HyrSurface){pixels, sizeof(pixels), 64u, 64u, 64u};
    if (hyr_render(&world, surface, camera, UINT32_C(0xff101010)) != HYR_OK) {
        fputs("HYR: CPU reference render failed\n", stderr);
        return 1;
    }
    for (index = 0u; index < 64u * 64u; ++index) {
        if (pixels[index] == UINT32_C(0xffffd400)) ++visible_pixels;
    }
    if (visible_pixels == 0u) {
        fputs("HYR: expected player pixels were not rendered\n", stderr);
        return 1;
    }

    if (hyr_world_state_hash(&world, &state_hash) != HYR_OK) {
        fputs("HYR: state hash failed\n", stderr);
        return 1;
    }

    printf("HopeYouRise minimal consumer: tick=%" PRIu64
           " draw_commands=%zu visible_pixels=%zu state_hash=%016" PRIx64 "\n",
           report.tick, command_count, visible_pixels, state_hash);
    return 0;
}
