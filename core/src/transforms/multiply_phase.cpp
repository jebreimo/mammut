#include "common.h"

#include "mammut/random.h"

namespace mammut {

void multiply_phase(Document& doc, const MultiplyPhaseParams& params, Progress& progress)
{
    auto [lyd, N, samps_per_frame, binfreq] = detail::Spectrum(doc);
    Random random(params.seed);
    int i;
    double real, imag, amp, phase;
    int ch, chN;

    const long progress_max = samps_per_frame * N / 2;

    for (ch = 0; ch < samps_per_frame; ch++) {
        chN = ch * N;
        for (i = 0; i < N / 2; i++) {
            progress.update(chN / 2 + i, progress_max);
            real = lyd[i + i + chN];
            imag = lyd[i + i + 1 + chN];

            if (params.random) {
                phase = 2 * 3.14159265 * random.unit();
            } else {
                phase = std::atan2(imag, real);
                phase *= params.multiplier;
            }

            amp = std::sqrt(imag * imag + real * real);

            lyd[i + i + chN] = amp * std::cos(phase);
            lyd[i + i + 1 + chN] = amp * std::sin(phase);
        }
    }
}

}
