#include "common.h"

namespace mammut {

// Exchanges the phases, but not the amplitudes, of the two channels.
void phase_swap(Document& doc, Progress& progress)
{
    auto [lyd, N, samps_per_frame, binfreq] = detail::Spectrum(doc);
    if (samps_per_frame != 2)
        return;
    auto lyd2 = detail::scratch(doc);
    long i;
    double real1, imag1, real2, imag2, amp1, amp2, phase1, phase2;

    for (i = 0; i < N + N; i++)
        lyd2[i] = lyd[i];
    for (i = 1; i < N / 2; i++) {
        progress.update(i, N / 2);
        real1 = lyd2[i * 2];
        imag1 = lyd2[i * 2 + 1];
        real2 = lyd2[i * 2 + N];
        imag2 = lyd2[i * 2 + 1 + N];
        amp1 = std::sqrt(real1 * real1 + imag1 * imag1);
        amp2 = std::sqrt(real2 * real2 + imag2 * imag2);
        phase1 = std::atan2(imag1, real1);
        phase2 = std::atan2(imag2, real2);
        lyd[i + i] = amp1 * std::cos(phase2);
        lyd[i + i + 1] = amp1 * std::sin(phase2);
        lyd[i + i + N] = amp2 * std::cos(phase1);
        lyd[i + i + 1 + N] = amp2 * std::sin(phase1);
    }
}

}
