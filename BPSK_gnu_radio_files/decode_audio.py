"""
decode_audio.py — ELEC341 Universal Audio Decoder
==================================================
Decodes rx_bits.bin files from BPSK, QPSK, or 16-QAM GRC flowgraphs.

Usage:
    python decode_audio.py [rx_bits.bin] [output.wav] [reference.wav] [modulation]

Modulations:
    bpsk       — old BPSK flowgraph (no differential)
    bpsk_diff  — wiki BPSK flowgraph (with differential)
    qpsk       — old QPSK flowgraph (no differential)
    qpsk_diff  — first wiki attempt QPSK
    qpsk_wiki  — wiki QPSK flowgraph (constellation_rect + differential + Gray)
    qam16      — 16-QAM flowgraph

Examples:
    python decode_audio.py rx_bits_qpsk.bin  out.wav ex1_3.wav    qpsk_wiki
    python decode_audio.py rx_bits_bpsk.bin  out.wav Recording.wav bpsk_diff
    python decode_audio.py rx_bits_qam16.bin out.wav ex1_4.wav    qam16
"""

import sys, os, re
import numpy as np
import scipy.io.wavfile as wav

N_MSGS     = 16
HEADER_LEN = 52   # 26 Barker chips x2

BARKER      = np.array([1,1,1,1,1,-1,-1,1,1,-1,1,-1,1,
                         1,1,1,1,1,-1,-1,1,1,-1,1,-1,1], dtype=float)
HEADER_BITS = ((1 - np.repeat(BARKER, 2)) / 2).astype(np.uint8)

# ── Rotation tables ──────────────────────────────────────────────────────────

GRC_ROT_QPSK = {
    0:   np.array([0,1,2,3], dtype=np.uint8),
    90:  np.array([1,2,3,0], dtype=np.uint8),
    180: np.array([2,3,0,1], dtype=np.uint8),
    270: np.array([3,0,1,2], dtype=np.uint8),
}

GRC_ROT_QAM16 = {
    0:   np.arange(16, dtype=np.uint8),
    90:  np.array([4,5,6,7,8,9,10,11,12,13,14,15,0,1,2,3], dtype=np.uint8),
    180: np.array([8,9,10,11,12,13,14,15,0,1,2,3,4,5,6,7], dtype=np.uint8),
    270: np.array([12,13,14,15,0,1,2,3,4,5,6,7,8,9,10,11], dtype=np.uint8),
}


# ── DSP helpers ──────────────────────────────────────────────────────────────

def scramble_fast(bits: np.ndarray) -> np.ndarray:
    """Fast LFSR scrambler — integer shift register, self-inverse."""
    bits = bits.astype(np.uint8)
    n, sr = len(bits), 0
    seq = np.empty(n, dtype=np.uint8)
    for i in range(n):
        out = (sr >> 3) & 1
        seq[i] = out
        fb = out ^ ((sr >> 2) & 1) ^ (sr & 1)
        sr = ((sr << 1) | fb) & 0xF
    return np.bitwise_xor(bits, seq)


def bits_to_string(bits: np.ndarray) -> str:
    n  = (len(bits) // 7) * 7
    b7 = bits[:n].reshape(-1, 7)
    b8 = np.pad(b7, ((0,0),(1,0)))
    rb = np.packbits(b8, axis=1, bitorder='big').flatten()
    return ''.join(chr(b) for b in rb if 32 <= b < 127)


def score_text(text: str) -> float:
    tokens = text.split()[:120]
    if len(tokens) < 5:
        return 0.0
    strict = sum(1 for t in tokens if _float_ok(t))
    loose  = len(re.findall(r'-?0\.\d{3,5}', ' '.join(tokens)))
    return max(strict, loose * 0.9) / len(tokens)


def _float_ok(s):
    try:
        return '.' in s and -2.0 < float(s) < 2.0
    except ValueError:
        return False


# ── Rotation functions ────────────────────────────────────────────────────────

def apply_bpsk_rotation(bits: np.ndarray, rot: int) -> np.ndarray:
    return np.bitwise_xor(bits, 1) if rot == 180 else bits.copy()


def apply_qpsk_rotation(bits: np.ndarray, rot: int) -> np.ndarray:
    remap = GRC_ROT_QPSK[rot]
    n     = (len(bits) // 2) * 2
    pairs = bits[:n].reshape(-1, 2)
    idx   = (pairs[:,0]*2 + pairs[:,1]).astype(np.uint8)
    c     = remap[idx]
    return np.stack([c>>1, c&1], axis=1).flatten()


def gray_to_binary_pairs(bits: np.ndarray) -> np.ndarray:
    """Gray-to-binary for 2-bit pairs: MSB unchanged, LSB = MSB XOR LSB."""
    n     = (len(bits) // 2) * 2
    pairs = bits[:n].reshape(-1, 2)
    return np.stack([pairs[:,0], pairs[:,0]^pairs[:,1]], axis=1).flatten()


# ── QAM wiki symbol-index → original-bits lookup tables ─────────────────────
# These correct for the Gray coding applied by constellation_rect.
# After repack(k->1), we have raw index bits. We need to convert:
#   raw index bits -> index -> sym_map[index] (Gray) -> binary -> original bits

# 16-QAM: sym_map=[0,1,3,2,4,5,7,6,12,13,15,14,8,9,11,10]
# Lookup: index -> original nibble (4 bits)
QAM16_IDX_TO_ORIG = np.array([0,1,2,3,7,6,5,4,8,9,10,11,15,14,13,12], dtype=np.uint8)

# 8-QAM: sym_map=[0,4,1,5,3,7,2,6]
# Lookup: index -> original tribble (3 bits)
QAM8_IDX_TO_ORIG = np.array([0,7,1,6,2,5,3,4], dtype=np.uint8)


def apply_qam_wiki_rotation(bits: np.ndarray, rot: int,
                             bits_per_sym: int,
                             idx_to_orig: np.ndarray) -> np.ndarray:
    """
    Decode wiki QAM received bits:
    1. Pack groups of bits_per_sym back to symbol index
    2. Apply Gray-code correction via lookup table
    3. Unpack corrected index back to bits_per_sym bits
    """
    bps = bits_per_sym
    n   = (len(bits) // bps) * bps
    grp = bits[:n].reshape(-1, bps)
    # Reconstruct index from bits (MSB first)
    powers = np.array([1 << (bps-1-i) for i in range(bps)], dtype=np.uint8)
    idx    = (grp.astype(np.uint8) @ powers).astype(np.uint8)
    # Apply Gray correction
    orig   = idx_to_orig[idx]
    # Unpack back to bits
    out_rows = np.stack([(orig >> (bps-1-i)) & 1 for i in range(bps)], axis=1)
    return out_rows.flatten().astype(np.uint8)


def apply_qam16_wiki_rotation(bits: np.ndarray, rot: int) -> np.ndarray:
    return apply_qam_wiki_rotation(bits, rot, 4, QAM16_IDX_TO_ORIG)


def apply_qam8_wiki_rotation(bits: np.ndarray, rot: int) -> np.ndarray:
    return apply_qam_wiki_rotation(bits, rot, 3, QAM8_IDX_TO_ORIG)


def apply_qpsk_wiki_rotation(bits: np.ndarray, rot: int) -> np.ndarray:
    """Wiki QPSK: rotate → skip 2-bit diff-decoder startup → Gray decode."""
    corrected = apply_qpsk_rotation(bits, rot)
    return gray_to_binary_pairs(corrected[2:])   # skip 1-symbol startup delay


def apply_qam16_rotation(bits: np.ndarray, rot: int) -> np.ndarray:
    remap = GRC_ROT_QAM16[rot]
    n     = (len(bits) // 4) * 4
    g     = bits[:n].reshape(-1, 4)
    idx   = (g[:,0]*8 + g[:,1]*4 + g[:,2]*2 + g[:,3]).astype(np.uint8)
    c     = remap[idx]
    return np.stack([(c>>3)&1,(c>>2)&1,(c>>1)&1,c&1], axis=1).flatten()


# ── Frame detection ───────────────────────────────────────────────────────────

def detect_frame_length(bits: np.ndarray, hint: int) -> int:
    """
    Find frame length by measuring bit-stream repetition.
    Checks offsets around hint using fast NumPy XOR — no Python loops.
    Returns best matching length (≥ hint*0.3).
    """
    best_m, best_l = 0.0, hint
    n_check = min(100_000, len(bits) // 3)

    # Build candidate list: hint ± 30%, plus fractions
    candidates = set()
    lo, hi = max(10_000, int(hint * 0.3)), min(len(bits) - n_check - 1, int(hint * 2.0))
    step = max(2, (hi - lo) // 4000)   # at most ~4000 candidates
    for c in range(lo, hi, step):
        candidates.add(c)

    for cand in sorted(candidates):
        if cand + n_check > len(bits):
            continue
        # XOR-match: identical bits give 0, differences give 1
        m = 1.0 - float(np.mean(np.bitwise_xor(bits[:n_check], bits[cand:cand+n_check])))
        if m > best_m:
            best_m, best_l = m, cand

    return best_l if best_m > 0.55 else hint


def find_frame_start_fast(rx_bits: np.ndarray, bits_per_sym: int,
                           rot: int, rot_fn, payload_bits: int,
                           max_search: int) -> tuple:
    """
    Vectorised preamble search using NumPy correlate on symbol stream.
    Returns (best_offset_in_bits, score, text).
    """
    # Build preamble symbol sequence from header bits
    bps   = bits_per_sym
    hdr   = HEADER_BITS[:HEADER_LEN - (HEADER_LEN % bps)]
    L_prb = len(hdr) // bps

    # Convert preamble bits to symbol index array
    hdr_syms = np.packbits(
        hdr.reshape(-1, bps),
        axis=1, bitorder='big'
    ).flatten().astype(np.int8) >> (8 - bps)

    # Apply rotation+transform to search window
    search_bits = rx_bits[:max_search]
    transformed = rot_fn(search_bits, rot)
    n_syms = len(transformed) // bps

    # Convert transformed bits to symbol indices (vectorised)
    t_trim = transformed[:n_syms * bps].reshape(n_syms, bps)
    powers = np.array([1 << (bps-1-i) for i in range(bps)], dtype=np.int8)
    rx_syms = (t_trim.astype(np.int8) @ powers).astype(np.float32)
    prb_f   = hdr_syms.astype(np.float32)

    if len(rx_syms) < len(prb_f):
        return 0, 0.0, ''

    xcorr      = np.correlate(rx_syms, prb_f, mode='valid')
    best_sym   = int(np.argmax(xcorr))
    best_bits  = best_sym * bps

    # Decode at that offset
    start   = best_bits + HEADER_LEN
    payload = transformed[start:start + payload_bits]
    if len(payload) < payload_bits // 2:
        return best_bits, 0.0, ''

    desc = scramble_fast(payload)
    text = bits_to_string(desc)
    sc   = score_text(text)
    return best_bits, sc, text


# ── Main decode ───────────────────────────────────────────────────────────────

def decode(rx_bits_file: str, output_wav: str, audio_ref: str,
           modulation: str = 'qpsk_wiki', frame_override: int = None):

    mod = modulation.lower().replace('-', '_')
    valid = ('bpsk','bpsk_diff','qpsk','qpsk_diff','qpsk_wiki','qam16','qam16_wiki','qam8_wiki')
    assert mod in valid, f"Unknown modulation: {modulation}. Choose from {valid}"

    bps      = {'bpsk':1,'bpsk_diff':1,'qpsk':2,'qpsk_diff':2,'qpsk_wiki':2,
               'qam16':4,'qam16_wiki':4,'qam8_wiki':3}[mod]
    rotations = {'bpsk':[0,180],'bpsk_diff':[0],'qpsk':[0,180,90,270],
                 'qpsk_diff':[0],'qpsk_wiki':[0,90,180,270],'qam16':[0,90,180,270],
                 'qam16_wiki':[0],'qam8_wiki':[0]}[mod]
    rot_fn   = {'bpsk':apply_bpsk_rotation,'bpsk_diff':apply_bpsk_rotation,
                'qpsk':apply_qpsk_rotation,'qpsk_diff':apply_qpsk_rotation,
                'qpsk_wiki':apply_qpsk_wiki_rotation,'qam16':apply_qam16_rotation,
                'qam16_wiki':apply_qam16_wiki_rotation,
                'qam8_wiki':apply_qam8_wiki_rotation}[mod]

    # ── Frame size from reference audio ──────────────────────────────────────
    fs_wav, audio_raw = wav.read(audio_ref)
    audio_f = audio_raw.astype(np.float32) / 32768.0
    if audio_f.ndim > 1:
        audio_f = audio_f.mean(axis=1)
    if fs_wav != 10000:
        from scipy.signal import resample
        audio_f = resample(audio_f, int(len(audio_f)*10000/fs_wav)).astype(np.float32)
        fs_wav  = 10000
    A_sig   = ' '.join(f'{v:.4f}' for v in audio_f)
    msg_len = len(A_sig) + 5
    payload_bits_count = N_MSGS * msg_len * 7
    frame_bits = HEADER_LEN + payload_bits_count
    n_expected = len(audio_f)

    print(f"[decode] Modulation       : {mod.upper()}")
    print(f"[decode] Reference        : {audio_ref}  ({n_expected} samples)")
    print(f"[decode] Expected frame   : {frame_bits:,} bits")
    print(f"[decode] Reading {rx_bits_file} ...")

    rx_bits = np.fromfile(rx_bits_file, dtype=np.uint8, count=frame_bits * 2)
    print(f"[decode] Loaded           : {len(rx_bits):,} bits\n")

    if len(rx_bits) < frame_bits:
        short = frame_bits - len(rx_bits)
        extra = short / 400000 * bps
        print(f"[decode] WARNING: {short:,} bits short. "
              f"Run RX for ~{extra:.0f} more seconds.\n")

    # ── Override frame size if provided directly ────────────────────────────
    if frame_override is not None:
        print(f"[decode] Using provided frame size: {frame_override:,} bits")
        payload_bits_count = frame_override - HEADER_LEN
        frame_bits = frame_override
        n_expected = max(500, int(payload_bits_count / N_MSGS / 7 / 7.5))

    # ── Auto-detect frame length if reference doesn't match ──────────────────
    if len(rx_bits) >= frame_bits:
        detected = detect_frame_length(rx_bits, frame_bits)
        if abs(detected - frame_bits) > 5000:
            print(f"[decode] Auto-detected frame: {detected:,} bits "
                  f"(reference gave {frame_bits:,})")
            payload_bits_count = detected - HEADER_LEN
            frame_bits = detected
            n_expected = max(500, int(payload_bits_count / N_MSGS / 7 / 7.5))

    # ── Preamble search ───────────────────────────────────────────────────────
    print("[decode] Locating frame boundary ...\n")
    best = (-1.0, 0, 0, '')

    for rot in rotations:
        max_search = min(len(rx_bits), frame_bits + 10000)
        off, sc, text = find_frame_start_fast(
            rx_bits, bps, rot, rot_fn, payload_bits_count, max_search)
        print(f"  {rot:3d}°  offset={off:8d}  score={sc:.2f}  '{text[:55]}'")
        if sc > best[0]:
            best = (sc, rot, off, text)
        if sc > 0.8:
            break

    best_score, best_rot, best_offset, best_text = best
    print(f"\n[decode] Best: rotation={best_rot}°  "
          f"offset={best_offset}  score={best_score:.2f}")

    # ── If score still low, try brute-force with small offsets (fast) ─────────
    if best_score < 0.3:
        print("[decode] Low score — trying fine offset search ...")
        for rot in rotations:
            # Transform entire bit stream once, then slide
            transformed = rot_fn(rx_bits, rot)
            window = min(payload_bits_count + 200, len(transformed))
            for skip in range(0, min(200, len(transformed)-payload_bits_count), 2):
                payload = transformed[skip + HEADER_LEN:
                                      skip + HEADER_LEN + min(700, payload_bits_count)]
                if len(payload) < 100:
                    break
                desc = scramble_fast(payload)
                text = bits_to_string(desc)
                sc   = score_text(text)
                if sc > best[0]:
                    best = (sc, rot, skip, text)
                if sc > 0.5:
                    break
        best_score, best_rot, best_offset, best_text = best
        print(f"[decode] After fine search: score={best_score:.2f}  "
              f"'{best_text[:55]}'")

    if best_score < 0.15:
        print("\n[decode] Score too low — attempting raw decode anyway ...")
        # Last resort: just decode from offset 0 with best rotation
        for rot in rotations:
            transformed = rot_fn(rx_bits, rot)
            payload = transformed[HEADER_LEN:]
            n_usable = min(len(payload), payload_bits_count)
            desc = scramble_fast(payload[:n_usable])
            text = bits_to_string(desc)
            sc   = score_text(text)
            if sc > best_score:
                best_score = sc
                best_text  = text
                best_rot   = rot
        print(f"[decode] Raw decode score: {best_score:.2f}")
        if best_score < 0.05:
            print("[decode] Cannot decode — check modulation flag, file, and audio ref.")
            return

    # ── Extract audio samples ─────────────────────────────────────────────────
    # If we have a full payload, re-decode at the best offset properly
    if best_score > 0.3:
        transformed = rot_fn(rx_bits[best_offset:], best_rot) if best_offset > 0 \
                      else rot_fn(rx_bits, best_rot)
        full_payload = transformed[HEADER_LEN:HEADER_LEN + payload_bits_count]
        if len(full_payload) >= payload_bits_count * 0.5:
            desc      = scramble_fast(full_payload)
            best_text = bits_to_string(desc)

    full = best_text
    first_msg = full.split(' 000')[0].strip() if ' 000' in full else full

    samples = []
    for t in re.split(r'\s+', first_msg):
        m = re.match(r'^-?0\.\d{3,5}', t)
        if m:
            try:
                v = float(m.group(0))
                if -2.0 < v < 2.0:
                    samples.append(v)
            except ValueError:
                pass

    if len(samples) < n_expected * 0.3:
        # Try pulling from full text
        for t in re.split(r'\s+', full):
            m = re.match(r'^-?0\.\d{3,5}', t)
            if m:
                try:
                    v = float(m.group(0))
                    if -2.0 < v < 2.0 and len(samples) < n_expected * 2:
                        samples.append(v)
                except ValueError:
                    pass

    if len(samples) > n_expected * 1.5:
        samples = samples[:n_expected]

    print(f"[decode] Parsed {len(samples)} samples  (expected ~{n_expected})")

    if len(samples) < 10:
        print("[decode] Too few samples — BER too high.")
        return

    audio_out = np.clip(np.array(samples, dtype=np.float32), -1.0, 1.0)
    wav.write(output_wav, fs_wav, (audio_out * 32767).astype(np.int16))
    print(f"[decode] Saved  → {output_wav}")
    print(f"[decode] Length : {len(audio_out)/fs_wav:.2f} s  "
          f"({len(audio_out)} samples @ {fs_wav} Hz)")
    print("[decode] Done!")


if __name__ == '__main__':
    # Usage: decode_audio.py rx.bin out.wav ref.wav [modulation] [frame_bits]
    # frame_bits: optional exact frame size — skips auto-detection
    rx_bits   = sys.argv[1] if len(sys.argv) > 1 else 'rx_bits.bin'
    out_wav   = sys.argv[2] if len(sys.argv) > 2 else 'received_audio.wav'
    audio_ref = sys.argv[3] if len(sys.argv) > 3 else 'ex1_4.wav'
    mod       = sys.argv[4] if len(sys.argv) > 4 else 'qpsk_wiki'
    frame_override = int(sys.argv[5]) if len(sys.argv) > 5 else None

    for f in [rx_bits, audio_ref]:
        if not os.path.isfile(f):
            print(f"[decode] ERROR: not found: {f}")
            sys.exit(1)

    decode(rx_bits, out_wav, audio_ref, mod, frame_override=frame_override)