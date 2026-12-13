# INMP441 microphone diagnostic

This standalone sketch checks I2S initialization and prints one-second sample statistics. It uses the same candidate T4-S3 microphone pins documented for the project:

| INMP441 | LILYGO T4-S3 |
| --- | --- |
| VDD | 3V3 |
| GND | GND |
| SCK | GPIO21 |
| WS | GPIO38 |
| SD | GPIO47 |
| L/R | GND (left channel) |

**The microphone must be connected to verify microphone capture.** With only the T4-S3 connected to the Mac, `I2S read OK` proves that the ESP32-S3 I2S peripheral is configured and returning samples; it does not prove that an INMP441 is attached or working. A disconnected input may read as zero or noise.

## VS Code setup on this Mac

- VS Code is installed at `/Applications/Visual Studio Code.app`.
- Arduino Community (`vscode-arduino.vscode-arduino-community`) and Microsoft Serial Monitor (`ms-vscode.vscode-serial-monitor`) extensions are installed. Microsoft C/C++ tools are also installed.
- Arduino CLI is installed at `/opt/homebrew/bin/arduino-cli` and Arduino-ESP32 core 3.3.12 is installed.
- The workspace settings select `ESP32S3 Dev Module`, enable hardware CDC for serial output, and use `/dev/cu.usbmodem101` (this port can change if the board reconnects).

Open the repository in VS Code and open `firmware/MicTest/MicTest.ino`. The Arduino extension uses the board, sketch, and current serial port in `.vscode/arduino.json`. Use **Arduino: Verify** to compile, **Arduino: Upload** to flash, and **Arduino: Open Serial Monitor** at 115200 baud to read results.

Equivalent terminal command from the repository root:

```sh
/opt/homebrew/bin/arduino-cli compile \
  --fqbn 'esp32:esp32:esp32s3:USBMode=hwcdc,CDCOnBoot=cdc,UploadMode=default' \
  --upload --port /dev/cu.usbmodem101 \
  firmware/MicTest
```

If the port disappears during upload, hold **BOOT**, tap and release **RST**, release **BOOT**, then recheck the port list and retry. Only connect or remove the microphone wiring with power disconnected. Do not apply 5 V to the INMP441 or ESP32 GPIO pins.

With the microphone connected, keep the room quiet and note the `RMS` and `peak` values, then speak close to the microphone. Both should respond to speech. A stable zero or repeated I2S read failures indicates a wiring, pin, or device setup issue. Sample levels alone are not a calibrated microphone sensitivity test.
