"""
uart_echo_client.py

Simple helper module used by Robot Framework tests to talk to the
STM32-based robot over a serial port.

Provided functions (used from Robot with Evaluate):
    - open_robot(port='COM21', baudrate=115200) -> bool
    - close_robot() -> bool
    - send_robot_line(command: str) -> str

Protocol assumptions:
    - The board echoes the command line.
    - Then it prints some status lines.
    - It ends the response with a line containing only '>' as a prompt.
"""

import time
from typing import Optional

import serial  # pyserial


_ser: Optional[serial.Serial] = None


def open_robot(port: str = "COM21", baudrate: int = 115200, timeout: float = 0.2) -> bool:
    """
    Open the serial port to the robot.

    Returns True on success, False on failure.
    Subsequent calls will close the previous port and reopen.
    """
    global _ser

    # Close any previous port
    if _ser is not None and _ser.is_open:
        try:
            _ser.close()
        except Exception:
            pass
        _ser = None

    try:
        _ser = serial.Serial(
            port=port,
            baudrate=int(baudrate),
            timeout=timeout,          # read timeout per read
            write_timeout=1.0
        )
        # Clear any pending data once at open
        _ser.reset_input_buffer()
        _ser.reset_output_buffer()
        return True
    except Exception as e:
        print(f"[uart_echo_client] Failed to open {port} @ {baudrate}: {e}")
        _ser = None
        return False


def close_robot() -> bool:
    """
    Close the serial port if it is open.

    Returns True if it was open and is now closed, False otherwise.
    """
    global _ser
    if _ser is not None and _ser.is_open:
        try:
            _ser.close()
            _ser = None
            return True
        except Exception as e:
            print(f"[uart_echo_client] Error closing port: {e}")
            return False
    _ser = None
    return False


def _read_reply(overall_timeout: float = 12.0) -> str:
    """
    Read lines from the robot until:
      - we see a line that is just '>' (prompt), or
      - overall_timeout seconds have passed.

    Returns the concatenated text (without trailing newlines).
    If nothing is received, returns '<nothing>'.
    """
    if _ser is None or not _ser.is_open:
        return "<serial not open>"

    end_time = time.monotonic() + overall_timeout
    lines = []

    while time.monotonic() < end_time:
        try:
            raw = _ser.readline()
        except Exception as e:
            return f"<read error: {e}>"

        if not raw:
            # No data yet, keep looping until timeout
            continue

        try:
            line = raw.decode("ascii", errors="replace")
        except Exception:
            line = raw.decode("latin1", errors="replace")

        lines.append(line)

        # Prompt detection: line with just '>'
        if line.strip() == ">":
            break

    text = "".join(lines).strip("\r\n")
    if not text:
        return "<nothing>"
    return text


def send_robot_line(command: str, wait_timeout: float = 8.0, inter_char_delay: float = 0.001) -> str:
    if _ser is None or not _ser.is_open:
        return "<serial not open>"

    cmd = (command or "").strip()
    if not cmd:
        return "<empty command>"

    full_cmd = (cmd + "\r\n").encode("ascii", errors="replace")

    try:
        # paced write to avoid RX overrun on the MCU (due to echo + polling RX)
        for b in full_cmd:
            _ser.write(bytes([b]))
            _ser.flush()
            if inter_char_delay > 0:
                time.sleep(inter_char_delay)
    except Exception as e:
        return f"<write error: {e}>"

    time.sleep(0.02)
    return _read_reply(overall_timeout=wait_timeout)



# Optional interactive test mode: run this file directly to talk to the robot.
if __name__ == "__main__":
    import argparse

    parser = argparse.ArgumentParser(description="Simple UART echo client for STM32 robot.")
    parser.add_argument("--port", default="COM21", help="Serial port (default: COM21)")
    parser.add_argument("--baud", type=int, default=115200, help="Baudrate (default: 115200)")
    args = parser.parse_args()

    if not open_robot(port=args.port, baudrate=args.baud):
        print("Could not open serial port.")
        raise SystemExit(1)

    print(f"Connected to {args.port} @ {args.baud}.")
    print("Type commands to send to the robot. 'exit' or 'quit' to close.")

    try:
        while True:
            try:
                line = input("> ").strip()
            except EOFError:
                break

            if not line:
                continue
            if line.lower() in ("exit", "quit"):
                break

            reply = send_robot_line(line)
            print(reply)
    except KeyboardInterrupt:
        pass
    finally:
        close_robot()
        print("Serial port closed.")
