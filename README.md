# SEN0491 Distance Sensor

This repository contains the configuration and ROS 2 driver for the [SEN0491 sensor](https://www.dfrobot.com/product-2646.html).

## Directory Structure
- `firmware/`: Contains the ESPHome configuration (`atomlite-distance.yaml`) and related files for the [Atom Lite board](https://shop.m5stack.com/products/atom-lite-esp32-development-kit) with [Grove cable](https://docs.m5stack.com/en/accessory/cable/grove_cable) to the [SEN0491 sensor](https://www.dfrobot.com/wiki/index.php/Laser_Ranging_Sensor_UART_(4-400cm)_SKU:_SEN0491).

- `ros_node/`: Contains the `sen0491_driver` ROS 2 package to interface with the sensor over HTTP.

## Sensor Wiring

| Color  | Label | Description                       |
| ------ | ----- | --------------------------------- |
| Red    | VCC   | power supply input positive pole  |
| Black  | GND   | power ground wire                 |
| Yellow | TX    | UART transmitting data line       |
| Green  | RX    | UART receiving data line          |
| White  | ALARM | alarm output line                 |

### Connection to M5 Atom Lite (Grove Port)

> **Important:** The SEN0491 requires an external **6–36 V DC** power supply. Do **not** power it from the Atom Lite Grove 5V pin (5 V is below the sensor's operating range and causes unstable readings). Connect the sensor GND and external supply GND together with the Atom Lite GND.

| Sensor Pin  | Grove Cable Color | Connection                     | Function                |
| ----------- | ----------------- | ------------------------------ | ----------------------- |
| Red (VCC)   | —                 | External 6–36 V DC (+)         | Sensor power (6–36 V)   |
| Black (GND) | Black             | Atom Lite GND + PSU (-)        | Common ground           |
| Yellow (TX) | Yellow            | Atom Lite GPIO26               | ESP32 RX (UART TX->RX)  |
| Green (RX)  | White             | Atom Lite GPIO32               | ESP32 TX (UART RX<-TX)  |

## Build and Flash Instructions

Run from the `firmware/` directory:
```bash
pixi run compile
pixi run upload
```

## Network Configuration

The sensor is configured to use a static IP address on a private network.
Copy `firmware/secrets-template.yaml` to `firmware/secrets.yaml` and fill in your
Wi-Fi credentials and network settings (or use the ESPHome captive portal when
the device cannot connect to the configured network).

Format of `firmware/secrets.yaml` (see `firmware/secrets-template.yaml`):
```yaml
wifi_ssid: "YourWiFiSSID"
wifi_password: "YourWiFiPassword"

static_ip: xxx.xxx.xxx.xxx
gateway: xxx.xxx.xxx.xxx
subnet: 255.255.255.0
dns1: xxx.xxx.xxx.xxx
```

## ROS 2 Node

The corresponding ROS 2 node for this sensor is `sen0491_node`. It polls the
ESPHome web server to retrieve distance measurements and signal status, and publishes
valid measurements as a `sensor_msgs/Range` message.

- **Default IP:** `192.168.105.67`
- **ESPHome Endpoint:** `/text_sensor/paired_sensor_data`
- **Output Topic:** `/sen0491/distance` (Range in meters)
- **Status Topic:** `/sen0491/signal_status`
- **Frame ID:** `sen0491_link`

### Usage

Run the node (after building `ros_node/` inside your ROS 2 workspace with `colcon build`):
```bash
source <ROS Workspace>/install/setup.bash
ros2 run sen0491_driver sen0491_node --ros-args -p sensor_ip:=192.168.105.67
```

## Setup Instructions
1. (Recommended, not necessary) Connect the M5 Atom Lite to a PC and flash it with the factory firmware.
2. Go to `web.esphome.io` and connect to your desired Wi-Fi network. Check the device IP and modify `firmware/secrets.yaml` (or `firmware/atomlite-distance.yaml`) and `ros_node/sen0491_driver/sen0491_driver/sen0491_node.py` to reflect this.
3. Compile and flash the firmware using pixi (from the `firmware/` directory):
   ```bash
   pixi run compile
   pixi run upload --device {ip_address}
   ```
4. Verify that the device runs properly, either by checking the web server, endpoint, or ROS node (if something isn't working, debugging in this order is recommended).
