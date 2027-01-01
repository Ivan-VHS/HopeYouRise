#!/usr/bin/env python3
"""Build a reproducible full-source ZIP for all 13 Ivan-VHS repositories."""

from __future__ import annotations

import argparse
import hashlib
import json
import os
import shutil
import subprocess
import sys
import tempfile
import zipfile
from datetime import datetime, timezone
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[1]
REGISTRY_FILE = ROOT / "provenance/source-repositories.v1.json"
PINS_FILE = ROOT / "provenance/PORTFOLIO_BUNDLE_INPUTS_V1.tsv"
TOTAL_REPOSITORIES = 13
SKIP_DIRS = {
    ".git", ".cache", ".pytest_cache", ".mypy_cache", ".ruff_cache", ".tox",
    ".venv", "venv", "__pycache__", "node_modules", "site-packages",
    "build", "dist", "target", "cmake-build-debug", "cmake-build-release",
}
SKIP_NAMES = {".DS_Store", "Thumbs.db"}
SKIP_SUFFIXES = {".pyc", ".pyo", ".tmp", ".log"}
STORE_SUFFIXES = {
    ".7z", ".avi", ".flac", ".gif", ".gz", ".jpg", ".jpeg", ".m4a",
    ".mkv", ".mov", ".mp3", ".mp4", ".ogg", ".pdf", ".png", ".webm",
    ".webp", ".woff", ".woff2", ".zip", ".xz",
}


class BuildError(RuntimeError):
    pass


def run(args: list[str], cwd: Path | None = None, capture: bool = False) -> str:
    env = os.environ.copy()
    env["GIT_TERMINAL_PROMPT"] = "0"
    result = subprocess.run(
        args, cwd=cwd, env=env, text=True, check=False,
        stdout=subprocess.PIPE if capture else None,
        stderr=subprocess.PIPE if capture else None,
    )
    if result.returncode:
        details = (result.stderr or result.stdout or "").strip() if capture else ""
        raise BuildError(
            f"Command failed ({result.returncode}): {' '.join(args)}"
            + (f"\n{details}" if details else "")
        )
    return (result.stdout or "").strip() if capture else ""


def read_json(path: Path) -> dict[str, Any]:
    try:
        value = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        raise BuildError(f"Cannot read {path}: {exc}") from exc
    if not isinstance(value, dict):
        raise BuildError(f"Expected a JSON object in {path}.")
    return value


def load_sources() -> tuple[dict[str, Any], dict[str, dict[str, str]]]:
    registry = read_json(REGISTRY_FILE)
    if registry.get("schema_version") != 1 or registry.get("archive") != "HopeYouRise":
        raise BuildError("Unsupported source registry schema.")
    entries = registry.get("source_repositories")
    if not isinstance(entries, list) or len(entries) != TOTAL_REPOSITORIES - 1:
        raise BuildError("The source registry must contain 12 companion repositories.")

    by_short = {}
    for item in entries:
        repo = item.get("repository", "")
        folder = item.get("archive_directory", "")
        if not repo.startswith("Ivan-VHS/") or repo.count("/") != 1:
            raise BuildError(f"Invalid repository name: {repo!r}")
        if not folder or Path(folder).is_absolute() or ".." in Path(folder).parts:
            raise BuildError(f"Unsafe archive folder: {folder!r}")
        short = repo.split("/", 1)[1]
        if short in by_short:
            raise BuildError(f"Duplicate source: {repo}")
        by_short[short] = item

    pins = {}
    try:
        lines = PINS_FILE.read_text(encoding="utf-8").splitlines()
    except OSError as exc:
        raise BuildError(f"Cannot read pinned inputs: {exc}") from exc
    for number, raw in enumerate(lines, 1):
        line = raw.strip()
        if not line or line.startswith("#"):
            continue
        fields = line.split("|")
        if len(fields) != 4:
            raise BuildError(f"{PINS_FILE}:{number}: expected repository|branch|commit|archive_directory.")
        name, branch, commit, folder = fields
        if name not in by_short:
            raise BuildError(f"{PINS_FILE}:{number}: unknown repository {name}.")
        source = by_short[name]
        if branch != "main" or folder != source["archive_directory"]:
            raise BuildError(f"{PINS_FILE}:{number}: branch or folder mismatch.")
        if len(commit) not in (40, 64) or any(ch not in "0123456789abcdef" for ch in commit):
            raise BuildError(f"{PINS_FILE}:{number}: invalid Git commit ID.")
        if name in pins:
            raise BuildError(f"{PINS_FILE}:{number}: duplicate source pin.")
        pins[name] = {
            "repository": source["repository"],
            "branch": branch,
            "commit": commit,
            "object_format": "sha256" if len(commit) == 64 else "sha1",
            "archive_directory": folder,
        }

    if set(pins) != set(by_short):
        raise BuildError(f"Pinned repository list mismatch: expected {sorted(by_short)}, found {sorted(pins)}.")
    if registry.get("primary_repository") != "Ivan-VHS/HopeYouRise":
        raise BuildError("The primary repository must be Ivan-VHS/HopeYouRise.")
    return registry, pins


def safe_file(root: Path, relative: str) -> Path:
    path = Path(relative)
    if path.is_absolute() or ".." in path.parts or not path.parts:
        raise BuildError(f"Unsafe repository path: {relative!r}")
    try:
        resolved = (root / path).resolve(strict=True)
        resolved.relative_to(root.resolve())
    except (OSError, ValueError) as exc:
        raise BuildError(f"Missing or escaping path: {relative!r}") from exc
    if not resolved.is_file():
        raise BuildError(f"Not a file: {relative!r}")
    return resolved


def validate_work_order(registry: dict[str, Any], snapshots: dict[str, Path]) -> dict[str, Any]:
    work = read_json(safe_file(snapshots["Ivan-VHS/Reaper"], "portfolio-work-order.json"))
    task_id = work.get("task_id")
    required = work.get("required_repositories")
    rows = work.get("repositories")
    expected = {registry["primary_repository"]}
    expected.update(item["repository"] for item in registry["source_repositories"])
    if not isinstance(task_id, str) or len(task_id.strip()) < 8:
        raise BuildError("Canonical work order has no task ID.")
    if not isinstance(required, list) or len(required) != TOTAL_REPOSITORIES or set(required) != expected:
        raise BuildError("Canonical work order does not contain exactly the 13 registered repositories.")
    if not isinstance(rows, list) or len(rows) != TOTAL_REPOSITORIES:
        raise BuildError("Canonical work order must have exactly 13 rows.")

    indexed = {}
    for row in rows:
        repo = row.get("repository")
        if not isinstance(repo, str) or repo not in expected or repo in indexed:
            raise BuildError(f"Invalid or duplicate portfolio row: {repo!r}")
        indexed[repo] = row
    if set(indexed) != expected:
        raise BuildError("One or more repositories are missing from the work order.")

    for repo, row in indexed.items():
        if not isinstance(row.get("contribution"), str) or len(row["contribution"].strip()) < 32:
            raise BuildError(f"{repo}: missing substantive contribution.")
        if not isinstance(row.get("evidence"), str) or len(row["evidence"].strip()) < 24:
            raise BuildError(f"{repo}: missing evidence description.")
        if row.get("status") not in {"implemented", "verified"}:
            raise BuildError(f"{repo}: unsupported status {row.get('status')!r}.")
        deliverables = row.get("deliverables")
        if not isinstance(deliverables, list) or not deliverables:
            raise BuildError(f"{repo}: no deliverables.")

        source_root = ROOT if repo == registry["primary_repository"] else snapshots[repo]
        task = read_json(safe_file(source_root, ".portfolio/task.json"))
        if task.get("repository") != repo or task.get("task_id") != task_id:
            raise BuildError(f"{repo}: task record identity differs from canonical work order.")
        if task.get("status") != row["status"]:
            raise BuildError(f"{repo}: task status differs from work order.")
        local_paths = task.get("deliverables")
        if not isinstance(local_paths, list) or set(local_paths) != set(deliverables):
            raise BuildError(f"{repo}: local task deliverables do not match Reaper's row.")
        for path in deliverables:
            if not isinstance(path, str):
                raise BuildError(f"{repo}: invalid deliverable path.")
            safe_file(source_root, path)

    return work


def clone_source(pin: dict[str, str], temporary: Path) -> tuple[Path, dict[str, str]]:
    target = temporary / pin["archive_directory"]
    target.mkdir()
    run(["git", "init", "--quiet", f"--object-format={pin['object_format']}", str(target)])
    run(["git", "remote", "add", "origin", f"https://github.com/{pin['repository']}.git"], target)
    if shutil.which("git-lfs"):
        run(["git", "lfs", "install", "--local"], target)

    print(f"[fetch] {pin['repository']} @ {pin['commit']}", flush=True)
    run(["git", "fetch", "--quiet", "--no-tags", "--depth=1", "origin", f"refs/heads/{pin['branch']}"], target)
    run(["git", "checkout", "--quiet", "--detach", "FETCH_HEAD"], target)
    actual = run(["git", "rev-parse", "HEAD"], target, capture=True)
    if actual != pin["commit"]:
        raise BuildError(
            f"{pin['repository']} moved after source pinning: expected {pin['commit']}, "
            f"received {actual}. Refresh the input TSV and rerun."
        )

    if (target / ".gitmodules").is_file():
        run(["git", "submodule", "update", "--init", "--recursive", "--depth", "1"], target)
        state = run(["git", "submodule", "status", "--recursive"], target, capture=True)
        if any(line.startswith("-") for line in state.splitlines()):
            raise BuildError(f"{pin['repository']} contains uninitialized submodules.")
    if shutil.which("git-lfs"):
        run(["git", "lfs", "pull"], target)

    actual_format = run(["git", "rev-parse", "--show-object-format"], target, capture=True)
    if actual_format != pin["object_format"]:
        raise BuildError(f"{pin['repository']} Git object format is not {pin['object_format']}.")

    return target, {
        "repository": pin["repository"],
        "url": f"https://github.com/{pin['repository']}",
        "branch": pin["branch"],
        "commit": actual,
        "object_format": actual_format,
        "archive_directory": pin["archive_directory"],
    }


def check_symlinks(root: Path) -> None:
    for current, dirs, files in os.walk(root, topdown=True, followlinks=False):
        base = Path(current)
        for name in dirs + files:
            item = base / name
            if item.is_symlink():
                try:
                    item.resolve(strict=True).relative_to(root.resolve())
                except (OSError, ValueError) as exc:
                    raise BuildError(f"Broken or escaping symlink: {item.relative_to(root)}") from exc


def ignore_generated(_directory: str, names: list[str]) -> set[str]:
    ignored = set()
    for name in names:
        if name in SKIP_DIRS or name in SKIP_NAMES:
            ignored.add(name)
        elif Path(name).suffix.lower() in SKIP_SUFFIXES or name.startswith("cmake-build-"):
            ignored.add(name)
    return ignored


def copy_source(source: Path, destination: Path) -> None:
    check_symlinks(source)
    shutil.copytree(source, destination, symlinks=False, ignore=ignore_generated)
    if (destination / ".git").exists():
        raise BuildError(f"Git metadata leaked into {destination}.")


def hash_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def files_under(root: Path) -> list[Path]:
    found = []
    for current, _dirs, names in os.walk(root):
        found.extend(Path(current) / name for name in names)
    return sorted(found, key=lambda path: path.relative_to(root).as_posix())


def check_lfs(root: Path) -> None:
    unresolved = []
    for path in files_under(root):
        if path.stat().st_size <= 2048:
            with path.open("rb") as stream:
                if stream.read(160).startswith(b"version https://git-lfs.github.com/spec/v1"):
                    unresolved.append(path.relative_to(root).as_posix())
    if unresolved:
        raise BuildError("Unresolved Git LFS pointer(s): " + ", ".join(unresolved[:20]))


def write_checksums(root: Path) -> int:
    files = [p for p in files_under(root) if p.name != "SHA256SUMS.txt"]
    lines = [f"{hash_file(p)}  {p.relative_to(root).as_posix()}" for p in files]
    (root / "SHA256SUMS.txt").write_text("\n".join(lines) + "\n", encoding="utf-8")
    return len(files)


def build_archive(output: Path) -> dict[str, Any]:
    registry, pins = load_sources()
    with tempfile.TemporaryDirectory(prefix="hope-you-rise-portfolio-") as raw_temp:
        temporary = Path(raw_temp)
        clones = temporary / "clones"
        package = temporary / "HopeYouRise"
        clones.mkdir()
        package.mkdir()

        root_sha = run(["git", "rev-parse", "HEAD"], ROOT, capture=True)
        root_branch = run(["git", "branch", "--show-current"], ROOT, capture=True) or "detached-HEAD"
        copy_source(ROOT, package)

        snapshots = {}
        sources = []
        for source in registry["source_repositories"]:
            short = source["repository"].split("/", 1)[1]
            clone, metadata = clone_source(pins[short], clones)
            snapshots[source["repository"]] = clone
            sources.append(metadata)
            destination = package / "portfolio" / source["archive_directory"]
            destination.parent.mkdir(parents=True, exist_ok=True)
            print(f"[copy] {source['repository']}", flush=True)
            copy_source(clone, destination)

        work_order = validate_work_order(registry, snapshots)
        provenance = package / "provenance"
        provenance.mkdir(parents=True, exist_ok=True)
        (provenance / "PORTFOLIO_SOURCE_COMMITS.json").write_text(
            json.dumps({
                "schema_version": 1,
                "task_id": work_order["task_id"],
                "primary_repository": {
                    "repository": registry["primary_repository"],
                    "branch": root_branch,
                    "commit": root_sha,
                    "object_format": "sha256" if len(root_sha) == 64 else "sha1",
                },
                "companions": sources,
                "history_note": "Full working tree at each pinned main commit; Git histories, tags and other branches are not included.",
            }, ensure_ascii=False, indent=2) + "\n",
            encoding="utf-8",
        )
        task_index = {
            "task_id": work_order["task_id"],
            "required_repositories": work_order["required_repositories"],
            "rows": work_order["repositories"],
        }
        (provenance / "PORTFOLIO_TASK_INDEX.v1.json").write_text(
            json.dumps(task_index, ensure_ascii=False, indent=2) + "\n",
            encoding="utf-8",
        )

        check_lfs(package)
        included = [p for p in files_under(package) if p.name not in {"SHA256SUMS.txt", "PORTFOLIO_BUILD_MANIFEST.v1.json"}]
        bytes_total = sum(p.stat().st_size for p in included)
        manifest = {
            "schema_version": 1,
            "archive": "HopeYouRise",
            "generated_at_utc": datetime.now(timezone.utc).isoformat(),
            "task_id": work_order["task_id"],
            "primary_commit": root_sha,
            "portfolio_repository_count": len(sources) + 1,
            "work_order_row_count": len(work_order["repositories"]),
            "sources": sources,
            "included_file_count_before_manifests": len(included),
            "uncompressed_bytes_before_manifests": bytes_total,
            "excluded_generated_directories": sorted(SKIP_DIRS),
            "scope": "Full current source trees, native languages, tests, docs, assets, licences, submodules and LFS content; Git history is not included.",
        }
        (provenance / "PORTFOLIO_BUILD_MANIFEST.v1.json").write_text(
            json.dumps(manifest, ensure_ascii=False, indent=2) + "\n",
            encoding="utf-8",
        )
        checksum_count = write_checksums(package)

        output.parent.mkdir(parents=True, exist_ok=True)
        temporary_zip = output.with_suffix(output.suffix + ".tmp")
        if temporary_zip.exists():
            temporary_zip.unlink()
        with zipfile.ZipFile(temporary_zip, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=6, allowZip64=True) as archive:
            for path in files_under(package):
                method = zipfile.ZIP_STORED if path.suffix.lower() in STORE_SUFFIXES else zipfile.ZIP_DEFLATED
                archive.write(path, (Path("HopeYouRise") / path.relative_to(package)).as_posix(), compress_type=method)
        with zipfile.ZipFile(temporary_zip, "r") as archive:
            corrupt = archive.testzip()
            if corrupt:
                raise BuildError(f"ZIP CRC check failed at {corrupt!r}.")
        temporary_zip.replace(output)

        archive_hash = hash_file(output)
        sidecar = output.with_suffix(output.suffix + ".sha256")
        sidecar.write_text(f"{archive_hash}  {output.name}\n", encoding="utf-8")
        if sidecar.read_text(encoding="utf-8") != f"{hash_file(output)}  {output.name}\n":
            raise BuildError("External SHA-256 sidecar did not verify.")

        return {
            "archive": str(output),
            "sha256": archive_hash,
            "size_bytes": output.stat().st_size,
            "repositories": len(sources) + 1,
            "work_order_rows": len(work_order["repositories"]),
            "task_id": work_order["task_id"],
            "checksummed_files": checksum_count,
            "sidecar": str(sidecar),
        }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", default=str(ROOT / "dist" / "HopeYouRise-Portfolio.zip"))
    parser.add_argument("--validate-only", action="store_true")
    args = parser.parse_args()
    try:
        registry, pins = load_sources()
        if not (ROOT / ".portfolio/task.json").is_file():
            raise BuildError("Root .portfolio/task.json is missing.")
        if args.validate_only:
            print(f"VALID: 12 companion repositories, 13 total, {len(pins)} pinned commits.")
            return 0
        output = Path(args.output)
        if not output.is_absolute():
            output = ROOT / output
        print(json.dumps(build_archive(output), ensure_ascii=False, indent=2))
        return 0
    except BuildError as exc:
        print(f"ARCHIVE FAILED: {exc}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
