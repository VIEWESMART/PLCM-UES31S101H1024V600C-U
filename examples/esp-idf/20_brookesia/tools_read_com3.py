"""Read COM3, resetting the board into a normal boot first."""
import sys
import time

import serial

PORT = "COM3"
BAUD = 115200
SECONDS = 35
OUT = r"E:\idf-debuging\02_s31_examples\ues31s043h1024v600c_u\examples\esp-idf\19_brookesia\com3_boot.log"


def main() -> int:
    ser = serial.Serial()
    ser.port = PORT
    ser.baudrate = BAUD
    ser.timeout = 0.2
    ser.dtr = False
    ser.rts = False
    ser.open()
    # EN is driven by RTS through the auto-reset transistor.
    # Keep DTR released so GPIO0 stays high and the chip boots the app.
    ser.dtr = False
    ser.rts = True
    time.sleep(0.2)
    ser.rts = False
    time.sleep(0.05)
    deadline = time.time() + SECONDS
    chunks = []
    while time.time() < deadline:
        data = ser.read(8192)
        if data:
            chunks.append(data)
            sys.stdout.buffer.write(data)
            sys.stdout.buffer.flush()
    ser.close()
    blob = b"".join(chunks)
    with open(OUT, "wb") as handle:
        handle.write(blob)
    print(f"\n---CAPTURE_DONE bytes {len(blob)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
