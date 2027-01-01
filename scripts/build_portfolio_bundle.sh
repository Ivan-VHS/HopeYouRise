#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
INPUTS_FILE="$ROOT_DIR/provenance/PORTFOLIO_BUNDLE_INPUTS_V1.tsv"
OUTPUT_DIR="${1:-$ROOT_DIR/dist}"
WORK_ROOT="$(mktemp -d "${TMPDIR:-/tmp}/hyr-bundle.XXXXXX")"
PACKAGE_ROOT="$WORK_ROOT/HopeYouRise"
SOURCES_ROOT="$WORK_ROOT/sources"
RECEIPT_FILE="$WORK_ROOT/bundle-receipt.tsv"

cleanup() {
    rm -rf "$WORK_ROOT"
}
trap cleanup EXIT

for command_name in git rsync zip sha256sum find sort awk; do
    if ! command -v "$command_name" >/dev/null 2>&1; then
        printf 'Required command not found: %s\n' "$command_name" >&2
        exit 2
    fi
done

if [[ ! -f "$INPUTS_FILE" ]]; then
    printf 'Bundle input manifest is missing: %s\n' "$INPUTS_FILE" >&2
    exit 2
fi

SOURCE_SHA="$(git -C "$ROOT_DIR" rev-parse HEAD)"
SOURCE_SHORT="${SOURCE_SHA:0:12}"
mkdir -p "$OUTPUT_DIR" "$SOURCES_ROOT" "$PACKAGE_ROOT"

# Copy the canonical HopeYouRise tree, excluding local build outputs and
# Python source/runtime/package artifacts. This never mutates the source tree.
rsync -a \
    --exclude='/.git/' \
    --exclude='/build/' \
    --exclude='/dist/' \
    --exclude='/.cache/' \
    --exclude='/.venv/' \
    --exclude='/venv/' \
    --exclude='/**/__pycache__/' \
    --exclude='/**/.pytest_cache/' \
    --exclude='/**/.mypy_cache/' \
    --exclude='/**/.tox/' \
    --exclude='/**/site-packages/' \
    --exclude='*.py' \
    --exclude='*.pyi' \
    --exclude='*.pyw' \
    --exclude='*.pyc' \
    --exclude='*.pyo' \
    --exclude='*.pyd' \
    --exclude='*.pyx' \
    --exclude='*.pxd' \
    --exclude='*.ipynb' \
    --exclude='pyproject.toml' \
    --exclude='requirements*.txt' \
    --exclude='Pipfile' \
    --exclude='Pipfile.lock' \
    --exclude='poetry.lock' \
    --exclude='.python-version' \
    --exclude='*.egg-info/' \
    "$ROOT_DIR/" "$PACKAGE_ROOT/"

mkdir -p "$PACKAGE_ROOT/portfolio/contributions" \
         "$PACKAGE_ROOT/portfolio/source-records" \
         "$PACKAGE_ROOT/portfolio/licenses" \
         "$PACKAGE_ROOT/provenance"

printf 'repository|source_head|artifact_path|artifact_commit\n' > "$RECEIPT_FILE"
printf 'HopeYouRise|%s|@root|%s\n' "$SOURCE_SHA" "$SOURCE_SHA" >> "$RECEIPT_FILE"

declare -A source_heads=()

while IFS='|' read -r repository artifact_path artifact_commit; do
    [[ -z "${repository:-}" ]] && continue
    [[ "$repository" == \#* ]] && continue
    [[ "$repository" == "HopeYouRise" && "$artifact_path" == "@root" ]] && continue

    if [[ ! "$repository" =~ ^[A-Za-z0-9._-]+$ ]]; then
        printf 'Invalid repository name in manifest: %s\n' "$repository" >&2
        exit 2
    fi
    if [[ "$artifact_path" == /* || "$artifact_path" == *".."* || "$artifact_path" == *$'\\'* ]]; then
        printf 'Unsafe artifact path in manifest: %s\n' "$artifact_path" >&2
        exit 2
    fi
    if [[ ! "$artifact_commit" =~ ^[0-9a-f]{40,64}$ ]]; then
        printf 'Invalid artifact commit in manifest: %s\n' "$artifact_commit" >&2
        exit 2
    fi

    source_dir="$SOURCES_ROOT/$repository"
    if [[ ! -d "$source_dir/.git" ]]; then
        mkdir -p "$source_dir"
        git -C "$source_dir" init -q
        git -C "$source_dir" remote add origin "https://github.com/Ivan-VHS/$repository.git"
        git -C "$source_dir" config core.sparseCheckout true
        git -C "$source_dir" config core.sparseCheckoutCone false
        {
            printf '/%s\n' "$artifact_path"
            printf '/portfolio-work-order.json\n'
            printf '/.portfolio/task.json\n'
            printf '/LICENSE\n'
        } > "$source_dir/.git/info/sparse-checkout"
        git -C "$source_dir" fetch --quiet --depth=1 origin refs/heads/main
        git -C "$source_dir" checkout -q --detach FETCH_HEAD
        source_heads["$repository"]="$(git -C "$source_dir" rev-parse HEAD)"
    fi

    if [[ ! -f "$source_dir/$artifact_path" ]]; then
        printf 'Declared bundle artifact is absent: %s/%s\n' "$repository" "$artifact_path" >&2
        exit 3
    fi
    if [[ ! -f "$source_dir/.portfolio/task.json" ]]; then
        printf 'Portfolio task record is absent: %s/.portfolio/task.json\n' "$repository" >&2
        exit 3
    fi

    destination="$PACKAGE_ROOT/portfolio/contributions/$repository/$artifact_path"
    mkdir -p "$(dirname "$destination")"
    cp "$source_dir/$artifact_path" "$destination"

    record_destination="$PACKAGE_ROOT/portfolio/source-records/$repository/task.json"
    mkdir -p "$(dirname "$record_destination")"
    cp "$source_dir/.portfolio/task.json" "$record_destination"

    if [[ -f "$source_dir/LICENSE" ]]; then
        mkdir -p "$PACKAGE_ROOT/portfolio/licenses/$repository"
        cp "$source_dir/LICENSE" "$PACKAGE_ROOT/portfolio/licenses/$repository/LICENSE"
    fi

    printf '%s|%s|%s|%s\n' \
        "$repository" "${source_heads[$repository]}" "$artifact_path" "$artifact_commit" \
        >> "$RECEIPT_FILE"
done < "$INPUTS_FILE"

cp "$INPUTS_FILE" "$PACKAGE_ROOT/provenance/PORTFOLIO_BUNDLE_INPUTS_V1.tsv"
cp "$RECEIPT_FILE" "$PACKAGE_ROOT/provenance/BUNDLE_BUILD_RECEIPT.tsv"

# Enforce that no Python source, bytecode, notebook, cache or environment
# slipped into the deliverable.
forbidden_entry="$(find "$PACKAGE_ROOT" \
    \( -type f \( \
        -iname '*.py' -o -iname '*.pyi' -o -iname '*.pyw' -o \
        -iname '*.pyc' -o -iname '*.pyo' -o -iname '*.pyd' -o \
        -iname '*.pyx' -o -iname '*.pxd' -o -iname '*.ipynb' -o \
        -iname 'pyproject.toml' -o -iname 'requirements*.txt' -o \
        -iname 'Pipfile' -o -iname 'Pipfile.lock' -o -iname 'poetry.lock' -o \
        -iname '.python-version' \
    \) -o -type d \( \
        -name '__pycache__' -o -name '.venv' -o -name 'venv' -o \
        -name 'site-packages' -o -name '*.egg-info' \
    \) \) -print -quit)"
if [[ -n "$forbidden_entry" ]]; then
    printf 'Python artifact found in bundle: %s\n' "$forbidden_entry" >&2
    exit 4
fi

(
    cd "$PACKAGE_ROOT"
    find . -type f ! -name 'SHA256SUMS.txt' -print0 \
        | sort -z \
        | xargs -0 sha256sum
) > "$PACKAGE_ROOT/SHA256SUMS.txt"

ARCHIVE="$OUTPUT_DIR/HopeYouRise-portfolio-$SOURCE_SHORT.zip"
rm -f "$ARCHIVE" "$ARCHIVE.sha256"
(
    cd "$WORK_ROOT"
    zip -X -qr "$ARCHIVE" HopeYouRise
)
sha256sum "$ARCHIVE" > "$ARCHIVE.sha256"

printf 'Archive: %s\n' "$ARCHIVE"
printf 'SHA-256: %s\n' "$(awk '{print $1}' "$ARCHIVE.sha256")"
printf 'Source commit: %s\n' "$SOURCE_SHA"
