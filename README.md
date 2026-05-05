# In‑Place Audio Sample Reversal (WAV / PCM)

This project implements a **memory‑efficient C++ audio reversal engine** that reverses
raw PCM audio samples *inside* a WAV file. The algorithm processes audio frames
**in place**, minimizing auxiliary memory usage while maintaining correctness.

> ⚠️ This project reverses **audio samples themselves**, producing backwards‑sounding audio.
> It does *not* reorder a playlist of songs.

---

## Features
- Manual parsing of RIFF/WAVE headers (PCM / IEEE float)
- Frame‑aligned reversal using `blockAlign`
- Streaming, block‑based processing for large files
- Constant auxiliary space (memory‑efficient)
- Runtime benchmarking and performance visualization

---

## Algorithm Overview
1. Parse the WAV header and locate the `data` chunk.
2. Read fixed‑size blocks from the *end* of the file.
3. Reverse audio frames **in place** using a two‑pointer swap.
4. Write reversed blocks sequentially to the output file.

This avoids loading the entire audio file into memory.

---

## Time & Space Complexity
- **Time Complexity:** Θ(N), where N is the number of audio frames
- **Auxiliary Space:** Θ(1), excluding the fixed‑size buffer

The algorithm touches each frame exactly once and uses only a small working buffer.

---

## Performance Benchmark
The full WAV reversal completed in **8.083 seconds** on the test system.
Performance is bounded primarily by disk I/O rather than algorithmic overhead.

The plot below shows measured reversal runtime behavior:

![Runtime Plot](inplace_reverse_runtime_python.png)

---

## Example Usage
```bash
wav_reverse input.wav output_reversed.wav
