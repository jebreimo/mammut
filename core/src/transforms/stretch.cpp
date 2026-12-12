#include "common.h"

namespace mammut {

void stretch(Document& doc, const StretchParams& params, Progress& progress)
{
    auto [lyd, N, samps_per_frame, binfreq] = detail::Spectrum(doc);
    auto lyd2 = detail::scratch(doc);
    int i, tnum;
    double scal;
    int ch, chN;

    const long progress_max = samps_per_frame * 3;

    scal = (N / 2) / std::pow(N / 2, params.exponent);

    for (ch = 0; ch < samps_per_frame; ch++) {
        chN = ch * N;
        for (i = 0; i < N; i++)
            lyd2[i + chN] = 0.;
        progress.update(ch * 3 + 1, progress_max);
        for (i = 0; i < N / 2; i++) {
            tnum = (int)(std::pow(i, params.exponent) * scal);
            if (tnum >= N / 2)
                tnum = N / 2 - 1;
            lyd2[chN + tnum + tnum] = lyd[chN + i + i];
            lyd2[chN + tnum + tnum + 1] = lyd[chN + i + i + 1];
        }
        progress.update(ch * 3 + 2, progress_max);
        for (i = 0; i < N; i++)
            lyd[i + chN] = lyd2[i + chN];
        progress.update(ch * 3 + 3, progress_max);
    }
}

}
