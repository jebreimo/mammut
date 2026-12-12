#pragma once

#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_utils/juce_audio_utils.h>

#include <atomic>
#include <memory>
#include <vector>

// Plays resynthesized sound and the startup sound through the audio device.
// All methods are called on the message thread.
class Player : private juce::ChangeListener {
public:
    explicit Player(juce::PropertiesFile& settings);
    ~Player() override;

    // Starts playing `channels` (one buffer per channel) at `sampleRate`.
    void play(std::vector<std::vector<float>> channels, double sampleRate, float normalizeGain);
    void playStartupSound(const void* oggData, size_t size);
    void stop();

    bool isPlaying() const;
    bool isPlayingSound() const { return isPlaying() && !playingStartupSound; }

    // Position in the current sound, 0-1.
    double getPosition() const;
    void setPosition(double fraction);

    void setLooping(bool shouldLoop);
    void setNormalize(bool shouldNormalize);

    void showAudioSettings(juce::Component* parent);

private:
    void changeListenerCallback(juce::ChangeBroadcaster*) override;
    void updateGain();

    juce::PropertiesFile& settings;
    juce::AudioDeviceManager deviceManager;
    juce::AudioSourcePlayer sourcePlayer;
    juce::AudioTransportSource transport;

    juce::AudioBuffer<float> buffer;
    std::unique_ptr<juce::MemoryAudioSource> memorySource;
    std::unique_ptr<juce::AudioFormatReaderSource> startupSource;

    bool playingStartupSound = false;
    bool looping = true;
    bool normalize = false;
    float normalizeGain = 1.0f;
};
