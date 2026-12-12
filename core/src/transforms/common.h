#pragma once

// Shared by the transform implementations.

#include "mammut/document.h"
#include "mammut/progress.h"
#include "mammut/transforms.h"

#include <cmath>
#include <vector>

namespace mammut::detail {

// The constants of the original code; changing them would change results.
constexpr double PI = 3.141592654;

// The spectrum, with the names the original algorithms use.
struct Spectrum {
    explicit Spectrum(Document& doc)
        : lyd(doc.data()), N(doc.size()), samps_per_frame(doc.channels()), binfreq(doc.bin_frequency())
    {
    }

    float* lyd;
    long N;
    int samps_per_frame;
    float binfreq;
};

// A scratch buffer the size of the document's spectrum (lyd2 in the original).
inline std::vector<float> scratch(const Document& doc)
{
    return std::vector<float>(doc.samples().size(), 0.0f);
}

}
