/*
 * dvdeco.c - DeltaVinyl Decoder (Mainline .dvy format)
 * 
 * Decodes .dvy files back to WAV. Supports both new 'mn' and legacy 'pv' files.
 * 
 * Compile:
 *   gcc -O3 -o dvdeco dvdeco.c -lm
 * 
 * Usage:
 *   ./dvdeco input.dvy output.wav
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

int16_t deltas[16];

int main(int argc, char **argv) {
    if (argc < 3) {
        fprintf(stderr, "Usage: %s <input.dvy> <output.wav>\n", argv[0]);
        return 1;
    }

    FILE *f = fopen(argv[1], "rb");
    if (!f) {
        perror("Cannot open input .dvy file");
        return 1;
    }

    unsigned char header[42];
    size_t read = fread(header, 1, 42, f);
    if (read != 42 || header[0] != 'N' || header[1] != 'x') {
        fprintf(stderr, "Not a valid DeltaVinyl file\n");
        fclose(f);
        return 1;
    }

    // Read delta table
    for (int i = 0; i < 16; i++) {
        deltas[i] = (header[4 + i*2] << 8) | header[5 + i*2];
    }

    // Read sample rate (kHz)
    uint16_t sampleRateKHz = (header[38] << 8) | header[39];
    uint32_t sampleRate = (uint32_t)sampleRateKHz * 1000;

    printf("Decoding: %d Hz stereo DeltaVinyl file\n", sampleRate);

    // === Decoding ===
    int32_t left = 0, right = 0;
    unsigned char byte;
    uint32_t sampleCount = 0;

    float* samples = malloc(2000000 * 2 * sizeof(float));   // generous starting size
    uint32_t maxSamples = 2000000;

    while (fread(&byte, 1, 1, f) == 1) {
        int idxL = byte >> 4;
        int idxR = byte & 0x0F;

        left  += deltas[idxL];
        right += deltas[idxR];

        if (sampleCount >= maxSamples) {
            maxSamples *= 2;
            samples = realloc(samples, maxSamples * 2 * sizeof(float));
        }

        samples[sampleCount*2]     = left  / 16000.0f;
        samples[sampleCount*2 + 1] = right / 16000.0f;
        sampleCount++;
    }

    fclose(f);

    printf("Decoded %u samples\n", sampleCount);

    if (sampleCount == 0) {
        fprintf(stderr, "Error: No audio data found after header!\n");
        free(samples);
        return 1;
    }

    // Write WAV
    drwav_data_format format;
    format.container = drwav_container_riff;
    format.format = DR_WAVE_FORMAT_IEEE_FLOAT;
    format.channels = 2;
    format.sampleRate = sampleRate;
    format.bitsPerSample = 32;

    drwav wav;
    if (!drwav_init_file_write(&wav, argv[2], &format, NULL)) {
        fprintf(stderr, "Failed to create output WAV file\n");
        free(samples);
        return 1;
    }

    drwav_write_pcm_frames(&wav, sampleCount, samples);
    drwav_uninit(&wav);
    free(samples);

    printf("Success! Wrote %u samples to %s\n", sampleCount, argv[2]);
    return 0;
}