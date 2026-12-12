#pragma once

#include "Player.h"
#include "Prefs.h"
#include "ProcessRunner.h"
#include "SpectrumView.h"
#include "TransformPanel.h"

#include <mammut/document.h>
#include <mammut/registry.h>
#include <mammut/sound_io.h>
#include <mammut/undo_stack.h>

#include <juce_gui_extra/juce_gui_extra.h>

#include <functional>
#include <memory>
#include <vector>

// The main window's content: spectrum view, transform tabs and the play,
// undo, load, multiply and save controls.
class MainComponent : public juce::Component,
                      public juce::FileDragAndDropTarget,
                      private juce::Timer {
public:
    MainComponent(juce::PropertiesFile& settings, std::function<void(const juce::String&)> setTitle);
    ~MainComponent() override;

    void loadFile(const juce::File& file);

    void paint(juce::Graphics& g) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress& key) override;

    bool isInterestedInFileDrag(const juce::StringArray& files) override;
    void filesDropped(const juce::StringArray& files, int x, int y) override;

private:
    // Actions.
    void play();
    void stop();
    void applyTransform(const mammut::TransformInfo& transform, mammut::ParameterValues values, bool redo);
    void loadAndMultiply(const juce::File& file);
    void save(const juce::File& file);
    void saveAs();
    void browseForLoad();
    void browseForMultiply();
    void setUndoPosition(int position);
    void showAbout();
    void showPrefs();
    void showHelp();
    void showError(const juce::String& message);

    void documentChanged();
    void updateUndoControls();
    void updateEnablement();
    void addRecentFile(juce::ComboBox& box, const juce::File& file, const char* key);
    void loadRecentFiles(juce::ComboBox& box, const char* key);

    void timerCallback() override;
    void animate(juce::uint32 now);

    juce::PropertiesFile& settings;
    Prefs prefs;
    std::function<void(const juce::String&)> setTitle;

    mammut::Document document;
    mammut::UndoStack undo;
    ProcessRunner runner;
    Player player;
    juce::Random random;
    juce::File savedFile;
    juce::String lastLoadText, lastMultiplyText;
    mammut::MultiplyMode multiplyMode = mammut::MultiplyMode::Convolve;
    std::unique_ptr<juce::FileChooser> chooser;

    // Background pictures and their animation.
    juce::Image pictures[3];
    int currentPicture = 0;
    juce::Image firstRunHint;
    // The visible part of the picture when the camera moves.
    int picX = 15, picY = 5, picX2 = 872 - 15, picY2 = 738 - 15;
    int addvalX = 0, addvalY = 0, addvalSize = 0;
    juce::uint32 nextPictureChange = 0;
    juce::uint32 lastRepaint = 0, paintDuration = 0;
    bool wasPlaying = false;

    // Spectrum and transforms.
    SpectrumView spectrumView;
    class Tabs : public juce::TabbedComponent {
    public:
        Tabs() : TabbedComponent(juce::TabbedButtonBar::TabsAtTop) {}
        void paint(juce::Graphics&) override {}
    } tabs;
    std::vector<std::unique_ptr<juce::Component>> tabPanels;
    ZoomPanel* zoomPanel = nullptr;
    int stereoTabIndex = -1;
    juce::Label infoText{{}, "Start by loading and analyzing a soundfile"};

    // Play.
    juce::GroupComponent playGroup{{}, "Play"};
    juce::TextButton playButton{"Start"}, stopButton{"Stop"};
    juce::Slider playPosition;

    // Undo/Redo.
    juce::GroupComponent undoGroup{{}, "Undo/Redo"};
    juce::Slider undoIncDec, undoSlider;

    // Misc.
    juce::GroupComponent miscGroup{{}, "Misc"};
    juce::TextButton aboutButton{"About"}, prefsButton{"Prefs"};
    juce::HyperlinkButton helpLink{"Help", juce::URL()};

    // Load & Analyze.
    juce::GroupComponent loadGroup{{}, "Load & Analyze"};
    juce::Label doublingLabel{{}, "Duration Doubling"};
    juce::Slider doublingSlider;
    juce::TextButton reloadButton{"reload"}, loadBrowseButton{"browse"};
    juce::ComboBox loadBox;

    // Load & Multiply.
    juce::GroupComponent multiplyGroup{{}, "Load & Multiply"};
    juce::TextButton convolveButton{"Convolve"}, correlateButton{"Correlate"}, funButton{"Fun"},
        abButton{"A^B"}, phaseAmpButton{"Phase/Amp"};
    juce::TextButton reloadMultiplyButton{"reload"}, multiplyBrowseButton{"browse"};
    juce::ComboBox multiplyBox;

    // Save.
    juce::GroupComponent saveGroup{{}, "Save"};
    juce::TextButton saveButton{"Save"}, saveAsButton{"Save As"};
    juce::ToggleButton normalizeButton{"normalize"};

    juce::TooltipWindow tooltipWindow{this};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};
