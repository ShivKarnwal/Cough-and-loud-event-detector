"""Test the Wokwi RFC2217 bridge and print incoming Arduino serial lines."""
import queue
import time
from serial.rfc2217 import Serial as RFC2217Serial


class WokwiRFC2217Serial(RFC2217Serial):
    def _reconfigure_port(self):
        # Wokwi's virtual UART speed is set by Serial.begin() in the firmware.
        # Skip RFC2217 SET_* serial parameter commands that some bridge builds
        # do not acknowledge.
        return

    def reset_input_buffer(self):
        buffer = getattr(self, "_read_buffer", None)
        if buffer is not None:
            while True:
                try:
                    buffer.get_nowait()
                except queue.Empty:
                    break

    def reset_output_buffer(self):
        return


def main():
    print("Connecting to Wokwi at 127.0.0.1:4000 ...")
    try:
        with WokwiRFC2217Serial(
            port="rfc2217://127.0.0.1:4000",
            baudrate=9600,
            timeout=1,
            dsrdtr=True,
            rtscts=True,
        ) as port:
            print("Connected. Waiting for serial lines (Ctrl+C to stop):")
            deadline = time.time() + 15
            count = 0
            while time.time() < deadline and count < 30:
                line = port.readline().decode("utf-8", errors="replace").strip()
                if line:
                    print(line)
                    count += 1
            if count == 0:
                print("Connected, but no serial data arrived in 15 seconds.")
                raise SystemExit(2)
    except KeyboardInterrupt:
        print("\nStopped.")
    except Exception as exc:
        print(f"Bridge test failed: {type(exc).__name__}: {exc}")
        raise SystemExit(1)


if __name__ == "__main__":
    main()
