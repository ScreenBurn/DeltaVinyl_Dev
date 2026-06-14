# DeltaVinyl

**The best digital format for people who prefer vinyl’s soul.**

### Philosophy
Redbook CD (44.1 kHz / 16-bit) sounds like a CD.  
DeltaVinyl sounds like **vinyl** — but in a convenient, archivable digital package.

We’re not trying to beat every modern codec at transparency. We’re targeting the specific feeling that many people miss when they listen to digital audio: the continuous flow, the rich midrange, the gentle warmth, and the “alive” quality of good analog vinyl.

DeltaVinyl was built for vinyl rip enthusiasts who want the soul of their records without the inconvenience of physical playback.

### License & Philosophy

**Source code**: MIT License — extremely permissive. Use it freely in any project (open or closed source).

**File format**: Open and protected against lock-in.

I want DeltaVinyl to be **infinitely usable**. The goal is maximum adoption and interoperability. Any effort to restrict access, create incompatible proprietary versions, or hinder widespread use goes directly against the spirit and intent of why I released this as open source.

### Native Recording Mode – One-Shot Lossless Compression

DeltaVinyl has a powerful and unusual property:

When you record **directly** into the DeltaVinyl format (microphone → ADC → real-time DeltaVinyl encoder), the resulting file becomes **generationally lossless**.

Because re-encoding a DeltaVinyl file produces a bitwise identical copy, the very first encode *is* the archival master. There is no cumulative generational loss — only the intentional sonic decisions made during the initial capture.

This gives DeltaVinyl a rare dual personality:

- **For vinyl rips**: A musically transparent, vinyl-soul-preserving codec (with a noise floor well below vinyl’s own)
- **For live recording**: A true one-shot compressed lossless workflow

You only take the “hit” once (if any), and every future decode/re-encode cycle remains perfectly stable.

### A note about “lossy” compression

I completely understand why many vinyl lovers immediately dismiss anything labeled “lossy.” The word carries years of disappointment from codecs that sucked the life out of music.

DeltaVinyl was built with a different promise.

From the very first working version, I told myself: *If this doesn’t sound like the vinyl I love, then it’s not worth releasing.* Vinyl has its own real-world noise floor around -75 dB. DeltaVinyl’s encoding error stays well below that — roughly -90.4 dB. The differences are quieter than the medium itself.

This isn’t about mathematical perfection. It’s about preserving the warmth, the midrange beauty, and that continuous, alive quality that makes vinyl special — now in a convenient digital form.

If it doesn’t sound like vinyl to *your* ears, then it hasn’t done its job. That’s the only test that matters.

### Technical Goals
- Target bitrate: **768 kbps per channel** (≈ 1536 kbps stereo) — very close to Redbook CD’s 1411 kbps
- Optimized for 192 kHz and higher source material
- Preserves the character of vinyl while remaining fully digital

### Current Status
- Working command-line encoder (`dvcomp`) and decoder (`dvdeco`)
- Basic single-file web demo with playback
- Actively testing and tuning the compressor
- Native recording pipeline in development

### How to Build

```bash
make