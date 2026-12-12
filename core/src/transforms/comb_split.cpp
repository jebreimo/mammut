#include "common.h"

#include "mammut/error.h"
#include "mammut/fft.h"
#include "mammut/sound_io.h"

namespace mammut {

// Splits the spectrum into `files` interleaved combs of `block_size` bins
// and writes each comb as a separate sound file.
void comb_split(Document& doc, const CombSplitParams& params, Progress& progress)
{
    const long N = doc.size();
    const int samps_per_frame = doc.channels();
    const float* lyd2 = doc.data();
    int div = params.block_size;
    int num = params.files;
    if (div < 1 || num < 1)
        return;

    std::vector<std::string> failed;
    for (int ch = 0; ch < num; ch++) {
        std::vector<std::vector<float>> channels(static_cast<size_t>(samps_per_frame), std::vector<float>(static_cast<size_t>(N)));
        for (int nch = 0; nch < samps_per_frame; nch++) {
            float* lyd = channels[static_cast<size_t>(nch)].data();
            const float* src = lyd2 + nch * N;
            for (long i = 0; i < N / 2; i++) {
                if (((i / div) % num) == ch) {
                    lyd[i + i] = src[i + i];
                    lyd[i + i + 1] = src[i + i + 1];
                } else {
                    lyd[i + i] = 0.;
                    lyd[i + i + 1] = 0.;
                }
            }
            progress.begin_pass(ch * samps_per_frame + nch, samps_per_frame * num);
            rfft(lyd, static_cast<int>(N / 2), kInverse);
        }

        auto path = numbered_path(doc.path(), ch);
        try {
            write_sound(doc, path, std::move(channels), SaveSettings{params.normalize});
        } catch (const Error&) {
            failed.push_back(path.string());
        }
    }
    if (!failed.empty())
        throw Error("Could not write " + failed.front() +
                    (failed.size() > 1 ? " and " + std::to_string(failed.size() - 1) + " other files" : ""));
}

}
