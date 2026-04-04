#!/bin/bash
# SPDX-License-Identifier: LicenseRef-CSSL-1.0
# Copyright: Fraunhofer Heinrich Hertz Institute

export TERM=xterm-256color

#echo "got options $@"

echo "=================================="
echo "== Configure TLS Support =="
sysrepocfg --edit=/adapter/tls/tls_keystore.xml --format=xml --datastore=startup --module=ietf-keystore
sysrepocfg --edit=/adapter/tls/tls_truststore.xml --format=xml --datastore=startup --module=ietf-truststore
sysrepocfg --edit=/adapter/tls/tls_listen.xml --format=xml --datastore=startup --module=ietf-netconf-server
sysrepocfg --copy-from=startup --datastore=running

echo "=================================="
echo "== Starting netopeer2-server =="
netopeer2-server -v2 -t 60

echo "=================================="
echo "== Starting adapter =="
cd /adapter
./gnb-adapter #$@
