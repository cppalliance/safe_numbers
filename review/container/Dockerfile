# Optional Linux environment for the safe_numbers adversarial review.
#
# Why: on macOS there is no -m32 / x87 (lanes L03, L07), Apple clang ships no libFuzzer,
# and a container is the simplest way to keep hunters' shell commands away from your machine.
#
# Build (from the repo root):
#   docker build -t sn-review review/container
#
# Run, mounting a Boost superproject checkout and this repo:
#   docker run -it --rm \
#     -v "$BOOST_ROOT":/boost -e BOOST_ROOT=/boost \
#     -v "$PWD":/work -w /work \
#     -e ANTHROPIC_API_KEY \
#     sn-review
#   # inside: claude --model opus
#
# On a Linux host, add --user "$(id -u):$(id -g)" so files the review writes stay owned by you.
#
# If this repo lives at $BOOST_ROOT/libs/safe_numbers, mount only $BOOST_ROOT and use
#   -w /boost/libs/safe_numbers
#
# Claude Code itself needs network access to the API. If you want hunters' Bash commands
# cut off from the network as well, also enable Claude Code's sandboxed Bash inside the container.

FROM ubuntu:24.04

ARG DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y --no-install-recommends \
        build-essential g++-14 g++-multilib \
        clang llvm lld libclang-rt-18-dev \
        cmake ninja-build make \
        libmpfr-dev libgmp-dev \
        git python3 jq ca-certificates curl \
        nodejs npm \
    && rm -rf /var/lib/apt/lists/*

RUN npm install -g @anthropic-ai/claude-code

# Non-root user: Claude Code refuses --dangerously-skip-permissions as root,
# and the review never needs root.
RUN useradd -m -s /bin/bash reviewer
USER reviewer
WORKDIR /work

CMD ["bash"]
