# In‑Place Audio Sample Reversal (WAV/PCM)

This project implements a **memory‑efficient C++ audio reversal engine** that reverses
raw PCM audio samples **inside a WAV file**. The algorithm processes audio in
**block‑aligned frames**, reversing samples **in place** using constant auxiliary space.

> ⚠️ This project reverses **audio samples themselves**, producing backwards-sounding audio.
> It does **not** reorder playlists.

---

## Features
- Parses RIFF/WAVE headers manually (PCM / IEEE Float)
- Frame‑aligned in‑place reversal (constant extra memory)
- Block‑based streaming to handle large files
- Preserves audio format metadata
- Designed for mobile / memory‑constrained environments

---

## Algorithm Overview
- Reads the WAV `data` chunk from end to beginning
- Processes fixed‑size blocks aligned to `blockAlign`
- Reverses frames in place using a two‑pointer swap
- Writes reversed audio sequentially to output

---

## Complexity
- **Time:** Θ(N) where N is number of audio frames
- **Auxiliary Space:** Θ(1) (bounded buffer only)

---

## Example Usage
```bash
wav_reverse input.wav output_reversed.wav
``
