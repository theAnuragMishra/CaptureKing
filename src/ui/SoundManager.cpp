#include "SoundManager.h"
#include <cmath>
#include <algorithm>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// ─── helpers ──────────────────────────────────────────────────────────────────

sf::SoundBuffer SoundManager::makeMono16(const std::vector<int16_t>& samples) {
    sf::SoundBuffer buf;
    [[maybe_unused]] bool ok =
        buf.loadFromSamples(samples.data(), samples.size(), 1, SAMPLE_RATE,
                            {sf::SoundChannel::Mono});
    return buf;
}

std::vector<int16_t> SoundManager::makeClick(float durationSec, float freqHz,
                                              float decay, float volume) {
    int n = static_cast<int>(SAMPLE_RATE * durationSec);
    std::vector<int16_t> buf(n);
    for (int i = 0; i < n; i++) {
        float t   = static_cast<float>(i) / SAMPLE_RATE;
        float env = std::exp(-decay * t);
        float sig = std::sin(2.0f * static_cast<float>(M_PI) * freqHz * t);
        buf[i] = static_cast<int16_t>(env * sig * volume * 32767.0f);
    }
    return buf;
}

std::vector<int16_t> SoundManager::makeThud(float durationSec, float freqHz,
                                             float decay, float volume) {
    int n = static_cast<int>(SAMPLE_RATE * durationSec);
    std::vector<int16_t> buf(n);
    const int attackSamples = static_cast<int>(SAMPLE_RATE * 0.005f);
    for (int i = 0; i < n; i++) {
        float t   = static_cast<float>(i) / SAMPLE_RATE;
        float att = (i < attackSamples)
                    ? static_cast<float>(i) / attackSamples
                    : 1.0f;
        float env = att * std::exp(-decay * t);
        float sig = std::sin(2.0f * static_cast<float>(M_PI) * freqHz * t);
        buf[i] = static_cast<int16_t>(env * sig * volume * 32767.0f);
    }
    return buf;
}

std::vector<int16_t> SoundManager::makeChime(float durationSec,
                                              float freq1Hz, float freq2Hz,
                                              float volume) {
    int n = static_cast<int>(SAMPLE_RATE * durationSec);
    std::vector<int16_t> buf(n);
    for (int i = 0; i < n; i++) {
        float t  = static_cast<float>(i) / SAMPLE_RATE;
        float e1 = std::exp(-6.0f * t);
        float e2 = std::exp(-4.0f * t);
        float sig = e1 * std::sin(2.0f * static_cast<float>(M_PI) * freq1Hz * t)
                  + e2 * std::sin(2.0f * static_cast<float>(M_PI) * freq2Hz * t);
        buf[i] = static_cast<int16_t>(sig * 0.5f * volume * 32767.0f);
    }
    return buf;
}

std::vector<int16_t> SoundManager::makeArpeggio(const std::vector<float>& freqs,
                                                 float noteLen, float volume) {
    int samplesPerNote = static_cast<int>(SAMPLE_RATE * noteLen);
    std::vector<int16_t> buf;
    buf.reserve(freqs.size() * samplesPerNote);
    for (float freq : freqs) {
        for (int i = 0; i < samplesPerNote; i++) {
            float t   = static_cast<float>(i) / SAMPLE_RATE;
            float env = std::exp(-5.0f * t / noteLen);
            float sig = std::sin(2.0f * static_cast<float>(M_PI) * freq * t);
            buf.push_back(static_cast<int16_t>(env * sig * volume * 32767.0f));
        }
    }
    return buf;
}

// ─── constructor ──────────────────────────────────────────────────────────────

SoundManager::SoundManager() {
    // Build PCM buffers
    moveBuffer    = makeMono16(makeClick(0.12f, 800.0f, 22.0f, 0.65f));

    {
        auto base = makeThud(0.20f, 260.0f, 12.0f, 0.50f);
        auto hi   = makeClick(0.10f, 520.0f, 30.0f, 0.25f);
        std::vector<int16_t> mix(base.size());
        for (size_t i = 0; i < mix.size(); i++) {
            int sum = base[i] + (i < hi.size() ? hi[i] : 0);
            mix[i] = static_cast<int16_t>(std::clamp(sum, -32767, 32767));
        }
        captureBuffer = makeMono16(mix);
    }

    castleBuffer   = makeMono16(makeChime(0.30f, 660.0f, 880.0f, 0.55f));
    gameOverBuffer = makeMono16(makeArpeggio({440.0f, 370.0f, 311.0f, 261.0f}, 0.18f, 0.55f));

    // SFML 3: sf::Sound requires a SoundBuffer at construction — use emplace.
    moveSound.emplace(moveBuffer);
    captureSound.emplace(captureBuffer);
    castleSound.emplace(castleBuffer);
    gameOverSound.emplace(gameOverBuffer);
}

// ─── public API ───────────────────────────────────────────────────────────────

void SoundManager::playMove()     { if (moveSound)     moveSound->play(); }
void SoundManager::playCapture()  { if (captureSound)  captureSound->play(); }
void SoundManager::playCastle()   { if (castleSound)   castleSound->play(); }
void SoundManager::playGameOver() { if (gameOverSound) gameOverSound->play(); }
