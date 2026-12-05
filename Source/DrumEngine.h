#pragma once
#include "Common.h"
#include "SampleBank.h"

namespace dl
{
// Motor de bateria: 32 voces pre-asignadas, cero asignaciones dinamicas durante process().
class DrumEngine
{
public:
    static constexpr int kVoices = 32;
    struct Event { int offset; int part; float vel; };

    void prepare (double sampleRate);
    void reset();
    void setBank (const SampleBank* b) { bank = b; }
    void setPartMix (int part, float volDb, float pan, float tuneSemis);
    bool writeMain = true;            // false: solo escribe en los buffers por parte (los efectos por parte los suman al master)

    // Los eventos deben venir ordenados por offset. L/R deben estar a cero (se suma sobre ellos).
    // partL/partR (opcional): 8 punteros a buffers por parte, para exportar stems.
    void process (const Event* ev, int nEv, float* L, float* R, int n, float* const* partL, float* const* partR);

    std::array<std::atomic<float>, kParts> hit;   // 1.0 al golpear; la interfaz lo usa para animar

private:
    struct Voice
    {
        const Sample* s = nullptr;
        double pos = 0.0, inc = 1.0;
        float gain = 0.f, fade = 1.f, fadeStep = 0.f, atk = 0.f;
        int part = -1;
        uint32_t age = 0;
        bool active = false;
    };

    void trigger (int part, float vel);
    void renderSegment (int start, int len, float* L, float* R, float* const* partL, float* const* partR);

    const SampleBank* bank = nullptr;
    double fs = 44100.0;
    std::array<Voice, kVoices> voices;
    float pGL[kParts] {}, pGR[kParts] {}, pRatio[kParts] {};
    uint32_t ageCounter = 0;
};

// Convierte un patron en eventos con precision de muestra para el bloque [ppq0, ppq0 + n * bps).
// bps = pulsos por muestra. limitBeats > 0 corta el patron en ese pulso (exportacion).
int sequencerEvents (const Pattern& pat, double ppq0, double bps, int n, double limitBeats,
                     DrumEngine::Event* out, int cap);
}
