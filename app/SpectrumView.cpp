#include "SpectrumView.h"

#include <cmath>

namespace {
constexpr int STARTX = 20;
}

SpectrumView::SpectrumView()
{
    setInterceptsMouseClicks(false, false);
}

void SpectrumView::resized()
{
    render();
}

void SpectrumView::update(const mammut::Document* doc)
{
    document = doc;
    if (doc == nullptr || doc->empty()) {
        channels = 0;
        sampleRate = 44100;
        size = 0;
        zoomStartKHz = 0;
    } else {
        channels = doc->channels();
        sampleRate = doc->sample_rate();
        size = doc->size();
        zoomStartKHz = std::min(zoomStartKHz, sampleRate / 2000);
    }
    render();
    repaint();
}

void SpectrumView::setZoomed(bool shouldZoom)
{
    if (zoomed == shouldZoom)
        return;
    zoomed = shouldZoom;
    render();
    repaint();
}

void SpectrumView::scrollLeft()
{
    if (!zoomed || zoomStartKHz == 0)
        return;
    --zoomStartKHz;
    render();
    repaint();
}

void SpectrumView::scrollRight()
{
    if (!zoomed || zoomStartKHz == sampleRate / 2000)
        return;
    ++zoomStartKHz;
    render();
    repaint();
}

void SpectrumView::paint(juce::Graphics& g)
{
    g.drawImageAt(image, 0, 0);
}

void SpectrumView::drawScale(juce::Graphics& g)
{
    const int theheight = kGraphHeight;
    const bool havefile = channels != 0;
    const int startx = havefile ? STARTX : STARTX - 10;
    const int R = sampleRate;

    g.setColour(juce::Colours::darkgrey);
    g.setFont(juce::FontOptions(12.0f));

    auto line = [&g](int x1, int y1, int x2, int y2) {
        g.drawLine((float)x1, (float)y1, (float)x2, (float)y2);
    };
    line(startx, theheight + 20, 850, theheight + 20);
    line(startx, theheight + 20, startx, 10);

    for (int i = 0; i <= (int)(R / 2000.); i++) {
        int grafx = (int)(i * 1600000. / R) + STARTX + 10;
        line(grafx, theheight + 15, grafx, theheight + 25);
        if (zoomed) {
            if ((i % 2 == 0) && (i > 0) && (i < 22))
                g.drawSingleLineText(juce::String(i * 100 + zoomStartKHz * 1000), grafx - 14, theheight + 40);
        } else {
            g.drawSingleLineText(juce::String(i), grafx - 6, theheight + 40);
        }
    }

    const int spf = std::max(channels, 1);
    for (int ch = 0; ch < channels; ch++) {
        for (int i = 0; i <= 10; i++) {
            int grafx = (int)((ch + 1) * theheight / spf - i * 35. / spf + 10);
            line(startx - 5, grafx, startx + 5, grafx);
            g.drawSingleLineText(juce::String(i).paddedLeft(' ', 2), 0, grafx + 5);
        }
    }
}

void SpectrumView::render()
{
    if (getWidth() <= 0 || getHeight() <= 0)
        return;
    image = juce::Image(juce::Image::ARGB, getWidth(), getHeight(), true);
    juce::Graphics g(image);
    drawScale(g);

    if (document == nullptr || channels == 0)
        return;

    // The spectrum drawing of the original gui.cpp.
    const int theheight = kGraphHeight;
    const long N = size;
    const int R = sampleRate;
    const int samps_per_frame = channels;
    const float* lyd = document->data();

    const double n = (double)N;
    long start = zoomed ? (long)(1000. * zoomStartKHz * n / R) : 0;
    long range = N / (zoomed ? 20 : 2);
    if (start + range >= N / 2)
        range = N / 2 - start - 1;

    g.setColour(juce::Colours::black);
    for (int ch = 0; ch < samps_per_frame; ch++) {
        int grafold = -1;
        double maxamp = -1.;
        for (long i = 0; i < range; i++) {
            int grafx = (int)((double)i * 800. / (n / (zoomed ? 20. : 2.))) + STARTX + 10;
            double real = lyd[(i + start) * 2 + ch * N];
            double imag = lyd[(i + start) * 2 + 1 + ch * N];
            double amp = std::sqrt(real * real + imag * imag) * n;
            if (amp > maxamp)
                maxamp = amp;
            if (grafx != grafold) {
                maxamp /= samps_per_frame;
                int base = (ch + 1) * theheight / samps_per_frame + 10;
                int y = base - (int)(maxamp / 10.);
                g.drawVerticalLine(grafx, (float)std::max(y, 0), (float)base);
                grafold = grafx;
                maxamp = -1.;
            }
        }
    }
}
