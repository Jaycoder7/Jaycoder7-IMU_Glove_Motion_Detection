import asyncio
import subprocess
from bleak import BleakClient, BleakScanner
from pynput.mouse import Controller as MouseController

DEVICE_NAME = "AI-IMU-Glove"
GESTURE_CHARACTERISTIC_UUID = "19B10001-E8F2-537E-4F6C-D104768A1214"
mouse = MouseController()
armed = True

def scroll_up(): mouse.scroll(0, 5)
def scroll_down(): mouse.scroll(0, -5)
def previous_space(): subprocess.run(["osascript", "-e", 'tell application "System Events" to key code 123 using control down'])
def next_space(): subprocess.run(["osascript", "-e", 'tell application "System Events" to key code 124 using control down'])

actions = {"wrist_up": scroll_up, "wrist_down": scroll_down, "wrist_left": previous_space, "wrist_right": next_space}

def handle_gesture(data):
    global armed
    gesture = data.decode("utf-8", errors="ignore").split("\x00", 1)[0].strip()
    if not gesture: return
    print("BLE message:", repr(gesture)); armed = True
    if armed and gesture in actions:
        print("Detected:", gesture); actions[gesture](); armed = True
    else: print("Unmapped gesture:", repr(gesture))

async def main():
    print(f"Searching for {DEVICE_NAME}...")
    device = await BleakScanner.find_device_by_name(DEVICE_NAME, timeout=15.0)
    if device is None: print(f"Could not find {DEVICE_NAME}"); return
    print(f"Found {DEVICE_NAME}\nConnecting...")
    async with BleakClient(device) as client:
        print("Connected to BLE glove")
        def notification_handler(sender, data): print("Raw BLE data:", data); handle_gesture(bytes(data))
        await client.start_notify(GESTURE_CHARACTERISTIC_UUID, notification_handler)
        print("Listening for BLE gestures...\nPress Ctrl+C to stop.")
        while client.is_connected:
            armed = True
            await asyncio.sleep(0.1)

if __name__ == "__main__":
    try: asyncio.run(main())
    except KeyboardInterrupt: print("\nStopped")
