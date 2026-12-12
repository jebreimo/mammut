#include "common.h"

namespace mammut {

void filter(Document& doc, const FilterParams& params, Progress& progress)
{
    auto [lyd, N, samps_per_frame, binfreq] = detail::Spectrum(doc);
    int i, low, up, mid, ch;
    double fact, sharp;

    const long progress_max = samps_per_frame * 2;

    sharp = params.sharpness;
    if (sharp == 11.)
        sharp = 0.;
    else
        sharp = 1. / sharp;

    low = params.lower_cutoff / binfreq;
    up = params.upper_cutoff / binfreq;
    if (low < 0)
        low = 0;
    if (low >= N / 2)
        low = N / 2 - 1;
    if (up >= N / 2)
        up = N / 2 - 1;
    mid = (low + up) / 2;

    for (ch = 0; ch < samps_per_frame; ch++) {
        fact = sharp;
        for (i = low; i <= mid; i++) {
            lyd[i + i + ch * N] *= fact;
            lyd[i + i + 1 + ch * N] *= fact;
            fact *= sharp;
        }
        progress.update(ch * 2, progress_max);
        fact = sharp;
        for (i = up; i > mid; i--) {
            lyd[i + i + ch * N] *= fact;
            lyd[i + i + 1 + ch * N] *= fact;
            fact *= sharp;
        }
        progress.update(ch * 2 + 1, progress_max);
    }
}

}
