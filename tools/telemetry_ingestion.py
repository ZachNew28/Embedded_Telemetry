import argparse
import socket
from pathlib import Path

from telemetry_receiver import decode_frame


def receive(host, port, count, ready_file=None):
    received = 0
    valid = 0
    invalid = 0
    missing = 0
    reordered = 0

    previous = None

    if ready_file is not None:
        ready_file.unlink(missing_ok=True)

    with socket.socket(
        socket.AF_INET,
        socket.SOCK_DGRAM
    ) as sock:
        sock.bind((host, port))

        print(
            f"Listening on UDP {host}:{port}",
            flush=True
        )

        try:
            if ready_file is not None:
                ready_file.touch()
            
            while count == 0 or received < count:
                data, peer = sock.recvfrom(65535)

                received += 1

                packet = decode_frame(data)

                if packet is None:
                    invalid += 1
                    print(
                        "REJECT: Invalid telemetry frame",
                        flush=True
                    )

                    continue

                valid += 1

                seq = packet["sequence"]

                # Sequence tracking with uint32 rollover
                if previous is None:
                    previous = seq
                else:
                    delta = (seq - previous) & 0xFFFFFFFF

                    if 0 < delta < 0x80000000:
                        missing += delta - 1
                        previous = seq  
                    else:
                        reordered += 1

                print(
                    f"Seq={seq:6d} "
                    f"Time={packet['timestamp_ms']:8d}ms "
                    f"Samples={packet['sample_count']:6d} "
                    f"Health={packet['health_flags']} "
                    f"Accel={packet['accel']}",
                    flush=True
                )
        except KeyboardInterrupt:
            pass

        finally:
            if ready_file is not None:
                ready_file.unlink(missing_ok=True)
            
            print(
                f"Received={received} "
                f"Valid={valid} "
                f"Invalid={invalid} "
                f"Missing={missing} "
                f"DuplicateOrLate={reordered}",
                flush=True
            )

def main():
    parser = argparse.ArgumentParser()

    parser.add_argument("--host", default="127.0.0.1")
    parser.add_argument("--port", type=int, default=5005)
    parser.add_argument("--count", type=int, default=0)
    parser.add_argument("--ready-file", type=Path, default=None)

    args = parser.parse_args()

    if args.count < 0:  
        parser.error("Count must be non-negative")

    receive(args.host, args.port, args.count, args.ready_file)


if __name__ == "__main__":
    main()