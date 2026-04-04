#!/bin/bash
# SPDX-License-Identifier: LicenseRef-CSSL-1.0
# Copyright: Fraunhofer Heinrich Hertz Institute

START_DEV="false"
START_ADAPTER="false"
GO="false"

until [ -z "$1" ]
do
    case "$1" in
        --dev)
            START_DEV="true"
            shift
            ;;

        --adapter)
            START_ADAPTER="true"
            shift
            ;;

        --go)
            GO="true"
            shift
            ;;

        *)
            shift
            ;;
    esac
done

if $START_DEV; then
    if $GO; then
        docker exec -it adapter-dev bash
    else
	docker kill adapter-dev
	docker rm adapter-dev

        docker run -d --name adapter-dev --rm -w /adapter/src -v $(pwd)/src:/adapter/src -v $(pwd)/docker/config:/adapter/config -v $(pwd)/docker/scripts/servertest.py:/adapter/scripts/servertest.py -p 1830:830 -p 1222:22 adapter-dev
        if [ ! $? -eq 0 ]; then
            exit 1
        fi
    fi
fi
if $START_ADAPTER; then
    if $GO; then
        docker exec -it adapter-gnb bash
    else
	docker kill adapter-gnb
	docker rm adapter-gnb

        docker run -d --name adapter-gnb -p 11830:830 -p 11221:21 adapter-gnb
        if [ ! $? -eq 0 ]; then
                exit 1
        fi

        docker logs adapter-gnb -f
    fi
fi
