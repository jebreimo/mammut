#include "common.h"

namespace mammut {

void amplitude_phase(Document& doc, const AmplitudePhaseParams& params, Progress& progress)
{
    auto [lyd, N, samps_per_frame, binfreq] = detail::Spectrum(doc);
    long i;
    double mul, real, imag, amp, phase;
    int ch, chN;

    const long progress_max = samps_per_frame * N / 2;

    mul = params.multiplier * 1000.;

    for (ch = 0; ch < samps_per_frame; ch++) {
        chN = ch * N;
        for (i = 0; i < N / 2; i++) {
            progress.update(chN / 2 + i, progress_max);
            real = lyd[i + i + chN];
            imag = lyd[i + i + 1 + chN];
            phase = std::atan2(imag, real);
            amp = std::sqrt(imag * imag + real * real);
            phase += amp * mul;
            lyd[i + i + chN] = amp * std::cos(phase);
            lyd[i + i + 1 + chN] = amp * std::sin(phase);
        }
    }
}

}
