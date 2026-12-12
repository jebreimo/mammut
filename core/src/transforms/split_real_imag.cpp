#include "common.h"

#include "mammut/error.h"
#include "mammut/fft.h"
#include "mammut/sound_io.h"

namespace mammut {

// Writes two files: one with the real parts of the spectrum only, one with
// the imaginary parts only.
void split_real_imag(Document& doc, const SplitRealImagParams& params, Progress& progress)
{
    const long N = doc.size();
    const int samps_per_frame = doc.channels();
    const float* lyd2 = doc.data();

    for (int ch = 0; ch < 2; ch++) {
        std::vector<std::vector<float>> channels(static_cast<size_t>(samps_per_frame), std::vector<float>(static_cast<size_t>(N)));
        for (int nch = 0; nch < samps_per_frame; nch++) {
            float* lyd = channels[static_cast<size_t>(nch)].data();
            const float* src = lyd2 + nch * N;
            for (long i = 0; i < N / 2; i++) {
                if (ch % 2) {
                    lyd[i + i] = 0.;
                    lyd[i + i + 1] = src[i + i + 1];
                } else {
                    lyd[i + i] = src[i + i];
                    lyd[i + i + 1] = 0.;
                }
            }
            progress.begin_pass(ch * samps_per_frame + nch, samps_per_frame * 2);
            rfft(lyd, static_cast<int>(N / 2), kInverse);
        }
        write_sound(doc, numbered_path(doc.path(), ch), std::move(channels), SaveSettings{params.normalize});
    }
}

}
