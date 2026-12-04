// Veit SynthZ - human-voice synth core. Header-only, no dependencies.
// Source: Rosenberg glottal pulse -> parallel formant bank (vowel table) + breath noise.
#pragma once
#include <cmath>
#include <cstdint>
#include <algorithm>
#include <array>

namespace veit {

constexpr float kPi = 3.14159265358979f;
constexpr int kNumFormants = 5;

struct Vowel { float f[kNumFormants]; float bw[kNumFormants]; float amp[kNumFormants]; };

// Male-ish formant tables (Hz), amps are linear levels for the parallel bank.
enum VowelId { AH, OH, OO, EE, EH, AW, MM, DD, HA, NumVowels };
inline const Vowel& vowel(int id) {
    static const Vowel t[NumVowels] = {
        /*AH*/ {{800,1150,2900,3900,4950},{80,90,120,130,140},{1.0f,.50f,.25f,.15f,.08f}},
        /*OH*/ {{450, 800,2830,3800,4950},{70,80,120,130,140},{1.0f,.45f,.15f,.10f,.05f}},
        /*OO*/ {{325, 700,2530,3500,4950},{60,70,120,130,140},{1.0f,.30f,.10f,.06f,.03f}},
        /*EE*/ {{270,2140,2950,3900,4950},{60,90,120,130,140},{1.0f,.30f,.30f,.15f,.08f}},
        /*EH*/ {{530,1840,2480,3500,4950},{60,90,120,130,140},{1.0f,.45f,.25f,.12f,.06f}},
        /*AW*/ {{600, 900,2600,3800,4950},{70,80,120,130,140},{1.0f,.55f,.18f,.10f,.05f}},
        /*MM*/ {{250,1000,2200,3300,4500},{80,200,250,250,250},{1.0f,.08f,.04f,.02f,.01f}},  // nasal hum
        /*DD*/ {{300,1700,2600,3500,4500},{90,150,200,200,200},{1.0f,.25f,.15f,.08f,.04f}},  // closed "d" start
        /*HA*/ {{700,1300,2700,3800,4900},{150,180,220,250,250},{1.0f,.60f,.40f,.30f,.20f}}, // bright, wide
    };
    return t[std::clamp(id, 0, (int)NumVowels - 1)];
}

// One "instrument type" = one clip name from the playlist screenshot.
struct Instrument {
    const char* name;
    int   octave;          // octave shift of played note
    int   vowelA, vowelB;  // start vowel -> end vowel
    float morphTime;       // seconds A->B
    float attack, decay, sustain, release;
    float vibRate, vibDepth, vibDelay; // Hz, semitones, seconds
    float breath;          // noise mixed into source
    float burst;           // noise burst at note start (consonant / "ha")
    int   unison; float detuneCents;
    float subLevel;        // pure sine one octave below, bypasses formants
    float formantShift;    // semitones (negative = bigger/deeper throat)
    float openQuotient;    // glottal open phase 0.4..0.8 (lower = buzzier)
    float glide;           // seconds
    float gain;
};

constexpr int kNumInstruments = 8;
inline const Instrument& instrument(int i) {
    static const Instrument t[kNumInstruments] = {
    // name       oct vA  vB  morph atk   dec   sus   rel   vRate vDep vDel brth burst uni det  sub  fSh  OQ   glide gain
    {"Bass",      -1, OH, OH, 0.f, .02f, .30f, .85f, .25f, 4.5f, .10f,.30f, .02f,.00f, 2, 6.f, .25f,-3.f,.55f, .02f, 1.25f},
    {"Fencer",     0, HA, AH, .12f,.003f,.22f, .00f, .12f, 0.f,  0.f, 0.f,  .20f,.55f, 1, 0.f, .00f, 0.f,.70f, 0.f,  .95f},
    {"A",          0, AH, AH, 0.f, .08f, .20f, .90f, .45f, 5.2f, .18f,.25f, .03f,.00f, 5,12.f, .00f, 0.f,.60f, .03f, 1.90f},
    {"Do C",       0, DD, OH, .07f,.005f,.25f, .70f, .30f, 5.0f, .12f,.30f, .04f,.35f, 2, 5.f, .00f,-1.f,.60f, 0.f,  .90f},
    {"SubOCT",    -2, OO, OO, 0.f, .05f, .20f, .95f, .35f, 3.5f, .06f,.40f, .01f,.00f, 1, 0.f, .60f,-4.f,.50f, .02f, .90f},
    {"Sub",       -1, MM, MM, 0.f, .06f, .20f, .95f, .35f, 4.0f, .05f,.40f, .01f,.00f, 1, 0.f, .45f,-2.f,.50f, .02f, .90f},
    {"Drone",     -1, AW, OO, 4.0f,.80f, .50f, 1.0f, 1.2f, 0.9f, .20f,.50f, .05f,.00f, 4,18.f, .20f,-2.f,.45f, .10f, .65f},
    {"Lead",       0, AH, EE, .35f,.04f, .15f, .90f, .30f, 5.8f, .35f,.20f, .02f,.00f, 3, 7.f, .00f,+3.f,.65f, .06f, 1.05f},
    };
    return t[std::clamp(i, 0, kNumInstruments - 1)];
}

struct Biquad {
    float b0=0,b2=0,a1=0,a2=0,z1=0,z2=0;     // constant-peak bandpass: b1 = 0
    void set(float f, float bw, float sr) {
        f = std::clamp(f, 40.f, sr * 0.45f);
        float q = f / std::max(bw, 10.f), w = 2*kPi*f/sr, al = std::sin(w)/(2*q), a0 = 1+al;
        b0 = al/a0; b2 = -al/a0; a1 = -2*std::cos(w)/a0; a2 = (1-al)/a0;
    }
    float tick(float x) { // transposed direct form II
        float y = b0*x + z1; z1 = -a1*y + z2; z2 = b2*x - a2*y; return y;
    }
};

struct Modulators { float formantShift = 0, breathMul = 1, vibMul = 1, morphBias = 0; };

class Voice {
public:
    void prepare(float sampleRate) { sr = sampleRate; }
    bool active() const { return env > 0.0001f || stage != Idle; }

    void noteOn(int midi, float velocity, int instrIdx) {
        ins = &instrument(instrIdx);
        float target = (float)(midi + 12 * ins->octave);
        if (!active() || ins->glide <= 0) cur = target;
        tgt = target; vel = velocity; t = 0; stage = Attack;
        glideCoef = ins->glide > 0 ? std::exp(-1.f / (ins->glide * sr)) : 0.f;
        for (int u = 0; u < 5; ++u) phase[u] = u * 0.173f;
        burstEnv = ins->burst;
        for (auto& b : bank) b.z1 = b.z2 = 0;
        ctr = 0;
    }
    void noteOff() { if (stage != Idle) stage = Release; }

    float process(const Modulators& m) {
        if (!ins) return 0;
        const Instrument& I = *ins;
        float dt = 1.f / sr; t += dt;
        // envelope
        switch (stage) {
            case Attack:  env += dt / std::max(I.attack, 0.0005f); if (env >= 1) { env = 1; stage = Decay; } break;
            case Decay:   env += (I.sustain - env) * (1 - std::exp(-dt / std::max(I.decay, .001f) * 3)); break;
            case Release: env *= std::exp(-dt / std::max(I.release, .005f) * 4); if (env < 0.0001f) { env = 0; stage = Idle; } break;
            default: break;
        }
        if (stage == Idle) return 0;
        // pitch: glide + delayed vibrato + tiny jitter
        cur = tgt + (cur - tgt) * glideCoef;
        float vibAmt = I.vibDepth * m.vibMul * std::clamp((t - I.vibDelay) * 3.f, 0.f, 1.f);
        vibPh += I.vibRate * dt; if (vibPh > 1) vibPh -= 1;
        float semis = cur + vibAmt * std::sin(2*kPi*vibPh) + 0.03f * noise();
        float f0 = 440.f * std::pow(2.f, (semis - 69.f) / 12.f);
        // source
        float src = 0;
        for (int u = 0; u < I.unison; ++u) {
            float off = I.unison == 1 ? 0.f : ((float)u / (I.unison - 1) - 0.5f) * 2.f * I.detuneCents;
            float fu = f0 * std::pow(2.f, off / 1200.f);
            phase[u] += fu * dt; if (phase[u] >= 1) phase[u] -= 1;
            src += glottal(phase[u], I.openQuotient);
        }
        src /= std::sqrt((float)I.unison);
        float breath = (I.breath * m.breathMul) * noise();
        burstEnv *= std::exp(-dt / 0.05f);
        float exc = src + breath + burstEnv * noise() * 1.5f;
        // formant bank (control-rate coefficient update)
        if ((ctr++ & 15) == 0) updateFormants(m);
        float out = 0;
        for (int k = 0; k < kNumFormants; ++k) out += bank[k].tick(exc) * amps[k];
        // sub sine (bypasses formants)
        if (I.subLevel > 0) { subPh += f0 * 0.5f * dt; if (subPh > 1) subPh -= 1; out += I.subLevel * std::sin(2*kPi*subPh); }
        return out * env * vel * I.gain * 0.5f;
    }

private:
    enum Stage { Idle, Attack, Decay, Release };
    static float glottal(float p, float oq) { // differentiated Rosenberg-style pulse
        float tp = oq * 0.7f, tn = oq * 0.3f, g;
        if (p < tp) g = 0.5f * (1 - std::cos(kPi * p / tp));
        else if (p < tp + tn) g = std::cos(0.5f * kPi * (p - tp) / tn);
        else g = 0;
        return g - 0.5f * oq; // crude DC trim; DC is removed by bandpass bank anyway
    }
    float noise() { rng = rng * 1664525u + 1013904223u; return ((rng >> 8) * (1.f / 8388608.f)) - 1.f; }
    void updateFormants(const Modulators& m) {
        const Instrument& I = *ins;
        float mt = I.morphTime > 0 ? std::clamp(t / I.morphTime + m.morphBias, 0.f, 1.f) : std::clamp(m.morphBias, 0.f, 1.f);
        const Vowel &a = vowel(I.vowelA), &b = vowel(I.vowelB);
        float ratio = std::pow(2.f, (I.formantShift + m.formantShift) / 12.f);
        for (int k = 0; k < kNumFormants; ++k) {
            float f = (a.f[k] + (b.f[k] - a.f[k]) * mt) * ratio;
            float bw = a.bw[k] + (b.bw[k] - a.bw[k]) * mt;
            amps[k] = (a.amp[k] + (b.amp[k] - a.amp[k]) * mt) * 2.2f;
            bank[k].set(f, bw, sr);
        }
    }
    const Instrument* ins = nullptr;
    float sr = 44100, env = 0, t = 0, cur = 60, tgt = 60, vel = 1, glideCoef = 0, vibPh = 0, subPh = 0, burstEnv = 0;
    float phase[5] = {}, amps[kNumFormants] = {};
    Biquad bank[kNumFormants];
    Stage stage = Idle; uint32_t rng = 22222u; int ctr = 0;
};

} // namespace veit
