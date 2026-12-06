#!/usr/bin/env bash
set -euo pipefail

usage() {
    cat <<'EOF'
Usage: setup_vsg_deps.sh [options]

Build and install VulkanSceneGraph and vsgImGui. The default dependency
checkout is ../vsg_deps relative to this script, and its install directory
defaults to <dependency checkout>/install.

Options:
  --deps-dir PATH       vsg_deps checkout (default: sibling ../vsg_deps)
  --install-prefix PATH install prefix (default: <deps-dir>/install)
  --build-root PATH     out-of-source build root (default: <deps-dir>/build-setup)
  --build-type TYPE     CMake build type (default: Release)
  --jobs N              parallel build jobs (default: detected CPU count)
  -h, --help            show this help

The script does not install operating-system packages. Install a C++ compiler,
CMake, Git, Vulkan development files, and the platform's VSG windowing
development dependencies before running it.
EOF
}

script_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
deps_dir="${VSG_DEPS_DIR:-${script_dir}/../vsg_deps}"
install_prefix=""
build_root=""
build_type="Release"
jobs=""

while (($#)); do
    case "$1" in
        --deps-dir)
            (($# >= 2)) || { echo "Missing value for --deps-dir" >&2; exit 2; }
            deps_dir=$2
            shift 2
            ;;
        --install-prefix)
            (($# >= 2)) || { echo "Missing value for --install-prefix" >&2; exit 2; }
            install_prefix=$2
            shift 2
            ;;
        --build-root)
            (($# >= 2)) || { echo "Missing value for --build-root" >&2; exit 2; }
            build_root=$2
            shift 2
            ;;
        --build-type)
            (($# >= 2)) || { echo "Missing value for --build-type" >&2; exit 2; }
            build_type=$2
            shift 2
            ;;
        --jobs)
            (($# >= 2)) || { echo "Missing value for --jobs" >&2; exit 2; }
            jobs=$2
            shift 2
            ;;
        -h|--help)
            usage
            exit 0
            ;;
        *)
            echo "Unknown option: $1" >&2
            usage >&2
            exit 2
            ;;
    esac
done

deps_dir=$(cd -- "$deps_dir" 2>/dev/null && pwd) || {
    echo "Dependency checkout not found: $deps_dir" >&2
    exit 1
}
install_prefix=${install_prefix:-${deps_dir}/install}
build_root=${build_root:-${deps_dir}/build-setup}
if [[ "$install_prefix" != /* ]]; then install_prefix="${script_dir}/${install_prefix}"; fi
if [[ "$build_root" != /* ]]; then build_root="${script_dir}/${build_root}"; fi
if [[ -z "$jobs" ]]; then
    jobs=$(getconf _NPROCESSORS_ONLN 2>/dev/null || printf '1')
fi
if ! [[ "$jobs" =~ ^[1-9][0-9]*$ ]]; then
    echo "--jobs must be a positive integer" >&2
    exit 2
fi

for tool in cmake git; do
    if ! command -v "$tool" >/dev/null 2>&1; then
        echo "Required command not found: $tool" >&2
        exit 1
    fi
done

vsg_source="${deps_dir}/VulkanSceneGraph"
imgui_source="${deps_dir}/vsgImGui"
if [[ ! -f "${vsg_source}/CMakeLists.txt" || ! -f "${imgui_source}/CMakeLists.txt" ]]; then
    echo "Expected VulkanSceneGraph and vsgImGui under: $deps_dir" >&2
    exit 1
fi

mkdir -p "$install_prefix" "$build_root"

echo "Updating vsgImGui's Dear ImGui and ImPlot submodules..."
git -C "$imgui_source" submodule update --init --recursive

echo "Configuring VulkanSceneGraph (install prefix: $install_prefix)..."
cmake -S "$vsg_source" -B "${build_root}/VulkanSceneGraph" \
    -DCMAKE_BUILD_TYPE="$build_type" \
    -DCMAKE_INSTALL_PREFIX="$install_prefix"
cmake --build "${build_root}/VulkanSceneGraph" --parallel "$jobs"
cmake --install "${build_root}/VulkanSceneGraph"

echo "Configuring vsgImGui..."
cmake -S "$imgui_source" -B "${build_root}/vsgImGui" \
    -DCMAKE_BUILD_TYPE="$build_type" \
    -DCMAKE_INSTALL_PREFIX="$install_prefix" \
    -DCMAKE_PREFIX_PATH="$install_prefix"
cmake --build "${build_root}/vsgImGui" --parallel "$jobs"
cmake --install "${build_root}/vsgImGui"

echo "Installed VSG and vsgImGui into: $install_prefix"
