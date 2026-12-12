#include "Prefs.h"

// The keys of the original program, so existing preferences are kept.
namespace keys {
constexpr auto startupSound = "Startup_Sound";
constexpr auto backgroundPicture = "Background_Picture";
constexpr auto animation = "Animation";
constexpr auto movingCamera = "Moving_Camera";
constexpr auto loop = "Loop_playing";
constexpr auto firstRun = "firstrun";
}

Prefs::Prefs(juce::PropertiesFile& propertiesFile) : file(propertiesFile) {}

bool Prefs::startupSound() const { return file.getBoolValue(keys::startupSound, true); }
bool Prefs::backgroundPicture() const { return file.getBoolValue(keys::backgroundPicture, true); }
bool Prefs::animation() const { return file.getBoolValue(keys::animation, true); }
// Off by default since 0.60: it could stall the program.
bool Prefs::movingCamera() const { return file.getBoolValue(keys::movingCamera, false); }
bool Prefs::loop() const { return file.getBoolValue(keys::loop, true); }
bool Prefs::firstRun() const { return file.getBoolValue(keys::firstRun, true); }
void Prefs::setFirstRun(bool value) { file.setValue(keys::firstRun, value); }

PrefsComponent::PrefsComponent(Prefs& preferences, std::function<void()> changed,
                               std::function<void()> onAudioSettings)
    : prefs(preferences), onChange(std::move(changed))
{
    addToggle(startupSound, keys::startupSound, preferences.startupSound());
    addToggle(backgroundPicture, keys::backgroundPicture, preferences.backgroundPicture());
    addToggle(animation, keys::animation, preferences.animation());
    addToggle(movingCamera, keys::movingCamera, preferences.movingCamera());
    addToggle(loop, keys::loop, preferences.loop());

    audioSettings.onClick = std::move(onAudioSettings);
    addAndMakeVisible(audioSettings);

    setSize(240, 220);
}

void PrefsComponent::addToggle(juce::ToggleButton& button, const char* key, bool value)
{
    button.setToggleState(value, juce::dontSendNotification);
    button.setColour(juce::ToggleButton::textColourId, juce::Colours::white);
    button.onClick = [this, &button, key] {
        prefs.file.setValue(key, button.getToggleState());
        if (onChange)
            onChange();
    };
    addAndMakeVisible(button);
}

void PrefsComponent::resized()
{
    auto area = getLocalBounds().reduced(16);
    for (auto* b : {&startupSound, &backgroundPicture, &animation, &movingCamera, &loop})
        b->setBounds(area.removeFromTop(28));
    area.removeFromTop(8);
    audioSettings.setBounds(area.removeFromTop(28));
}
