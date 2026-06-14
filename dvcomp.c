#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <math.h>
#include <string.h>
#include <limits.h>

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
        fprintf(stderr, "Usage: %s input.wav output.dv\n", argv[0]);
        return 1;
    }

    FILE *in = fopen(argv[1], "rb");
    if (!in) {
        perror("Cannot open input WAV");
        return 1;
    }

    uint8_t header[44];
    if (fread(header, 1, 44, in) != 44) {
        fprintf(stderr, "Error: Not a valid WAV file (too small)\n");
        fclose(in);
        return 1;
    }

    if (memcmp(header, "RIFF", 4) != 0 || memcmp(header + 8, "WAVE", 4) != 0) {
        fprintf(stderr, "Error: Not a RIFF WAVE file\n");
        fclose(in);
        return 1;
    }

    uint16_t channels   = header[22] | (header[23] << 8);
    uint32_t sample_rate = header[24] | (header[25] << 8) | (header[26] << 16) | (header[27] << 24);
    uint16_t bit_depth  = header[34] | (header[35] << 8);

    if (channels != 2 || bit_depth != 32 || sample_rate != 192000) {
        fprintf(stderr, "Error: Only 192kHz stereo 32-bit float WAV supported\n");
        fprintf(stderr, "Got: %u Hz, %u ch, %u bits\n", sample_rate, channels, bit_depth);
        fclose(in);
        return 1;
    }

    uint32_t data_size = header[40] | (header[41] << 8) | (header[42] << 16) | (header[43] << 24);
    uint32_t num_samples = data_size / (channels * 4);

    FILE *out = fopen(argv[2], "wb");
    if (!out) {
        perror("Cannot create output .dv file");
        fclose(in);
        return 1;
    }

    /* Write DeltaVinyl header */
    fputc('N', out); fputc('x', out); fputc('N', out); fputc('0', out);

    for (int i = 0; i < 16; i++) {
        int16_t v = deltas[i];
        fputc((v >> 8) & 0xFF, out);
        fputc(v & 0xFF, out);
    }

    fputc(0, out); fputc(2, out);
    fputc((192000 >> 8) & 0xFF, out);
    fputc(192000 & 0xFF, out);
    fputc('p', out); fputc('v', out);

    /* Compress */
    int32_t left = 0, right = 0;
    float sample[2];

    for (uint32_t i = 0; i < num_samples; i++) {
        if (fread(sample, sizeof(float), 2, in) != 2) break;

        int16_t targetL = (int16_t)roundf(sample[0] * 16000.0f);
        int16_t targetR = (int16_t)roundf(sample[1] * 16000.0f);

        int dl = find_nearest_delta(left, targetL);
        int dr = find_nearest_delta(right, targetR);

        fputc((dl << 4) | dr, out);

        left  += deltas[dl];
        right += deltas[dr];
    }

    fclose(in);
    fclose(out);

    printf("Success: Compressed %u samples → %s\n", num_samples, argv[2]);
    
    return 0;
}
