#include "MainComponent.h"

#include "BinaryData.h"

#include <mammut/error.h>
#include <mammut/progress.h>

namespace {

constexpr auto kRecentLoadKey = "recentFiles";
constexpr auto kRecentMultiplyKey = "recentMultiplyFiles";
constexpr int kMaxRecentFiles = 20;

const juce::String kFileFilter = "*.wav;*.aif;*.aiff;*.flac;*.ogg;*.opus;*.mp3;*.au;*.snd;*.caf;*.w64;*.raw";

juce::Image loadImage(const char* data, int size)
{
    return juce::ImageCache::getFromMemory(data, size);
}

void styleGroup(juce::GroupComponent& group)
{
    group.setColour(juce::GroupComponent::outlineColourId, juce::Colour(0xb2000000));
    group.setColour(juce::GroupComponent::textColourId, juce::Colours::black);
}

void styleIncDec(juce::Slider& slider)
{
    slider.setSliderStyle(juce::Slider::IncDecButtons);
    slider.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0x37ffffff));
}

}

MainComponent::MainComponent(juce::PropertiesFile& propertiesFile,
                             std::function<void(const juce::String&)> titleSetter)
    : settings(propertiesFile), prefs(propertiesFile), setTitle(std::move(titleSetter)), player(propertiesFile)
{
    pictures[0] = loadImage(BinaryData::mammut_zerlegen3_jpg, BinaryData::mammut_zerlegen3_jpgSize);
    pictures[1] = loadImage(BinaryData::mammut_zerlegen2_jpg, BinaryData::mammut_zerlegen2_jpgSize);
    pictures[2] = loadImage(BinaryData::mammut_zerlegen4_jpg, BinaryData::mammut_zerlegen4_jpgSize);
    firstRunHint = loadImage(BinaryData::first_run_hint_png, BinaryData::first_run_hint_pngSize);

    // Spectrum.
    addAndMakeVisible(spectrumView);
    infoText.setFont(juce::FontOptions(55.9f));
    infoText.setColour(juce::Label::textColourId, juce::Colour(0x72000000));
    infoText.setInterceptsMouseClicks(false, false);
    addAndMakeVisible(infoText);

    // Transform tabs, in the order and colours of the original.
    auto applyFn = [this](const mammut::TransformInfo& t, mammut::ParameterValues v, bool redo) {
        applyTransform(t, std::move(v), redo);
    };
    struct TabSpec {
        const char* title;
        std::vector<const char*> ids;
        juce::uint32 colour;
    };
    const TabSpec specs[] = {
        {"Stretch", {"stretch"}, 0x3bf8f4c6},
        {"Wobble", {"wobble"}, 0x95e0cce6},
        {"Multiply Phase", {"multiply-phase"}, 0x6aa9e2d8},
        {"Derivate Amp", {"derivate-amp"}, 0x65fb95ca},
        {"Filter", {"filter"}, 0xb2e6c3c3},
        {"Invert", {"invert"}, 0x617ae7e4},
        {"Threshold", {"threshold"}, 0x70f7f1f7},
        {"Spectrum Shift", {"spectrum-shift"}, 0x7dc5e3f9},
        {"Block Swap", {"block-swap"}, 0x499affee},
        {"Mirror", {"mirror"}, 0x91d9daff},
        {"Keep Peaks", {"keep-peaks"}, 0x84f7e1e1},
        {"Amplitude->Phase", {"amplitude-phase"}, 0x82e5f8e3},
        {"Gain", {"gain"}, 0x6ef1f2d1},
        {"CombSplit", {"comb-split"}, 0x7bc4ffef},
        {"Split Real/Imag", {"split-real-imag"}, 0x98d6d5ea},
        {"Stereo", {"phase-swap", "crossover"}, 0xa3d3d3d3},
    };
    for (const auto& spec : specs) {
        std::vector<const mammut::TransformInfo*> infos;
        for (const auto* id : spec.ids) {
            const auto* info = mammut::find_transform(id);
            jassert(info != nullptr);
            infos.push_back(info);
        }
        if (spec.ids.size() > 1)
            stereoTabIndex = tabs.getNumTabs();
        tabPanels.push_back(std::make_unique<TransformPanel>(spec.title, infos, applyFn));
        tabs.addTab(spec.title, juce::Colour(spec.colour), tabPanels.back().get(), false);
    }
    auto zoom = std::make_unique<ZoomPanel>();
    zoomPanel = zoom.get();
    zoomPanel->onZoom = [this](bool on) { spectrumView.setZoomed(on); };
    zoomPanel->onLeft = [this] { spectrumView.scrollLeft(); };
    zoomPanel->onRight = [this] { spectrumView.scrollRight(); };
    tabs.addTab("Zoom", juce::Colour(0xb0f5f5dc), zoom.get(), false);
    tabPanels.push_back(std::move(zoom));
    tabs.setTabBarDepth(20);
    tabs.setOutline(0);
    tabs.setIndent(0);
    addAndMakeVisible(tabs);

    // Play.
    for (auto* g : {&playGroup, &undoGroup, &miscGroup, &loadGroup, &multiplyGroup, &saveGroup}) {
        styleGroup(*g);
        addAndMakeVisible(*g);
    }
    playButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0x5cabba2a));
    playButton.onClick = [this] { play(); };
    addAndMakeVisible(playButton);
    stopButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0x5cabba2a));
    stopButton.onClick = [this] { stop(); };
    addAndMakeVisible(stopButton);
    playPosition.setSliderStyle(juce::Slider::LinearBar);
    playPosition.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    playPosition.setRange(0, 256, 1);
    playPosition.setColour(juce::Slider::trackColourId, juce::Colour(0x58000000));
    playPosition.onValueChange = [this] { player.setPosition(playPosition.getValue() / 256.0); };
    addAndMakeVisible(playPosition);

    // Undo/Redo.
    styleIncDec(undoIncDec);
    undoIncDec.setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
    undoIncDec.onValueChange = [this] { setUndoPosition((int)undoIncDec.getValue()); };
    addAndMakeVisible(undoIncDec);
    undoSlider.setSliderStyle(juce::Slider::LinearBar);
    undoSlider.setColour(juce::Slider::trackColourId, juce::Colour(0x5c8d8f92));
    undoSlider.onValueChange = [this] { setUndoPosition((int)undoSlider.getValue()); };
    addAndMakeVisible(undoSlider);

    // Misc.
    for (auto* b : {&aboutButton, &prefsButton})
        b->setColour(juce::TextButton::buttonColourId, juce::Colour(0x1fbbbbff));
    aboutButton.onClick = [this] { showAbout(); };
    prefsButton.onClick = [this] { showPrefs(); };
    helpLink.onClick = [this] { showHelp(); };
    helpLink.setTooltip("Open the Mammut manual");
    addAndMakeVisible(aboutButton);
    addAndMakeVisible(prefsButton);
    addAndMakeVisible(helpLink);

    // Load & Analyze.
    addAndMakeVisible(doublingLabel);
    styleIncDec(doublingSlider);
    doublingSlider.setRange(0, 4, 1);
    doublingSlider.setTextBoxStyle(juce::Slider::TextBoxLeft, false, 40, 20);
    doublingSlider.setTooltip(
        "You may select a number of duration doublings in order to zero-pad your sound to "
        "progressively higher powers of 2. This may be useful to increase the duration of "
        "silence at the end of a sound. Some transforms may insert interesting sound in this "
        "region. You will have to run a new analysis after this value has been changed. "
        "CAREFUL! A duration doubling of 3 means that your sound will get 8 times longer. "
        "Processing time will increase even more.");
    addAndMakeVisible(doublingSlider);
    reloadButton.onClick = [this] {
        if (loadBox.getText().isEmpty())
            browseForLoad();
        else
            loadFile(juce::File(loadBox.getText()));
    };
    loadBrowseButton.onClick = [this] { browseForLoad(); };
    addAndMakeVisible(reloadButton);
    addAndMakeVisible(loadBrowseButton);
    loadBox.setEditableText(true);
    loadBox.setTextWhenNothingSelected("(choose a soundfile)");
    loadBox.setColour(juce::ComboBox::backgroundColourId, juce::Colour(0x47422222));
    loadBox.onChange = [this] {
        auto text = loadBox.getText();
        if (text.isNotEmpty() && text != lastLoadText)
            loadFile(juce::File(text));
    };
    loadRecentFiles(loadBox, kRecentLoadKey);
    addAndMakeVisible(loadBox);

    // Load & Multiply.
    struct ModeButton {
        juce::TextButton* button;
        mammut::MultiplyMode mode;
        const char* tooltip;
    };
    const ModeButton modes[] = {
        {&convolveButton, mammut::MultiplyMode::Convolve,
         "Will complex-multiply with the spectrum of the reversed sound. Use this for standard, "
         "high-quality convolution with eg. a room response."},
        {&correlateButton, mammut::MultiplyMode::Correlate,
         "Correlate. Will simply complex-multiply two spectra, giving the correlation."},
        {&funButton, mammut::MultiplyMode::Fun,
         "Fun. Simple complex multiplication, with intended programming \"errors\" (sign "
         "reversals and coefficient swaps)."},
        {&abButton, mammut::MultiplyMode::AToTheB, "A^B. Raise spectrum A to the power of spectrum B. Useless (?)"},
        {&phaseAmpButton, mammut::MultiplyMode::PhaseAmp,
         "Phase/Amp. Keeps the amplitudes of this sound and takes the phases of the loaded one."},
    };
    for (const auto& m : modes) {
        m.button->setClickingTogglesState(true);
        m.button->setRadioGroupId(23456);
        m.button->setTooltip(m.tooltip);
        m.button->setColour(juce::TextButton::buttonColourId, juce::Colour(0x4bd8530a));
        m.button->setColour(juce::TextButton::buttonOnColourId, juce::Colour(0x8284ff44));
        auto mode = m.mode;
        m.button->onClick = [this, mode] { multiplyMode = mode; };
        addAndMakeVisible(*m.button);
    }
    convolveButton.setConnectedEdges(juce::Button::ConnectedOnRight);
    for (auto* b : {&correlateButton, &funButton, &abButton})
        b->setConnectedEdges(juce::Button::ConnectedOnLeft | juce::Button::ConnectedOnRight);
    phaseAmpButton.setConnectedEdges(juce::Button::ConnectedOnLeft);
    convolveButton.setToggleState(true, juce::dontSendNotification);

    reloadMultiplyButton.onClick = [this] {
        if (multiplyBox.getText().isNotEmpty())
            loadAndMultiply(juce::File(multiplyBox.getText()));
    };
    multiplyBrowseButton.onClick = [this] { browseForMultiply(); };
    addAndMakeVisible(reloadMultiplyButton);
    addAndMakeVisible(multiplyBrowseButton);
    multiplyBox.setEditableText(true);
    multiplyBox.setTextWhenNothingSelected("(choose a soundfile)");
    multiplyBox.setColour(juce::ComboBox::backgroundColourId, juce::Colour(0x47422222));
    multiplyBox.onChange = [this] {
        auto text = multiplyBox.getText();
        if (text.isNotEmpty() && text != lastMultiplyText)
            loadAndMultiply(juce::File(text));
    };
    loadRecentFiles(multiplyBox, kRecentMultiplyKey);
    addAndMakeVisible(multiplyBox);

    // Save.
    saveButton.onClick = [this] {
        if (savedFile == juce::File())
            saveAs();
        else
            save(savedFile);
    };
    saveAsButton.onClick = [this] { saveAs(); };
    normalizeButton.setTooltip("Also works when playing");
    normalizeButton.onClick = [this] { player.setNormalize(normalizeButton.getToggleState()); };
    addAndMakeVisible(saveButton);
    addAndMakeVisible(saveAsButton);
    addAndMakeVisible(normalizeButton);

    setWantsKeyboardFocus(true);
    setSize(855, 737);
    updateUndoControls();
    updateEnablement();
    documentChanged();

    if (prefs.startupSound())
        player.playStartupSound(BinaryData::startup_sound_ogg, BinaryData::startup_sound_oggSize);

    startTimer(20);
}

MainComponent::~MainComponent()
{
    stopTimer();
    player.stop();
}

//==============================================================================
// Layout and painting

void MainComponent::resized()
{
    spectrumView.setBounds(0, 0, getWidth(), 456);
    infoText.setBounds(32, 216, 800, 64);
    tabs.setBounds(7, 450, 848, 136);

    playGroup.setBounds(9, 587, 424, 64);
    playButton.setBounds(17, 603, 71, 40);
    stopButton.setBounds(87, 604, 71, 40);
    playPosition.setBounds(168, 612, 256, 24);

    undoGroup.setBounds(433, 587, 216, 64);
    undoIncDec.setBounds(449, 611, 56, 24);
    undoSlider.setBounds(513, 611, 120, 24);

    miscGroup.setBounds(649, 587, 200, 64);
    aboutButton.setBounds(664, 604, 80, 22);
    prefsButton.setBounds(752, 604, 80, 22);
    helpLink.setBounds(656, 626, 184, 20);

    loadGroup.setBounds(9, 651, 368, 80);
    doublingLabel.setBounds(17, 667, 136, 24);
    doublingSlider.setBounds(153, 667, 148, 24);
    reloadButton.setBounds(305, 667, 64, 24);
    loadBox.setBounds(17, 699, 280, 24);
    loadBrowseButton.setBounds(305, 699, 64, 24);

    multiplyGroup.setBounds(377, 651, 368, 80);
    convolveButton.setBounds(385, 667, 62, 24);
    correlateButton.setBounds(447, 667, 62, 24);
    funButton.setBounds(509, 667, 40, 24);
    abButton.setBounds(549, 667, 40, 24);
    phaseAmpButton.setBounds(589, 667, 76, 24);
    reloadMultiplyButton.setBounds(673, 667, 64, 24);
    multiplyBox.setBounds(385, 699, 280, 24);
    multiplyBrowseButton.setBounds(673, 699, 64, 24);

    saveGroup.setBounds(745, 651, 104, 80);
    saveButton.setBounds(761, 667, 72, 20);
    saveAsButton.setBounds(761, 687, 72, 21);
    normalizeButton.setBounds(758, 707, 88, 22);
}

void MainComponent::paint(juce::Graphics& g)
{
    auto start = juce::Time::getMillisecondCounter();

    g.fillAll(juce::Colour(0xffddf1ee));

    g.setGradientFill(juce::ColourGradient(juce::Colours::red, 50.0f, 50.0f, juce::Colours::green, 744.0f,
                                           576.0f, false));
    g.fillRoundedRectangle(0.0f, 448.0f, 960.0f, 384.0f, 21.5f);

    g.setGradientFill(juce::ColourGradient(juce::Colour(0x7bf98f33), 664.0f, 40.0f, juce::Colour(0xd78c8c8c),
                                           720.0f, 560.0f, false));
    g.fillRect(-8, -24, 976, 864);

    g.setGradientFill(juce::ColourGradient(juce::Colour(0x219d2323), 16.0f, 736.0f, juce::Colour(0x5f0f1615),
                                           696.0f, 752.0f, true));
    g.fillRoundedRectangle(0.0f, 584.0f, 960.0f, 304.0f, 21.5f);

    if (document.empty() && prefs.firstRun()) {
        g.setOpacity(1.0f);
        g.drawImage(firstRunHint, -8, 640, 384, 104, 0, 0, firstRunHint.getWidth(), firstRunHint.getHeight());
    }

    if (prefs.backgroundPicture()) {
        g.setImageResamplingQuality(juce::Graphics::lowResamplingQuality);
        g.setOpacity(0.27f);
        const auto& picture = pictures[currentPicture];
        if (prefs.movingCamera())
            g.drawImage(picture, 0, 0, 872, 738, picX, picY, picX2 - picX, picY2 - picY);
        else
            g.drawImageAt(picture, 0, 0);
    }

    lastRepaint = juce::Time::getMillisecondCounter();
    paintDuration = lastRepaint - start;
}

//==============================================================================
// Timer: play position and background animation

void MainComponent::timerCallback()
{
    auto now = juce::Time::getMillisecondCounter();
    // Don't let the animation stall the computer.
    if (now - lastRepaint < 10 || now - lastRepaint < paintDuration)
        return;

    if (player.isPlayingSound()) {
        playPosition.setValue(player.getPosition() * 256.0, juce::dontSendNotification);
        wasPlaying = true;
    } else if (wasPlaying) {
        playPosition.setValue(0.0, juce::dontSendNotification);
        wasPlaying = false;
    }

    animate(now);
}

void MainComponent::animate(juce::uint32 now)
{
    if (runner.isBusy() || !prefs.backgroundPicture())
        return;

    bool mustPaint = false;

    if (prefs.movingCamera()) {
        // A random walk of the visible part of the picture.
        constexpr int MAXADDVAL = 12;
        constexpr int CORVAL = 1;
        addvalX = juce::jlimit(-MAXADDVAL, MAXADDVAL, addvalX + random.nextInt(3) - 1);
        addvalY = juce::jlimit(-MAXADDVAL, MAXADDVAL, addvalY + random.nextInt(3) - 1);
        addvalSize = juce::jlimit(-MAXADDVAL, MAXADDVAL, addvalSize + random.nextInt(3) - 1);

        int newX = picX + addvalX;
        int newY = picY + addvalY;
        if (newX < 0) { addvalSize += CORVAL; newY -= newX; newX = 0; addvalX += CORVAL; }
        if (newX > 350) { addvalSize -= CORVAL; newY += 350 - newX; newX = 350; addvalX -= CORVAL; }
        if (newY < 0) { newY = 0; addvalY += CORVAL; }
        if (newY > 350) { newY = 350; addvalY -= CORVAL; }

        int newX2 = picX2 + addvalSize;
        int newY2 = picY2 + addvalSize;
        if (newX2 >= 872) { newX2 -= addvalSize; newY2 -= addvalSize; }
        if (newY2 >= 738) { newX2 -= addvalSize; newY2 -= addvalSize; }
        if (newX2 <= 400) { newX2 += addvalSize; newY2 += addvalSize; }
        if (newY2 <= 400) { newX2 += addvalSize; newY2 += addvalSize; }
        if (newX2 < 872 && newX2 > 400 && newY2 < 738 && newY2 > 400) {
            picX2 = newX2;
            picY2 = newY2;
        } else {
            addvalSize = 0;
        }
        picX = newX;
        picY = newY;
        // Keep the source rectangle valid.
        picX2 = std::max(picX2, picX + 1);
        picY2 = std::max(picY2, picY + 1);
        mustPaint = true;
    }

    if (prefs.animation() && now >= nextPictureChange) {
        int next = random.nextInt(3);
        while (next == currentPicture)
            next = random.nextInt(3);
        currentPicture = next;
        mustPaint = true;
        nextPictureChange = now + 300 + (juce::uint32)random.nextInt(300);
    }

    if (mustPaint)
        repaint();
}

//==============================================================================
// Keyboard and drag & drop

bool MainComponent::keyPressed(const juce::KeyPress& key)
{
    auto c = key.getTextCharacter();
    if (c == '<' || c == ',') {
        spectrumView.scrollLeft();
    } else if (c == '>' || c == '.') {
        spectrumView.scrollRight();
    } else if (c == '+' || c == '-') {
        spectrumView.setZoomed(!spectrumView.isZoomed());
        zoomPanel->setZoomed(spectrumView.isZoomed());
    } else if (key == juce::KeyPress::spaceKey) {
        if (player.isPlaying())
            stop();
        else
            play();
    } else {
        return false;
    }
    return true;
}

bool MainComponent::isInterestedInFileDrag(const juce::StringArray& files)
{
    return files.size() == 1;
}

void MainComponent::filesDropped(const juce::StringArray& files, int, int)
{
    loadFile(juce::File(files[0]));
}

//==============================================================================
// Actions

void MainComponent::showError(const juce::String& message)
{
    juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, "Mammut", message, {}, this);
}

void MainComponent::play()
{
    if (document.empty() || runner.isBusy())
        return;
    player.stop();
    auto result = std::make_shared<std::vector<std::vector<float>>>();
    const auto* doc = &document;
    runner.run("Preparing playback...",
               [doc, result](mammut::Progress& progress) { *result = mammut::resynthesize(*doc, progress); },
               [this, result](const juce::String& error) {
                   if (error.isNotEmpty())
                       return showError(error);
                   float gain = mammut::normalize_gain(*result);
                   player.setLooping(prefs.loop());
                   player.setNormalize(normalizeButton.getToggleState());
                   player.play(std::move(*result), document.sample_rate(), gain);
               });
}

void MainComponent::stop()
{
    player.stop();
}

void MainComponent::loadFile(const juce::File& file)
{
    if (runner.isBusy())
        return;
    player.stop();
    prefs.setFirstRun(false);

    auto path = std::filesystem::path(file.getFullPathName().toStdString());
    int doublings = (int)doublingSlider.getValue();
    auto result = std::make_shared<mammut::Document>();
    runner.run("Loading and analyzing...",
               [path, doublings, result](mammut::Progress& progress) {
                   *result = mammut::analyze(path, mammut::AnalysisSettings{doublings}, progress);
               },
               [this, file, result](const juce::String& error) {
                   if (error.isNotEmpty()) {
                       loadBox.setText(lastLoadText, juce::dontSendNotification);
                       return showError(error + " (" + file.getFullPathName() + ")");
                   }
                   document = std::move(*result);
                   undo.clear();
                   savedFile = juce::File();
                   lastLoadText = file.getFullPathName();
                   addRecentFile(loadBox, file, kRecentLoadKey);
                   setTitle("Mammut - " + file.getFileName());
                   documentChanged();
                   updateUndoControls();
                   updateEnablement();
               });
}

void MainComponent::applyTransform(const mammut::TransformInfo& transform, mammut::ParameterValues values, bool redo)
{
    if (document.empty() || runner.isBusy())
        return;
    if (transform.stereo_only && document.channels() != 2)
        return showError(transform.name + " works on stereo files only.");

    const bool resume = player.isPlayingSound();
    player.stop();

    const bool changesDocument = !transform.writes_files;
    try {
        if (changesDocument) {
            if (redo && undo.can_undo()) {
                // "Redo it!": the same as Undo followed by "Do it!".
                undo.undo(document);
                undo.push(document);
            } else {
                undo.push(document);
            }
        }
    } catch (const mammut::Error& e) {
        return showError(e.what());
    }

    auto* doc = &document;
    const auto* info = &transform;
    const auto seed = (std::uint64_t)random.nextInt64();
    const bool normalize = normalizeButton.getToggleState();
    runner.run(transform.name + "...",
               [doc, info, params = std::move(values), seed, normalize](mammut::Progress& progress) {
                   mammut::TransformContext context{progress, seed, normalize};
                   info->apply(*doc, params, context);
               },
               [this, changesDocument, resume](const juce::String& error) {
                   if (error.isNotEmpty()) {
                       if (changesDocument)
                           undo.discard_last();
                       showError(error);
                   }
                   documentChanged();
                   updateUndoControls();
                   if (resume && error.isEmpty())
                       play();
               });
}

void MainComponent::loadAndMultiply(const juce::File& file)
{
    if (document.empty() || runner.isBusy())
        return;
    player.stop();
    try {
        undo.push(document);
    } catch (const mammut::Error& e) {
        return showError(e.what());
    }

    auto* doc = &document;
    auto path = std::filesystem::path(file.getFullPathName().toStdString());
    auto mode = multiplyMode;
    runner.run("Loading and multiplying...",
               [doc, path, mode](mammut::Progress& progress) { mammut::load_and_multiply(*doc, path, mode, progress); },
               [this, file](const juce::String& error) {
                   if (error.isNotEmpty()) {
                       undo.discard_last();
                       multiplyBox.setText(lastMultiplyText, juce::dontSendNotification);
                       return showError(error + " (" + file.getFullPathName() + ")");
                   }
                   lastMultiplyText = file.getFullPathName();
                   addRecentFile(multiplyBox, file, kRecentMultiplyKey);
                   documentChanged();
                   updateUndoControls();
               });
}

void MainComponent::save(const juce::File& file)
{
    if (document.empty() || runner.isBusy())
        return;
    player.stop();
    const auto* doc = &document;
    auto path = std::filesystem::path(file.getFullPathName().toStdString());
    mammut::SaveSettings saveSettings{normalizeButton.getToggleState()};
    runner.run("Saving...",
               [doc, path, saveSettings](mammut::Progress& progress) {
                   mammut::save(*doc, path, saveSettings, progress);
               },
               [this, file, path](const juce::String& error) {
                   if (error.isNotEmpty())
                       return showError(error + " (" + file.getFullPathName() + ")");
                   savedFile = file;
                   document.set_path(path);
                   setTitle("Mammut - " + file.getFileName());
               });
}

void MainComponent::saveAs()
{
    if (document.empty())
        return;
    auto start = savedFile != juce::File() ? savedFile : juce::File(lastLoadText).getParentDirectory();
    chooser = std::make_unique<juce::FileChooser>("Please choose file to save...", start, kFileFilter);
    chooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles |
                             juce::FileBrowserComponent::warnAboutOverwriting,
                         [this](const juce::FileChooser& fc) {
                             auto file = fc.getResult();
                             if (file != juce::File())
                                 save(file);
                         });
}

void MainComponent::browseForLoad()
{
    chooser = std::make_unique<juce::FileChooser>("Please choose file to load and analyze...",
                                                  juce::File(lastLoadText).getParentDirectory(), kFileFilter);
    chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                         [this](const juce::FileChooser& fc) {
                             auto file = fc.getResult();
                             if (file != juce::File())
                                 loadFile(file);
                         });
}

void MainComponent::browseForMultiply()
{
    if (document.empty())
        return;
    chooser = std::make_unique<juce::FileChooser>("Please choose file to load and multiply...",
                                                  juce::File(lastLoadText).getParentDirectory(), kFileFilter);
    chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                         [this](const juce::FileChooser& fc) {
                             auto file = fc.getResult();
                             if (file != juce::File())
                                 loadAndMultiply(file);
                         });
}

void MainComponent::setUndoPosition(int position)
{
    if (runner.isBusy() || position == (int)undo.undo_count())
        return;
    const bool resume = player.isPlayingSound();
    player.stop();
    try {
        while ((int)undo.undo_count() < position && undo.can_redo())
            undo.redo(document);
        while ((int)undo.undo_count() > position && undo.can_undo())
            undo.undo(document);
    } catch (const mammut::Error& e) {
        showError(e.what());
    }
    documentChanged();
    updateUndoControls();
    if (resume)
        play();
}

void MainComponent::showAbout()
{
    juce::String message;
    message << "V" << JUCE_APPLICATION_VERSION_STRING << ", Notam 1995-2007.\n\n"
            << "Mammut is a program for experimental\n"
            << "audio processing, using mammut FFT.\n\n"
            << "Signal processing programming by Oyvind Hammer.\n"
            << "User interface programming by Kjetil Matheussen.\n\n"
            << "Background picture painted by Zdenek Burian.\n"
            << "Animation by Kjetil Matheussen.\n\n"
            << "The slightly crushed Mammoth Scull in the program's icon\n"
            << "can be observed in real life at the Palaeontological\n"
            << "Museum, University of Oslo. (and the incident causing this\n"
            << "injury, is realistically animated in the background of the\n"
            << "program)\n\n"
            << "Mammut uses these libraries: JUCE and libsndfile.";
    juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::InfoIcon, "Mammut", message, {}, this);
}

void MainComponent::showPrefs()
{
    auto* content = new PrefsComponent(
        prefs,
        [this] {
            player.setLooping(prefs.loop());
            repaint();
        },
        [this] { player.showAudioSettings(this); });
    juce::DialogWindow::LaunchOptions options;
    options.content.setOwned(content);
    options.dialogTitle = "Preferences";
    options.componentToCentreAround = this;
    options.dialogBackgroundColour = juce::Colour(0xff404040);
    options.useNativeTitleBar = true;
    options.resizable = false;
    options.launchAsync();
}

void MainComponent::showHelp()
{
    auto file = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("mammuthelp.html");
    if (file.replaceWithData(BinaryData::mammuthelp_html, BinaryData::mammuthelp_htmlSize))
        file.startAsProcess();
    else
        showError("Could not open the manual.");
}

//==============================================================================
// State updates

void MainComponent::documentChanged()
{
    spectrumView.update(document.empty() ? nullptr : &document);
    infoText.setVisible(document.empty());
    repaint();
}

void MainComponent::updateUndoControls()
{
    const int total = (int)undo.size();
    const int position = (int)undo.undo_count();
    for (auto* slider : {&undoIncDec, &undoSlider}) {
        slider->setRange(0, std::max(total, 1), 1);
        slider->setValue(position, juce::dontSendNotification);
        slider->setEnabled(total > 0);
    }
}

void MainComponent::updateEnablement()
{
    const bool loaded = !document.empty();
    tabs.setEnabled(loaded);
    if (stereoTabIndex >= 0)
        tabs.getTabContentComponent(stereoTabIndex)->setEnabled(loaded && document.channels() == 2);
    for (auto* c : std::initializer_list<juce::Component*>{&saveButton, &saveAsButton, &reloadMultiplyButton,
                                                           &multiplyBrowseButton, &multiplyBox, &playButton})
        c->setEnabled(loaded);
}

void MainComponent::loadRecentFiles(juce::ComboBox& box, const char* key)
{
    juce::RecentlyOpenedFilesList list;
    list.restoreFromString(settings.getValue(key));
    list.removeNonExistentFiles();
    for (int i = 0; i < list.getNumFiles(); ++i)
        box.addItem(list.getFile(i).getFullPathName(), i + 1);
}

void MainComponent::addRecentFile(juce::ComboBox& box, const juce::File& file, const char* key)
{
    juce::RecentlyOpenedFilesList list;
    list.setMaxNumberOfItems(kMaxRecentFiles);
    list.restoreFromString(settings.getValue(key));
    list.addFile(file);
    settings.setValue(key, list.toString());

    box.clear(juce::dontSendNotification);
    for (int i = 0; i < list.getNumFiles(); ++i)
        box.addItem(list.getFile(i).getFullPathName(), i + 1);
    box.setText(file.getFullPathName(), juce::dontSendNotification);
}
