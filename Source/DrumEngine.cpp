#include "DrumEngine.h"

namespace dl
{
void DrumEngine::prepare (double sampleRate)
{
    fs = sampleRate;
    for (auto& h : hit) h.store (0.f);
    for (int p = 0; p < kParts; ++p) { pGL[p] = pGR[p] = 1.f; pRatio[p] = 1.f; }
    reset();
}

void DrumEngine::reset()
{
    for (auto& v : voices) v = Voice();
    ageCounter = 0;
}

void DrumEngine::setPartMix (int part, float volDb, float pan, float tuneSemis)
{
    const float g = juce::Decibels::decibelsToGain (volDb);
    const float ang = (juce::jlimit (-1.f, 1.f, pan) + 1.f) * 0.7853982f;
    pGL[part] = g * std::cos (ang) * 1.4142f;
    pGR[part] = g * std::sin (ang) * 1.4142f;
    pRatio[part] = std::pow (2.f, tuneSemis / 12.f);
}

void DrumEngine::trigger (int part, float vel)
{
    if (bank == nullptr) return;
    const Sample* s = bank->getRaw (part);
    if (s == nullptr || s->frames < 2) return;

    // el hi-hat cerrado corta el hi-hat abierto
    if (part == HiHat)
        for (auto& v : voices)
            if (v.active && v.part == OpenHat) v.fadeStep = 1.f / (0.01f * (float) fs);

    int idx = -1;
    for (int i = 0; i < kVoices; ++i) if (! voices[(size_t) i].active) { idx = i; break; }
    if (idx < 0)
    {
        uint32_t oldest = 0xffffffffu;
        for (int i = 0; i < kVoices; ++i)
            if (voices[(size_t) i].age < oldest) { oldest = voices[(size_t) i].age; idx = i; }
    }

    Voice& v = voices[(size_t) idx];
    v.s = s;
    v.pos = 0.0;
    v.inc = (s->rate / fs) * (double) pRatio[part];
    v.gain = 0.12f + 0.88f * std::pow (juce::jlimit (0.f, 1.f, vel), 1.4f);
    v.fade = 1.f; v.fadeStep = 0.f; v.atk = 0.f;
    v.part = part;
    v.age = ++ageCounter;
    v.active = true;
    hit[(size_t) part].store (1.f);
}

void DrumEngine::renderSegment (int start, int len, float* L, float* R, float* const* partL, float* const* partR)
{
    if (len <= 0) return;
    const float atkStep = 1.f / 64.f;
    for (auto& v : voices)
    {
        if (! v.active) continue;
        const float* a = v.s->buf.getReadPointer (0);
        const float* b = v.s->buf.getReadPointer (1);
        const int frames = v.s->frames;
        const float gL = v.gain * pGL[v.part], gR = v.gain * pGR[v.part];

        for (int i = 0; i < len; ++i)
        {
            const int ip = (int) v.pos;
            if (ip >= frames - 1) { v.active = false; break; }
            const float f = (float) (v.pos - (double) ip);
            float sl = a[ip] + f * (a[ip + 1] - a[ip]);
            float sr = b[ip] + f * (b[ip + 1] - b[ip]);

            if (v.atk < 1.f) { v.atk = juce::jmin (1.f, v.atk + atkStep); sl *= v.atk; sr *= v.atk; }
            if (v.fadeStep > 0.f)
            {
                v.fade -= v.fadeStep;
                if (v.fade <= 0.f) { v.active = false; break; }
                sl *= v.fade; sr *= v.fade;
            }
            sl *= gL; sr *= gR;

            if (writeMain) { L[start + i] += sl; R[start + i] += sr; }
            if (partL != nullptr && partL[v.part] != nullptr)
            {
                partL[v.part][start + i] += sl;
                partR[v.part][start + i] += sr;
            }
            v.pos += v.inc;
        }
    }
}

void DrumEngine::process (const Event* ev, int nEv, float* L, float* R, int n, float* const* partL, float* const* partR)
{
    int pos = 0;
    for (int e = 0; e < nEv; ++e)
    {
        const int off = juce::jlimit (pos, n, ev[e].offset);
        renderSegment (pos, off - pos, L, R, partL, partR);
        pos = off;
        trigger (ev[e].part, ev[e].vel);
    }
    renderSegment (pos, n - pos, L, R, partL, partR);
}

//==============================================================================
int sequencerEvents (const Pattern& pat, double ppq0, double bps, int n, double limitBeats,
                     DrumEngine::Event* out, int cap)
{
    const double ppq1 = ppq0 + bps * (double) n;
    const double loopLen = kSteps * 0.25;
    const long long L0 = (long long) std::floor (ppq0 / loopLen) - 1;
    const long long L1 = (long long) std::floor (ppq1 / loopLen) + 1;
    int count = 0;

    for (long long L = L0; L <= L1; ++L)
        for (int p = 0; p < kParts; ++p)
            for (int s = 0; s < kSteps; ++s)
            {
                const int v = pat.vel[p][s];
                if (v == 0) continue;
                double t = (double) L * loopLen + s * 0.25 + (double) pat.micro[p][s] * 0.25 / 24.0;
                if (s & 1) t += (double) pat.swing * 0.25 * 0.33;
                if (t < ppq0 || t >= ppq1 || t < 0.0) continue;
                if (limitBeats > 0.0 && t >= limitBeats) continue;
                if (count < cap) out[count++] = { (int) ((t - ppq0) / bps), p, (float) v / 127.f };
            }

    for (int i = 1; i < count; ++i)       // ordenar por offset (insercion; pocos eventos)
    {
        const auto e = out[i];
        int j = i - 1;
        while (j >= 0 && out[j].offset > e.offset) { out[j + 1] = out[j]; --j; }
        out[j + 1] = e;
    }
    return count;
}
} // namespace dl
