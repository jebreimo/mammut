#include "mammut/registry.h"

#include "mammut/document.h"
#include "mammut/transforms.h"

namespace mammut {

namespace {

ParameterInfo real(std::string id, std::string label, double def, double min, double max)
{
    return {std::move(id), std::move(label), ParameterType::Real, def, min, max};
}

ParameterInfo integer(std::string id, std::string label, int def, int min, int max)
{
    return {std::move(id), std::move(label), ParameterType::Integer, static_cast<double>(def),
            static_cast<double>(min), static_cast<double>(max)};
}

ParameterInfo boolean(std::string id, std::string label, bool def)
{
    return {std::move(id), std::move(label), ParameterType::Boolean, def ? 1.0 : 0.0, 0.0, 1.0};
}

bool flag(double v)
{
    return v != 0.0;
}

std::vector<TransformInfo> make_registry()
{
    std::vector<TransformInfo> r;

    r.push_back({"stretch", "Stretch",
                 "All frequencies are raised to the power of the exponent you specify, and the "
                 "frequency axis is then re-normalized. This is a non-linear stretching of the "
                 "frequency axis. Values close to 1 (0.9-1.1) are recommended. This transform "
                 "will produce dispersion effects, with frequency sweeps.",
                 {real("exponent", "Exponent", StretchParams{}.exponent, 0.5, 1.5)}});
    r.back().apply = [](Document& d, std::span<const double> v, TransformContext& c) {
        stretch(d, {v[0]}, c.progress);
    };

    r.push_back({"wobble", "Wobble",
                 "Alternately stretches and contracts the frequency axis using a sinusoidal "
                 "transfer function. Frequency controls the number of periods of the transfer "
                 "function from 0 Hz to the Nyquist frequency, while Amplitude controls its "
                 "amplitude (1 is the entire frequency axis).",
                 {real("frequency", "Frequency", WobbleParams{}.frequency, 0, 1000),
                  real("amplitude", "Amplitude", WobbleParams{}.amplitude, 0, 1)}});
    r.back().apply = [](Document& d, std::span<const double> v, TransformContext& c) {
        wobble(d, {v[0], v[1]}, c.progress);
    };

    r.push_back({"multiply-phase", "Multiply Phase",
                 "Multiplies all phases with the value you specify. A value of -1 will reverse "
                 "the sound. Random phases freezes the sound.",
                 {real("multiplier", "Phase multiplier", MultiplyPhaseParams{}.multiplier, -5, 5),
                  boolean("random", "Random phases", MultiplyPhaseParams{}.random)}});
    r.back().random = true;
    r.back().apply = [](Document& d, std::span<const double> v, TransformContext& c) {
        multiply_phase(d, {v[0], flag(v[1]), c.seed}, c.progress);
    };

    r.push_back({"derivate-amp", "Derivate Amp",
                 "Replaces the amplitude spectrum with its derivative (slope). You may specify a "
                 "gain factor.",
                 {real("multiplier", "Amp derivate multiplier", DerivateAmpParams{}.multiplier, -5, 5)}});
    r.back().apply = [](Document& d, std::span<const double> v, TransformContext& c) {
        derivate_amp(d, {v[0]}, c.progress);
    };

    r.push_back({"filter", "Filter", "Optimal bandstop filter. The ultimate in cut-off performance!",
                 {real("lower", "Lower cutoff (Hz)", FilterParams{}.lower_cutoff, 0, 10000),
                  real("upper", "Upper cutoff (Hz)", FilterParams{}.upper_cutoff, 0, 22050),
                  real("sharpness", "Sharpness", FilterParams{}.sharpness, 0, 10)}});
    r.back().apply = [](Document& d, std::span<const double> v, TransformContext& c) {
        filter(d, {v[0], v[1], v[2]}, c.progress);
    };

    r.push_back({"invert", "Invert",
                 "Splits the spectrum into regions with the specified size, and turns each of "
                 "these backwards. If you select a region size of 100%, the entire spectrum will "
                 "be mirrored around its center. The result is complex conjugated to avoid "
                 "reversal of the sound.",
                 {real("block-size", "Inversion block size (%)", InvertParams{}.block_size, 0, 100)}});
    r.back().apply = [](Document& d, std::span<const double> v, TransformContext& c) {
        invert(d, {v[0]}, c.progress);
    };

    r.push_back({"threshold", "Threshold",
                 "Removes all partials below (or above) a given amplitude threshold.",
                 {real("level", "Threshold level", ThresholdParams{}.level, 0, 10),
                  boolean("remove-above", "Remove above threshold", ThresholdParams{}.remove_above)}});
    r.back().apply = [](Document& d, std::span<const double> v, TransformContext& c) {
        threshold(d, {v[0], flag(v[1])}, c.progress);
    };

    r.push_back({"spectrum-shift", "Spectrum Shift",
                 "Optimal spectrum shift, with no window artefacts. The frequency you specify "
                 "(positive or negative) is added to all frequency values, shifting the "
                 "spectrum up or down.",
                 {real("shift", "Shift value (Hz)", SpectrumShiftParams{}.shift, -22050, 22050)}});
    r.back().apply = [](Document& d, std::span<const double> v, TransformContext& c) {
        spectrum_shift(d, {v[0]}, c.progress);
    };

    r.push_back({"block-swap", "Block Swap",
                 "Selects randomly positioned regions of the spectrum, and interchanges their "
                 "halves. Block size sets the size of the blocks, in percent of the whole "
                 "frequency axis. This is repeated the specified number of times, permutating "
                 "the partials.",
                 {integer("swaps", "Number of swaps", BlockSwapParams{}.swaps, 0, 10000),
                  real("block-size", "Block size (%)", BlockSwapParams{}.block_size, 0, 100),
                  boolean("old-version", "Old version with error", BlockSwapParams{}.old_version)}});
    r.back().random = true;
    r.back().apply = [](Document& d, std::span<const double> v, TransformContext& c) {
        block_swap(d, {static_cast<int>(v[0]), v[1], flag(v[2]), c.seed}, c.progress);
    };

    r.push_back({"mirror", "Mirror", "Reflects the whole spectrum around the frequency you specify.",
                 {real("frequency", "Mirror frequency (Hz)", MirrorParams{}.frequency, 0, 22050)}});
    r.back().apply = [](Document& d, std::span<const double> v, TransformContext& c) {
        mirror(d, {v[0]}, c.progress);
    };

    r.push_back({"keep-peaks", "Keep Peaks",
                 "Keeps only the bins whose amplitude is a local maximum and removes all others.",
                 {}});
    r.back().apply = [](Document& d, std::span<const double>, TransformContext& c) {
        keep_peaks(d, c.progress);
    };

    r.push_back({"amplitude-phase", "Amplitude->Phase",
                 "The phases of the partials are set to their respective amplitudes, after a "
                 "specified gain multiplication. Rather useless.",
                 {real("multiplier", "Amplitude multiplier", AmplitudePhaseParams{}.multiplier, 0, 100)}});
    r.back().apply = [](Document& d, std::span<const double> v, TransformContext& c) {
        amplitude_phase(d, {v[0]}, c.progress);
    };

    r.push_back({"gain", "Gain",
                 "A highly useful function, because many of the transforms change the gain and "
                 "the spectrum may have to be re-scaled manually. (An alternative is to use the "
                 "\"normalize\" button.)",
                 {real("multiplier", "Amplitude multiplier", GainParams{}.multiplier, 0, 100)}});
    r.back().apply = [](Document& d, std::span<const double> v, TransformContext& c) {
        gain(d, {v[0]}, c.progress);
    };

    r.push_back({"comb-split", "Comb Split",
                 "Splits the spectrum into interleaved combs of the given number of bins and "
                 "saves each comb as a separate file next to the current sound file "
                 "(name-0.wav, name-1.wav, ...). The spectrum is not changed.",
                 {integer("block-size", "Block size (bins)", CombSplitParams{}.block_size, 1, 99),
                  integer("files", "Number of files", CombSplitParams{}.files, 1, 10)}});
    r.back().writes_files = true;
    r.back().apply = [](Document& d, std::span<const double> v, TransformContext& c) {
        comb_split(d, {static_cast<int>(v[0]), static_cast<int>(v[1]), c.normalize}, c.progress);
    };

    r.push_back({"split-real-imag", "Split Real/Imag",
                 "Saves the real and the imaginary parts of the spectrum as two separate files "
                 "next to the current sound file (name-0.wav and name-1.wav). The spectrum is "
                 "not changed.",
                 {}});
    r.back().writes_files = true;
    r.back().apply = [](Document& d, std::span<const double>, TransformContext& c) {
        split_real_imag(d, {c.normalize}, c.progress);
    };

    r.push_back({"phase-swap", "Swap Phases",
                 "The phases, but not the amplitudes, are interchanged between the two channels.",
                 {}});
    r.back().stereo_only = true;
    r.back().apply = [](Document& d, std::span<const double>, TransformContext& c) {
        phase_swap(d, c.progress);
    };

    r.push_back({"crossover", "Crossover",
                 "Swaps blocks between the two channels. For each frequency bin, the program "
                 "switches between swapping and non-swapping mode with the given probability. "
                 "A small probability means that large blocks are swapped (or kept).",
                 {real("probability", "Switching probability", CrossoverParams{}.probability, 0, 1)}});
    r.back().stereo_only = true;
    r.back().random = true;
    r.back().apply = [](Document& d, std::span<const double> v, TransformContext& c) {
        crossover(d, {v[0], c.seed}, c.progress);
    };

    return r;
}

}

ParameterValues TransformInfo::defaults() const
{
    ParameterValues values;
    for (const auto& p : parameters)
        values.push_back(p.default_value);
    return values;
}

int TransformInfo::parameter_index(std::string_view parameter_id) const
{
    for (size_t i = 0; i < parameters.size(); ++i)
        if (parameters[i].id == parameter_id)
            return static_cast<int>(i);
    return -1;
}

const std::vector<TransformInfo>& transforms()
{
    static const std::vector<TransformInfo> registry = make_registry();
    return registry;
}

const TransformInfo* find_transform(std::string_view id)
{
    for (const auto& t : transforms())
        if (t.id == id)
            return &t;
    return nullptr;
}

}
