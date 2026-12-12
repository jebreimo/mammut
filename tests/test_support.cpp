#include "test_support.h"

#include <sndfile.h>

#include <cmath>
#include <cstdlib>
#include <fstream>
#include <random>
#include <sstream>

#ifndef MAMMUT_GOLDEN_DIR
#error MAMMUT_GOLDEN_DIR must be defined
#endif

namespace fs = std::filesystem;

namespace mammut::test {

namespace {

struct TempDir {
    fs::path path;
    TempDir()
    {
        std::random_device rd;
        path = fs::temp_directory_path() / ("mammut-tests-" + std::to_string(rd()));
        fs::create_directories(path);
    }
    ~TempDir()
    {
        std::error_code ec;
        fs::remove_all(path, ec);
    }
};

}

const fs::path& temp_dir()
{
    static TempDir dir;
    return dir.path;
}

fs::path write_test_signal(const std::string& name, int channels, int frames, int sample_rate,
                           unsigned seed)
{
    auto path = temp_dir() / name;
    SF_INFO info{};
    info.channels = channels;
    info.samplerate = sample_rate;
    info.format = SF_FORMAT_WAV | SF_FORMAT_FLOAT;
    SNDFILE* file = sf_open(path.string().c_str(), SFM_WRITE, &info);
    if (!file)
        throw std::runtime_error("cannot write " + path.string());

    // A simple LCG so the signal is identical on every platform.
    uint32_t state = seed;
    auto noise = [&] {
        state = state * 1664525u + 1013904223u;
        return static_cast<double>(state >> 8) / static_cast<double>(1u << 24) * 2.0 - 1.0;
    };

    std::vector<float> data(static_cast<size_t>(frames) * channels);
    for (int i = 0; i < frames; ++i) {
        double t = static_cast<double>(i) / sample_rate;
        for (int ch = 0; ch < channels; ++ch) {
            double v;
            if (ch % 2 == 0)
                v = 0.3 * std::sin(2 * M_PI * 440 * t) + 0.1 * std::sin(2 * M_PI * 1320 * t);
            else
                v = 0.3 * std::sin(2 * M_PI * 660 * t) * std::exp(-20 * t);
            data[static_cast<size_t>(i) * channels + ch] = static_cast<float>(v + 0.05 * noise());
        }
    }
    sf_writef_float(file, data.data(), frames);
    sf_close(file);
    return path;
}

std::vector<float> read_samples(const fs::path& path, int* channels, int* sample_rate)
{
    SF_INFO info{};
    SNDFILE* file = sf_open(path.string().c_str(), SFM_READ, &info);
    if (!file)
        throw std::runtime_error("cannot read " + path.string());
    std::vector<float> data(static_cast<size_t>(info.frames) * info.channels);
    sf_readf_float(file, data.data(), info.frames);
    sf_close(file);
    if (channels)
        *channels = info.channels;
    if (sample_rate)
        *sample_rate = info.samplerate;
    return data;
}

std::string check_golden(const std::string& name, const std::vector<float>& data,
                         double tolerance)
{
    auto path = fs::path(MAMMUT_GOLDEN_DIR) / (name + ".f32");

    if (const char* update = std::getenv("MAMMUT_UPDATE_GOLDEN"); update && update[0] == '1') {
        std::ofstream out(path, std::ios::binary);
        out.write(reinterpret_cast<const char*>(data.data()),
                  static_cast<std::streamsize>(data.size() * sizeof(float)));
        return out ? "" : "cannot write " + path.string();
    }

    std::ifstream in(path, std::ios::binary | std::ios::ate);
    if (!in)
        return "missing golden file " + path.string() + " (run with MAMMUT_UPDATE_GOLDEN=1)";
    auto size = static_cast<size_t>(in.tellg());
    if (size != data.size() * sizeof(float)) {
        std::ostringstream os;
        os << "size mismatch: golden has " << size / sizeof(float) << " values, got "
           << data.size();
        return os.str();
    }
    std::vector<float> golden(data.size());
    in.seekg(0);
    in.read(reinterpret_cast<char*>(golden.data()), static_cast<std::streamsize>(size));

    double scale = 0;
    for (float v : golden)
        scale = std::max(scale, static_cast<double>(std::fabs(v)));
    if (scale == 0)
        scale = 1;

    if (const char* exact = std::getenv("MAMMUT_GOLDEN_EXACT"); exact && exact[0] == '1')
        tolerance = 0;

    for (size_t i = 0; i < data.size(); ++i) {
        double diff = std::fabs(static_cast<double>(data[i]) - golden[i]);
        if (!(diff <= tolerance * scale)) {
            std::ostringstream os;
            os << "value " << i << " differs: expected " << golden[i] << ", got " << data[i]
               << " (max abs " << scale << ")";
            return os.str();
        }
    }
    return "";
}

}
