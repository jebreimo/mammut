#include "MainComponent.h"

#include <juce_gui_extra/juce_gui_extra.h>

class MainWindow : public juce::DocumentWindow {
public:
    explicit MainWindow(juce::PropertiesFile& settings)
        : DocumentWindow("Mammut", juce::Colours::lightgrey, DocumentWindow::allButtons)
    {
        setUsingNativeTitleBar(true);
        setContentOwned(new MainComponent(settings, [this](const juce::String& title) { setName(title); }), true);
        setResizable(false, false);
        centreWithSize(getWidth(), getHeight());
        setVisible(true);
    }

    MainComponent& content() { return *static_cast<MainComponent*>(getContentComponent()); }

    void closeButtonPressed() override { juce::JUCEApplication::getInstance()->systemRequestedQuit(); }
};

class MammutApplication : public juce::JUCEApplication {
public:
    const juce::String getApplicationName() override { return JUCE_APPLICATION_NAME_STRING; }
    const juce::String getApplicationVersion() override { return JUCE_APPLICATION_VERSION_STRING; }
    bool moreThanOneInstanceAllowed() override { return true; }

    void initialise(const juce::String& commandLine) override
    {
        juce::PropertiesFile::Options options;
        options.applicationName = "mammut";
        options.filenameSuffix = ".prefs";
        options.osxLibrarySubFolder = "Application Support";
        options.storageFormat = juce::PropertiesFile::storeAsXML;
        properties.setStorageParameters(options);

        juce::LookAndFeel::setDefaultLookAndFeel(&lookAndFeel);
        window = std::make_unique<MainWindow>(*properties.getUserSettings());

        auto file = commandLine.unquoted().trim();
        if (file.isNotEmpty() && !file.startsWithChar('-'))
            window->content().loadFile(juce::File::getCurrentWorkingDirectory().getChildFile(file));
    }

    void shutdown() override
    {
        window.reset();
        properties.closeFiles();
        juce::LookAndFeel::setDefaultLookAndFeel(nullptr);
    }

    void systemRequestedQuit() override { quit(); }

    void anotherInstanceStarted(const juce::String&) override {}

    void fileOpenRequest(const juce::String& file)  // macOS "Open With"
    {
        if (window)
            window->content().loadFile(juce::File(file));
    }

private:
    juce::ApplicationProperties properties;
    juce::LookAndFeel_V1 lookAndFeel;
    std::unique_ptr<MainWindow> window;
};

START_JUCE_APPLICATION(MammutApplication)
