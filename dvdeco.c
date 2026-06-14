// dvdeco.c - Simple DeltaVinyl to 192kHz WAV decoder
// Compile: clang -o dvdeco dvdeco.c -lm

#include <stdio.h>
#include <stdlib.h>

int16_t deltas[16];

int main(int argc, char **argv) {
    if (argc < 3) {
        fprintf(stderr, "Usage: %s <input.dv> <output.wav>\n", argv[0]);
        return 1;
    }

    FILE *f = fopen(argv[1], "rb");
    if (!f) { perror("Cannot open .dv file"); return 1; }

    unsigned char header[42];
    if (fread(header, 1, 42, f) != 42 || header[0] != 'N') {
        fprintf(stderr, "Not a valid .dv file\n");
        fclose(f);
        return 1;
    }

    for (int i = 0; i < 16; i++) {
        deltas[i] = (header[4 + i*2] << 8) | header[5 + i*2];
    }

    printf("Decoding %s to 192kHz WAV...\n", argv[1]);

    FILE *wav = fopen(argv[2], "wb");
    if (!wav) { perror("Cannot create output WAV"); fclose(f); return 1; }

    // WAV Header for 192kHz, 16-bit stereo
    unsigned char wavHeader[44] = {
        'R','I','F','F',0,0,0,0, 'W','A','V','E','f','m','t',' ',
        16,0,0,0, 1,0, 2,0, 0x00,0xEE,0x02,0, 0x00,0xDC,0x05,0, 4,0, 16,0,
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

	float scaleFactor = 1.0;

        int16_t l = (int16_t)(left * scaleFactor);
        int16_t r = (int16_t)(right * scaleFactor);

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

    printf("Done! Created %s (%.2f MB) at 192kHz\n", argv[2], dataSize / 
(1024.0 * 1024.0));
    return 0;
}
