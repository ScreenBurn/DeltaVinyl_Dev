# DeltaVinyl

**The best digital format for people who prefer vinyl’s soul.**

### Philosophy
Redbook CD (44.1 kHz / 16-bit) sounds like a CD.  
DeltaVinyl sounds like **vinyl** — but in a convenient, archivable digital package.

We’re not trying to beat every modern codec at transparency. We’re targeting the specific feeling that many people miss when they listen to digital audio: the continuous flow, the rich midrange, the gentle warmth, and the “alive” quality of good analog vinyl.

DeltaVinyl was built for vinyl rip enthusiasts who want the soul of their records without the inconvenience of physical playback.

### File Extension
DeltaVinyl files use the **`.dvy`** extension.

### License & Philosophy

**Source code**: MIT License — extremely permissive. Use it freely in any project (open or closed source).

**File format**: Open and protected against lock-in.

I want DeltaVinyl to be **infinitely usable**. The goal is maximum adoption and interoperability. Any effort to restrict access, create incompatible proprietary versions, or hinder widespread use goes directly against the spirit and intent of why I released this as open source.

### Native Recording Mode – One-Shot Lossless Compression

DeltaVinyl has a powerful property:

When you record **directly** into the DeltaVinyl format, the resulting file becomes **generationally lossless**. Re-encoding a DeltaVinyl file produces a bitwise identical copy, so the first encode *is* the archival master.

This gives DeltaVinyl a rare dual personality:
- **For vinyl rips**: A musically transparent, vinyl-soul-preserving codec
- **For live recording**: A true one-shot compressed lossless workflow

### A note about “lossy” compression

I completely understand why many vinyl lovers reject anything labeled “lossy.”

DeltaVinyl was built with a different promise. From day one I told myself: *If this doesn’t sound like the vinyl I love, it’s not worth releasing.*

Vinyl has a real-world noise floor around -75 dB. DeltaVinyl’s encoding error stays well below that (roughly -90.4 dB). The differences are quieter than the medium itself.

If it doesn’t sound like vinyl to *your* ears, then it hasn’t done its job.

### Technical Goals
- Target bitrate: **768 kbps per channel** (≈ 1536 kbps stereo)
- Optimized for 192 kHz and higher material
- Preserves vinyl character while remaining digital

### Current Status
- `dvcomp` – robust encoder (uses dr_wav.h for reliable WAV parsing)
- `dvdeco` – fixed decoder outputting proper 32-bit float WAV
- Basic single-file web demo (`index.html`)
- Actively tuning and testing

### How to Build

```bash
gcc -O2 -o dvcomp dvcomp.c -lm
gcc -O2 -o dvdeco dvdeco.c -lm

### How to Use

./dvcomp input.wav output.dvy
./dvdeco input.dvy output.wav



