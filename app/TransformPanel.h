#pragma once

#include <mammut/registry.h>

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <memory>
#include <vector>

// A tab with the controls for one or more transforms, built from the
// transform registry: a slider or toggle per parameter, a description and
// "Do it!", "Redo it!" and "reset" buttons.
class TransformPanel : public juce::Component {
public:
    // redo is true for "Redo it!": undo the last step, then apply.
    using ApplyFn = std::function<void(const mammut::TransformInfo&, mammut::ParameterValues, bool redo)>;

    TransformPanel(const juce::String& title, std::vector<const mammut::TransformInfo*> transforms,
                   ApplyFn apply);
    ~TransformPanel() override;

    void resized() override;

private:
    class Section;
    juce::GroupComponent group;
    std::vector<std::unique_ptr<Section>> sections;
};

// The zoom controls of the spectrum view.
class ZoomPanel : public juce::Component {
public:
    std::function<void(bool)> onZoom;
    std::function<void()> onLeft;
    std::function<void()> onRight;

    ZoomPanel();
    void setZoomed(bool zoomed);
    void resized() override;

private:
    juce::GroupComponent group;
    juce::ToggleButton zoomToggle{"Zoom"};
    juce::TextButton leftButton{"<"};
    juce::TextButton rightButton{">"};
};
