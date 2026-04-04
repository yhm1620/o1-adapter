#!/bin/bash

# SPDX-License-Identifier: LicenseRef-CSSL-1.0
# Copyright: Fraunhofer Heinrich Hertz Institute

INSTALL_PATH="/opt/dev/install"

# exit when any command fails
set -e

BUILD_MODE="Release"

# supress warnings from git
git config --global advice.detachedHead false

apt-get -y install telnet telnetd
echo "root:root" | chpasswd

pip3 install --no-cache-dir telnetlib3

ldconfig
