#!/bin/python3
# SPDX-License-Identifier: LicenseRef-CSSL-1.0

import asyncio, telnetlib3, time

o1_stats_template = """{
  "o1-config": {
    "NRFREQREL": {
      "nrfreqrel3gpp:pMax": 20
    },
    "NRCELLCU": [{
      "nrcellcu3gpp:cellLocalId": 10,
      "nrcellcu3gpp:mcc": "001",
      "nrcellcu3gpp:mnc": "01",
      "nrcellcu3gpp:sst": 1,
      "nrcellcu3gpp:sd": 16777215
    },{
      "nrcellcu3gpp:cellLocalId": 20,
      "nrcellcu3gpp:mcc": "001",
      "nrcellcu3gpp:mnc": "01",
      "nrcellcu3gpp:sst": 2,
      "nrcellcu3gpp:sd": 16777215
    }],
    "device": {
      "gnbId": @current_gnbid@,
      "gnbName": "CU-Eurecom-5GNRBox",
      "vendor": "OpenAirInterface Software Alliance"
    }
  }
}
OK"""

running_number = 0
modem_state = 1
new_gnbid = 234
current_gnbid = 1234

def execute_command(writer, command):
    global modem_state
    global o1_stats_template
    global running_number
    global new_gnbid
    global current_gnbid

    print('\'' + command + '\'')

    response = 'ERROR: command not found'
    if command == 'o1 stats':
        response = o1_stats_template.replace("@current_gnbid@", str(current_gnbid))
        response = response.replace("@running_number@", str(running_number))
        running_number = running_number + 1

    elif command == 'o1 stop_modem':
      if modem_state == 1:
        modem_state = 0
        response = 'OK'
        time.sleep(1)
      else:
        response = 'FAILURE'

    elif command == 'o1 start_modem':
      if modem_state == 0:
        response = 'OK'
        current_gnbid = new_gnbid
        modem_state = 1
        time.sleep(2)
      else:
        response = 'FAILURE'

    elif command.startswith('o1 gnbid '):
      if modem_state == 0:
        number_string = command[len('o1 gnbid'):]
        try:
            new_gnbid = int(number_string)
            response = 'OK'
            time.sleep(1)
        except ValueError:
            response = "FAILURE: parsing new gnbid"
      else:
        response = "FAILURE: modem still running"

    response = response.replace("\n", "\r\n")

    print('o1 stats')
    print('\'****' + response + '\'')

    writer.write("\r\n" + response + "\r\n")

async def shell(reader, writer):
    print('connection opened...')
    writer.write('softmodem_gnb> ')
    await writer.drain()
    command = ''

    while True:
        inp = await reader.read(1)
        if inp:
            command += inp
            writer.echo(inp)
            if (command.endswith("\r") or command.endswith("\n")):
                command = command.strip("\r\n ")

                print("Received command: " + command)
                # writer.write("softmodem_gnb> " + command + "\r\n")
                await writer.drain()
                execute_command(writer, command)

                writer.write('softmodem_gnb> ')
                await writer.drain()

                command = ""
        else:
          break

    writer.close()
    reader.close()
    print('connection closed...')


loop = asyncio.get_event_loop()
coro = telnetlib3.create_server(port=9091, shell=shell)
server = loop.run_until_complete(coro)
loop.run_until_complete(server.wait_closed())
