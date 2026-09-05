#!/usr/bin/env bash
set -euo pipefail

repo_root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd -P)

version_from_header() {
  awk '
    /^#define OT_VERSION_MAJOR / { major = $3 }
    /^#define OT_VERSION_MINOR / { minor = $3 }
    /^#define OT_VERSION_PATCH / { patch = $3 }
    END {
      if (major == "" || minor == "" || patch == "") {
        exit 1
      }
      print major "." minor "." patch
    }
  ' "$repo_root/include/ot/version.h"
}

version=$(version_from_header)
cmake_version=$(sed -n 's/^project(our_town VERSION \([^ ]*\) LANGUAGES CXX)$/\1/p' "$repo_root/CMakeLists.txt")
readme_version=$(sed -n 's/^# Our Town C++ Terminal v\(.*\)$/\1/p' "$repo_root/README.md")

if [ "$cmake_version" != "$version" ]; then
  printf 'CMake version %s does not match include/ot/version.h (%s).\n' "$cmake_version" "$version" >&2
  exit 1
fi

if [ "$readme_version" != "${version%.*}" ]; then
  printf 'README version %s does not match include/ot/version.h (%s).\n' "$readme_version" "$version" >&2
  exit 1
fi

if ! grep -Fqx "## $version" "$repo_root/CHANGELOG.md"; then
  printf 'CHANGELOG.md has no heading for %s.\n' "$version" >&2
  exit 1
fi

if [ "${GITHUB_REF_TYPE:-}" = "tag" ]; then
  patch=${version##*.}
  if [ "$patch" = "0" ]; then
    expected_tag="v${version%.*}"
  else
    expected_tag="v$version"
  fi

  if [ "${GITHUB_REF_NAME:-}" != "$expected_tag" ]; then
    printf 'Release tag %s does not match version %s (expected %s).\n' \
      "${GITHUB_REF_NAME:-<missing>}" "$version" "$expected_tag" >&2
    exit 1
  fi

  git -C "$repo_root" cat-file -e "${GITHUB_REF_NAME}^{tag}"
fi

printf 'Release metadata valid for %s.\n' "$version"
