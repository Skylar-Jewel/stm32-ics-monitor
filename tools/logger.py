
import sys
import serial

port, out = sys.argv[1], sys.argv[2]

with serial.Serial(port, 115200, timeout=1) as s, open(out, "a", encoding="utf-8") as f:
    print(f"Recording {port} to {out}. Press Ctrl+C to stop.")

    try:
        while True:
            line = s.readline().decode("utf-8", "replace").rstrip()
            if line:
                print(line)
                f.write(line + "\n")
                f.flush()
    except KeyboardInterrupt:
        print(f"\nCapture saved to {out}")
