#!/bin/bash

source $(dirname "$0")/env.sh

cpu_arch=$(uname -m)
docker build \
  --build-arg CMAKE_VERSION=4.5.1 \
  --build-arg CPU_ARCH=${cpu_arch} \
  --tag cpp_build_agent:WIP \
  .

  # --progress=plain \
