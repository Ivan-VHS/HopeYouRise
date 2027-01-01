const std = @import("std");

const engine_sources = &.{
    "engine/hyr/src/hyr.c",
    "engine/hyr/src/input.c",
    "engine/hyr/src/hyr_combat.c",
    "engine/hyr/src/hyr_ai.c",
    "engine/hyr/src/hyr_particles.c",
    "engine/hyr/src/hyr_camera_rig.c",
    "engine/hyr/src/hyr_system_graph.c",
    "engine/hyr/src/broadphase.c",
    "engine/hyr/src/navgrid.c",
    "engine/hyr/src/event_bus.c",
    "engine/hyr/src/pack.c",
    "engine/hyr/src/render.c",
    "engine/hyr/src/render_plus.c",
    "engine/hyr/src/animation.c",
    "engine/hyr/src/collision.c",
    "engine/hyr/src/physics.c",
    "engine/hyr/src/scene.c",
    "engine/hyr/src/rollback.c",
    "engine/hyr/src/session.c",
    "engine/hyr/src/replay.c",
    "engine/hyr/src/techniques.c",
    "engine/hyr/src/texture_import.c",
};

const test_sources = .{
    .{ .name = "test_hyr", .path = "engine/hyr/tests/test_hyr.c" },
    .{ .name = "test_render_plus", .path = "engine/hyr/tests/test_render_plus.c" },
    .{ .name = "test_techniques", .path = "engine/hyr/tests/test_techniques.c" },
    .{ .name = "test_hyr_systems", .path = "engine/hyr/tests/test_hyr_systems.c" },
    .{ .name = "test_hyr_texture", .path = "engine/hyr/tests/test_hyr_texture.c" },
    .{ .name = "test_hyr_replay", .path = "engine/hyr/tests/test_hyr_replay.c" },
    .{ .name = "test_hyr_session", .path = "engine/hyr/tests/test_hyr_session.c" },
};

pub fn build(b: *std.Build) void {
    const target = b.standardTargetOptions(.{});
    const optimize = b.standardOptimizeOption(.{});

    const engine = b.addLibrary(.{
        .name = "hyr",
        .linkage = .static,
        .root_module = b.createModule(.{
            .target = target,
            .optimize = optimize,
            .link_libc = true,
        }),
    });
    engine.root_module.addIncludePath(b.path("engine/hyr/include"));
    engine.root_module.addCSourceFiles(.{
        .files = engine_sources,
        .flags = &.{ "-std=c17", "-Wall", "-Wextra", "-Wpedantic", "-Wconversion", "-Wshadow" },
    });

    if (target.result.os.tag == .linux or target.result.os.tag == .macos) {
        engine.root_module.linkSystemLibrary("m", .{});
    }

    b.installArtifact(engine);

    const test_step = b.step("test", "Build and run the HYR native C17 test suite for the selected target");
    inline for (test_sources) |test_spec| {
        const test_module = b.createModule(.{
            .target = target,
            .optimize = optimize,
            .link_libc = true,
        });
        test_module.addIncludePath(b.path("engine/hyr/include"));
        test_module.addCSourceFile(.{
            .file = b.path(test_spec.path),
            .flags = &.{ "-std=c17", "-Wall", "-Wextra", "-Wpedantic", "-Wconversion", "-Wshadow", "-UNDEBUG" },
        });
        test_module.linkLibrary(engine);

        const test_executable = b.addExecutable(.{
            .name = test_spec.name,
            .root_module = test_module,
        });
        const run_test = b.addRunArtifact(test_executable);
        test_step.dependOn(&run_test.step);
    }
}