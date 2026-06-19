/*
 * dvcomp.c - DeltaVinyl Encoder (Mainline .dvy format)
 * 
 * Creates high-resolution DeltaVinyl (.dvy) files from 192kHz+ stereo WAVs.
 * 
 * Features:
 *   - Future-proof sample rate (stores kHz, supports 192k/384k/768k etc.)
 *   - Uses 'mn' codec identifier (mainline)
 *   - 1.536 Mbps stereo (192kHz, 4-bit delta per channel)
 * 
 * Compile:
 *   gcc -O3 -o dvcomp dvcomp.c -lm
 *   (or use clang: clang -O3 -o dvcomp dvcomp.c -lm)
 * 
 * Usage:
 *   ./dvcomp input.wav output.dvy
 * 
 * Supported input: 192000 Hz (or higher), Stereo, 32-bit float WAV
 * 
 * Updated: June 2026 - Fixed sample rate header bug
 * Part of DeltaVinyl Radio - "The Needle Drops"
 */
#define DR_WAV_IMPLEMENTATION
#include "dr_wav.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <math.h>

const int16_t deltas[16] = {3, -3, 6, -6, 24, -24, 54, -54, 108, -108, 
                           162, -162, 288, -288, 432, -432};

int find_nearest_delta(int16_t last, int16_t target) {
    int best = 0;
    int min_diff = INT_MAX;
    int diff = target - last;

    for (int i = 0; i < 16; i++) {
        int this_diff = abs(diff - deltas[i]);
        if (this_diff < min_diff) {
            min_diff = this_diff;
            best = i;
        }
    }
    return best;
}

int main(int argc, char **argv) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s input.wav output.dvy\n", argv[0]);
        return 1;
    }

    drwav wav;
    if (!drwav_init_file(&wav, argv[1], NULL)) {
        fprintf(stderr, "Error: Could not open WAV file\n");
        return 1;
    }

    if (wav.channels != 2 || wav.bitsPerSample != 32) {
        fprintf(stderr, "Error: Only stereo 32-bit float WAV supported\n");
        fprintf(stderr, "Got: %d Hz, %d ch, %d bits\n", wav.sampleRate, wav.channels, wav.bitsPerSample);
        drwav_uninit(&wav);
        return 1;
    }

    // Support multiple sample rates (192k, 384k, etc.)
    uint16_t sampleRateKHz = (uint16_t)(wav.sampleRate / 1000);

    FILE *out = fopen(argv[2], "wb");
    if (!out) {
        perror("Cannot create output .dvy");
        drwav_uninit(&wav);
        return 1;
    }

    // === Updated DeltaVinyl Header ===
    fputc('N', out); fputc('x', out); fputc('N', out); fputc('0', out);  // Magic

    // 16 deltas (32 bytes)
    for (int i = 0; i < 16; i++) {
        int16_t v = deltas[i];
        fputc((v >> 8) & 0xFF, out);
        fputc(v & 0xFF, out);
    }

    fputc(0, out); 
    fputc(2, out);                    // 0,2 = stereo

    // Sample rate as kHz (uint16) - This fixes the original bug
    fputc((sampleRateKHz >> 8) & 0xFF, out);
    fputc(sampleRateKHz & 0xFF, out);

    fputc('m', out); fputc('n', out); // 'mn' = mainline DeltaVinyl

    printf("Writing header: %d kHz stereo, 'mn' identifier\n", sampleRateKHz);

    // === Compression ===
    int32_t left = 0, right = 0;
    float sample[2];
    uint32_t num_samples = wav.totalPCMFrameCount;

    for (uint32_t i = 0; i < num_samples; i++) {
        drwav_read_pcm_frames_f32(&wav, 1, sample);

        int16_t targetL = (int16_t)roundf(sample[0] * 16000.0f);
        int16_t targetR = (int16_t)roundf(sample[1] * 16000.0f);

        int dl = find_nearest_delta(left, targetL);
        int dr = find_nearest_delta(right, targetR);

        fputc((dl << 4) | dr, out);

        left  += deltas[dl];
        right += deltas[dr];
    }

    drwav_uninit(&wav);
    fclose(out);

    printf("Success: Compressed %u samples → %s (%.1f seconds)\n", 
           num_samples, argv[2], num_samples / (float)wav.sampleRate);
    return 0;
}