import sys
import numpy as np

def load_bits(path):
    data = np.fromfile(path, dtype=np.uint8)

    # If file is already 0/1 per byte
    if np.all((data == 0) | (data == 1)):
        return data.astype(np.uint8)

    # Otherwise assume packed bytes and unpack
    return np.unpackbits(data).astype(np.uint8)

if len(sys.argv) < 3:
    print("Usage: python compare_bits.py tx_bits.bin rx_bits_bpsk.bin")
    sys.exit(1)

tx_file = sys.argv[1]
rx_file = sys.argv[2]

tx = load_bits(tx_file)
rx = load_bits(rx_file)

L = len(tx)

if len(rx) < L:
    print("RX is shorter than TX. Comparing available length only.")
    L = len(rx)
    errors = np.sum(tx[:L] != rx[:L])
    ber = errors / L
    print(f"Compared bits : {L:,}")
    print(f"Errors        : {errors:,}")
    print(f"BER           : {ber:.6e}")
    print(f"Accuracy      : {(1-ber)*100:.4f}%")
    sys.exit(0)

best_errors = None
best_offset = 0

# Search possible frame start offsets
max_search = min(len(rx) - L, 5_000_000)

print(f"TX bits       : {len(tx):,}")
print(f"RX bits       : {len(rx):,}")
print(f"Searching offsets from 0 to {max_search:,} ...")

step = 1

for offset in range(0, max_search + 1, step):
    segment = rx[offset:offset + L]
    errors = np.sum(tx[:L] != segment)

    if best_errors is None or errors < best_errors:
        best_errors = errors
        best_offset = offset

ber = best_errors / L

print("\n===== BEST MATCH =====")
print(f"Best offset   : {best_offset:,} bits")
print(f"Compared bits : {L:,}")
print(f"Errors        : {best_errors:,}")
print(f"BER           : {ber:.6e}")
print(f"Accuracy      : {(1-ber)*100:.4f}%")