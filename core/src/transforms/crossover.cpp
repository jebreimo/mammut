#include "common.h"

#include "mammut/random.h"

namespace mammut {

// Swaps blocks of bins between the two channels.
void crossover(Document& doc, const CrossoverParams& params, Progress& progress)
{
    auto [lyd, N, samps_per_frame, binfreq] = detail::Spectrum(doc);
    if (samps_per_frame != 2)
        return;
    auto lyd2 = detail::scratch(doc);
    Random random(params.seed);
    long i;
    int state = 0;

    for (i = 0; i < N + N; i++)
        lyd2[i] = lyd[i];
    for (i = 0; i < N / 2; i++) {
        progress.update(i, N / 2);
        if (state) {
            lyd[i + i] = lyd2[i + i + N];
            lyd[i + i + 1] = lyd2[i + i + N + 1];
            lyd[i + i + N] = lyd2[i + i];
            lyd[i + i + N + 1] = lyd2[i + i + 1];
        }
        if (random.unit() < params.probability) {
            state = state == 0 ? 1 : 0;
        }
    }
}

}
