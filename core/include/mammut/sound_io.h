#pragma once

#include "mammut/document.h"

#include <filesystem>
#include <vector>

namespace mammut {

class Progress;

struct AnalysisSettings {
    // Number of times the analysis size is doubled beyond the sound's length,
    // zero-padding the sound (0-4).
    int duration_doublings = 0;
};

// Loads a sound file and analyzes it. Throws mammut::Error.
Document analyze(const std::filesystem::path& path, const AnalysisSettings& settings,
                 Progress& progress);

// Resynthesizes the sound: one buffer of size() samples per channel.
std::vector<std::vector<float>> resynthesize(const Document& document, Progress& progress);

// The gain that normalizes `channels` to a peak of 0.9.
float normalize_gain(const std::vector<std::vector<float>>& channels);

struct SaveSettings {
    bool normalize = false;
};

// Resynthesizes and saves the sound. The file type follows the extension
// (.wav, .aif, .aiff, .raw), otherwise the type of the analyzed file.
// Throws mammut::Error.
void save(const Document& document, const std::filesystem::path& path,
          const SaveSettings& settings, Progress& progress);

// Writes resynthesized audio in the document's format. Throws mammut::Error.
void write_sound(const Document& document, const std::filesystem::path& path,
                 std::vector<std::vector<float>> channels, const SaveSettings& settings);

// "dir/name.ext" -> "dir/name-<index>.ext".
std::filesystem::path numbered_path(const std::filesystem::path& path, int index);

enum class MultiplyMode {
    Convolve,   // Complex multiplication with the spectrum of the reversed sound.
    Correlate,  // Complex multiplication, giving the correlation.
    Fun,        // Complex multiplication with intended "errors".
    AToTheB,    // Raises spectrum A to the power of spectrum B.
    PhaseAmp,   // Amplitudes of A with the phases of B.
};

// Loads another sound, analyzes it and multiplies its spectrum into
// `document`. The sound must have the same number of channels.
// Throws mammut::Error.
void load_and_multiply(Document& document, const std::filesystem::path& path, MultiplyMode mode,
                       Progress& progress);

}
