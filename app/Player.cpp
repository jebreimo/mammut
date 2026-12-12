#include "Player.h"

namespace {
constexpr auto kDeviceStateKey = "audiodevicemanager";
}

Player::Player(juce::PropertiesFile& propertiesFile) : settings(propertiesFile)
{
    auto state = settings.getXmlValue(kDeviceStateKey);
    auto error = deviceManager.initialise(0, 2, state.get(), true);
    if (error.isNotEmpty() || deviceManager.getCurrentAudioDevice() == nullptr) {
        juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, "Mammut",
                                               "Couldn't open an output device!\n\n" + error);
    }
    sourcePlayer.setSource(&transport);
    deviceManager.addAudioCallback(&sourcePlayer);
    deviceManager.addChangeListener(this);
}

Player::~Player()
{
    deviceManager.removeChangeListener(this);
    transport.setSource(nullptr);
    sourcePlayer.setSource(nullptr);
    deviceManager.removeAudioCallback(&sourcePlayer);
}

void Player::play(std::vector<std::vector<float>> channels, double sampleRate, float gain)
{
    stop();
    if (channels.empty() || channels.front().empty())
        return;

    // Play mono sounds in both loudspeakers.
    const int numChannels = std::max<int>(2, static_cast<int>(channels.size()));
    const int numSamples = static_cast<int>(channels.front().size());
    buffer.setSize(numChannels, numSamples);
    for (int ch = 0; ch < numChannels; ++ch) {
        const auto& source = channels[static_cast<size_t>(std::min<int>(ch, static_cast<int>(channels.size()) - 1))];
        buffer.copyFrom(ch, 0, source.data(), numSamples);
    }

    memorySource = std::make_unique<juce::MemoryAudioSource>(buffer, false, looping);
    transport.setSource(memorySource.get(), 0, nullptr, sampleRate, numChannels);
    normalizeGain = gain;
    playingStartupSound = false;
    updateGain();
    transport.setPosition(0);
    transport.start();
}

void Player::playStartupSound(const void* oggData, size_t size)
{
    juce::OggVorbisAudioFormat format;
    auto* reader = format.createReaderFor(new juce::MemoryInputStream(oggData, size, false), true);
    if (reader == nullptr)
        return;
    stop();
    auto rate = reader->sampleRate;
    startupSource = std::make_unique<juce::AudioFormatReaderSource>(reader, true);
    startupSource->setLooping(true);
    transport.setSource(startupSource.get(), 0, nullptr, rate, 2);
    playingStartupSound = true;
    updateGain();
    transport.start();
}

void Player::stop()
{
    transport.stop();
    transport.setSource(nullptr);
    memorySource.reset();
    startupSource.reset();
    playingStartupSound = false;
}

bool Player::isPlaying() const
{
    return transport.isPlaying();
}

double Player::getPosition() const
{
    auto length = transport.getLengthInSeconds();
    return length > 0 ? transport.getCurrentPosition() / length : 0.0;
}

void Player::setPosition(double fraction)
{
    if (memorySource)
        transport.setPosition(fraction * transport.getLengthInSeconds());
}

void Player::setLooping(bool shouldLoop)
{
    looping = shouldLoop;
    if (memorySource)
        memorySource->setLooping(shouldLoop);
}

void Player::setNormalize(bool shouldNormalize)
{
    normalize = shouldNormalize;
    updateGain();
}

void Player::updateGain()
{
    transport.setGain(normalize && !playingStartupSound ? normalizeGain : 1.0f);
}

void Player::showAudioSettings(juce::Component* parent)
{
    auto* selector = new juce::AudioDeviceSelectorComponent(deviceManager, 0, 0, 2, 8, false, false,
                                                            true, false);
    selector->setSize(500, 300);
    juce::DialogWindow::LaunchOptions options;
    options.content.setOwned(selector);
    options.dialogTitle = "Audio Settings";
    options.componentToCentreAround = parent;
    options.dialogBackgroundColour = juce::Colour(0xd0606090);
    options.useNativeTitleBar = true;
    options.resizable = false;
    options.launchAsync();
}

void Player::changeListenerCallback(juce::ChangeBroadcaster*)
{
    if (auto state = deviceManager.createStateXml())
        settings.setValue(kDeviceStateKey, state.get());
}
