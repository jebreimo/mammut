#include "common.h"

namespace mammut {

void keep_peaks(Document& doc, Progress& progress)
{
    auto [lyd, N, samps_per_frame, binfreq] = detail::Spectrum(doc);
    auto lyd2 = detail::scratch(doc);
    int i;
    double real, imag, amp, amplast, ampnext;
    int ch, chN;

    const long progress_max = samps_per_frame * (N / 2 - 1);

    for (ch = 0; ch < samps_per_frame; ch++) {
        chN = ch * N;
        for (i = 0; i < N; i++)
            lyd2[i + chN] = lyd[i + chN];
        for (i = 1; i < N / 2 - 1; i++) {
            progress.update(chN / 2 + i, progress_max);
            real = lyd2[i + i + chN];
            imag = lyd2[i + i + 1 + chN];
            amp = real * real + imag * imag;
            amplast = lyd2[i + i - 2 + chN] * lyd2[i + i - 2 + chN] + lyd2[i + i - 1 + chN] * lyd2[i + i - 1 + chN];
            ampnext = lyd2[i + i + 2 + chN] * lyd2[i + i + 2 + chN] + lyd2[i + i + 3 + chN] * lyd2[i + i + 3 + chN];
            if ((amp < amplast) || (amp < ampnext)) {
                lyd[i + i + chN] = lyd[i + i + 1 + chN] = 0.;
            }
        }
    }
}

}
