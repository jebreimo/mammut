#pragma once

#include <juce_data_structures/juce_data_structures.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

// User preferences, stored in the application's properties file.
struct Prefs {
    explicit Prefs(juce::PropertiesFile& file);

    bool startupSound() const;
    bool backgroundPicture() const;
    bool animation() const;
    bool movingCamera() const;
    bool loop() const;
    bool firstRun() const;
    void setFirstRun(bool value);

    juce::PropertiesFile& file;
};

// The preferences dialog content.
class PrefsComponent : public juce::Component {
public:
    PrefsComponent(Prefs& prefs, std::function<void()> onChange, std::function<void()> onAudioSettings);
    void resized() override;

private:
    void addToggle(juce::ToggleButton& button, const char* key, bool value);

    Prefs& prefs;
    std::function<void()> onChange;
    juce::ToggleButton startupSound{"Startup Sound"};
    juce::ToggleButton backgroundPicture{"Background Picture"};
    juce::ToggleButton animation{"Animation"};
    juce::ToggleButton movingCamera{"Moving Camera"};
    juce::ToggleButton loop{"Loop playing"};
    juce::TextButton audioSettings{"Audio Settings"};
};
