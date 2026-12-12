#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace mammut::test {

// A per-test-run temporary directory, removed at exit.
const std::filesystem::path& temp_dir();

// Writes a deterministic test signal (float WAV) and returns its path.
// Stereo: left = two sines + noise, right = decaying sine + noise.
std::filesystem::path write_test_signal(const std::string& name, int channels, int frames,
                                        int sample_rate = 44100, unsigned seed = 1);

// Reads all samples of a sound file, interleaved.
std::vector<float> read_samples(const std::filesystem::path& path, int* channels = nullptr,
                                int* sample_rate = nullptr);

// Compares data with the golden file `name`. With MAMMUT_UPDATE_GOLDEN=1 in the
// environment, (re)writes the golden file instead. With MAMMUT_GOLDEN_EXACT=1, values must
// match exactly. Returns an empty string on success.
std::string check_golden(const std::string& name, const std::vector<float>& data,
                         double tolerance = 1e-5);

}
