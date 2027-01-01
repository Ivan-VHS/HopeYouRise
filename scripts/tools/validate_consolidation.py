#!/usr/bin/env python3
"""Validate that every declared source repository has a real, path-backed contribution."""

from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[1]
MANIFEST = ROOT / "provenance" / "manifest.v1.json"


def load_manifest() -> dict[str, Any]:
    try:
        data = json.loads(MANIFEST.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        raise ValueError(f"cannot read provenance manifest: {exc}") from exc
    if data.get("schema") != "hyr.provenance-manifest/v1":
        raise ValueError("unsupported provenance manifest schema")
    return data


def validate() -> list[str]:
    errors: list[str] = []
    data = load_manifest()
    integrations = data.get("integrations")
    if not isinstance(integrations, list) or not integrations:
        return ["manifest integrations must be a non-empty array"]

    seen: set[str] = set()
    for index, item in enumerate(integrations):
        prefix = f"integrations[{index}]"
        if not isinstance(item, dict):
            errors.append(f"{prefix} must be an object")
            continue

        repository = item.get("repository")
        role = item.get("role")
        transfer = item.get("transfer")
        artifacts = item.get("artifacts")

        if not isinstance(repository, str) or not repository.strip():
            errors.append(f"{prefix}.repository is required")
        elif repository in seen:
            errors.append(f"duplicate repository entry: {repository}")
        else:
            seen.add(repository)

        if not isinstance(role, str) or len(role.strip()) < 24:
            errors.append(f"{prefix}.role must describe a substantive contribution")
        if not isinstance(transfer, str) or not transfer.strip():
            errors.append(f"{prefix}.transfer must be explicit")
        if not isinstance(item.get("license"), str) or not item["license"].strip():
            errors.append(f"{prefix}.license must be explicit")

        if not isinstance(artifacts, list) or not artifacts:
            errors.append(f"{prefix}.artifacts must contain at least one repository path")
            continue

        for relative in artifacts:
            if not isinstance(relative, str) or not relative.strip():
                errors.append(f"{prefix} contains an empty artifact path")
                continue
            candidate = (ROOT / relative).resolve()
            try:
                candidate.relative_to(ROOT)
            except ValueError:
                errors.append(f"{prefix} path escapes repository: {relative}")
                continue
            if not candidate.is_file():
                errors.append(f"{prefix} artifact does not exist: {relative}")

    required = {"Ivan-VHS/" + name for name in (
        "HopeYouRise", "Reaper", "Potreby", "Pytyliki", "OPlague",
        "Kaskad", "SAM", "Kungen", "DIND", "Noi", "Builder-UPT",
        "VentuSample", "DAK"
    )}
    missing = sorted(required - seen)
    if missing:
        errors.append("missing repository contributions: " + ", ".join(missing))

    readme = (ROOT / "README.md").read_text(encoding="utf-8")
    architecture = (ROOT / "docs" / "ARCHITECTURE.md").read_text(encoding="utf-8")
    if "general-purpose game engine" not in readme:
        errors.append("README must identify HopeYouRise as a general-purpose game engine")
    if "HopeYouRise is not a game" not in architecture:
        errors.append("architecture must preserve the engine/game boundary")

    # The engine must not acquire a parallel audio runtime or creative DSP suite.
    forbidden_audio_paths = (
        ROOT / "engine" / "hyr" / "src" / "audio.c",
        ROOT / "engine" / "hyr" / "include" / "hyr" / "audio.h",
        ROOT / "engine" / "hyr" / "include" / "hyr" / "hyr_audio.h",
    )
    for path in forbidden_audio_paths:
        if path.exists():
            errors.append(f"audio implementation is outside HYR scope: {path.relative_to(ROOT)}")

    return errors


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--quiet", action="store_true")
    args = parser.parse_args()
    try:
        errors = validate()
    except ValueError as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        return 2
    if errors:
        for error in errors:
            print(f"ERROR: {error}", file=sys.stderr)
        return 1
    if not args.quiet:
        count = len(load_manifest()["integrations"])
        print(f"Consolidation manifest valid: {count} repository contributions verified.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
