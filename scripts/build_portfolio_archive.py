#!/usr/bin/env python3
"""Build a provenance-checked source snapshot for the HopeYouRise portfolio."""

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
from typing import Any, Iterable

ROOT = Path(__file__).resolve().parents[1]
REGISTRY_PATH = ROOT / "provenance" / "source-repositories.v1.json"
EXPECTED_EXTERNAL_REPOSITORIES = 12
EXPECTED_PORTFOLIO_SIZE = 13
WORK_ORDER_TASK_ID = "2027-01-01-hyr-engine-consolidation"

SKIP_DIRS = {
    ".git", ".hg", ".svn", "__pycache__", ".pytest_cache", ".mypy_cache",
    ".ruff_cache", ".tox", ".venv", "venv", "node_modules", ".cache",
    "build", "dist", "target", "cmake-build-debug", "cmake-build-release",
}
SKIP_SUFFIXES = {
    ".pyc", ".pyo", ".o", ".obj", ".a", ".lib", ".dll", ".so",
    ".dylib", ".exe", ".pdb", ".ilk", ".tmp", ".log",
}
STORED_SUFFIXES = {
    ".zip", ".gz", ".xz", ".7z", ".png", ".jpg", ".jpeg", ".webp",
    ".gif", ".mp4", ".mkv", ".pdf", ".woff", ".woff2",
}
FORBIDDEN_MARKERS = (
    "n/a", "not applicable", "неприменимо", "не применимо",
    "skipped", "no change", "reviewed only",
)


class ArchiveError(RuntimeError):
    """Raised when an archive precondition is not satisfied."""


def run(command: list[str], *, cwd: Path | None = None, capture: bool = False) -> str:
    env = os.environ.copy()
    env["GIT_TERMINAL_PROMPT"] = "0"
    completed = subprocess.run(
        command,
        cwd=cwd,
        env=env,
        check=False,
        text=True,
        stdout=subprocess.PIPE if capture else None,
        stderr=subprocess.PIPE if capture else None,
    )
    if completed.returncode != 0:
        detail = (completed.stderr or completed.stdout or "").strip() if capture else ""
        raise ArchiveError(
            f"Command failed ({completed.returncode}): {' '.join(command)}"
            + (f"\n{detail}" if detail else "")
        )
    return (completed.stdout or "").strip() if capture else ""


def load_registry() -> dict[str, Any]:
    try:
        data = json.loads(REGISTRY_PATH.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        raise ArchiveError(f"Cannot read source registry: {exc}") from exc
    if data.get("schema_version") != 1 or data.get("archive") != "HopeYouRise":
        raise ArchiveError("Unsupported archive registry version or archive name.")
    sources = data.get("source_repositories")
    if not isinstance(sources, list) or len(sources) != EXPECTED_EXTERNAL_REPOSITORIES:
        raise ArchiveError(f"Expected exactly {EXPECTED_EXTERNAL_REPOSITORIES} external repositories.")
    seen_repos: set[str] = set()
    seen_dirs: set[str] = set()
    for source in sources:
        repo = source.get("repository", "")
        directory = source.get("archive_directory", "")
        project = source.get("project", "")
        role = source.get("role", "")
        if not all(isinstance(value, str) and value.strip() for value in (repo, directory, project, role)):
            raise ArchiveError(f"Incomplete source repository record: {source!r}")
        if repo.count("/") != 1 or not repo.startswith("Ivan-VHS/"):
            raise ArchiveError(f"Unexpected source repository owner/name: {repo!r}")
        if repo == data.get("primary_repository") or repo in seen_repos:
            raise ArchiveError(f"Duplicate or recursive source repository: {repo}")
        path = Path(directory)
        if path.is_absolute() or ".." in path.parts or len(path.parts) != 1:
            raise ArchiveError(f"Unsafe archive_directory: {directory!r}")
        if directory in seen_dirs:
            raise ArchiveError(f"Duplicate archive_directory: {directory}")
        seen_repos.add(repo)
        seen_dirs.add(directory)
    return data


def validate_local() -> dict[str, Any]:
    registry = load_registry()
    required = (
        ROOT / "README.md",
        ROOT / "CMakeLists.txt",
        ROOT / ".portfolio" / "task.json",
        ROOT / "engine" / "hyr" / "src" / "hyr.c",
        ROOT / "engine" / "hyr" / "tests" / "test_hyr.c",
        ROOT / "docs" / "CHAT_DEVELOPMENT_CATALOG.md",
        ROOT / "docs" / "PORTFOLIO_ARCHIVE.md",
    )
    for path in required:
        if not path.is_file():
            raise ArchiveError(f"Required HopeYouRise file is missing: {path.relative_to(ROOT)}")
    return registry


def safe_repo_path(repo_root: Path, relative: str) -> Path:
    rel = Path(relative)
    if rel.is_absolute() or ".." in rel.parts:
        raise ArchiveError(f"Unsafe deliverable path: {relative!r}")
    candidate = repo_root / rel
    try:
        candidate.resolve().relative_to(repo_root.resolve())
    except ValueError as exc:
        raise ArchiveError(f"Deliverable escapes repository root: {relative!r}") from exc
    return candidate


def validate_work_order(
    repositories: dict[str, Path],
    registry: dict[str, Any],
) -> dict[str, Any]:
    reaper_root = repositories.get("Ivan-VHS/Reaper")
    if reaper_root is None:
        raise ArchiveError("Reaper snapshot is required to validate the global work order.")
    work_order_path = safe_repo_path(reaper_root, "portfolio-work-order.json")
    try:
        work_order = json.loads(work_order_path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        raise ArchiveError(f"Cannot read Reaper portfolio work order: {exc}") from exc

    expected = {registry["primary_repository"]} | {
        source["repository"] for source in registry["source_repositories"]
    }
    required = work_order.get("required_repositories")
    rows = work_order.get("repositories")
    if work_order.get("task_id") != WORK_ORDER_TASK_ID:
        raise ArchiveError(f"Unexpected portfolio task_id: {work_order.get('task_id')!r}")
    if not isinstance(required, list) or set(required) != expected or len(required) != EXPECTED_PORTFOLIO_SIZE:
        raise ArchiveError("Reaper work order does not contain the exact 13-repository registry.")
    if not isinstance(rows, list) or len(rows) != EXPECTED_PORTFOLIO_SIZE:
        raise ArchiveError("Reaper work order must contain exactly 13 contribution rows.")

    rows_by_repo: dict[str, dict[str, Any]] = {}
    for row in rows:
        repo = row.get("repository")
        if not isinstance(repo, str) or repo in rows_by_repo or repo not in expected:
            raise ArchiveError(f"Invalid or duplicate work-order repository row: {repo!r}")
        rows_by_repo[repo] = row
    if set(rows_by_repo) != expected:
        missing = sorted(expected - set(rows_by_repo))
        extra = sorted(set(rows_by_repo) - expected)
        raise ArchiveError(f"Work-order row mismatch; missing={missing}, extra={extra}")

    for repo, row in rows_by_repo.items():
        contribution = row.get("contribution", "")
        status = row.get("status")
        deliverables = row.get("deliverables")
        if not isinstance(contribution, str) or len(contribution.strip()) < 32:
            raise ArchiveError(f"{repo}: contribution description is too short.")
        if status not in {"implemented", "verified"}:
            raise ArchiveError(f"{repo}: unsupported work-order status {status!r}.")
        if not isinstance(deliverables, list) or not deliverables:
            raise ArchiveError(f"{repo}: at least one deliverable is required.")
        values = [contribution, *[str(item) for item in deliverables]]
        if any(marker in value.casefold() for value in values for marker in FORBIDDEN_MARKERS):
            raise ArchiveError(f"{repo}: omission markers are forbidden in contribution records.")
        repo_root = repositories.get(repo)
        if repo_root is None:
            raise ArchiveError(f"{repo}: repository snapshot is missing.")
        for relative in deliverables:
            if not isinstance(relative, str) or not relative.strip():
                raise ArchiveError(f"{repo}: invalid deliverable path.")
            target = safe_repo_path(repo_root, relative)
            if not target.is_file():
                raise ArchiveError(f"{repo}: declared deliverable does not exist: {relative}")

    for source in registry["source_repositories"]:
        repo = source["repository"]
        repo_root = repositories[repo]
        task_path = safe_repo_path(repo_root, ".portfolio/task.json")
        try:
            task = json.loads(task_path.read_text(encoding="utf-8"))
        except (OSError, json.JSONDecodeError) as exc:
            raise ArchiveError(f"{repo}: cannot read .portfolio/task.json: {exc}") from exc
        if task.get("task_id") != work_order["task_id"] or task.get("repository") != repo:
            raise ArchiveError(f"{repo}: local task record does not match the global work order.")
        if task.get("status") not in {"implemented", "verified"}:
            raise ArchiveError(f"{repo}: local task status is not implemented/verified.")
        task_deliverables = task.get("deliverables")
        if not isinstance(task_deliverables, list) or not task_deliverables:
            raise ArchiveError(f"{repo}: local task record has no deliverables.")
        for relative in task_deliverables:
            target = safe_repo_path(repo_root, relative)
            if not target.is_file():
                raise ArchiveError(f"{repo}: local task deliverable is missing: {relative}")

    return work_order


def git_metadata(repo_root: Path, repository: str) -> dict[str, str]:
    branch = run(["git", "branch", "--show-current"], cwd=repo_root, capture=True)
    commit = run(["git", "rev-parse", "HEAD"], cwd=repo_root, capture=True)
    committed_at = run(["git", "show", "-s", "--format=%cI", "HEAD"], cwd=repo_root, capture=True)
    return {
        "repository": repository,
        "branch": branch or "detached-HEAD",
        "commit": commit,
        "commit_date": committed_at,
    }


def clone_sources(registry: dict[str, Any], work_root: Path) -> dict[str, Path]:
    repositories: dict[str, Path] = {"Ivan-VHS/HopeYouRise": ROOT}
    for source in registry["source_repositories"]:
        repository = source["repository"]
        destination = work_root / source["archive_directory"]
        url = f"https://github.com/{repository}.git"
        print(f"[clone] {repository}", flush=True)
        run([
            "git", "clone", "--depth", "1",
            "--recurse-submodules", "--shallow-submodules",
            url, str(destination),
        ])
        if shutil.which("git-lfs"):
            run(["git", "lfs", "pull"], cwd=destination)
        submodules = run(
            ["git", "submodule", "status", "--recursive"],
            cwd=destination,
            capture=True,
        )
        if any(line.startswith("-") for line in submodules.splitlines()):
            raise ArchiveError(f"{repository}: one or more submodules are not initialized.")
        repositories[repository] = destination
    return repositories


def iter_files(repo_root: Path) -> Iterable[Path]:
    for current, dirs, files in os.walk(repo_root, topdown=True, followlinks=False):
        current_path = Path(current)
        dirs[:] = sorted(
            name for name in dirs
            if name not in SKIP_DIRS and not (current_path / name).is_symlink()
        )
        for name in sorted(files):
            path = current_path / name
            if path.is_symlink() or path.suffix.lower() in SKIP_SUFFIXES:
                continue
            if name in {".DS_Store", "Thumbs.db"}:
                continue
            yield path


def is_lfs_pointer(path: Path) -> bool:
    if path.stat().st_size > 2048:
        return False
    try:
        prefix = path.read_bytes()[:256]
    except OSError:
        return False
    return prefix.startswith(b"version https://git-lfs.github.com/spec/v1")


def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as handle:
        for chunk in iter(lambda: handle.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def add_file(
    archive: zipfile.ZipFile,
    path: Path,
    archive_name: str,
    checksums: list[str],
    file_records: list[dict[str, Any]],
) -> None:
    if is_lfs_pointer(path):
        raise ArchiveError(f"Unresolved Git LFS pointer: {archive_name}")
    digest = sha256_file(path)
    size = path.stat().st_size
    compression = zipfile.ZIP_STORED if path.suffix.lower() in STORED_SUFFIXES else zipfile.ZIP_DEFLATED
    archive.write(path, archive_name, compress_type=compression)
    checksums.append(f"{digest}  {archive_name}")
    file_records.append({"path": archive_name, "size_bytes": size, "sha256": digest})


def build_archive(
    output: Path,
    repositories: dict[str, Path],
    registry: dict[str, Any],
    work_order: dict[str, Any],
) -> dict[str, Any]:
    output.parent.mkdir(parents=True, exist_ok=True)
    file_records: list[dict[str, Any]] = []
    checksums: list[str] = []
    snapshots: list[dict[str, str]] = []
    for source in registry["source_repositories"]:
        snapshots.append(git_metadata(repositories[source["repository"]], source["repository"]))
    root_meta = git_metadata(ROOT, registry["primary_repository"])

    with zipfile.ZipFile(
        output, mode="w", allowZip64=True,
        compression=zipfile.ZIP_DEFLATED, compresslevel=6,
    ) as archive:
        for path in iter_files(ROOT):
            relative = path.relative_to(ROOT).as_posix()
            add_file(
                archive, path, f"HopeYouRise/{relative}",
                checksums, file_records,
            )
        for source in registry["source_repositories"]:
            repo_root = repositories[source["repository"]]
            prefix = f"HopeYouRise/portfolio/{source['archive_directory']}"
            for path in iter_files(repo_root):
                relative = path.relative_to(repo_root).as_posix()
                add_file(
                    archive, path, f"{prefix}/{relative}",
                    checksums, file_records,
                )

        manifest = {
            "schema_version": 1,
            "archive": "HopeYouRise",
            "generated_at_utc": datetime.now(timezone.utc).isoformat(),
            "primary_repository": root_meta,
            "external_source_count": len(snapshots),
            "portfolio_repository_count": len(snapshots) + 1,
            "source_snapshot_policy": registry["source_snapshot_policy"],
            "sources": snapshots,
            "validated_work_order": {
                "task_id": work_order["task_id"],
                "contribution_rows": len(work_order["repositories"]),
                "repository_set": sorted(work_order["required_repositories"]),
            },
            "included_file_count": len(file_records),
            "included_bytes_uncompressed": sum(item["size_bytes"] for item in file_records),
            "excluded_directories": sorted(SKIP_DIRS),
            "integrity_manifest": "HopeYouRise/provenance/FILES.sha256",
            "files": file_records,
            "scope_note": (
                "Current default-branch source snapshots only. Git history, other branches, tags, "
                "pull-request metadata and deleted repositories are not embedded."
            ),
        }
        manifest_bytes = (json.dumps(manifest, ensure_ascii=False, indent=2) + "\n").encode("utf-8")
        manifest_name = "HopeYouRise/provenance/PORTFOLIO_BUILD_MANIFEST.v1.json"
        archive.writestr(manifest_name, manifest_bytes, compress_type=zipfile.ZIP_DEFLATED)
        checksums.append(f"{hashlib.sha256(manifest_bytes).hexdigest()}  {manifest_name}")
        checksum_text = "\n".join(checksums) + "\n"
        archive.writestr(
            "HopeYouRise/provenance/FILES.sha256",
            checksum_text.encode("utf-8"),
            compress_type=zipfile.ZIP_DEFLATED,
        )

    archive_digest = sha256_file(output)
    sidecar = output.with_suffix(output.suffix + ".sha256")
    sidecar.write_text(f"{archive_digest}  {output.name}\n", encoding="utf-8")
    return {
        "output": str(output),
        "archive_sha256": archive_digest,
        "size_bytes": output.stat().st_size,
        "included_files": len(file_records) + 2,
        "portfolio_repositories": EXPECTED_PORTFOLIO_SIZE,
        "task_id": work_order["task_id"],
        "sidecar": str(sidecar),
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--output",
        default=str(ROOT / "dist" / "HopeYouRise-Portfolio.zip"),
        help="Destination ZIP path (default: dist/HopeYouRise-Portfolio.zip).",
    )
    parser.add_argument(
        "--validate-only",
        action="store_true",
        help="Validate the local registry and HopeYouRise layout without cloning.",
    )
    args = parser.parse_args()

    try:
        registry = validate_local()
        if args.validate_only:
            print(
                f"VALID: {len(registry['source_repositories'])} source repositories; "
                f"{EXPECTED_PORTFOLIO_SIZE} repositories including HopeYouRise."
            )
            return 0
        with tempfile.TemporaryDirectory(prefix="hope-you-rise-portfolio-") as temporary:
            work_root = Path(temporary)
            repositories = clone_sources(registry, work_root)
            work_order = validate_work_order(repositories, registry)
            output = Path(args.output)
            if not output.is_absolute():
                output = ROOT / output
            result = build_archive(output, repositories, registry, work_order)
        print(json.dumps(result, ensure_ascii=False, indent=2))
        return 0
    except ArchiveError as exc:
        print(f"ARCHIVE FAILED: {exc}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
