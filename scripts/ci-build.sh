#!/usr/bin/env bash
# Run the same source build and tests in regular and weekly CI.
set -euo pipefail

arch=${1:?expected Debian architecture}
platform=${2:?expected Docker platform}
compiler=${3:?expected C compiler}

echo "Build host: $(uname -m); target: $platform; compiler: $compiler"
if [[ -n ${GITHUB_TOKEN:-} ]]; then
    echo "$GITHUB_TOKEN" | docker login ghcr.io -u "$GITHUB_ACTOR" --password-stdin || true
fi
image=ghcr.io/ddccontrol/ddccontrol-ci:latest
if ! docker pull --platform "$platform" "$image"; then
    image=ddccontrol-ci:$arch
    docker buildx create --use
    docker buildx inspect --bootstrap
    docker buildx build --platform "$platform" --load --tag "$image" .github/ci
fi

docker run --rm --interactive --platform "$platform" \
    -e CC="$compiler" -e EXPECTED_ARCH="$arch" \
    -v "$PWD:/src:ro" "$image" bash -ls <<'BUILD'
set -e
arch=$(dpkg --print-architecture)
if [ "$arch" != "$EXPECTED_ARCH" ]; then
    echo "Expected $EXPECTED_ARCH, got $arch" >&2
    exit 1
fi
cp -a /src /tmp/ddccontrol
cd /tmp/ddccontrol
git config --global --add safe.directory /tmp/ddccontrol
git clean -fdX
./.github/ci/install-rust.sh
./autogen.sh
./configure --enable-doc CFLAGS="$CFLAGS"
make -j"$(nproc)"
make check
# Exercise cached Cargo builds after Make prerequisites change.
touch config.status Cargo.lock
make -j"$(nproc)"
# Installation must work without a Rust toolchain.
make install DESTDIR=/tmp/ddccontrol-install CARGO=false
./scripts/format_code.sh
find -name "*.orig" -exec rm -v {} \;
./scripts/check_git_clean_after_build.sh
BUILD
