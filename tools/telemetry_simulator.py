import argparse
import math
import socket
import struct
import time

from telemetry_receiver import SYNC, FRAME_SIZE, PAYLOAD, crc16


def make_frame(sequence, timestamp_ms, sample_count):
    t = timestamp_ms / 1000.0

    payload = PAYLOAD.pack(
        sequence,
        timestamp_ms,
        sample_count,
        
        # Simulated accelerometer measurements
        0.1 * math.sin(t),
        0.1 * math.cos(t),
        1.0,

        # Simulated gyroscope measurements
        5.0 * math.sin(t),
        2.0 * math.cos(t),
        0.0,

        # Health counters and flags
        0, 0, 0,
    )

    body = SYNC + bytes([1, 1, FRAME_SIZE]) + payload

    return body + struct.pack('<H', crc16(body))

def main():
    parser = argparse.ArgumentParser()

    parser.add_argument("--host", default="127.0.0.1")
    parser.add_argument("--port", type=int, default=5005)
    parser.add_argument("--count", type=int, default=0)
    parser.add_argument("--corrupt-every", type=int, default=0)

    args = parser.parse_args()

    if args.count < 0 or args.corrupt_every < 0:
        parser.error("Counts must be non-negative")

    sent = 0
    start = time.monotonic()

    try:
        with socket.socket(
            socket.AF_INET,
            socket.SOCK_DGRAM
        ) as sock:
            while args.count == 0 or sent < args.count:
                frame = bytearray(make_frame(
                    sent & 0xFFFFFFFF,
                    (sent * 50) & 0xFFFFFFFF,
                    (sent * 5) & 0xFFFFFFFF,
                ))

                # Optional fault injection
                if (
                    args.corrupt_every
                    and (sent + 1) % args.corrupt_every == 0
                ):
                    frame[20] ^= 0x01

                sock.sendto(frame, (args.host, args.port))

                sent += 1

                time.sleep(max(
                    0,
                    start + sent * .05 - time.monotonic()
                ))
    except KeyboardInterrupt:
        pass

    print(f"Sent {sent} datagrams")


if __name__ == "__main__":
    main()