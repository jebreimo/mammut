#include "mammut/sound_io.h"

#include "mammut/error.h"
#include "mammut/fft.h"
#include "mammut/progress.h"

#include <sndfile.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <math.h>
#include <memory>
#include <string>

namespace mammut {

namespace {

struct SndFileCloser {
    void operator()(SNDFILE* file) const { sf_close(file); }
};
using SndFilePtr = std::unique_ptr<SNDFILE, SndFileCloser>;

SndFilePtr open_for_reading(const std::filesystem::path& path, SF_INFO& info)
{
    info = {};
    SNDFILE* file = sf_open(path.string().c_str(), SFM_READ, &info);
    if (!file)
        throw Error("Could not open file: " + std::string(sf_strerror(nullptr)));
    return SndFilePtr(file);
}

// Reads the file into `dest`, one block of `stride` floats per channel.
void read_channels(SNDFILE* file, const SF_INFO& info, float* dest, long stride)
{
    constexpr sf_count_t kChunk = 8192;
    std::vector<float> buffer(static_cast<size_t>(kChunk * info.channels));
    sf_count_t pos = 0;
    while (pos < stride) {
        sf_count_t read = sf_readf_float(file, buffer.data(), std::min<sf_count_t>(kChunk, stride - pos));
        if (read <= 0)
            break;
        for (int ch = 0; ch < info.channels; ++ch) {
            float* l = dest + ch * stride + pos;
            for (sf_count_t i = 0; i < read; ++i)
                l[i] = buffer[static_cast<size_t>(i * info.channels + ch)];
        }
        pos += read;
    }
}

long analysis_size(long frames, int doublings)
{
    long n = 1;
    while (n < frames)
        n *= 2;
    for (int i = 0; i < doublings; ++i)
        n *= 2;
    return n;
}

std::string lowercase_extension(const std::filesystem::path& path)
{
    std::string ext = path.extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return ext;
}

}

Document analyze(const std::filesystem::path& path, const AnalysisSettings& settings,
                 Progress& progress)
{
    SF_INFO info;
    auto file = open_for_reading(path, info);
    if (info.frames <= 0 || info.channels <= 0)
        throw Error("The sound file is empty");

    int doublings = std::clamp(settings.duration_doublings, 0, 4);

    SoundFormat format;
    format.channels = info.channels;
    format.sample_rate = info.samplerate;
    format.sndfile_format = info.format;
    format.frames = static_cast<long>(info.frames);

    Document doc(format, std::max(analysis_size(format.frames, doublings), 2L), path);
    read_channels(file.get(), info, doc.data(), doc.size());
    file.reset();

    for (int ch = 0; ch < doc.channels(); ++ch) {
        progress.begin_pass(ch, doc.channels());
        rfft(doc.channel(ch).data(), static_cast<int>(doc.size() / 2), kForward, &progress);
    }
    return doc;
}

std::vector<std::vector<float>> resynthesize(const Document& doc, Progress& progress)
{
    std::vector<std::vector<float>> channels;
    for (int ch = 0; ch < doc.channels(); ++ch) {
        progress.begin_pass(ch, doc.channels());
        auto spectrum = doc.channel(ch);
        channels.emplace_back(spectrum.begin(), spectrum.end());
        rfft(channels.back().data(), static_cast<int>(doc.size() / 2), kInverse, &progress);
    }
    return channels;
}

float normalize_gain(const std::vector<std::vector<float>>& channels)
{
    float max = -1e+10f;
    for (const auto& channel : channels) {
        for (float samp : channel) {
            if (samp > max)
                max = samp;
            if (-samp > max)
                max = -samp;
        }
    }
    if (!(max > 0))
        return 1.0f;
    return static_cast<float>(0.9 / max);
}

void write_sound(const Document& doc, const std::filesystem::path& path,
                 std::vector<std::vector<float>> channels, const SaveSettings& settings)
{
    SF_INFO info{};
    info.channels = doc.channels();
    info.samplerate = doc.sample_rate();
    info.format = doc.format().sndfile_format;

    auto ext = lowercase_extension(path);
    int type = 0;
    if (ext == ".wav")
        type = SF_FORMAT_WAV;
    else if (ext == ".aif" || ext == ".aiff")
        type = SF_FORMAT_AIFF;
    else if (ext == ".raw")
        type = SF_FORMAT_RAW;
    if (type != 0)
        info.format = (info.format & SF_FORMAT_SUBMASK) | type;
    if (!sf_format_check(&info))
        info.format = SF_FORMAT_WAV | SF_FORMAT_FLOAT;

    SNDFILE* raw = sf_open(path.string().c_str(), SFM_WRITE, &info);
    if (!raw)
        throw Error("Can't open file " + path.string() + ": " + sf_strerror(nullptr));
    SndFilePtr file(raw);

    if (settings.normalize) {
        float gain = normalize_gain(channels);
        for (auto& channel : channels)
            for (float& v : channel)
                v *= gain;
    }

    const long n = doc.size();
    const int nch = doc.channels();
    constexpr long kChunk = 1024;
    std::vector<float> frames(static_cast<size_t>(kChunk * nch));
    for (long i = 0; i < n; i += kChunk) {
        long count = std::min(n - i, kChunk);
        for (long f = 0; f < count; ++f)
            for (int ch = 0; ch < nch; ++ch)
                frames[static_cast<size_t>(f * nch + ch)] = channels[static_cast<size_t>(ch)][static_cast<size_t>(i + f)];
        if (sf_writef_float(file.get(), frames.data(), count) != count)
            throw Error("Could not write to disk completely.");
    }
}

void save(const Document& doc, const std::filesystem::path& path, const SaveSettings& settings,
          Progress& progress)
{
    write_sound(doc, path, resynthesize(doc, progress), settings);
}

std::filesystem::path numbered_path(const std::filesystem::path& path, int index)
{
    auto name = path.stem().string() + "-" + std::to_string(index) + path.extension().string();
    return path.parent_path() / name;
}

void load_and_multiply(Document& doc, const std::filesystem::path& path, MultiplyMode mode,
                       Progress& progress)
{
    if (doc.empty())
        throw Error("Must first load file");

    SF_INFO info;
    auto file = open_for_reading(path, info);
    if (info.channels != doc.channels())
        throw Error("Number of channels does not match");

    const long N = doc.size();
    long N2 = analysis_size(static_cast<long>(info.frames), 0);
    if (N2 < N)
        N2 = N;

    std::vector<float> lyd2(static_cast<size_t>(N2) * static_cast<size_t>(info.channels), 0.0f);
    read_channels(file.get(), info, lyd2.data(), N2);
    file.reset();

    const int samps_per_frame = doc.channels();
    for (int ch = 0; ch < samps_per_frame; ++ch) {
        progress.begin_pass(ch, samps_per_frame);
        rfft(lyd2.data() + N2 * ch, static_cast<int>(N2 / 2), kForward, &progress);
    }

    float* lyd = doc.data();
    float r1, r2, i1, i2, amp, phi;
    for (int ch = 0; ch < samps_per_frame; ch++) {
        for (long i = 0; i < N / 2; i++) {
            r1 = lyd[i + i + ch * N];
            r2 = lyd2[i + i + ch * N2];
            i1 = lyd[i + i + 1 + ch * N];
            i2 = lyd2[i + i + 1 + ch * N2];
            switch (mode) {
            case MultiplyMode::Convolve:
                lyd[i + i + ch * N] = (r1 * r2 - i1 * i2) * N / 1024;
                lyd[i + i + 1 + ch * N] = (i1 * r2 + r1 * i2) * N / 1024;
                break;
            case MultiplyMode::Correlate:
                lyd[i + i + ch * N] = (r1 * r2 + i1 * i2) * N / 1024;
                lyd[i + i + 1 + ch * N] = (i1 * r2 - r1 * i2) * N / 1024;
                break;
            case MultiplyMode::Fun:
                lyd[i + i + ch * N] = (r1 * r2 - i1 * r1) * N / 1024;
                lyd[i + i + 1 + ch * N] = (i1 * r2 + r1 * i2) * N / 1024;
                break;
            case MultiplyMode::AToTheB: {
                amp = static_cast<float>(std::sqrt(static_cast<double>(r2 * r2 + i2 * i2)) + 1.);
                float re = lyd[i + i + ch * N];
                float im = lyd[i + i + 1 + ch * N];
                lyd[i + i + ch * N] = static_cast<float>(std::copysign(static_cast<double>(powf(std::fabs(re), amp)), static_cast<double>(re)));
                lyd[i + i + 1 + ch * N] = static_cast<float>(std::copysign(static_cast<double>(powf(std::fabs(im), amp)), static_cast<double>(im)));
                break;
            }
            case MultiplyMode::PhaseAmp:
                amp = static_cast<float>(std::sqrt(static_cast<double>(r1 * r1 + i1 * i1)));
                phi = static_cast<float>(std::atan2(static_cast<double>(i2), static_cast<double>(r2)));
                lyd[i + i + ch * N] = static_cast<float>(amp * std::cos(static_cast<double>(phi)));
                lyd[i + i + 1 + ch * N] = static_cast<float>(amp * std::sin(static_cast<double>(phi)));
                break;
            }
        }
    }
}

}
