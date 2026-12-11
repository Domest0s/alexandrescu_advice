#!/bin/bash

# This script is to help with while developing the image.
# Not intended for deployment.

docker run \
    --name agent-wip \
    --rm \
    cpp_build_agent:WIP \
    git --version
    # ninja --version
    # cmake --version

