// dvplay.c - DeltaVinyl Player for macOS (Terminal)
// Compile: clang -o dvplay dvplay.c -framework AudioToolbox -framework 
CoreFoundation -lm

#include <stdio.h>
#include <stdlib.h>
#include <AudioToolbox/AudioToolbox.h>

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

    printf("Playing: %s @ 192kHz\n", argv[1]);

    // Audio Format Description
    AudioStreamBasicDescription asbd = {0};
    asbd.mSampleRate       = 192000.0;
    asbd.mFormatID         = kAudioFormatLinearPCM;
    asbd.mFormatFlags      = kLinearPCMFormatFlagIsSignedInteger | 
kLinearPCMFormatFlagIsPacked;
    asbd.mBytesPerPacket   = 4;
    asbd.mFramesPerPacket  = 1;
    asbd.mBytesPerFrame    = 4;
    asbd.mChannelsPerFrame = 2;
    asbd.mBitsPerChannel   = 16;

    AudioQueueRef queue = NULL;
    OSStatus err = AudioQueueNewOutput(&asbd, NULL, NULL, NULL, NULL, 0, 
&queue);
    if (err) {
        fprintf(stderr, "Failed to create audio queue (error %d)\n", err);
        fclose(f);
        return 1;
    }

    const int BUF_SIZE = 2048;
    int16_t *buffer = malloc(BUF_SIZE * 2 * sizeof(int16_t));
    int32_t left = 0, right = 0;
    unsigned char byte;
    int count = 0;

    while (fread(&byte, 1, 1, f) == 1) {
        int idxL = byte >> 4;
        int idxR = byte & 0x0F;

        left  += deltas[idxL];
        right += deltas[idxR];

        buffer[count*2]     = (int16_t)(left  * 4);   // scaling - we'll 
tune this
        buffer[count*2 + 1] = (int16_t)(right * 4);

        count++;

        if (count >= BUF_SIZE) {
            AudioQueueBufferRef aqBuffer = NULL;
            AudioQueueAllocateBuffer(queue, BUF_SIZE * 4, &aqBuffer);
            memcpy(aqBuffer->mAudioData, buffer, BUF_SIZE * 4);
            aqBuffer->mAudioDataByteSize = BUF_SIZE * 4;
            AudioQueueEnqueueBuffer(queue, aqBuffer, 0, NULL);
            count = 0;
        }
    }

    // Flush remaining samples
    if (count > 0) {
        AudioQueueBufferRef aqBuffer = NULL;
        AudioQueueAllocateBuffer(queue, count * 4, &aqBuffer);
        memcpy(aqBuffer->mAudioData, buffer, count * 4);
        aqBuffer->mAudioDataByteSize = count * 4;
        AudioQueueEnqueueBuffer(queue, aqBuffer, 0, NULL);
    }

    AudioQueueStart(queue, NULL);
    printf("Playback started... Press Enter to stop.\n");
    getchar();

    AudioQueueStop(queue, true);
    AudioQueueDispose(queue, true);
    free(buffer);
    fclose(f);

    printf("Playback finished.\n");
    return 0;
}
