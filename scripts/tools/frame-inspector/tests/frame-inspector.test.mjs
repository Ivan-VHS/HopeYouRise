import test from "node:test";
import assert from "node:assert/strict";
import { clampZoom, formatRgba, formatBytes, pixelCoordinate } from "../frame-inspector.mjs";

test("zoom is clamped to the supported inspection range", () => {
  assert.equal(clampZoom(0), 0.1);
  assert.equal(clampZoom(1), 1);
  assert.equal(clampZoom(99), 8);
  assert.equal(clampZoom(Number.NaN), 1);
});

test("pixel colors are normalized and retain alpha only when needed", () => {
  assert.equal(formatRgba(255, 214, 0), "#FFD600");
  assert.equal(formatRgba(12.4, 15.6, 16, 128), "#0C101080");
  assert.equal(formatRgba(-5, 300, 1), "#00FF01");
});

test("pointer coordinates map to bounded source pixels", () => {
  assert.equal(pixelCoordinate(50, 0, 100, 200), 100);
  assert.equal(pixelCoordinate(-20, 0, 100, 200), 0);
  assert.equal(pixelCoordinate(120, 0, 100, 200), 199);
  assert.equal(pixelCoordinate(0, 0, 0, 200), null);
});

test("byte sizes are stable and readable", () => {
  assert.equal(formatBytes(0), "0 B");
  assert.equal(formatBytes(1024), "1.00 KB");
  assert.equal(formatBytes(1024 * 1024), "1.00 MB");
  assert.equal(formatBytes(-1), "—");
});
