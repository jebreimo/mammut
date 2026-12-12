#include "common.h"

namespace mammut {

void spectrum_shift(Document& doc, const SpectrumShiftParams& params, Progress& progress)
{
    auto [lyd, N, samps_per_frame, binfreq] = detail::Spectrum(doc);
    auto lyd2 = detail::scratch(doc);
    int i, tnum, bins;
    int ch, chN;

    const long progress_max = samps_per_frame * 3;

    bins = params.shift / binfreq;

    for (ch = 0; ch < samps_per_frame; ch++) {
        progress.update(ch * 3, progress_max);
        chN = ch * N;
        for (i = 0; i < N; i++)
            lyd2[i + chN] = 0.;
        progress.update(ch * 3 + 1, progress_max);
        for (i = 0; i < N / 2; i++) {
            tnum = (int)(i + bins);
            if (tnum < 0)
                tnum = 0;
            if (tnum >= N / 2)
                tnum = N / 2 - 1;
            lyd2[tnum + tnum + chN] = lyd[i + i + chN];
            lyd2[tnum + tnum + 1 + chN] = lyd[i + i + 1 + chN];
        }
        progress.update(ch * 3 + 2, progress_max);
        for (i = 0; i < N; i++)
            lyd[i + chN] = lyd2[i + chN];
    }
}

}
