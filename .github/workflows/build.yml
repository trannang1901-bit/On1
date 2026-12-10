name: Build ESP32 firmware

on:
  push:
  workflow_dispatch:

permissions:
  contents: write

jobs:
  build:
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v4

      - uses: arduino/setup-arduino-cli@v2

      - name: Cai ESP32 core
        run: |
          arduino-cli config init
          arduino-cli config add board_manager.additional_urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
          arduino-cli core update-index
          arduino-cli core install esp32:esp32@3.0.7

      - name: Bien dich tat ca sketch esp32_*
        run: |
          FQBN="esp32:esp32:esp32:FlashMode=dio,FlashFreq=40,FlashSize=4M,PartitionScheme=default"
          fail=0
          for d in esp32_*/; do
            arduino-cli compile --fqbn "$FQBN" --export-binaries "${d%/}" || fail=1
          done
          find . -name "*.bin"
          exit $fail

      - name: Dang len Releases
        if: always()
        uses: softprops/action-gh-release@v2
        with:
          tag_name: firmware
          name: Firmware ESP32
          body: "Tai file .merged.bin, nap bang app o dia chi 0x0"
          files: "**/*.merged.bin"
