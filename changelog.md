# v0.0.1

first public version

---

# v0.0.2

## what's new
new command to switch between different heating programs

```
Topic: esp_heizung/setvalue/hk1_programm 
Payload: 0..8
```

0=Eigen
1=Familie
2=Frueh
3=Spaet
4=Vormittag
5=Nachmittag
6=Mittag
7=Single
8=Senior

## changelog

- add program information to mqtt messages

---

# v1.0.0

## what's new

add support for "Heating Circuit 2"

- [X] added Config values
- [X] added Status values
- [X] added Commands

for more informations take a look at the **[wiki](https://github.com/dewenni/ESP_Buderus_KM271/wiki)**

## changelog

- add support for "Heating Circuit 2"

----------------------------------------------------------------

# v1.1.0

## what's new
add Program Timer Information to the config values.

Each **program** has up to **42 switch points** (SP).  
Each switch point includes the **day**, **time** and **switch state** (on/off).

example for heating circuit 1:
```
HK1_Timer01 = SP01: Mo  05:30  (An)  | SP02: Mo  22:00  (Aus)  | SP03: Di  05:30  (An)  
HK1_Timer02 = SP04: Di  22:00  (Aus)  | SP05: Mi  05:30  (An)  | SP06: Mi  22:00  (Aus)  
HK1_Timer03 = SP07: Do  05:30  (An)  | SP08: Do  22:00  (Aus)  | SP09: Fr  05:30  (An)  
HK1_Timer04 = SP10: Fr  23:00  (Aus)  | SP11: Sa  06:30  (An)  | SP12: Sa  23:30  (Aus)  
HK1_Timer05 = SP13: So  07:00  (An)  | SP14: So  22:00  (Aus)  | SP15: frei  
HK1_Timer06 = SP16: frei | SP17: frei | SP18: frei  
HK1_Timer07 = SP19: frei | SP20: frei | SP21: frei 
HK1_Timer08 = SP22: frei | SP23: frei | SP24: frei  
HK1_Timer09 = SP25: frei | SP26: frei | SP27: frei  
HK1_Timer10 = SP28: frei | SP29: frei | SP30: frei  
HK1_Timer11 = SP31: frei | SP32: frei | SP33: frei  
HK1_Timer12 = SP34: frei | SP35: frei | SP36: frei  
HK1_Timer13 = SP37: frei | SP38: frei | SP39: frei  
HK1_Timer14 = SP40: frei | SP41: frei | SP42: frei  
```

## changelog

- add new timer information to mqtt config messages

---

# v1.2.1

## what's new

You can switch between german and english mqtt topics.  

There is a new config option in **[/include/config.h](https://github.com/dewenni/ESP_Buderus_KM271/blob/aa369b0bc6e71b8ec41ad1284f3467846cb56dcc/include/config.h)**
```
#define LANG                0           // 0=GERMAN / 1=ENGLISH
```

You can also change or add the used texts, by editing **[/include/language.h](https://github.com/dewenni/ESP_Buderus_KM271/blob/0439aeb246c99b3b6733f8a491dcddebd77829e8/include/language.h)**

With that, I hope you have all the flexibility to adapt this software for your needs and your smart home environment.

## changelog

- add multi language support

---

# v1.3.3

---

**:heavy_exclamation_mark: I have changed the linked tag of this release from v1.3.1 to v1.3.3 because the was a mistake in v1.3.1**

---

## what's new

### new alarm messages

with this release, the software also supports the last 4 alarm messages from the Logamatic.
The informations are from the messages (0x0300, 0x0307, 0x030e, 0x0315), and will be send with the MQTT topic: "/alarm/"

If the failure is still active, you will get a message in this format:
```
failure outdoor sensor (>> 16:31 -3 days)
```

If the failure is already gone, you will get a message in this format:
```
failure outdoor sensor (>> 16:31 -3 days | << 20:40 -2 days)
```
the language of the alarm texts are also depending on the language config Flag and are available in german and english.

### new set values

- ```/setvalue/hc1_holidays``` and ```/setvalue/hc2_holidays```
 Resolution: 1 day - Setting range: 0 - 99 days
 Note: This value is reduced by 1 every day by the controller.

- ```/setvalue/hc1_day_setpoint ``` and ```/setvalue/hc2_day_setpoint```
 Resolution: 0.5 °C - Range: 10 – 30 °C 
- ```/setvalue/hc1_night_setpoint``` and ```/setvalue/hc2_night_setpoint```
 Resolution: 0.5 °C - Range: 10 – 30 °C 
- ```/setvalue/hc1_holiday_setpoint``` and ```/setvalue/hc2_holiday_setpoint```
 Resolution: 0.5 °C - Range: 10 – 30 °C 

## changelog

- add alarm messages
- add new set values

---

# v1.3.4

## what's new
As not every Logamatic Model seems to support the alarm messages, I have added a config flag to be able to disable this messages.

## changelog

- Alarm message configurable #8 

---

# v2.0.0

## what's new
this release brings a new onboard webUI to monitor and control your Logamatic from the web browser. 🥳  
The webUI can be enabled/disabled within the config.h settings and can be accessed by the ip-address of your ESP.  
The values are automatically refreshed if they change.  

<img width="1062" alt="image" src="https://user-images.githubusercontent.com/46074831/212485914-3ac7b0ae-12a0-479a-bb8a-3af1ae9e0853.png">

**more details and screenshots can be found in the additional [wiki section](https://github.com/dewenni/ESP_Buderus_KM271/wiki/4.-WebUI)**

## changelog

- new webUI
- improved String handling (changed type String to type char for most variables)
- added calculated oil consumption (see config.h) #3 

---

# v2.1.0

## what's new
new function to set date and time from webUI
If the NTP Server is used, you can set the actual ESP time to the Logamatic.
But it is also possible to set date and time manually from the webUI.

<img width="472" alt="image" src="https://user-images.githubusercontent.com/46074831/213874759-0197cd4c-2237-43cc-b2d3-01a699afb070.png">

## changelog

    - change remaining Strings from type String to type char  
    - add limit function for cfgArray index  
    - km271SetDateTime() - day of week was wrong, fix mqtt response message 
    - rename km271SetDateTime() to km271SetDateTimeNTP()  
    - new function km271SetDateTimeDTI() to set time manually from webUI 
    - config options for NTP-Server and km271SetDateTimeNTP()  
    - config options for hardware settings
    - rename mqtt "info message" to "debug"
    - add new info message with relevant logamatic status values

---

# v2.2.0

## what's new

- new function to set the operation cycles of the warm water circulation pump over mqtt  (#14)

```
command:    warm water pump cycles
topic:      {"setvalue/ww_pumpen_zyklus", setvalue/ww_pump_cycles"}  
payload:    Resolution: 1 [cyles/hour] - Range: 0:OFF | 1..6 | 7:ON
```

and also from the webUI:
<img width="471" alt="image" src="https://user-images.githubusercontent.com/46074831/215259504-e05c46c8-2c93-48e2-8328-d9b9b635e2ee.png">

- There is also a new **[param.txt](https://github.com/dewenni/ESP_Buderus_KM271/blob/1c3b92ba8c515077c627aaf876f2f54df3c393f8/param.txt)** that contains a List of all mqtt commands and status values.

---

# v2.3.0

## what's new

CHANGE: ```summer mode threshold``` and ```frost_mode_threshold``` divided into separate values for heating circuit 1 and heating circuit 2 (#19)

❗️Attention: the mqtt commands changed ❗️
```
// NEW: Heating circuit 1
command:    heating circuit 1: summer mode threshold Temperature
topic:      {"setvalue/hk1_sommer_ab", setvalue/hc1_summer_mode_threshold"}
payload:    Resolution: 1 [°C] - Range: 9:Summer | 10°..30° | 31:Winter

command:    heating circuit 2: summer mode threshold Temperature
topic:      {"setvalue/hk2_sommer_ab", setvalue/hc2_summer_mode_threshold"}
payload:    Resolution: 1 [°C] - Range: 9:Summer | 10°..30° | 31:Winter

// NEW: Heating circuit 2
command:    heating circuit 1: frost mode threshold Temperature
topic:      {"setvalue/hk1_frost_ab", setvalue/hc1_frost_mode_threshold"}
payload:    Resolution: 1 [°C] - Range: -20 ... +10 [°C]

command:    heating circuit 2: frost mode threshold Temperature
topic:      {"setvalue/hk2_frost_ab", setvalue/hc2_frost_mode_threshold"}
payload:    Resolution: 1 [°C] - Range: -20 ... +10 [°C]
```

Also the **webUI** changed a bit depending this values. The values moved from "general values" to "heating circuit 1" and "heating circuit 2"


## changelog

- #19 ```summer mode threshold``` and ```frost_mode_threshold``` divided into separate values for heating circuit 1 and heating circuit 2
- #19 bugfix in callback of operation modes (heating circuit 1, heating circuit 2 and hot water) in webUI - did not work before!
- bugfix a typo in description for ```summer mode threshold``` (9:winter / 31:summer => 9:summer / 31:winter)
    

---

# v3.0.0

## what's new

🎉 this is a major update with a lot of cool new features! 🎉
The webUI was redesigned for a better availability and stability. It reacts faster and the resource problem could hopefully be solved.
There is also a completely new configuration section in the webUI, where you can configure all the settings.
Its also now possible to show heating circuit 1 and heating circuit 2 in parallel.

The OTA Library has changed from ArduinoOTA to AsyncElegantOTA. With that, there is also the possibility to update the Software without PlatformIO.  
In Future you can update the software with the `firmware.bin` files from the release section and upload this directly on the webUI.

To get access to the webUI, even when there is no valid WiFi configuration, there is a new "Setup-Mode".
The "Setup-Mode" starts automatically if the configuration is invalid or missing and can be activated manually.  
To enable it manually, press the Reset-Button on the ESP and click it again within 5 Seconds.
If the ESP goes into "Setup Mode", it will automatically create a own network access point with ssid 📶 `"ESP-Buderus-KM271"`  
After you are connected to this network, you can open the webUI on ip-address **"http://192.168.4.1"**

## changelog

- re-work of the webUI value Tables for better stability
- remove `credentials.h`
- remove configuration options in `config.h`
- add new possibility to configure everything in the webUI
- new "Setup-Mode" with fallback Access-Point
- remove Wiki and extend `README.md`

---

# v3.0.1

## what's new

this is a bugfix Version of the latest major release V3
see all details of the first V3 release here: [Release v3.0.0](https://github.com/dewenni/ESP_Buderus_KM271/releases/tag/v3.0.0)

## changelog

- fix some Translation issues #23
- increase char length of mqtt server from 20 to 128
- change datapoint of mqtt-port from int to uint16_t

---

# v3.1.0

## what's new

- new Widget with outdoor temperatures on the dashboard

see all details of the first V3 release here: [Release v3.0.0](https://github.com/dewenni/ESP_Buderus_KM271/releases/tag/v3.0.0)


## changelog

- fix LED config for Setup-Mode (for the78Mole Board, LED on GPIO21 is used to show Setup-Mode)
- fix virtual oilmeter is not shown in webUI #24
- fix mqtt info response message for ww_opmode

---

# v3.2.0

## what's new

- new Option to configure config messages from Logamatic in mqtt as retain #28

see all details of the first V3 release here: [Release v3.0.0](https://github.com/dewenni/ESP_Buderus_KM271/releases/tag/v3.0.0)

## changelog

- mqtt option to set config messages as retain #28
- change format specifier for printf #27
- fix some typos in [param.txt](Doc/MQTT.md)

---

# v3.2.1

## what's new

Handling for WiFi and mqtt redesigned. Blocking while-loop with delay was removed. In the past this could lead to an unwanted activation of the setup mode. Also the mqtt Library was changed from [pubsubclient](https://github.com/knolleary/pubsubclient) to [async-mqtt-client](https://github.com/marvinroger/async-mqtt-client)

see all details of the first V3 release here: [Release v3.0.0](https://github.com/dewenni/ESP_Buderus_KM271/releases/tag/v3.0.0)

## changelog

- change blocking mqtt reconnect handling to non-blocking implementation #33
- mqtt client Library changed to implementation based on AsyncTCP ([async-mqtt-client](https://github.com/marvinroger/async-mqtt-client))
- change blocking WiFi reconnect handling to non-blocking implementation
- Prevent division by ZERO if parameter Oil density is not set.
- Prevent writing the time on the Logamatic, 1 hour after the boot-up

---

# v3.2.2

## what's new

New release assets:
- ESP_Buderus_KM271_v3.2.2_install.bin (for initital installation)
- ESP_Buderus_KM271_v3.2.2_OTA_update.bin (for OTA Update of the application)

see detailed description in README.md in chapter **ESP-Flash-Tool**

## changelog

- bugfix in Heating Circuit 2 - #37
- mqtt bootup message (Topic: "../message" - Payload: "restarted!") - can be used to ignore alarms after reboot


---

# v3.2.3

## what's new

update release assets:
- buderus_km271_esp32_flash_v3.2.3.bin (for initital installation of esp32 boards like the78mole boards)
- buderus_km271_ota_update_v3.2.3.bin (for OTA Update of the application)

see detailed description in README.md in chapter **ESP-Flash-Tool**

## changelog

- changed bin-file creation in platformio_release.py


---

# v3.2.4

## what's new

New Tools Tab with embedded Update functionality and new Filemanager functionality.  
With the new Filemanager functionality you can download and upload the config.json for backup and restore.
The embedded Update functionality allows you to update the firmware as before by uploading the .bin file at the browser.

![ota-1](Doc/ota-update.gif)

**Attention:**  
the new embedded OTA function runs now on Port 80 as the normal WebUI.
Therefore the ```upload_port``` in ```platformio.ini``` has changed now (Port 8080 removed).

## changelog

- new "Tools" Tab with embedd ota and filemanager
- fix WebUI Dashboard Status of Summer/Winter #41
- Memory optimization with new Version of ESPUI
- modified platfrom.ini file - separate "extra_scripts" #43

---

# v3.2.5

## what's new

After some feedback that v3.2.4 is not stable for some users, I have downgraded espressif32 platform from 6.4.0 (in v3.2.4) back to 5.4.0
To be honest, I am not sure if this will fix the problem, but we give it a try.

**>>Attention:<<**  
I have also updated the partition schema from "default" to "min_spiffs" because we are on the limit of the free flash space (4 MB).
With the default partition schema there was about 1,3 MB of flash space for the Program, and wit the new partition schema we will have 1,9 MB.
The new partition schema will only applied if you flash the new firmware by serial cable to your ESP. This is why there is no OTA file for this version!
Be aware that this will delete your settings!
But with v3.2.4 you are able to download the config.json in the Tool Section of the WebUI.

## changelog

- fix wrong temperature value in WebUI #51
- Wrong position in the telegram used for hc1_switch_on_temperature #61
- implement service interface via mqtt #60  
- implement additional setvalue for "switch on temperature / Aufschalttemperatur" #60  
- fix some typo in param.txt
- add new system info in WebUI for flash size usage
- bugfix #67
- add EspStrUtil::readJSONstring() to check if parameter is valid

---

# v3.3.0

## what's new

This Versions brings some new features 🎉

### Manual ip parameters
There is now the possibility to set manual ip parameters instead of DHCP Mode.  

<img src="Doc/ip-settings.png" alt="IP-Settings" width="50%">


### Web-Authentication
There also the possibility to activate a new web-authentication. If the option is enabled, you have to enter username and password.
To manually logout, you can click on the "Logout" button below the settings. This seems to work fine on Chrome Browsers, but unfortunately it seems not to work on Safari.  

<img src="Doc/authentication.png" alt="web-auth" width="50%">  


### HC Reduction Mode
Added the command for "reductin mode" of heating circuits as mqtt command and to the webUI
```
command:    heating circuit 1: reduction mode
topic:      {"setvalue/hk1_absenkungsart", setvalue/hc1_reduction_mode"}
payload:    Number 0..3 (Abschalt,Reduziert,Raumhalt,Aussenhalt) / {off,fixed,room,outdoors)

command:    heating circuit 2: reduction mode
topic:      {"setvalue/hk2_absenkungsart", setvalue/hc2_reduction_mode"}
payload:    Number 0..3 (Abschalt,Reduziert,Raumhalt,Aussenhalt) / {off,fixed,room,outdoors)
```
<img src="Doc/reductionmode.png" alt="Reduction-Mode" width="50%">

(control to change the reduction mode)

### optional oneWire Sensor
You can now configure additional OneWire Sensors. In the configuration you can setup one ore two sensors.
The Sensor value will shown on the Dashboard and will also be send by mqtt with Topic `sensor` and the name that you can configure.
If you only configure one sensor, it will be shown as a single control. If you enable both sensors, it will be shown in a combined control.

<img src="Doc/opt_sensor_dash2.png" alt="opt-sensor-dash2" width="40%">

(single control)

<img src="Doc/opt_sensor_dash1.png" alt="opt-sensor-dash1" width="40%">

(combined control)

<img src="Doc/opt_sensor_cfg.png" alt="opt-sensor-config" width="50%">

(settings)

### Debug Filter
there is a new filter function for debug messages. Debug messages are send via mqtt with topic `debug_message`.
With the filter function you can influence what messages are sent.
The filter must consist of 11 hex values separated by a `_`. You can use `XX` as a wildcard instead of a hex value.
Example: `08_15_XX_XX_XX_XX_XX_XX_XX_XX_XX` will send all messages that begins with 08_15_...
You can also disable and enable debug mode with the mqtt command `cmd/debug` and payload 0 or 1.

```
command:    debug function - on/off
topic:      {cmd/debug", cmd/debug"}
payload:    0/1

command:    debug function - set Filter
topic:      {cmd/setdebugflt", cmd/setdebugflt"}
payload:    11 hex values separated with "_" (example: 08_15_XX_XX_XX_XX_XX_XX_XX_XX_XX)

command:    debug function - get Filter
topic:      {cmd/getdebugflt", cmd/getdebugflt"}
payload:    none (return value at message topic)
```

> [!NOTE]
> Remember that there is also a new service interface since v3.2.5 to send any command you like to the Logamatic.
```
command:    Service interface - only for Experts - use at your own risk!!!
topic:      {cmd/service", cmd/service"}
payload:    8 hex values separated with "_" (example: 08_15_04_65_65_65_65_65)
```

## changelog

- add manual IP-parameters instead of DHCP #56
- add authentication in WebUI #49
- add new command "reduction mode" for mqtt and webUI
- add new debug filter function
- calculate summer/winter if Logamatic is in manual mode #47
- add OneWire support #2

## Assets

> [!IMPORTANT]   
> Please only use the OTA update if you have already flashed v3.2.5 to the Board via the serial cable to activate the larger partition scheme.
> If you want to update from a version <= 3.2.4 to this version, please flash it by cable.
> If you have already flashed the v3.2.5 by cable, then you can also use the OTA update.

---

# v3.4.0

## what's new

This Versions is all about messages and brings some great new features 🎉

### Messaging option - Pushover

There is now the possibility to get messages via Pushover. 
Depending on the parameter "Filter", you can define what kind of messages you want to receive.
In the settings you can find all necessary parameters to setup the client.

Each application, service, or utility that sends notifications through Pushover's API needs to have its own API token which uniquely identifies all of the API requests that it makes.
API tokens are free and can be registered through [Pushover website](https://pushover.net/apps/build).

<img src="./Doc/pushover.png" width="75%">

### WebUI-Logger

There is also a new log function with which you can record various messages depending on the filter and display them via the WebUI. This can be useful for your own debugging and also for the further development of the software.

<img src="./Doc/logger.png" width="75%">


## changelog

- rework messaging function. mqtt publish function was replaced with a generic messaging function for further options.
- add messaging option for "Pushover" #31
- add WebUI-Logger #70
- bugfix for updating OneWire sensor values if not enabled
- remove mqtt message "info = {"burner":0,"pump":100,"ww_temp":57,"boiler_temp":38}"
- improve behavior for incoming mqtt messages without payload (this could lead to problems in the past)

## Assets

> [!IMPORTANT]   
> Please only use the OTA update if you have already flashed v3.2.5 or v3.3.1 to the Board via the serial cable to activate the larger partition scheme.
> If you want to update from a version <= 3.2.4 to this version, please flash it by cable.
> If you have already flashed the v3.2.5 or v3.3.1 by cable, then you can also use the OTA update.

---

# v4.0.0

## what's new

This major Update brings a completely new web frontend 🎉
Instead of previous that was based on ESPUI-Library, the new one is build on basic html, css and javascript.
Also the communication between server and client has changed from websocket to SSE (Server-Sent Events) and Fetch-API. 

The new webUI Desktop style:
![weubui_dash](Doc/weubui_dash.png)
(Desktop Version)

and in fact that the new WebUI has responsive design, it offers also a mobile layout:

<img style="display: inline;
  margin-right: 50px;
  width: 200px;" src="./Doc/webui_mobile_1.png"> 
<img style="display: inline;
  margin-right: 50px;
  width: 200px;" src="./Doc/webui_mobile_2.png"> 
<img style="display: inline;
  margin-left: auto;
  width: 200px;" src="./Doc/webui_mobile_3.png">   
(Mobile Version)

### Messaging option - Pushover

There is now the possibility to get messages via Pushover. 
Depending on the parameter "Filter", you can define what kind of messages you want to receive.
In the settings you can find all necessary parameters to setup the client.

Each application, service, or utility that sends notifications through Pushover's API needs to have its own API token which uniquely identifies all of the API requests that it makes.
API tokens are free and can be registered through [Pushover website](https://pushover.net/apps/build).

<img src="./Doc/pushover.png" width="75%">

### WebUI-Logger

There is also a new log function with which you can record various messages depending on the filter and display them via the WebUI. This can be useful for your own debugging and also for the further development of the software.

<img src="./Doc/logger.png" width="75%">

### Telnet

In addition to the WebUI and MQTT, there is also a new Telnet interface to communicate with the ESP.
The interface offers several commands to read out information and send commands.
An overview of the commands can be called up using the "help" command.
To connect, a simple Telnet connection can be started via the corresponding IP address of the ESP.

Example: 
```
> telnet 192.168.178.135
```

<img src="./Doc/telnet.png" width="75%">

## changelog

- update to espressif32 6.6.0
- complete new web UI.
- OTA and Config import/export was redesigned
- login authentication was redesigned
- rework messaging function. mqtt publish function was replaced with a generic messaging function for further options.
- add messaging option for "Pushover" #31
- separate mqtt language option independent of webUI language
- add WebUI-Logger #70
- upgrade to ArduinoJSON 7 #71
- bugfix for updating OneWire sensor values if not enabled
- Prevent zero values from being sent at startup for "info = {"burner":0,"pump":100,"ww_temp":57,"boiler_temp":38}"
- improve behavior for incoming mqtt messages without payload (this could lead to problems in the past)
- change DoubleResetDetection time from 10s to 3s
- local copy of ESPAsyncWebServer and AsyncTCP with bugfixes of known issues
- add "Simulation-Mode" for testing purposes. Can be activated in config settings and will provide sample Data of a Logamatic 2107.
- add Telnet Server as an additional operator interface with different command options
- add Version information from github. If you click on the version info on the bottom left, a dialog with the version information of the latest github release is shown.


> [!IMPORTANT]   
> With this version, the dependency of the WebUI language and the MQTT messages has been removed. There is now a separate language setting in the MQTT settings that is used for the MQTT topics!

---

# v4.0.1

## what's new

this is a minor bugfix version of the major release 4.0.0
For further details of the major release, see [release v4.0.0](https://github.com/dewenni/ESP_Buderus_KM271/releases/tag/v4.0.0)

## changelog

- bugfix Refresh issue of operation mode #48
- improve input behavior of pushover test message and oil meter set value #83
- bugfix oil meter value on dashboard #83

---

# v4.0.2

## what's new

this is a minor bugfix version of the major release 4.0.0
For further details of the major release, see [release v4.0.0](https://github.com/dewenni/ESP_Buderus_KM271/releases/tag/v4.0.0)

## changelog

- bugfix value of virtual oil meter #85
- bugfix HC1_HeatingForwardActualTemp (was the same as HC1_HeatingForwardTargetTemp)
- bugfix of ntp enable switch in settings section
- add automatically reconnect of SSE connection #84
- update to bblanchon/ArduinoJson @7.0.4
- fix warnings in OneWire Library

---

# v4.0.3

## what's new

this is a minor bugfix version of the major release 4.0.0
For further details of the major release, see [release v4.0.0](https://github.com/dewenni/ESP_Buderus_KM271/releases/tag/v4.0.0)

## changelog

- add internal restart reasons (ota-update, mqtt-command, telnet-command, webUI, lost WiFi connection, lost mqtt connection)
- change format of burner runtime in webUI to years, days, hours, minutes
- fix gpio templates in webUI settings #86
- fix mqtt command language setting #90

---

# v4.0.4

## what's new

this is a minor update of the major release 4.0.0
For further details of the major release, see [release v4.0.0](https://github.com/dewenni/ESP_Buderus_KM271/releases/tag/v4.0.0)

### new footer bar
there is a new footer bar indicates that reading data from the Logamatic is active after restart

### feature-request: set Logamatic time with NTP automatically after power loss
I have added a feature-request that the ntp time of the ESP is automatically send to the Logamatic after restart of the ESP.
This can be activated in the "date and time" settings.

### add further pushover commands
```
{"ESP hat neu gestartet!", "ESP has been restarted!"}
{"Heizung hat in Sommerbetrieb gewechselt ☀️", "Heating has changed to summer mode ☀️"}
{"Heizung hat in Winterbetrieb gewechselt ❄️", "Heating has changed to winter mode ❄️"}
{"Heizkreis 2 hat in Sommerbetrieb gewechselt ☀️","Heating Circuit 2 has changed to summer mode ☀️"}
{"Heizkreis 2 hat in Winterbetrieb gewechselt ❄️","Heating Circuit 2 has changed to winter mode ❄️"}
{"Heizung hat in Frostmodus gewechselt ❄️", "Heating has changed to frost mode ❄️"}
{"Heizkreis 2 hat in Frostmodus gewechselt ❄️", "Heating Circuit 2 has changed to frost mode ❄️"}
{"Heizung hat den Frostmodus verlassen ❄️", "Heating has exited frost mode ❄️"}
{"Heizkreis 2 hat den Frostmodus verlassen ❄️", "Heating Circuit 2 has exited frost mode ❄️"}
```
and in addition there is als a message when the ESP receives a mqtt or webUI command


## changelog

- add "receiving data" footer bar - indicates that reading data from the Logamatic is active
- feature-request: set Logamatic time with NTP automatically after power loss #87
- add further Pushover Info Messages #92
- fix handling special characters from user input #94
- fix description of Setup-Mode #96

---

# v4.1.0

## what's new

with this version comes the first implementation of mqtt discovery for Home Assistant 🎉

Unfortunately I have to do some breaking changes!


### Home Assistant mqtt auto Discovery

MQTT discovery for Home Assistant makes it easy to get all values in Home Assistant.
The Logamatic values will automatically visible as mqtt device in Home Assistant.
The config values and the status values are displayed. Some config values can also be changed as in the WebUI.
This is the first implementation, therefore lets see this an experimental state.
I am open for feedback and further improvements. Please use the issues and discussion section.

### BREAING CHANGES!!!

> [!IMPORTANT]   
> In the past, there were separate mqtt topics defined for the setvalues of the logamatic config values.
These topics were similar to the config Topics itself, but unfortunately there were some differences.
Now the setvalue topics are the same as the config topics.

some examples:
OLD: {"/setvalue/hk1_tag_soll", "/setvalue/hc1_day_setpoint"} => NEW {"/setvalue/HK1_Tagtemperatur", "/setvalue/hc1_day_temp"}
OLD: {"/setvalue/hk1_frost_ab", "/setvalue/hc1_frost_mode_threshold"} => NEW {"/setvalue/HK1_Frost_ab", "/setvalue/hc1_frost_protection_threshold"}
OLD: {"/setvalue/hk1_ferien_tage", "/setvalue/hc1_holidays"} => NEW {"/setvalue/HK1_Ferien_Tage", "/setvalue/hc1_holiday_days"}

To be more compatible, it is possible to use upper and lower case letters in the german setvalue topics.
It is also now possible to use the "string options" instead of num values as this is necessary for the home assistant integration. 

example:

- hc_operation_mode - payload: "day", "night", "auto"
- hc1_reduction_mode - payload: "off", "fixed", "room", "outdoors"
- hc_program - payload: "custom", "family", "early", "late", "AM", "PM", "noon", "single", "senior"

## changelog

- fix value of HC1_SwitchOffOptimizationTime, HC2_SwitchOffOptimizationTime, HW_SwitchOffOptimizationTime (was not set before)
- If there is a whitespace in optional sensor name, it will be replaced in the responding mqtt topic
- Fixes the saving of the hostname. This was previously saved incorrectly as wifi.ssid which made the WiFi settings unusable. #98

---

# v4.1.1

## what's new

some smaller changes and fixes


## changelog

- fix login problem #109
- add info dialog for GPIO settings
- add exhaust temp for HA discovery

---

# v4.1.2

## what's new

There are some changes to MQTT Discovery for Home Assistant

## changelog

- fixes the behavior that the devices are "not available" in Home Assistant, after Home Assistant has restarted. #108
- change control for "summer threshold" from Slider to DropDown
- add support to control "warm water pump circulation" at Home Assistant #110
- add restart button in Home Assistant

---

# v4.1.3

## what's new

There are some changes to MQTT Discovery for Home Assistant

> [!IMPORTANT]   
> with v4.1.2 the discovery config for "HK1_Sommer_ab", "hc1_summer_mode_threshold and "WW_Zirkulation", "ww_circulation" has changed.
> Therefore, it may be necessary to delete the old Discovery Config manually.
> This can be achieved by manually sending an MQTT message with the appropriate topic and an **empty** payload.
> Alternatively, with this version you can also reset all config messages via Telnet (ha resetconfig) and also resend the config via command (ha sendconfig)  
>
> Example for german Topics (payload empty):  
> `old Topic: homeassistant/number/Logamatic/HK1_Sommer_ab/config`  
> `old Topic: homeassistant/sensor/Logamatic/WW_Zirkulation/config`

## changelog

- bugfix Home Assistant setvalues not working - this bug was introduced in v4.1.2 #108
- add function to send MQTT discovery manually via Telnet (> ha sendconfig)
- add function to reset MQTT discovery manually via Telnet (> ha resetconfig)

---

# v4.1.4

## what's new

  only stability improvements

## changelog

- bugfix possible problems when connecting webUI clients. #116

---

# v5.0.0

## what's new

This is a major update with some new features and some redesign under the hood.
The Framework is updated to the new Arduino v3 based on ESP-IDF v5.1+
Several modifications have been made to achieve better performance and stability.

### Performance and stability improvements

Various improvements have been made to increase performance and stability. In particular, the communication between ESP and the web server has been redesigned and improved. The protocol was changed from SSE (Server-Sent-Events) to Websockets.
The maximum number of client connections is monitored and limited to the number of 2 active connections.


### Ethernet Support W5500

There is a new support for W5500 Ethernet Modules. This brings the possibility to use ethernet connection in parallel to WiFi connection.
This could be useful in situations where the WiFi connection is not available or stable.

For mor details, please have a look at the [documentation](https://github.com/dewenni/ESP_Buderus_KM271?tab=readme-ov-file#optional-ethernet-module-w5500) 


### Solar Support FM244

Support for optional Buderus Solar Module FM244 added. You can activate this in the same way as the heating circuits and hot-water.
Values are send by mqtt and are also available in the webUI.

### System Logger

The logging function has been extended. The mode can now also be switched to ‘System log’. In this case, the serial monitor is redirected to the log and you can see the messages that are normally only visible when you are connected via cable.

### new HC1/HC2 Control Elements

There are new HC1/HC2 control elements on the web UI

- HC1 Day Temperature / HC2 Day Temperature
- HC1 Night Temperature / HC2 Night Temperature
- HC1 Holiday Temperature / HC2 Holiday Temperature
- HC1 Switch-On Temperature / HC2 Switch-On Temperature

### additional Status Information in the web UI

There are some additional information in the status Tab of the web UI

- Status information about Ethernet connection
- Status information about KM271 connection
- Status information about MQTT connection

### BREAKING CHANGES!!!

> [!IMPORTANT]   
> In the past, there was a separate setting for the static IP. Now we have two possible interfaces and therefore the static IP setting is also duplicated and is located together with the WiFi and Ethernet settings. If you previously used static IP, you will need to adjust your settings.
>
>**I would recommend deactivating the static IP before the update!**


## changelog

- update to espressif/arduino-esp32 V3.07
- change AsyncTCP library to [mathieucarbou/AsyncTCP](https://github.com/mathieucarbou/AsyncTCP) v3.2.14
- update ESPAsyncWebServer [mathieucarbou/ESPAsyncWebServer](https://github.com/mathieucarbou/ESPAsyncWebServer) v3.3.22
- change communication from ServerSentEvents to websockets
- optimization and reduction of the data sent from the ESP to the web server
- remove "uptime" from MQTT discovery, because it floods the log #108
- fix typo "Ferhler" in OTA Dialog #108
- fix name of exported config.json file
- clean unused webUI texts
- direct apply of the settings after import of config.json
- update Descriptions for Ethernet and Exhaust Sensor in README.md
- add Task Watchdog to automatically reboot if ESP is getting stuck
- add Solar FM244 support #64
- add status icons for WiFi and Ethernet
- add "Mode: SystemLog" to the WebUI Logger function that shows the ESP_LOG messages
- add Status information about Ethernet connection
- add Status information about KM271 connection
- add Status information about MQTT connection
- add control for HC1 Day Temperature / HC2 Day Temperature
- add control for HC1 Night Temperature / HC2 Night Temperature to webUI
- add control for HC1 Holiday Temperature / HC2 Holiday Temperature to webUI
- add control for HC1 Switch-On Temperature / HC2 Switch-On Temperature to webUI

---

# v5.1.0

## what's new

This is a minor update version, but it is based on a major update 5.0.0
Please see here what´s changed in [release v5.0.0](https://github.com/dewenni/ESP_Buderus_KM271/releases/tag/v5.0.0)

> [!IMPORTANT]   
> unfortunately there was a bug in the MQTT handling in v5.0.0 which led to commands not being accepted correctly. Therefore please update to this version if you are already using 5.0.0!

### reminder Ethernet Extention

I would also like to point out again that since V5 it is possible to connect the ESP via Ethernet.  
Daniel already has a great expansion board designed for this, which you are welcome to register for.  
https://www.tindie.com/products/the78mole/km271-wifi-ethernet-extension

### new functions

- now the active Page is highlighted in the navigation bar.
- due to the increased number of possible used GPIO´s - there is a check whether the GPIOs are valid and individual GPIOs are not configured multiple times

## changelog

- bugfix incorrect handling of received mqtt payload #131
- bugfix incorrect heap usage value
- change mqtt client-id back to WiFi-Hostname #128
- no restart of the ESP if the WiFi connection cannot be established but there is an Ethernet connection.
- interval for renewed mqtt connection attempt increases with each attempt by a further 10s (max. 50s). The ESP restarts after 5 failed attempts
- change previous used Libraries for DS18B20 sensors to [mathieucarbou/MycilaDS18](https://github.com/mathieucarbou/MycilaDS18)
- add function to check whether the configured GPIOs are valid and have not been assigned twice
- highlight active page in sidebar navigation
- update Readme.md

---

# v5.2.0

## what's new

some minor bugfixes, updates and changes

## changelog

- fix [[BUG] ws.closeAll() causes a crash on Safari](https://github.com/mathieucarbou/ESPAsyncWebServer/issues/162)
- fix "Solar Collector Temperature wrong" #133
- fix HCx_MixingValue (change from unsigned to signed value) #133
- update ArduinoJSON @ 7.2.1
- update AsyncTCP @ 3.3.1
- update ESPAsyncWebServer @ 3.4.5
- update to Arduino core 3.1.0 based on IDF 5.3.2.241210
- added a scrollbar to the sidebar navigation to ensure accessibility for content exceeding the viewport height.
- added information about actual used HCx programs
- added command queue for incoming mqtt messages to ensure that no message get lost even if they are received in a very short time
- uploaded files via "config-upload" are now automatically renamed to config.json, regardless of the original filename.
- reorganize internal Libraries with new Libraries EspStrUtil and EspSysUtil
- reduced font sizes across viewports by 10% for a cleaner and less cluttered appearance.

---

# v5.3.0

## what's new

### direct GitHub Update 🎉🎉🎉

This update introduces an exciting new feature: You can now update to the latest version directly from GitHub in the WebUI – no need to download the .bin file manually anymore!

Simply click on the version info in the bottom left corner, and a dialog will open. If a new version is available, you can initiate the update right there. It will automatically download and install the latest release from GitHub.

![ota-2](Doc/github_ota.gif)

> [!TIP]
> Maybe it is necessary to clean your browser cache after the update, to be sure that everything works well!

### encrypted Passwords

Passwords are now better protected and stored in encrypted form in the config.json
When updating, the existing passwords are automatically encrypted and saved again.

effected config elements:

- WiFi Password
- Web Authentication Password
- MQTT Password
- Pushover API_Key
- Pushover User_Key

> [!CAUTION]
> As the passwords are stored in encrypted form after this update, it is no longer possible to switch to an older version without re-entering the passwords after the downgrade

## changelog

- [UPDATE] Arduino core 3.1.1 based on IDF 5.3.2.241224
- [UPDATE] mathieucarbou/AsyncTCP @ 3.3.2
- [UPDATE] mathieucarbou/ESPAsyncWebServer @ 3.6.0
- [FEATURE] new feature to update directly from GitHub
- [FEATURE] Home Assistant: `state_class: measurement` added for Logamatic Status values #138
- [IMPROVE] Improved behavior when the restart button is pressed immediately after a change in the settings.
- [IMPROVE] Passwords are better protected and are stored in encrypted form

---

# v5.3.1

## what's new

this is a minor bugfix version.

> [!CAUTION]
> Please see also the [changelog of v5.3.0](https://github.com/dewenni/ESP_Buderus_KM271/releases/tag/v5.3.0) if you update from version <5.3.0

## changelog

- [FIX] missing status values in Home Assistant after adding `"state_class": "measurement"` #140
- [IMPROVE] when Home Assistant or the mqtt plugin of HASS restarts, now all values are send again

---

# v5.4.0

## what's new

this brings different improvements and some new function.

### WebUI-Demo

For a first impression of the functions and the WebUI, a limited demo is also available.  
This can be accessed via the following link: [WebUI-DEMO](https://dewenni.github.io/ESP_Buderus_KM271/)

### Changed condition for Setup-Mode

Setup mode is now activated when the ESP is restarted **5** times.
A maximum of 5 seconds may elapse after each restart.

Example: restart 1/5 - wait 2s - restart 2/5 - wait 2s - restart 3/5 - wait 2s - restart 4/5 - wait 2s - restart /5/5 => Setup-Mode

### Extended Logger

The Logger source is now split into "System" and "Logamatic" log source.
System and Logamatic is recorded in parallel. You can switch between this two sources without deleting the buffer.
But the buffer will be deleted if you change the log filter for the Logamatic log.

### Flexible Oil-Meter Configuration

For the Hardware Oil-Meter you can now configure the "pulses per litre" and a "debouncing time"
For the virtual Oil-Meter you can noe define a offset value to correct the calculated value to your needs.

## changelog

- [UPDATE]  ESP32Async/AsyncTCP @ 3.3.5
- [UPDATE]  ESP32Async/ESPAsyncWebServer @ 3.7.0
- [UPDATE]  update ArduinoJSON @ 7.4.0
- [CHANGE]  Basic WebUI functions were outsourced to a separate [EspWebUI](https://github.com/dewenni/EspWebUI) library
- [IMPROVE] rework internal logging functions
- [IMPROVE] Added validation for IP input fields in the setup area to avoid wrong syntax
- [IMPROVE] Conversion of the storage of the oil counter from EEPROM to NVS
- [IMPROVE] change "Double-Reset-Detection" to "Multi-Reset-Detection" now it needs 5 restarts within 5s timeout to enter Setup-Mode
- [FEATURE] Add a [WebUI-DEMO](https://dewenni.github.io/ESP_Buderus_KM271/) under github-pages
- [FEATURE] For the Hardware Oil-Meter you can now configure the "pulses per litre" and a "debouncing time" #148
- [FEATURE] For the virtual Oil-Meter you can noe define a offset value to correct the calculated value to your needs. #147

---

# v5.4.1

## what's new

this is a minor bugfix version.

## changelog

- [UPDATE]  ESP32Async/ESPAsyncWebServer @ 3.7.6
- [UPDATE]  update ArduinoJSON @ 7.4.1
- [UPDATE]  dewenni/EspWebUI @ 0.0.6
- [BUGFIX]  Recalculate the virtual oil meter value when any dependent parameter changes (#147).
- [BUGFIX]  Ensure system info is sent regardless of Logamatic initialization (#152)
- [IMPROVE] Add FAQ section to README and reference it in the issue template
- [IMPROVE] Preserve hardware oil meter value across restarts
- [IMPROVE] Automatically refresh Logger when the Logger Page is opened
- [IMPROVE] Colorize logger messages depending on log level

---

# v6.0.0

## What's new

**A major release with a redesigned WebUI, temperature trends and clearer operation and setup.** This release also improves MQTT recovery, oil-meter handling, Home Assistant discovery and update stability.

### Highlights

- **New WebUI design:** a consistent grey-blue theme with subtle orange accents, responsive layouts, clearer controls and a compact header with connection status. The project logo and favicons have also been refreshed.
- **Temperature trends:** charts for boiler flow, HC1/HC2 flow, hot water, solar and outdoor temperature. Burner operation and hot-water priority appear as overlays where applicable. The ESP records the last **60 minutes at one-minute intervals in a RAM ring buffer**, even without an open browser, and supplies the history when opening the page or reconnecting. History is cleared when the ESP restarts.
- **Custom-program weekly view:** switching times of the Logamatic's **Eigen/custom program** are displayed as a weekly schedule, with an expandable switching-point list. The currently selected program is shown separately and is also available on the dashboard. Editing individual switching times is not included.
- **New offline Help page:** German and English guidance for operation, setup, wiring, troubleshooting, MQTT/Home Assistant and service access, with links to the full documentation.
- **Grouped settings:** five categories — **General, Network, Integrations, Device, Access & maintenance** — replace the long settings list. Home Assistant has its own section under Integrations.
- **SSID and BSSID search:** scan for WiFi networks and access points, select an entry and copy it into the configuration. An optional fixed BSSID allows targeting a specific access point in a mesh network (#182).

## Improvements and fixes

### Connections and updates

- MQTT accepts **hostnames as well as IP addresses** for the broker (#166).
- Added an **MQTT connection test** using the current settings, with live connection status.
- An unavailable MQTT broker **no longer causes repeated ESP restarts**. Reconnection uses bounded backoff, connection timeouts and transport recovery.
- Improved WiFi recovery and mesh compatibility; an optional BSSID lock is supported. Short network outages no longer trigger the previous rapid restart cycle.
- Improved **OTA update stability**.
- Local-file and GitHub firmware updates are clearly separated on the Tools page. Version information, installation actions and update progress are shown directly there.
- Improved WebSocket reconnection, background-tab recovery and connection feedback. Controls are disabled while the browser is disconnected.
- W5500 Ethernet now uses the native ESP-IDF SPI driver.

### Access and configuration

- Separated **WebUI authentication, Setup Mode recovery access and service access**. Normal WebUI authentication remains optional and supports a custom username and password.
- **Telnet must be enabled explicitly** and uses a service password. Remote ArduinoOTA uses the same service password; web updates follow the normal WebUI access settings.
- Setup Mode uses fixed recovery credentials independently of `config.json`, including when the configuration is missing or damaged.
- More robust configuration saving and recovery after interrupted writes; missing configuration fields retain their defaults.
- Improved input validation and command handling, including protection against truncated numeric values and invalid date/time writes.

### Oil meter and Logamatic values

- Hardware oil pulses are counted after a **complete, debounced contact cycle**, on release. Debouncing covers activation and release, reducing false counts from contact bounce and incomplete cycles.
- Invalid MQTT oil-counter commands, such as `offline` or an empty payload, are rejected instead of resetting the counter to zero.
- Improved pulse handling and access to the stored oil-counter value. The oil-counter input uses `INPUT` instead of `INPUT_PULLUP`.
- Suppressed publication of uninitialized cached Logamatic values before the initial data set has been received, addressing the startup-zero problem affecting cumulative counters (#161, #172).
- Added detection and recovery for missing serial reception instead of continuing to report the KM271 connection as live.
- Expanded the Logamatic error-code table and improved handling of unknown codes.

### Home Assistant and languages

- Added missing Home Assistant discovery entities, including supported fault indicators and second-stage burner status (#171).
- Corrected binary-sensor ON/OFF payload mapping and cumulative-counter statistics metadata.
- Corrected the hardware oil-meter discovery value to **litres**, including conversion from the raw MQTT value in hundredths of a litre.
- WebUI status and configuration texts now follow the **WebUI language independently of the MQTT language**, including alarms and time-offset text (#177).
- Corrected the initial WebUI language selection in EspWebUI (#183) and localized the Tools file-selection controls.
- Updated English and German documentation, screenshots and wiring/troubleshooting guidance.

## Notes for existing installations

- **Export `config.json` before updating.** After the update, review the new **Access & maintenance** settings if you use Telnet or remote ArduinoOTA. In normal operation, these services require a non-empty service password; Telnet additionally requires its enable switch.
- **Setup Mode login:** `admin` / `km271-2026!`. These recovery credentials apply independently of the normal WebUI login. Web-based firmware updates do not require an additional service password.
- **Oil-meter wiring:** the configured counter GPIO is now an input **without an internal pull-up**. Reed contacts/open-collector outputs need a suitable external pull-up unless the board already provides one. GPIO35, for example, has no internal pull-up. The raw MQTT counter unit remains unchanged: **`12345` = 123.45 L**.
- **Home Assistant:** review oil-counter dashboards and existing statistics after the corrected litre scaling and counter metadata are applied. Raw MQTT topics retain their existing units.
- Do not retain messages on MQTT command topics. Old retained commands must be removed at the broker; a status update on a different topic does not overwrite them.
- Trends are a short-term RAM history, not a persistent archive. The weekly schedule is a read-only view of the custom program and can differ from the currently selected program.

## Updated dependencies

| Component | Version |
| --- | --- |
| pioarduino ESP32 platform | 55.03.312-1 |
| ESPAsyncWebServer | 3.12.1 |
| AsyncTCP | 3.6.1 |
| ArduinoJson | 7.4.3 |
| MycilaDS18 | 5.2.1 |
| EspWebUI | 0.0.14 |

## Thanks

Thanks to **@xn101de** for the reliability, Home Assistant discovery and issue fixes in #170, #171 and #172, and **@maxarndt** for MQTT hostname support and WiFi improvements in #166 and #182.

# v6.0.1

## Improvements and fixes

- **Wi-Fi power saving is enabled by default again**, restoring the behavior of v5.x and reducing the continuous Wi-Fi load compared with v6.0.0. This addresses the suspected cause of brownouts reported on boards powered from the Logamatic (#192). The effect on affected hardware still needs confirmation.
- Added a **Wi-Fi power saving switch** under the Wi-Fi settings. If you experience connection problems, for example in a mesh network, you can disable power saving selectively. Existing configurations default to enabled. Changes apply on the next Wi-Fi connection or after a restart.
- **OTA firmware validation after 30 seconds of uptime**, independent of network availability. The rollback hook is now correctly overridden; validation pauses during an active update and retries after API errors.
- Avoided a large temporary configuration copy on the ESP32 stack when initializing default settings.

## Notes for existing installations

For the full v6 feature overview and important upgrade notes, please read the detailed [v6.0.0 release notes](https://github.com/dewenni/ESP_Buderus_KM271/releases/tag/v6.0.0), especially when upgrading from v5.x.

The later freezes reported despite an external power supply remain a separate, unconfirmed issue.

# v6.1.0

Editable weekly heating programs, more configuration controls, on-device backups and a clearer alarm view. This release also adds ESP32-S3 support for KM271-WiFi v2.0.

## Highlights

### Weekly programs and equipment controls

- **Weekly timer editor for heating circuits 1 and 2:** view the custom program as a seven-day timeline and add, change or remove heating periods. Supports multiple selected days, ten-minute steps, midnight crossings and an end time of 24:00. Saving reports completion only after all associated transport acknowledgements; incomplete or outdated controller data prevents editing.
- **Eight additional configuration controls** in the WebUI, MQTT and Home Assistant: maximum flow temperature, room temperature offset and heating system for each heating circuit, plus hot water preparation enable and hot water priority for heating circuit 2. Maximum temperatures use 20–90 °C, limited to 60 °C for underfloor heating on circuit 2; room temperature offsets use −5 to +5 °C in 0.5 °C steps.
- Reorganized heating circuit pages into Settings, Timer, Operating values and Diagnostics tabs. Hot water and solar pages follow the same structure without a timer tab. Controls now sit alongside their associated equipment; the separate central control page has been removed.

### Configuration backup and restore

- **Configuration backups on the device:** create, restore and export `config_backup.json` in addition to importing and exporting configuration files on the computer. The WebUI shows configuration and backup timestamps.

### Open alarms and history at a glance

- Redesigned the alarm page to separate currently open alarms from the controller's alarm history and show reported start/end times. An indicator in desktop and mobile navigation highlights active alarms.
- Alarm presentation distinguishes loading, incomplete data, disabled monitoring and disconnected states. Cached alarms after a connection loss are marked as last known; missing data is not presented as an all-clear.


### Hardware support and crash diagnostics

- **ESP32-S3 support for the KM271-WiFi v2.0 board**, with separate matching flash, update and debug assets and a dedicated GPIO preset.
- **Persistent crash diagnostics** under Settings → Access & Maintenance: inspect, download and delete a stored core dump using the separate service password. Dumps survive normal restarts. Builds now include a debug ZIP with the matching firmware ELF and build metadata for analysis.
- **Optional W5500 level shifter enable GPIO** for boards such as KM271-WiFi. When enabled, the configured GPIO is driven high before Ethernet initialization so the W5500 reset signal can pass through the level shifter. The Ethernet help dialog includes wiring and configuration guidance (#196).

## WebUI improvements

- Grouped heating circuit mode, program and holiday settings together, with heating system and setback type below. Hot water mode, preparation and priority are grouped above the temperature and circulation controls. Layouts adapt to narrow screens.
- Moved the oil meter reading adjustment to Settings → Device → Oil meter.
- Added contextual setting help through hover, keyboard focus or tap, with German and English texts.

## Fixes and communication improvements

- Fixed hot water dashboard mode updates when switching between manual day and night operation (#193).
- Wi-Fi signal strength and quality now update independently of MQTT, including when MQTT is disabled or disconnected.
- Corrected clock correction decoding and units: the value is signed seconds per day (`s/d`), rather than a scaled value in hours. Updated MQTT, WebUI and Home Assistant presentation accordingly.
- Corrected negative room temperature offset decoding for both heating circuits.
- Improved KM271 writes with an ordered, bounded queue, separate send and completion acknowledgements, limited retries after explicit rejection, and resynchronization after ambiguous responses or timeouts.
- Successful parameter writes resume logging directly, preserving live connection, alarm and chart validity instead of triggering a full refresh after every write.
- After a transport acknowledgement, supported configuration values are updated in the local cache, WebUI and existing MQTT topics. These updates assume acceptance; subsequent controller reports remain authoritative. A transport acknowledgement is not an independent read-back confirmation.
- Initial NTP time setting waits for an established KM271 logging connection and retries queue admission through the existing cycle if necessary. Rejected daylight-saving adjustments remain eligible for a later attempt.
- GitHub OTA selects the exact release asset for the device chip and version, preventing ESP32/ESP32-S3 firmware mix-ups.
- Unified MQTT and WebUI configuration command handling and tightened numeric input validation, rejecting empty, incomplete, non-finite, overflowing and inappropriate fractional values.
- Home Assistant discovery exposes the eight new controls as `number` or `select` entities, updates the circuit 2 maximum temperature limit when the heating system changes, and removes obsolete sensor discovery definitions. Discovery reset now also clears retained definitions on the broker.

## Build and project maintenance

- Updated EspWebUI from v0.0.14 to **v0.0.16**, including configuration backup support and reproducible WebUI simulation generation from source.
- Release binaries and the demo WebUI are now built from source in GitHub Actions. Generated `release/` and `web/output/` files are no longer versioned; the Pages workflow deploys its generated artifact from `main`.
- Release creation validates the version tag against the firmware version and release notes, and uploads the matching firmware files and debug archive.
- Pinned ESP_Git_OTA to v0.0.3.
- Local builds recreate missing release exports without recompiling unchanged firmware and preserve unrelated or older release files.
- Reorganized the guides, updated screenshots and added complete bilingual [MQTT](https://github.com/dewenni/ESP_Buderus_KM271/blob/v6.1.0/Doc/MQTT.md) and [hardware](https://github.com/dewenni/ESP_Buderus_KM271/blob/v6.1.0/Doc/hardware.md) references, replacing the former `param.txt` documentation.
- Added regression coverage for KM271 writes, weekly timers, equipment pages, alarms, crash diagnostics, Home Assistant discovery and simulation generation, plus build and protocol documentation.
- Kept the project README visible on the repository homepage and updated contributor instructions.

## Upgrade notes

- **Home Assistant entity migration:** the eight former configuration sensors become `number` or `select` entities with new entity IDs. Update dashboards and automations that reference the old sensor IDs. Automatic cleanup applies to the currently configured discovery prefix, device name and MQTT language.
- **Crash diagnostics:** core dumps require a compatible core-dump partition; an application-only OTA update does not replace an older partition table. Protected diagnostic operations require a configured service password. Dumps may contain credentials or other sensitive memory contents; keep them private and retain the debug archive matching the affected firmware.
- **Weekly timer writes can partially succeed:** multi-block changes are not atomic on the controller. After a failure or connection loss, obtain fresh data and inspect the actual program before retrying. The editor changes the custom program without changing the active program selector.
- When upgrading from v5.x, also read the [v6.0.0 release notes](https://github.com/dewenni/ESP_Buderus_KM271/releases/tag/v6.0.0) and the [v6.0.1 release notes](https://github.com/dewenni/ESP_Buderus_KM271/releases/tag/v6.0.1).

---

# v6.1.1

Bugfix release for v6.1.0: correct weekly heating program storage and keep all timer switching points visible in the logger.

## Fixes

- **Correct chronological storage of weekly heating periods for heating circuits 1 and 2.** Added periods were previously placed in the next free slots, potentially leaving a new Monday period behind the existing Sunday period. The timeline displayed the periods in time order even when their storage order differed. Saving now rebuilds the complete program as chronological ON/OFF pairs without gaps; only changed three-point blocks are transmitted. Week-crossing pairs and the special Sunday 24:00 encoding are preserved.
- **Complete timer logger entries:** shortened timer labels such as `hc1_T01` and removed redundant spaces so all three switching points fit within the existing log-line limit, including the timestamp. The same compact output is used by the Telnet stream. MQTT topics and payloads are unchanged.

## After updating

- **Repair existing programs:** open each affected heating circuit's Timer tab, open an existing heating period and save it again, even without changing its times. This reorders that circuit's complete custom program. Installing the firmware or restarting alone does not rewrite existing timer data.
- Check the resulting program and verify the next automatic switching event. The custom program is used with operating mode **Auto** and program **Custom / Eigen** selected.
- Multi-block writes are not atomic. After an interrupted or failed write, obtain fresh controller data and inspect the program before retrying.

This patch is based on v6.1.0 and does not include the new operating-history chart.

---

# v6.2.0

The WebUI now shows up to six hours of heating activity, updates the system and KM271 logs live, and fills in W5500 Ethernet pins through board presets.

## Six-hour operating history

The new **History** page plots temperatures and shows when the burner, pumps and hot-water priority were active. Choose a one-hour or six-hour view and inspect readings and operating states at the same time using the mouse, touch or arrow keys. Dashed segments in the activity tracks identify unknown states.

The ESP records one sample per minute in RAM, even with the browser closed. A restart clears the recorded history.

![WebUI operating history showing temperature curves and burner and pump activity](https://raw.githubusercontent.com/dewenni/ESP_Buderus_KM271/v6.2.0/Doc/webui_history.png)

[English user guide](https://github.com/dewenni/ESP_Buderus_KM271/blob/v6.2.0/README.md#dashboard) · [Deutsche Anleitung mit Screenshot](https://github.com/dewenni/ESP_Buderus_KM271/blob/v6.2.0/README_DE.md#dashboard)

## Live logger and hardware setup

- **Live system and KM271 logs.** The logger fetches new entries while the page is open and preserves the scroll position while you read older entries. EspWebUI v0.0.17 provides the shared logger UI.
- **W5500 presets for KM271-WiFi.** The ESP32 preset for boards 0.0.6–1.x and the ESP32-S3 preset for board 2.0 fill in the W5500 pin assignments. Apply the preset explicitly, then enable Ethernet separately if needed. The [hardware guide](https://github.com/dewenni/ESP_Buderus_KM271/blob/v6.2.0/Doc/hardware.md#optional-ethernet-module-w5500) covers reset wiring and the optional level shifter.

## Fixes and refinements

- Keeps fragmented system log messages together and reduces repeated Wi-Fi reconnect messages. The Ethernet IP log entry no longer adds a blank line.
- Home Assistant discovery templates for restart reason, heap and flash handle messages with missing fields. ([#203](https://github.com/dewenni/ESP_Buderus_KM271/issues/203))
- **GitHub version checks** now read release metadata directly from the HTTP response with ESP_Git_OTA v0.0.4. This reduces memory use and reports transfer and JSON parsing errors separately. ([#205](https://github.com/dewenni/ESP_Buderus_KM271/issues/205))
- The configuration import status has its own space beside the controls. Connection rows have a consistent order in the system view.
- Builds for ESP32 and ESP32-S3 use Arduino-ESP32 4.0.0 and ESP-IDF 6.1.1, with EspStrUtil v1.1.1, MycilaDS18 5.3.0 and ESPTelnet 2.3.0.

## Upgrade notes

- **WebUI login defaults to off for a fresh configuration.** Existing explicit settings are read from the saved configuration. You can enable the login under **Settings → Access & maintenance**. Setup mode still requires its own login.
- This release includes the [v6.1.1 weekly timer fix](https://github.com/dewenni/ESP_Buderus_KM271/releases/tag/v6.1.1). If an existing custom program has out-of-order switching points, re-save an existing heating period in each affected circuit to reorder the stored program.

---

# v6.2.1

This patch frees about **88 KiB of flash** on both ESP32 and ESP32-S3. The classic 4 MiB ESP32 has **more than 128 KiB of headroom** in its standard OTA slot.

## Changes

- GitHub OTA uses Espressif’s compact CA bundle. HTTPS still verifies the server certificate and hostname.
- Official builds include the W5500 driver for SPI Ethernet. Builds for custom hardware using DM9051 or KSZ8851SNL can enable their driver in PlatformIO.
- Shared firmware text tables are stored once. The release workflow checks the exact OTA image size and warns when the slot has less than 128 KiB to spare.

## Upgrade

Use the OTA image for your chip in the WebUI. This patch fits the existing 1,920 KiB OTA slots. [OTA update instructions](https://github.com/dewenni/ESP_Buderus_KM271/blob/v6.2.0/README.md#ota-updates) · [Deutsche Anleitung](https://github.com/dewenni/ESP_Buderus_KM271/blob/v6.2.0/README_DE.md#ota-updates)

---

# v6.3.0

## Deutsch

In v6.3.0 kannst du die Heizkennlinie vor dem Übernehmen prüfen, einen externen Alarmkontakt überwachen und im KM271-Log nach Messwerten oder Registern filtern.

- **Heizkreise** Die [Einstellungen für HK1 und HK2](https://github.com/dewenni/ESP_Buderus_KM271/blob/v6.3.0/Doc/weubui_hc1.png) gruppieren Raumtemperaturen, Heizkennlinie und Grenzwerte. Gib an, welchen Vorlauf du bei einer bestimmten Außentemperatur möchtest. Die WebUI schlägt dafür eine Auslegungstemperatur vor. Unter [Betriebswerte](https://github.com/dewenni/ESP_Buderus_KM271/blob/v6.3.0/Doc/weubui_hc_values.png) siehst du die drei Reglerpunkte, Vorlauf-Soll und -Ist sowie Tag-, Nacht- oder Ferienbetrieb.
- **Neue Seitenstruktur** Die Seite **Diagnose** bündelt Systemlog, KM271-Diagnose und Absturzberichte. Updates und Neustart findest du unter **Wartung** (bisher **Tools**). Beim Öffnen der WebUI prüft dein Browser GitHub auf Updates und speichert das Ergebnis für sechs Stunden. Ein Klick auf die Versionsnummer öffnet die Versionshinweise.
- **Externer Alarmeingang** Unter **Einstellungen → Gerät** kannst du einen freien GPIO für einen Alarmkontakt einrichten. Nach der Einrichtung ist ein Neustart erforderlich. Ein aktiver Alarm erscheint auf dem Dashboard und unter [Alarme](https://github.com/dewenni/ESP_Buderus_KM271/blob/v6.3.0/Doc/weubui_alarm.png). MQTT und Home Assistant melden den Zustand. Auf Wunsch informiert Pushover bei Alarm und Entwarnung. Der Eingang ist standardmäßig deaktiviert. [Idee aus Diskussion #212](https://github.com/dewenni/ESP_Buderus_KM271/discussions/212)
- **KM271-Diagnose** Prüfe die Verbindung und die Zahl der gesendeten und empfangenen Bytes. Filtere gezielt nach [Logamatic-Werten](https://github.com/dewenni/ESP_Buderus_KM271/blob/v6.3.0/Doc/weubui_logger_km271.png) oder blende in den Rohdaten einzelne [Register](https://github.com/dewenni/ESP_Buderus_KM271/blob/v6.3.0/Doc/webui_logger_raw.png) ein oder aus. So kannst du etwa nur die Vorlauftemperaturen verfolgen oder wiederkehrende Telegramme von `0x0400` ausblenden. Der Filter gilt nur im jeweiligen Browser-Tab. Identische Telegramme in Folge erscheinen als eine Zeile mit Zähler.
- **Logbücher und Verlauf** Beide Logs haben kompakte Zeitstempel und lassen sich getrennt pausieren und sortieren. Der **Verlauf** merkt sich die Kurvenauswahl und nutzt das 24-Stunden-Format. Die Außenskala zeigt mindestens ±5 °C um den letzten gerundeten Messwert.
- **Lokale Updates** Der ESP erkennt Schreibfortschritt auch bei gleichbleibender Prozentanzeige. Ein abgebrochener Upload löst keine Serie von Watchdog-Warnungen mehr aus. Die Korrektur greift ab dem Start von v6.3.0.

### Hinweise zum Update von v6.2.x

Starte unter **Tools** das [Update](https://github.com/dewenni/ESP_Buderus_KM271/blob/v6.3.0/README_DE.md#ota-updates) über GitHub oder wähle für den lokalen Upload die passende Datei.

- ESP32 · `buderus_km271_ota_update_v6.3.0.bin`
- ESP32-S3 · `buderus_km271_esp32s3_update_v6.3.0.bin`

Beim Update bleibt der Modus **Logamatic-Werte** erhalten. Alle entfallenen KM271-Modi wechseln auf **Aus**. Für Hex-Telegramme wähle **Diagnose → KM271-Diagnose → Rohwerte**. Der Wechsel zwischen den beiden aktiven Modi leert das KM271-Log.

### MQTT und Telnet

Logamatic-Werte und Pushover-Nachrichten folgen der WebUI-Sprache. Rückmeldungen auf `<base>/message` folgen der MQTT-Sprache. Prüfe Regeln, die auf einen exakten Wortlaut reagieren.

- Die MQTT-Befehle `cmd/debug`, `cmd/setdebugflt` und `cmd/getdebugflt` sowie die Topics `debug_message` und `undefined_message` entfallen. `<base>/debug` liefert weiterhin den Verbindungsstatus.
- Der Telnet-Befehl `debug` entfällt. Wähle den Aufzeichnungsmodus mit `log mode values` oder `log mode raw`.

## English

With v6.3.0 you can preview a heating curve before applying it, monitor an external alarm contact and filter the KM271 log by measurement or register.

- **Heating circuits** The [settings for HC1 and HC2](https://github.com/dewenni/ESP_Buderus_KM271/blob/v6.3.0/Doc/weubui_hc1-en.png) group room temperatures, the heating curve and limits. Set the flow temperature you want at a given outside temperature to get a suggested design temperature. The [Operating values](https://github.com/dewenni/ESP_Buderus_KM271/blob/v6.3.0/Doc/weubui_hc_values-en.png) tab shows the three controller points, target and actual flow temperatures, and the active day, night or holiday mode.
- **WebUI navigation** Open **Diagnostics** for the system log, KM271 diagnostics and crash reports. Use **Maintenance** (formerly **Tools**) to update the firmware or restart the ESP. When you open the WebUI, your browser checks GitHub for updates and caches the result for six hours. Select the version number to read the release notes.
- **External alarm input** Under **Settings → Device**, assign a spare GPIO to an alarm contact. Restart the ESP to activate the input. Active alarms appear on the dashboard and the [Alarms page](https://github.com/dewenni/ESP_Buderus_KM271/blob/v6.3.0/Doc/weubui_alarm-en.png). MQTT and Home Assistant report the state. Optional Pushover notifications cover alarms and the all-clear. The input is disabled by default. [Suggested in discussion #212](https://github.com/dewenni/ESP_Buderus_KM271/discussions/212)
- **KM271 diagnostics** Check the connection status and byte counters, then filter by [Logamatic values](https://github.com/dewenni/ESP_Buderus_KM271/blob/v6.3.0/Doc/weubui_logger_km271-en.png) or [registers](https://github.com/dewenni/ESP_Buderus_KM271/blob/v6.3.0/Doc/webui_logger_raw-en.png). Select a row to focus on flow temperatures or hide recurring telegrams from `0x0400`. Filters apply only to the current browser tab. Consecutive identical raw telegrams share one row with a repeat count.
- **Logs and history** Both logs use compact timestamps. You can pause and sort them independently. **History** remembers your selected curves and uses a 24-hour clock. The outdoor temperature scale covers at least ±5 °C around the latest reading rounded to the nearest degree.
- **Local updates** The ESP detects flash writes even when the displayed percentage stays the same. An interrupted upload no longer triggers repeated watchdog warnings. This fix takes effect once v6.3.0 is running.

### Upgrading from v6.2.x

Open **Tools** to [update](https://github.com/dewenni/ESP_Buderus_KM271/blob/v6.3.0/README.md#ota-updates) from GitHub or choose the local upload file for your chip.

- ESP32 · `buderus_km271_ota_update_v6.3.0.bin`
- ESP32-S3 · `buderus_km271_esp32s3_update_v6.3.0.bin`

The update preserves the **Logamatic values** recording mode. All retired KM271 modes switch to **Off**. For hex telegrams, select **Diagnostics → KM271 diagnostics → Raw data**. Switching between the two active modes clears the KM271 log.

### MQTT and Telnet

The WebUI language controls the display of Logamatic values and the wording of Pushover notifications. Feedback on `<base>/message` follows the MQTT language. Check rules that match exact message text.

- The ESP no longer accepts the MQTT commands `cmd/debug`, `cmd/setdebugflt` or `cmd/getdebugflt`. It also stops publishing to `debug_message` and `undefined_message`. `<base>/debug` still reports connection status.
- The Telnet `debug` command has been removed. Select the recording mode with `log mode values` or `log mode raw`.
