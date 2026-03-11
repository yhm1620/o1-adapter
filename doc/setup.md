# Setting up O1-ADAPTER

Copy settings from docker/config into src

Inside config.json set your host set network host and telnet host as your local ID for DU

Under docker/scripts run netconf_dep_install.sh to install dependencies required for netconf, however you may encounter a problem with curl, you should set the symlink on the right path under /lib/x86_64-linux-gnu/ then run get-yang.sh to retrieve the yang models, finally run install-yangs.sh to install them locally

Then under folder src you can run build.sh to generate the executable.

**NOTE**:
Inside pmData-meadData, the line ```<suspect>false</suspect>``` has a fix value, we will find a way later to fix it properly**
