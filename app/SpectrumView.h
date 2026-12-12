#pragma once

#include <mammut/document.h>

#include <juce_gui_basics/juce_gui_basics.h>

// Draws the amplitude spectrum of a document over the background, with a
// frequency scale. Zoom shows a tenth of the spectrum, starting at a
// multiple of 1 kHz.
class SpectrumView : public juce::Component {
public:
    SpectrumView();

    // Shows `doc` (nullptr for none) and renders it. Call again after the
    // document has changed. The document is read only during update(),
    // setZoomed() and the scroll functions, never while painting, so it may
    // be modified on another thread in between.
    void update(const mammut::Document* doc);

    bool isZoomed() const { return zoomed; }
    void setZoomed(bool shouldZoom);
    void scrollLeft();
    void scrollRight();

    void paint(juce::Graphics& g) override;
    void resized() override;

    // Height of the graph area, as in the original.
    static constexpr int kGraphHeight = 400;

private:
    void render();
    void drawScale(juce::Graphics& g);

    int channels = 0;
    int sampleRate = 44100;
    long size = 0;
    const mammut::Document* document = nullptr;

    bool zoomed = false;
    int zoomStartKHz = 0;
    juce::Image image;
};
