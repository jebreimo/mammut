#include "common.h"

namespace mammut {

void wobble(Document& doc, const WobbleParams& params, Progress& progress)
{
    using detail::PI;
    auto [lyd, N, samps_per_frame, binfreq] = detail::Spectrum(doc);
    auto lyd2 = detail::scratch(doc);
    int i, tnum;
    int ch, chN;

    const long progress_max = samps_per_frame * N / 2;

    for (ch = 0; ch < samps_per_frame; ch++) {
        chN = ch * N;
        for (i = 0; i < N; i++)
            lyd2[i + chN] = 0.;
        for (i = 0; i < N / 2; i++) {
            progress.update(chN / 2 + i, progress_max);
            tnum = (int)(0.5 * (std::sin(4. * PI * i * params.frequency / N) + 1.) * params.amplitude * N / 4. + i);
            if (tnum < 0)
                tnum = 0;
            if (tnum >= N / 2)
                tnum = N / 2 - 1;
            lyd2[tnum + tnum + chN] = lyd[i + i + chN];
            lyd2[tnum + tnum + 1 + chN] = lyd[i + i + 1 + chN];
        }
        for (i = 0; i < N; i++)
            lyd[i + chN] = lyd2[i + chN];
    }
}

}
