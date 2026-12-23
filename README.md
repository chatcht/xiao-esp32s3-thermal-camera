# XIAO ESP32S3 thermal camera · MLX90641 and visible light overlay

Build a USB thermal camera with a Seeed Studio XIAO ESP32-S3 Sense and a Melexis MLX90641. See the heat map over live video in your browser, drag it into alignment and hover to read a temperature. Both streams travel over one USB cable. No Wi-Fi or cloud service is required.

| Input | Resolution | Connection |
| --- | --- | --- |
| Sense camera | 320 × 240 JPEG | Camera expansion board |
| MLX90641 | 16 × 12 temperatures | I²C at 0x33 |

## Start here

Install Python 3.10+ with pip and get the project.

```sh
git clone https://github.com/chatcht/xiao-esp32s3-thermal-camera.git
cd xiao-esp32s3-thermal-camera
```

**New build** — [Wire the sensors and flash the board](#wire-and-flash) first.

**Already flashed** — Connect a USB data cable and close any serial monitor.

## Run the viewer

**Linux or macOS**

```sh
python3 -m venv .venv
.venv/bin/python -m pip install -r requirements.txt
.venv/bin/python viewer.py
```

**Windows PowerShell**

```powershell
py -3 -m venv .venv
.\.venv\Scripts\python.exe -m pip install -r requirements.txt
.\.venv\Scripts\python.exe viewer.py
```

The last command starts the viewer on subsequent runs. Open http://127.0.0.1:8765/ if the browser does not open automatically. Stop the server with Ctrl+C in the terminal. Closing the tab alone leaves it running. Unplug USB to power down a USB-powered board.

The viewer looks for one Espressif USB Serial/JTAG port (303A:1001). If detection fails, use the same Python executable with `-m serial.tools.list_ports -v` to list devices, then run `viewer.py --port COM4` or `viewer.py --port /dev/ttyACM0` using your port. On macOS prefer the /dev/cu.* device. On Linux check serial access for your user (often dialout or uucp).

## Align the images

Hold a warm object at your working distance. Adjust mirror and rotation, drag the overlay, and tune its width, height and opacity. Settings stay in the current browser. Hover to read a thermal pixel. Alignment varies with distance because the lenses are separated. The color scale adapts to each frame. Temperature estimates assume 0.95 emissivity. Video and thermal frames are paired by latest availability, without hardware synchronization.

## Wire and flash

| MLX90641 | XIAO ESP32S3 Sense |
| --- | --- |
| VDD | 3V3 |
| GND | GND |
| SDA | D4 / GPIO 5 |
| SCL | D5 / GPIO 6 |


Use the XIAO ESP32-S3 Sense camera expansion board with 8 MB OPI PSRAM. The visible camera uses GPIO 40/39 for its separate control bus. The sketch includes its camera pin map and the thermal driver.

Install Arduino CLI and run these commands in the repository folder. Stop the viewer first. Replace PORT with the board's port from the list. Uploading replaces existing firmware.

```sh
arduino-cli core update-index --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core install esp32:esp32@4.0.0 --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli board list
arduino-cli compile --upload --port PORT --fqbn esp32:esp32:XIAO_ESP32S3:CDCOnBoot=default,USBMode=hwcdc,PSRAM=opi Thermal
```

On Bash, `./flash-dual.sh PORT` replaces the last command. Omit PORT for a compile-only check. Both sensors must be connected because firmware waits for thermal calibration before starting video.

## Source and protocol

Thermal/ contains firmware and the [Melexis MLX90641 driver](https://github.com/melexis/mlx90641-library/tree/3c94aa87384e2cb2afc05b2f2b961ed1c8c87e04) with local include paths and its Apache 2.0 license. Thermal.ino implements the I²C adapter. USB CDC at 115200 carries newline-delimited 192-value Celsius CSV and J: followed by base64 JPEG. viewer.py serves viewer.html and the latest data at /frame and /visible.jpg on loopback only. Frames expire after two seconds. No snapshots are saved.


## Licensing

Original viewer, firmware glue and scripts use the [MIT license](LICENSE). The bundled Melexis driver retains its [Apache 2.0 license](Thermal/LICENSE).
