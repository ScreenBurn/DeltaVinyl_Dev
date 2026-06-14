// dvplay.c - DeltaVinyl Player using afplay (most reliable on Mac)
// Compile: clang -o dvplay dvplay.c -lm

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int16_t deltas[16];

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <file.dv>\n", argv[0]);
        return 1;
    }

    FILE *f = fopen(argv[1], "rb");
    if (!f) { 
        perror("Cannot open file"); 
        return 1; 
    }

    unsigned char header[42];
    if (fread(header, 1, 42, f) != 42 || header[0] != 'N') {
        fprintf(stderr, "Not a valid .dv file\n");
        fclose(f);
        return 1;
    }

    for (int i = 0; i < 16; i++) {
        deltas[i] = (header[4 + i*2] << 8) | header[5 + i*2];
    }

    printf("Decoding %s ...\n", argv[1]);

    const char *tempWav = "/tmp/dv_temp.wav";
    FILE *wav = fopen(tempWav, "wb");
    if (!wav) {
        perror("Cannot create temp WAV");
        fclose(f);
        return 1;
    }

    // Minimal WAV header (48kHz, 16-bit stereo)
    unsigned char wavHeader[44] = {
        'R','I','F','F',0,0,0,0, 'W','A','V','E','f','m','t',' ',
        16,0,0,0, 1,0, 2,0, 0x80,0xbb,0,0, 0,0x77,0x01,0, 4,0, 16,0,
        'd','a','t','a',0,0,0,0
    };
    fwrite(wavHeader, 1, 44, wav);

    int32_t left = 0, right = 0;
    unsigned char byte;
    uint32_t sampleCount = 0;

    while (fread(&byte, 1, 1, f) == 1) {
        int idxL = byte >> 4;
        int idxR = byte & 0x0F;

        left  += deltas[idxL];
        right += deltas[idxR];

        int16_t l = (int16_t)(left * 4);
        int16_t r = (int16_t)(right * 4);

        fwrite(&l, 2, 1, wav);
        fwrite(&r, 2, 1, wav);
        sampleCount++;
    }

    // Fix WAV header sizes
    uint32_t dataSize = sampleCount * 4;
    uint32_t riffSize = dataSize + 36;
    fseek(wav, 4, SEEK_SET);
    fwrite(&riffSize, 4, 1, wav);
    fseek(wav, 40, SEEK_SET);
    fwrite(&dataSize, 4, 1, wav);
    fclose(wav);
    fclose(f);

    printf("Playing...\n");
    char cmd[300];
    snprintf(cmd, sizeof(cmd), "afplay \"%s\"", tempWav);
    system(cmd);

    remove(tempWav);
    printf("Playback finished.\n");
    return 0;
}
