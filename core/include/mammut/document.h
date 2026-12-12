#pragma once

#include <filesystem>
#include <span>
#include <vector>

namespace mammut {

// The format of the analyzed sound file, used when saving.
struct SoundFormat {
    int channels = 0;
    int sample_rate = 44100;
    int sndfile_format = 0;  // libsndfile SF_FORMAT_* flags.
    long frames = 0;         // Frames in the original file.
};

// A sound analyzed with one FFT over its whole duration.
//
// Each channel holds size() floats: size()/2 bins of interleaved
// (real, imaginary) pairs as produced by rfft(), with the real part of the
// Nyquist bin stored in the imaginary part of bin 0.
class Document {
public:
    Document() = default;
    Document(SoundFormat format, long size, std::filesystem::path path);

    bool empty() const { return channels() == 0; }
    int channels() const { return format_.channels; }
    long size() const { return size_; }  // FFT size per channel (a power of two).
    int sample_rate() const { return format_.sample_rate; }
    float bin_frequency() const { return static_cast<float>(sample_rate()) / static_cast<float>(size_); }
    double duration() const { return static_cast<double>(format_.frames) / sample_rate(); }

    const SoundFormat& format() const { return format_; }

    // All channels, one after the other.
    float* data() { return data_.data(); }
    const float* data() const { return data_.data(); }
    std::vector<float>& samples() { return data_; }
    const std::vector<float>& samples() const { return data_; }

    std::span<float> channel(int ch) { return {data_.data() + ch * size_, static_cast<size_t>(size_)}; }
    std::span<const float> channel(int ch) const
    {
        return {data_.data() + ch * size_, static_cast<size_t>(size_)};
    }

    // The file the document was loaded from or last saved to. Transforms
    // that write files put them next to it.
    const std::filesystem::path& path() const { return path_; }
    void set_path(std::filesystem::path path) { path_ = std::move(path); }

private:
    SoundFormat format_;
    long size_ = 0;
    std::vector<float> data_;
    std::filesystem::path path_;
};

}
