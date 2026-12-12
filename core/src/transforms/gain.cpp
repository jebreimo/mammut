#include "common.h"

namespace mammut {

void gain(Document& doc, const GainParams& params, Progress& progress)
{
    auto [lyd, N, samps_per_frame, binfreq] = detail::Spectrum(doc);
    long i;
    int ch;

    for (ch = 0; ch < samps_per_frame; ch++) {
        progress.update(ch, samps_per_frame);
        for (i = 0; i < N / 2; i++) {
            lyd[i + i + ch * N] *= params.multiplier;
            lyd[i + i + 1 + ch * N] *= params.multiplier;
        }
    }
}

}
