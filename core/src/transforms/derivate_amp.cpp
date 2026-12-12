#include "common.h"

namespace mammut {

void derivate_amp(Document& doc, const DerivateAmpParams& params, Progress& progress)
{
    auto [lyd, N, samps_per_frame, binfreq] = detail::Spectrum(doc);
    int i;
    double real, imag, amp, phase, lastamp = 0., da;
    int ch, chN;

    const long progress_max = samps_per_frame * N / 2;

    // Note: lastamp carries over from one channel to the next, as in the original.
    for (ch = 0; ch < samps_per_frame; ch++) {
        chN = ch * N;
        for (i = 1; i < N / 2; i++) {
            progress.update(chN / 2 + i, progress_max);
            real = lyd[i + i + chN];
            imag = lyd[i + i + 1 + chN];
            phase = std::atan2(imag, real);
            amp = std::sqrt(imag * imag + real * real);
            da = (amp - lastamp) * params.multiplier;
            lyd[i + i + chN] = da * std::cos(phase);
            lyd[i + i + 1 + chN] = da * std::sin(phase);
            lastamp = amp;
        }
    }
}

}
