import os
import time
from datetime import datetime, timezone, timedelta
import serial

# ==============================================================================
# CONFIGURATION — Update PORT to match your ESP32-S3 COM port (e.g., COM3, COM5)
# ==============================================================================
PORT = "COM3"
BAUD = 115200
CSV_HEADER = (
    "time,uptime_ms,mode,class,raw_ldr_v,cal_ldr_v,ldr_lux,bh_lux,"
    "ntc_c,humidity_pct,temp_slope_cps,target_deg,servo_deg,measured_deg,"
    "error_deg,inference_us,decision_us,observed_step_to_command_ms"
)

# Always save solar_tilt_log.csv in the exact folder where this script lives
SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
CSV_PATH = os.path.join(SCRIPT_DIR, "solar_tilt_log.csv")
QATAR_TZ = timezone(timedelta(hours=3))


def get_existing_row_count(path):
    if not os.path.exists(path) or os.path.getsize(path) == 0:
        return 0
    with open(path, "r", encoding="utf-8") as f:
        lines = [line.strip() for line in f if line.strip()]
    return max(0, len(lines) - 1)  # Exclude header


def main():
    existing_rows = get_existing_row_count(CSV_PATH)
    file_exists = existing_rows > 0 or (
        os.path.exists(CSV_PATH) and os.path.getsize(CSV_PATH) > 0
    )

    print(f"[LOGGER] Saving CSV to: {CSV_PATH}")
    if file_exists:
        print(f"[LOGGER] Resuming existing file ({existing_rows} rows already saved).")
    else:
        print("[LOGGER] Creating new CSV file with header.")

    while True:
        try:
            with serial.Serial(PORT, BAUD, timeout=1) as ser, open(
                CSV_PATH, "a", encoding="utf-8", newline=""
            ) as csv_file:
                print(f"[LOGGER] Connected to {PORT} at {BAUD} baud. Listening...")

                if not file_exists:
                    csv_file.write(CSV_HEADER + "\n")
                    csv_file.flush()
                    file_exists = True

                while True:
                    raw = ser.readline()
                    if not raw:
                        continue
                    line = raw.decode("utf-8", errors="replace").strip()
                    if not line:
                        continue

                    # Print everything to terminal for live monitoring
                    print(line)

                    # Auto-send Qatar time if ESP32 hotspot sync failed
                    if "use Serial time command" in line:
                        qatar_now = datetime.now(QATAR_TZ).strftime("%Y-%m-%d %H:%M:%S")
                        cmd = f"T {qatar_now}\n"
                        ser.write(cmd.encode("utf-8"))
                        print(f"[LOGGER] Auto-synced Qatar time -> {cmd.strip()}")

                    # Skip comment lines (# ...) and duplicate headers on ESP32 reboot
                    if line.startswith("#") or line.startswith("time,uptime_ms"):
                        continue

                    # Only append valid 18-column CSV rows
                    if line.count(",") == 17:
                        csv_file.write(line + "\n")
                        csv_file.flush()

        except serial.SerialException:
            print(f"[LOGGER] Waiting for {PORT} (ESP32-S3 disconnected/off)...")
            time.sleep(2)
        except KeyboardInterrupt:
            print("\n[LOGGER] Stopped by user.")
            break


if __name__ == "__main__":
    main()