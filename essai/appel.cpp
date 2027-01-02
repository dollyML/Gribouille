// Un faux programme d'appels : il sonne, puis il ouvre le micro, comme Discord ou Teams.
//   Discord.exe <sonnerie.wav> <secondes de sonnerie> <secondes d'appel>
#include <windows.h>
#include <mmsystem.h>
#include <cstdio>
#include <cstdlib>
int main(int argc, char** argv) {
    if (argc < 4) return 1;
    PlaySoundA(argv[1], nullptr, SND_FILENAME | SND_ASYNC | SND_LOOP);
    Sleep(DWORD(atof(argv[2]) * 1000));
    PlaySoundA(nullptr, nullptr, 0);
    WAVEFORMATEX format{WAVE_FORMAT_PCM, 1, 16000, 32000, 2, 16, 0};
    HWAVEIN in{};
    const MMRESULT opened = waveInOpen(&in, WAVE_MAPPER, &format, 0, 0, CALLBACK_NULL);
    static short heard[1600];
    WAVEHDR block{};
    block.lpData = reinterpret_cast<char*>(heard), block.dwBufferLength = sizeof heard;
    if (!opened) waveInPrepareHeader(in, &block, sizeof block), waveInAddBuffer(in, &block, sizeof block), waveInStart(in);
    printf("micro : %s\n", opened ? "refusé" : "ouvert");
    fflush(stdout);
    // Un vrai appel écoute sans arrêt : chaque morceau fini est redonné.
    for (const ULONGLONG end = GetTickCount64() + ULONGLONG(atof(argv[3]) * 1000); GetTickCount64() < end; Sleep(20))
        if (!opened && block.dwFlags & WHDR_DONE) waveInAddBuffer(in, &block, sizeof block);
    if (!opened) waveInReset(in), waveInUnprepareHeader(in, &block, sizeof block), waveInClose(in);
}
