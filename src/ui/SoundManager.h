#pragma once

#include <SFML/Audio.hpp>
#include <optional>
#include <vector>
#include <cstdint>

// Generates and plays short procedural sounds without any external audio files.
// All samples are synthesised as 16-bit signed PCM at 44100 Hz.
class SoundManager {
public:
    SoundManager();

    void playMove();
    void playCapture();
    void playCastle();
    void playGameOver();

private:
    static constexpr unsigned SAMPLE_RATE = 44100;

    sf::SoundBuffer moveBuffer;
    sf::SoundBuffer captureBuffer;
    sf::SoundBuffer castleBuffer;
    sf::SoundBuffer gameOverBuffer;

    // sf::Sound requires a SoundBuffer in its constructor (SFML 3).
    // Use optional so we can construct them after the buffers are ready.
    std::optional<sf::Sound> moveSound;
    std::optional<sf::Sound> captureSound;
    std::optional<sf::Sound> castleSound;
    std::optional<sf::Sound> gameOverSound;

    static sf::SoundBuffer makeMono16(const std::vector<int16_t>& samples);

    static std::vector<int16_t> makeClick(float durationSec, float freqHz,
                                          float decay = 18.0f, float volume = 0.7f);
    static std::vector<int16_t> makeThud(float durationSec, float freqHz,
                                         float decay = 10.0f, float volume = 0.6f);
    static std::vector<int16_t> makeChime(float durationSec,
                                          float freq1Hz, float freq2Hz,
                                          float volume = 0.5f);
    static std::vector<int16_t> makeArpeggio(const std::vector<float>& freqs,
                                             float noteLen, float volume = 0.5f);
};
