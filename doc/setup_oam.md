# How to setup OAM

First of all you should clone the oam repository:

## Basic setup

```bash
git clone https://github.com/o-ran-sc/oam.git
```

Inside solution/infra/.env file set INTERFACE_NAME with your choosen interface.

Then in other .env files, set HOST_IP as your local IP address

## Common errors

- various .env files : NEXUS3_DOCKER_REPO is set on wrong port, change 10004 or 10003 to 10001 as 10004 and 10003 are used when built locally
- If needed you can fix the IP addresses of the containers inside the various docker-compose files
