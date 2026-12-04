"""
build_tx_bits.py — Build TX bit file for GRC constellation_modulator
=====================================================================
Run once before starting any TX flowgraph.

Usage:
    python build_tx_bits.py [audio.wav] [output.bin]

Default output: tx_bits.bin  (works for all modulations — same bit content)
"""

import sys, os
import numpy as np
import scipy.io.wavfile as wav

AUDIO_FILE = sys.argv[1] if len(sys.argv) > 1 else "ex1_4.wav"
OUT_FILE   = sys.argv[2] if len(sys.argv) > 2 else "tx_bits.bin"
N_MSGS     = 16

if not os.path.isfile(AUDIO_FILE):
    print(f"ERROR: {AUDIO_FILE} not found.")
    sys.exit(1)

# ── Load audio ────────────────────────────────────────────────────────────────
fs_wav, audio_raw = wav.read(AUDIO_FILE)
audio = audio_raw.astype(np.float32) / 32768.0
if audio.ndim > 1:
    audio = audio.mean(axis=1)

# Resample to 10000 Hz if needed (keep payload small)
if fs_wav != 10000:
    from scipy.signal import resample
    n_out = int(len(audio) * 10000 / fs_wav)
    audio = resample(audio, n_out).astype(np.float32)
    fs_wav = 10000
    print(f"[build] Resampled to 10000 Hz: {len(audio)} samples")

A_sig = " ".join(f"{v:.4f}" for v in audio)
print(f"[build] Audio         : {len(audio)} samples @ {fs_wav} Hz")
print(f"[build] Payload string: {len(A_sig)} chars")

# ── Build message bytes ───────────────────────────────────────────────────────
MSG_LEN   = len(A_sig) + 5
msg_bytes = np.zeros(N_MSGS * MSG_LEN, dtype=np.uint8)
for k in range(N_MSGS):
    packet = f"{A_sig} {k:03d}\n"
    pb = np.array([ord(c) for c in packet[:MSG_LEN]], dtype=np.uint8)
    if len(pb) < MSG_LEN:
        pb = np.pad(pb, (0, MSG_LEN - len(pb)))
    msg_bytes[k * MSG_LEN:(k + 1) * MSG_LEN] = pb

# 7-bit ASCII → flat bit stream
bits_7 = np.unpackbits(msg_bytes, bitorder='big').reshape(-1, 8)[:, 1:].flatten()

# ── Barker header (unscrambled) ───────────────────────────────────────────────
barker      = np.array([1,1,1,1,1,-1,-1,1,1,-1,1,-1,1,
                         1,1,1,1,1,-1,-1,1,1,-1,1,-1,1], dtype=float)
header_bits = ((1 - np.repeat(barker, 2)) / 2).astype(np.uint8)  # 52 bits

# ── Fast LFSR scrambler (integer shift register — no Python list ops) ─────────
print(f"[build] Scrambling {len(bits_7):,} payload bits ...")
sr  = 0   # 4-bit register
seq = np.empty(len(bits_7), dtype=np.uint8)
for i in range(len(bits_7)):
    out_bit = (sr >> 3) & 1
    seq[i]  = out_bit
    fb      = out_bit ^ ((sr >> 2) & 1) ^ (sr & 1)
    sr      = ((sr << 1) | fb) & 0xF
scrambled = np.bitwise_xor(bits_7, seq)

# ── Pack to bytes (constellation_modulator reads 8 bits per byte) ─────────────
all_bits = np.concatenate([header_bits, scrambled])
pad      = (8 - len(all_bits) % 8) % 8
packed   = np.packbits(np.pad(all_bits, (0, pad)), bitorder='big')
packed.tofile(OUT_FILE)

frame_bits = len(all_bits)
print(f"[build] Total bits    : {frame_bits:,}")
print(f"[build] Packed bytes  : {len(packed):,}")
print(f"[build] Frame duration: BPSK={frame_bits/200000:.1f}s  "
      f"QPSK={frame_bits/2/200000:.1f}s  "
      f"16-QAM={frame_bits/4/200000:.1f}s")
print(f"[build] Saved → {OUT_FILE}")
print(f"[build] Done! Copy this file alongside your .grc files.")