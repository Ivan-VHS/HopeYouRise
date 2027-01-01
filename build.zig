const std = @import("std");

const c_flags = &.{
    "-std=c17",
    "-Wall",
    "-Wextra",
    "-Wpedantic",
    "-Wconversion",
    "-Wshadow",
};

const test_c_flags = &.{
    "-std=c17",
    "-Wall",
    "-Wextra",
    "-Wpedantic",
    "-Wconversion",
    "-Wshadow",
    "-UNDEBUG",
};

const engine_sources = &.{
    "engine/hyr/src/hyr.c",
    "engine/hyr/src/scene.c",
    "engine/hyr/src/input.c",
    "engine/hyr/src/hyr_combat.c",
    "engine/hyr/src/hyr_ai.c",
    "engine/hyr/src/hyr_particles.c",
    "engine/hyr/src/hyr_camera_rig.c",
    "engine/hyr/src/hyr_system_graph.c",
    "engine/hyr/src/broadphase.c",
    "engine/hyr/src/navgrid.c",
    "engine/hyr/src/event_bus.c",
    "engine/hyr/src/render.c",
    "engine/hyr/src/render_plus.c",
    "engine/hyr/src/animation.c",
    "engine/hyr/src/collision.c",
    "engine/hyr/src/physics.c",
    "engine/hyr/src/rollback.c",
    "engine/hyr/src/replay.c",
    "engine/hyr/src/techniques.c",
    "engine/hyr/src/texture_import.c",
    "engine/hyr/src/pack.c",
};

const test_sources = .{
    .{ .name = "test_hyr", .path = "engine/hyr/tests/test_hyr.c" },
    .{ .name = "test_render_plus", .path = "engine/hyr/tests/test_render_plus.c" },
    .{ .name = "test_techniques", .path = "engine/hyr/tests/test_techniques.c" },
    .{ .name = "test_hyr_systems", .path = "engine/hyr/tests/test_hyr_systems.c" },
    .{ .name = "test_hyr_texture", .path = "engine/hyr/tests/test_hyr_texture.c" },
    .{ .name = "test_pack", .path = "engine/hyr/tests/test_pack.c" },
    .{ .name = "test_hyr_physics", .path = "engine/hyr/tests/test_hyr_physics.c" },
    .{ .name = "test_hyr_replay", .path = "engine/hyr/tests/test_hyr_replay.c" },
    .{ .name = "test_hyr_rollback", .path = "engine/hyr/tests/test_hyr_rollback.c" },
    .{ .name = "test_runtime_expansion", .path = "engine/hyr/tests/test_runtime_expansion.c" },
};

pub fn build(b: *std.Build) void {
    const target = b.standardTargetOptions(.{});
    const optimize = b.standardOptimizeOption(.{});

    const engine_module = b.createModule(.{
        .target = target,
        .optimize = optimize,
        .link_libc = true,
    });
    engine_module.addIncludePath(b.path("engine/hyr/include"));
    engine_module.addCSourceFiles(.{
        .files = engine_sources,
        .flags = c_flags,
    });

    if (target.result.os.tag == .linux) {
        engine_module.addCSourceFile(.{
            .file = b.path("engine/hyr/src/host_linux.c"),
            .flags = c_flags,
        });
    }
    if (target.result.os.tag == .linux or target.result.os.tag == .macos) {
        engine_module.linkSystemLibrary("m", .{});
    }

    const engine = b.addLibrary(.{
        .name = "hyr",
        .linkage = .static,
        .root_module = engine_module,
    });
    b.installArtifact(engine);

    const example_module = b.createModule(.{
        .target = target,
        .optimize = optimize,
        .link_libc = true,
    });
    example_module.addIncludePath(b.path("engine/hyr/include"));
    example_module.addCSourceFile(.{
        .file = b.path("engine/hyr/examples/minimal_game/main.c"),
        .flags = c_flags,
    });
    example_module.linkLibrary(engine);
    const example = b.addExecutable(.{
        .name = "hyr-minimal-game",
        .root_module = example_module,
    });
    b.installArtifact(example);

    const test_step = b.step("test", "Build and run all standalone HYR C17 runtime tests");
    inline for (test_sources) |test_spec| {
        const test_module = b.createModule(.{
            .target = target,
            .optimize = optimize,
            .link_libc = true,
        });
        test_module.addIncludePath(b.path("engine/hyr/include"));
        test_module.addCSourceFile(.{
            .file = b.path(test_spec.path),
            .flags = test_c_flags,
        });
        test_module.linkLibrary(engine);

        const test_executable = b.addExecutable(.{
            .name = test_spec.name,
            .root_module = test_module,
        });
        const run_test = b.addRunArtifact(test_executable);
        test_step.dependOn(&run_test.step);
    }

    const bridge_module = b.createModule(.{
        .target = target,
        .optimize = optimize,
        .link_libc = true,
    });
    bridge_module.addIncludePath(b.path("engine/hyr/include"));
    bridge_module.addCSourceFiles(.{
        .files = &.{
            "engine/hyr/src/editor_bridge.c",
            "engine/hyr/tests/test_editor_bridge.c",
        },
        .flags = c_flags ++ &.{"-UNDEBUG"},
    });
    bridge_module.linkLibrary(engine);
    const bridge_test = b.addExecutable(.{
        .name = "test_editor_bridge",
        .root_module = bridge_module,
    });
    const run_bridge_test = b.addRunArtifact(bridge_test);
    test_step.dependOn(&run_bridge_test.step);

    if (target.result.os.tag == .linux) {
        const host_test_module = b.createModule(.{
            .target = target,
            .optimize = optimize,
            .link_libc = true,
        });
        host_test_module.addIncludePath(b.path("engine/hyr/include"));
        host_test_module.addCSourceFile(.{
            .file = b.path("engine/hyr/tests/test_host_linux.c"),
            .flags = c_flags ++ &.{"-UNDEBUG"},
        });
        host_test_module.linkLibrary(engine);
        const host_test = b.addExecutable(.{
            .name = "test_host_linux",
            .root_module = host_test_module,
        });
        const run_host_test = b.addRunArtifact(host_test);
        test_step.dependOn(&run_host_test.step);
    }

    const example_step = b.step("example", "Build and run the public-header minimal game consumer");
    const run_example = b.addRunArtifact(example);
    example_step.dependOn(&run_example.step);
    test_step.dependOn(&run_example.step);
}
