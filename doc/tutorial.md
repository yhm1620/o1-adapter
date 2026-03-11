# Tutorial

## Prerequisites

Setup o1-adapter using [setup.md](./setup.md) and OAM using [setup_oam.md](setup_oam.md). Do not forget to refer to OpenAirInterface5g documentation or Mosaic5g Flexric documentation depending on your setup.

## Local proxy creation

Modify your /etc/hosts by adding following lines

```
# SMO OAM development system
[local_ip]               smo.o-ran-sc.org
[local_ip]       gateway.smo.o-ran-sc.org
[local_ip]       identity.smo.o-ran-sc.org
[local_ip]       messages.smo.o-ran-sc.org
[local_ip]   kafka-bridge.smo.o-ran-sc.org
[local_ip]       kafka-ui.smo.o-ran-sc.org
[local_ip]    odlux.oam.smo.o-ran-sc.org
[local_ip]    flows.oam.smo.o-ran-sc.org
[local_ip]    tests.oam.smo.o-ran-sc.org
[local_ip] controller.dcn.smo.o-ran-sc.org
[local_ip] ves-collector.dcn.smo.o-ran-sc.org
```

## OAM

**Terminal 1**
```bash
cd ~/oam
source .oam/bin/activate
cd solution
sudo systemctl stop nginx #If not stop, it blocks the gateway
sudo docker compose -f infra/docker-compose.yaml up -d
sudo docker compose -f smo/common/docker-compose.yaml up -d
sudo python3 smo/common/identity/config.py
sudo docker compose -f smo/oam/docker-compose.yaml up -d
cd smo/oam/pm
sudo ./setup.sh
```

**Browser**
http://localhost:8086 → Create an API token with write and read permissions

**Terminal 1**
```bash
sudo docker exec -it --user root influxdb2 influx config create \
  --config-name default \
  --host-url http://localhost:8086 \
  --org o-ran-sc \
  --token <TOKEN>

#Then you should reuse setup.sh to relaunch pmlog with the token
sudo ./setup.sh
```

## Netconf server

**Terminal 1**
```bash
sudo netopeer2-server -d -v3 -t  60
```

## Core Network

**Terminal 2**
```bash
cd ~/oai-cn5g
sudo docker compose up -d
```

## Radio Access Network

Add the IP to bind CU and DU

```bash
sudo ip addr add [IP_CU] dev [INTERFACE]
sudo ip addr add [IP_DU] dev [INTERFACE]
```

**CU**
**Terminal 2**
```bash
cd ~/openairinterface5g/cmake_targets/ran_build/build
sudo ./nr-softmodem -O ../../../targets/PROJECTS/GENERIC-NR-5GC/CONF/gnb-cu.sa.f1.conf --rfsim --telnetsrv --telnetsrv.shrmod o1
```

**DU**
**Terminal 3**
```bash
cd ~/openairinterface5g/cmake_targets/ran_build/build
sudo ./nr-softmodem -O ../../../targets/PROJECTS/GENERIC-NR-5GC/CONF/gnb-du.sa.band78.106prb.rfsim.pci1.conf --rfsim --telnetsrv --telnetsrv.shrmod o1
```

**O1-ADAPTER**
**Terminal 4**
```bash
cd ~/o1-adapter/src
sudo ./gnb-adapter
```

You can know configure the O1-ADAPTER from the configuration panel of the OAM web interface.
To do so, you can go on the configuration panel, select the DU, select _3gpp-common-managed-element then _3gpp-common-measurements, PERFMETRICJOB, Attributes and from here you can modify the list of metrics you want to retrieve.
You can then connect to InfluxDB to check the metrics.

**NOTE: **

List of supported metrics:

- DU:
    - DRB.MaxActiveUeUl
    - DRB.MaxActiveUeDl
    - DRB.MeanActiveUeUl
    - DRB.MeanActiveUeDl
    - RRU.PrbTotDl
    - DRB.UEThpUl
    - DRB.UEThpDl
    - DRB.UEUnresVolThpUl
    - DRB.UEUnresVolThpDl
    - DRB.RlcPacketDropRateDl
- CU-UP:
    - DRB.PdcpSduVolumeUl
    - DRB.PdcpSduVolumeDl
    - DRB.PdcpPduVolumeUl
    - DRB.PdcpPduVolumeDl

## Known bug

If you do not see the DU on the OAM interface you may have to restart the O1-ADAPTER due to a bug needing a second pnfregistration event.
