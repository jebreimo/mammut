#include "common.h"

namespace mammut {

void threshold(Document& doc, const ThresholdParams& params, Progress& progress)
{
    auto [lyd, N, samps_per_frame, binfreq] = detail::Spectrum(doc);
    long i;
    double amp;
    int ch, chN;

    const long progress_max = samps_per_frame * N / 2;

    for (ch = 0; ch < samps_per_frame; ch++) {
        chN = ch * N;
        for (i = 0; i < N / 2; i++) {
            progress.update(chN / 2 + i, progress_max);
            float power = lyd[i + i + chN] * lyd[i + i + chN] + lyd[i + i + 1 + chN] * lyd[i + i + 1 + chN];
            amp = std::sqrt(static_cast<double>(power)) * N / 350.;
            if (params.remove_above) {
                if (amp > params.level) {
                    lyd[i + i + chN] = 0.;
                    lyd[i + i + 1 + chN] = 0.;
                }
            } else {
                if (amp < params.level) {
                    lyd[i + i + chN] = 0.;
                    lyd[i + i + 1 + chN] = 0.;
                }
            }
        }
    }
}

}
