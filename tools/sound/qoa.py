"""Reads and writes QOA, the "Quite OK Audio" format (https://qoaformat.org), one channel only.

QOA guesses each sample from the four before it and stores what the guess missed in three bits. How it guesses is
written down at the start of every frame of 5120 samples, so all frames of all files can be worked on side by side,
which is what makes this quick enough in numpy.
"""
import struct

import numpy as np

SLICE, FRAME, SHIFTS = 20, 5120, np.arange(57, -1, -3, dtype=np.uint64)
SCALES = np.array([round((s + 1) ** 2.75) for s in range(16)])
STEPS = np.array([0.75, 2.5, 4.5, 7])  # The four sizes of a miss, times the scale. The lowest bit of a code is its sign.
VALUES = np.array([[sign * int(scale * step + 0.5) for step in STEPS for sign in (1, -1)] for scale in SCALES])
FIRST_GUESS = np.array([0, 0, -(1 << 13), 1 << 14])  # The next sample lies on the line through the last two.


def guess(past, weights):
    return (past * weights).sum(0) >> 13


def learn(past, weights, sample, miss):
    """Pulls the weights a little towards what would have been right, and moves on by a sample."""
    weights += np.where(past < 0, -1, 1) * (miss >> 4)
    past[:-1] = past[1:]
    past[-1] = sample


def encode_frames(frames, past, weights):
    """Tries all 16 scales for each slice and keeps the best. Gives the slices, and the weights at the end."""
    count = len(frames)
    rows = np.arange(count)
    past, weights = (np.repeat(state[:, :, None], 16, 2).astype(np.int64) for state in (past, weights))
    slices = np.zeros((count, FRAME // SLICE), np.uint64)
    for number in range(FRAME // SLICE):
        cost = np.zeros((count, 16))
        codes = np.zeros((SLICE, count, 16), np.uint64)
        for i in range(SLICE):
            wanted = frames[:, number * SLICE + i, None]
            guessed = guess(past, weights)
            left = wanted - guessed
            size = np.abs(left)
            code = 2 * ((size > 1.625 * SCALES).astype(np.int64) + (size > 3.5 * SCALES) + (size > 5.75 * SCALES)) + (left < 0)
            miss = VALUES[np.arange(16), code]
            got = np.clip(guessed + miss, -32768, 32767)
            # Weights that grow too large make clicks, so the reference encoder punishes them. So does this.
            heavy = np.maximum(((weights * weights).sum(0) >> 18) - 0x8ff, 0)
            cost += (wanted - got) ** 2.0 + heavy ** 2.0
            learn(past, weights, got, miss)
            codes[i] = code
        best = cost.argmin(1)
        past[:], weights[:] = past[:, rows, best][:, :, None], weights[:, rows, best][:, :, None]
        packed = (codes[:, rows, best] << SHIFTS[:, None]).sum(0, dtype=np.uint64)
        slices[:, number] = packed | best.astype(np.uint64) << np.uint64(60)
    return slices, weights[:, :, 0]


def encode(sounds):
    """Whole files for a list of (samples as 16-bit numbers, samples per second, whether it repeats)."""
    frames, past, before = [], [], []  # `before` is the number of the frame that comes before each one, if any.
    for samples, _, loops in sounds:
        around = samples if loops else np.zeros(FRAME)  # What comes before the start and after the end.
        padded = np.concatenate([around[-4:], samples, around[:-len(samples) % FRAME]]).astype(np.int64)
        count = -(-len(samples) // FRAME)
        before += [len(before) + count - 1 if loops else -1] + list(range(len(before), len(before) + count - 1))
        for start in range(0, len(samples), FRAME):
            past.append(padded[start:start + 4])
            frames.append(padded[start + 4:start + 4 + FRAME])
    frames, past, before = np.array(frames), np.array(past).T, np.array(before)
    weights = np.repeat(FIRST_GUESS[:, None], len(frames), 1)
    # The first round only finds out which weights each frame would inherit from the one before it.
    _, last = encode_frames(frames, past, weights)
    weights = np.where(before < 0, weights, np.clip(last[:, before], -32768, 32767))
    slices, _ = encode_frames(frames, past, weights)

    files, number = [], 0
    for samples, rate, _ in sounds:
        data = [b"qoaf" + struct.pack(">I", len(samples))]
        for start in range(0, len(samples), FRAME):
            count = min(FRAME, len(samples) - start)
            used = slices[number, :-(-count // SLICE)].copy()
            if count % SLICE:  # The bits behind the last sample have to be zero.
                used[-1] &= ~((np.uint64(1) << np.uint64(60 - 3 * (count % SLICE))) - np.uint64(1))
            data.append(struct.pack(">IHH", 1 << 24 | rate, count, 24 + 8 * len(used)))
            data.append(past[:, number].astype(">i2").tobytes() + weights[:, number].astype(">i2").tobytes())
            data.append(used.astype(">u8").tobytes())
            number += 1
        files.append(b"".join(data))
    return files


def decode(files):
    """The (samples, rate) of each file. Stops with an error at anything that the format does not allow."""
    heads, states, slices = [], [], []
    for data in files:
        magic, total = struct.unpack_from(">4sI", data)
        assert magic == b"qoaf" and total, "not a QOA file"
        at, rates, left = 8, set(), total
        while left:
            word, count, size = struct.unpack_from(">IHH", data, at)
            assert word >> 24 == 1 and count == min(left, FRAME) and size == 24 + 8 * -(-count // SLICE), "a bad frame"
            assert at + size <= len(data), "the file is cut off"
            rates.add(word & 0xffffff)
            states.append(np.frombuffer(data, ">i2", 8, at + 8))
            slices.append(np.pad(np.frombuffer(data, ">u8", (size - 24) // 8, at + 24), (0, FRAME // SLICE - (size - 24) // 8)))
            at, left = at + size, left - count
        assert at == len(data) and len(rates) == 1, "something is left over at the end"
        heads.append((total, rates.pop()))
    states, slices = np.array(states).astype(np.int64).T, np.array(slices).astype(np.uint64)
    past, weights = states[:4].copy(), states[4:].copy()
    out = np.zeros((slices.shape[0], FRAME), np.int16)
    for at in range(FRAME):
        word = slices[:, at // SLICE]
        miss = VALUES[(word >> np.uint64(60)).astype(int), (word >> SHIFTS[at % SLICE] & np.uint64(7)).astype(int)]
        sample = np.clip(guess(past, weights) + miss, -32768, 32767)
        learn(past, weights, sample, miss)
        out[:, at] = sample
    sounds, number = [], 0
    for total, rate in heads:
        frames = -(-total // FRAME)
        sounds.append((out[number:number + frames].reshape(-1)[:total], rate))
        number += frames
    return sounds
