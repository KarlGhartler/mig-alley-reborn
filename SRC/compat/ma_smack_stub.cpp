/* Smacker decode without libav. The Windows link stays free of ffmpeg.
   Callers already treat a NULL open as "no movie" and keep going. */
#include "ma_smack_core.h"
#include <stdio.h>

struct MaSmk { int unused; };

extern "C" MaSmk* ma_smk_open(const char* path)
{
    (void)path;
    return 0;
}
extern "C" void ma_smk_close(MaSmk* s) { (void)s; }
extern "C" int ma_smk_width(const MaSmk* s) { (void)s; return 0; }
extern "C" int ma_smk_height(const MaSmk* s) { (void)s; return 0; }
extern "C" double ma_smk_frame_ms(const MaSmk* s) { (void)s; return 0; }
extern "C" int ma_smk_audio_rate(const MaSmk* s) { (void)s; return 0; }
extern "C" int ma_smk_audio_channels(const MaSmk* s) { (void)s; return 0; }
extern "C" int ma_smk_next_frame(MaSmk* s) { (void)s; return 0; }
extern "C" int ma_smk_frame_index(const MaSmk* s) { (void)s; return 0; }
extern "C" const unsigned char* ma_smk_frame_bits(const MaSmk* s) { (void)s; return 0; }
extern "C" int ma_smk_pitch(const MaSmk* s) { (void)s; return 0; }
extern "C" const unsigned char* ma_smk_palette_bgra(const MaSmk* s) { (void)s; return 0; }
extern "C" int ma_smk_take_audio(MaSmk* s, unsigned char* out, int max)
{
    (void)s; (void)out; (void)max;
    return 0;
}
extern "C" int ma_smk_audio_pending(const MaSmk* s) { (void)s; return 0; }
