#!/bin/bash

# SPDX-License-Identifier: LicenseRef-CSSL-1.0
# Copyright: Fraunhofer Heinrich Hertz Institute

BUILD_DEV="false"
BUILD_ADAPTER="false"

until [ -z "$1" ]
do
    case "$1" in
        --dev)
            BUILD_DEV="true"
            shift
            ;;

        --adapter)
            BUILD_ADAPTER="true"
            shift
            ;;

        --no-cache)
            NO_CACHE="--no-cache"
            shift
            ;;

        *)
            shift
            ;;
    esac
done

if $BUILD_DEV; then
    docker build $NO_CACHE --target adapter-dev --tag adapter-dev:latest --file docker/Dockerfile.dev . --progress=plain
    if [ ! $? -eq 0 ]; then
        exit 1
    fi
fi
if $BUILD_ADAPTER; then
    docker build $NO_CACHE --target adapter-gnb --tag adapter-gnb:latest --file docker/Dockerfile.adapter . --progress=plain
    if [ ! $? -eq 0 ]; then
            exit 1
    fi
fi
