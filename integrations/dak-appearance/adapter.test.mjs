import test from "node:test";
import assert from "node:assert/strict";
import { readFile } from "node:fs/promises";
import { fileURLToPath } from "node:url";
import { dirname, join } from "node:path";

const root = dirname(fileURLToPath(import.meta.url));
const manifest = JSON.parse(await readFile(join(root, "adapter.v1.json"), "utf8"));
const css = await readFile(join(root, "theme.css"), "utf8");

test("adapter belongs to the expected repository and remains opt-in", () => {
  assert.equal(manifest.contract, "dak.appearance.adapter.v1");
  assert.equal(manifest.consumer.repository, "Ivan-VHS/HopeYouRise");
  assert.equal(manifest.activation.status, "prepared-opt-in");
});
test("all three DAK theme profiles are declared in the contract and stylesheet", () => {
  assert.deepEqual(manifest.themes.map(theme => theme.id), ["signal-gold", "ivory", "blackline"]);
  for (const id of ["signal-gold", "ivory", "blackline"]) assert.match(css, new RegExp('data-dak-theme="' + id + '"'));
});
test("accessibility hooks and product-domain guard are present", () => {
  assert.equal(manifest.constraints.min_touch_target_px, 44);
  assert.equal(manifest.constraints.focus_visible, true);
  assert.equal(manifest.constraints.reduced_motion, true);
  assert.ok(manifest.constraints.guard.length > 20);
  assert.match(css, /:focus-visible/);
  assert.match(css, /prefers-reduced-motion/);
  assert.match(css, /min-height:44px/);
});
