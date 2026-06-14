// dvdeco.c - DeltaVinyl Decoder (improved)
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
    if (fread(header, 1, 42, f) != 42 || header[0] != 'N') {
        fprintf(stderr, "Not a valid DeltaVinyl file\n");
        fclose(f);
        return 1;
    }

    // Read delta table
    for (int i = 0; i < 16; i++) {
        deltas[i] = (header[4 + i*2] << 8) | header[5 + i*2];
    }

    printf("Decoding %s to 192kHz 32-bit float WAV...\n", argv[1]);

    int32_t left = 0, right = 0;
    unsigned char byte;
    uint32_t sampleCount = 0;

    // We'll collect all samples first, then write with dr_wav (easiest)
    float* samples = NULL;
    uint32_t maxSamples = 1000000;  // start with 1M samples, grow as needed
    samples = malloc(maxSamples * 2 * sizeof(float));

    while (fread(&byte, 1, 1, f) == 1) {
        int idxL = byte >> 4;
        int idxR = byte & 0x0F;

        left  += deltas[idxL];
        right += deltas[idxR];

        // Scale back to float (-1.0 to 1.0 range)
        if (sampleCount >= maxSamples) {
            maxSamples *= 2;
            samples = realloc(samples, maxSamples * 2 * sizeof(float));
        }

        samples[sampleCount*2]     = left  / 16000.0f;
        samples[sampleCount*2 + 1] = right / 16000.0f;
        sampleCount++;
    }

    fclose(f);

    // Write output WAV using dr_wav (clean 32-bit float)
    drwav_data_format format;
    format.container = drwav_container_riff;
    format.format = DR_WAVE_FORMAT_IEEE_FLOAT;
    format.channels = 2;
    format.sampleRate = 192000;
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

    printf("Done! Created %s (%.2f MB) — %u samples\n", 
           argv[2], (sampleCount * 8.0) / (1024*1024), sampleCount);

    return 0;
}