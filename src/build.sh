#!/bin/bash

# SPDX-License-Identifier: LicenseRef-CSSL-1.0
# Copyright: Fraunhofer Heinrich Hertz Institute


files=(
    # alarms
    "alarms/alarms.c"

    # common
    "common/config.c"
    "common/utils.c"

    # netconf
    "netconf/netconf.c"
    "netconf/netconf_session.c"
    "netconf/netconf_data.c"

    # oai
    "oai/oai.c"
    "oai/oai_data.c"

    # pm_data
    "pm_data/pm_data.c"

    # telnet
    "telnet/telnet.c"

    # ves
    "ves/ves.c"
    "ves/ves_internal.c"

    "main.c"
)

include=(
    "."
)

libs=(
    "pthread"
    "yang"
    "sysrepo"
    "curl"
    "telnet"
    "cjson"
)

sources=""
for i in ${files[@]}
do
    sources="$sources $i"
done

libraries=""
for i in ${libs[@]}
do
    libraries="$libraries -l$i"
done

includes=""
for i in ${other_include[@]}
do
    includes="$includes -I$i"
done

for i in ${include[@]}
do
    includes="$includes -I$i"
done

output="gnb-adapter"
build="gcc -g -Wall -pedantic $includes $sources $libraries -o$output"

clear
echo "Building with command: $build"
$build
if [ "$?" -ne "0" ]; then
  echo "Build failed"
  exit 1
fi

exit $?
