# IMU Glove Motion Detection

This project uses the Seeed XIAO nRF52840 Sense 6-axis IMU and an Edge Impulse model to recognize wrist gestures. The board runs inference and sends gesture labels over BLE; the optional macOS Python listener maps labels to scrolling and Spaces actions.

## Layout

- `arduino/imu_glove_ble/imu_glove_ble.ino` — IMU sampling, Edge Impulse inference, and BLE notifications.
- `python/ble_gesture_actions.py` — BLE listener and optional macOS actions.
- `python/requirements.txt` — Python dependencies.
- `model/` — generated Edge Impulse inference library.

## Arduino

Select **Seeed XIAO nRF52840 Sense** and upload the sketch. Install the board's LSM6DS3 library and copy the generated inference library from `model/` into your Arduino libraries folder. The device advertises as `AI-IMU-Glove` and uses characteristic UUID `19B10001-E8F2-537E-4F6C-D104768A1214`.

## Python

```bash
python3 -m venv .venv
source .venv/bin/activate
python -m pip install -r python/requirements.txt
python python/ble_gesture_actions.py
```

The `actions` keys must exactly match the Edge Impulse labels. Grant Terminal or Python Accessibility permission in macOS System Settings if scrolling or Spaces actions are blocked.
