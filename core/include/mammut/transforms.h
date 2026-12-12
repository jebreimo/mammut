#pragma once

// The spectral transforms. Each one modifies a Document in place and reports
// progress. Parameter defaults are the defaults of the original Mammut.

#include <cstdint>

namespace mammut {

class Document;
class Progress;

struct StretchParams {
    double exponent = 1.3;
};
void stretch(Document& doc, const StretchParams& params, Progress& progress);

struct WobbleParams {
    double frequency = 10.0;
    double amplitude = 0.01;
};
void wobble(Document& doc, const WobbleParams& params, Progress& progress);

struct MultiplyPhaseParams {
    double multiplier = 1.0;
    bool random = false;
    std::uint64_t seed = 0;
};
void multiply_phase(Document& doc, const MultiplyPhaseParams& params, Progress& progress);

struct DerivateAmpParams {
    double multiplier = 1.0;
};
void derivate_amp(Document& doc, const DerivateAmpParams& params, Progress& progress);

struct FilterParams {
    double lower_cutoff = 0.0;
    double upper_cutoff = 1000.0;
    double sharpness = 10.0;
};
void filter(Document& doc, const FilterParams& params, Progress& progress);

struct InvertParams {
    double block_size = 1.0;  // Percent of the spectrum.
};
void invert(Document& doc, const InvertParams& params, Progress& progress);

struct ThresholdParams {
    double level = 1.0;
    bool remove_above = false;
};
void threshold(Document& doc, const ThresholdParams& params, Progress& progress);

struct SpectrumShiftParams {
    double shift = 50.0;  // Hz.
};
void spectrum_shift(Document& doc, const SpectrumShiftParams& params, Progress& progress);

struct BlockSwapParams {
    int swaps = 8981;
    double block_size = 100.0;  // Percent of the spectrum.
    bool old_version = false;   // The original, slightly buggy, algorithm.
    std::uint64_t seed = 0;
};
void block_swap(Document& doc, const BlockSwapParams& params, Progress& progress);

struct MirrorParams {
    double frequency = 400.0;  // Hz.
};
void mirror(Document& doc, const MirrorParams& params, Progress& progress);

void keep_peaks(Document& doc, Progress& progress);

struct AmplitudePhaseParams {
    double multiplier = 50.0;
};
void amplitude_phase(Document& doc, const AmplitudePhaseParams& params, Progress& progress);

struct GainParams {
    double multiplier = 10.0;
};
void gain(Document& doc, const GainParams& params, Progress& progress);

// Comb split and split real/imag write files named after doc.path() and
// leave the document unchanged. They throw mammut::Error if a file cannot
// be written.
struct CombSplitParams {
    int block_size = 99;  // Bins.
    int files = 10;
    bool normalize = false;
};
void comb_split(Document& doc, const CombSplitParams& params, Progress& progress);

struct SplitRealImagParams {
    bool normalize = false;
};
void split_real_imag(Document& doc, const SplitRealImagParams& params, Progress& progress);

// Stereo only.
void phase_swap(Document& doc, Progress& progress);

struct CrossoverParams {
    double probability = 0.01;
    std::uint64_t seed = 0;
};
void crossover(Document& doc, const CrossoverParams& params, Progress& progress);

}
