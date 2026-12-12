#include "common.h"

namespace mammut {

void mirror(Document& doc, const MirrorParams& params, Progress& progress)
{
    auto [lyd, N, samps_per_frame, binfreq] = detail::Spectrum(doc);
    auto lyd2 = detail::scratch(doc);
    long i, j, num;
    int ch, chN;

    num = (long)(params.frequency / binfreq);

    const long progress_max = samps_per_frame * N / 2;

    for (ch = 0; ch < samps_per_frame; ch++) {
        chN = ch * N;
        for (i = 0; i < N / 2; i++) {
            progress.update(chN / 2 + i, progress_max);
            j = num + num - i;
            if ((j < N / 2) && (j >= 0)) {
                lyd2[i + i + chN] = lyd[j + j + chN];
                lyd2[i + i + 1 + chN] = -lyd[j + j + 1 + chN];
                lyd2[j + j + chN] = lyd[i + i + chN];
                lyd2[j + j + 1 + chN] = -lyd[i + i + 1 + chN];
            } else {
                lyd2[i + i + chN] = 0.;
                lyd2[i + i + 1 + chN] = 0.;
            }
        }
        for (i = 0; i < N; i++)
            lyd[i + chN] = lyd2[i + chN];
    }
}

}
