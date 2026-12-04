// Offline renderer: plays the notes found in Veit_SynthZ_Key_NOtes.flac through every instrument.
#include "../Source/VoiceCore.h"
#include <cstdio>
#include <vector>
#include <string>
using namespace veit;
struct N { double s, e; int m; };
static void wav(const std::string& p, const std::vector<float>& x, int sr) {
    FILE* f = fopen(p.c_str(), "wb"); uint32_t n = x.size() * 2, v;
    auto w32 = [&](uint32_t a){ fwrite(&a, 4, 1, f); }; auto w16 = [&](uint16_t a){ fwrite(&a, 2, 1, f); };
    fwrite("RIFF",1,4,f); w32(36+n); fwrite("WAVEfmt ",1,8,f); w32(16); w16(1); w16(1); w32(sr); w32(sr*2); w16(2); w16(16);
    fwrite("data",1,4,f); w32(n);
    for (float s : x) { int16_t q = (int16_t)std::lrint(std::clamp(s, -1.f, 1.f) * 32767); fwrite(&q, 2, 1, f); }
    fclose(f); (void)v;
}
int main(int argc, char** argv) {
    std::string out = argc > 1 ? argv[1] : ".";
    const int sr = 44100;
    std::vector<N> seq = {{0,1.63,48},{2.07,3.78,48},{4.18,5.20,60},{5.20,5.92,48},{6.29,8.08,48},{8.50,10.19,48},{12.72,13.42,72},{13.42,13.63,73},{13.63,14.58,72}};
    for (int i = 0; i < kNumInstruments; ++i) {
        Voice v; v.prepare(sr); Modulators m;
        std::vector<float> buf((size_t)(16.5 * sr), 0.f);
        size_t pos = 0; size_t ni = 0; bool on = false; double peak = 0;
        for (size_t s = 0; s < buf.size(); ++s) {
            double t = (double)s / sr;
            if (!on && ni < seq.size() && t >= seq[ni].s) { v.noteOn(seq[ni].m, 0.9f, i); on = true; }
            if (on && t >= seq[ni].e) { v.noteOff(); on = false; ++ni; }
            buf[s] = v.process(m); peak = std::max(peak, (double)std::fabs(buf[s]));
        }
        (void)pos;
        wav(out + "/SynthZ_" + std::string(instrument(i).name) + ".wav", buf, sr);
        printf("%-7s peak %.3f\n", instrument(i).name, peak);
    }
}
