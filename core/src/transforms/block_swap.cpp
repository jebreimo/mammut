#include "common.h"

#include "mammut/random.h"

namespace mammut {

void block_swap(Document& doc, const BlockSwapParams& params, Progress& progress)
{
    auto [lyd, N, samps_per_frame, binfreq] = detail::Spectrum(doc);
    auto lyd2 = detail::scratch(doc);
    Random random(params.seed);
    long i, j, s, num, len, len2;
    double size;
    int ch, chN;

    num = (long)params.swaps;
    size = params.block_size;

    const long progress_max = samps_per_frame * num;

    if (params.old_version) {
        for (ch = 0; ch < samps_per_frame; ch++) {
            chN = ch * N;
            for (i = 0; i < num; i++) {
                progress.update(ch * num + i, progress_max);
                len = (long)(size * N / 200.);
                s = random.below(N / 2);
                if (s + len >= N / 2)
                    len = N / 2 - s - 1;
                for (j = s; j < s + len / 2; j++) {
                    lyd2[j + j + chN] = lyd[j + j + chN];
                    lyd2[j + j + 1 + chN] = lyd[j + j + 1 + chN];
                    lyd[j + j + chN] = lyd[j + j + len + chN];
                    lyd[j + j + 1 + chN] = lyd[j + j + len + 1 + chN];
                    lyd[j + j + len + chN] = lyd2[j + j + chN];
                    lyd[j + j + len + 1 + chN] = lyd2[j + j + 1 + chN];
                }
            }
        }
    } else {
        for (ch = 0; ch < samps_per_frame; ch++) {
            chN = ch * N;
            for (i = 0; i < num; i++) {
                progress.update(ch * num + i, progress_max);
                len = (long)(size * N / 200.);
                s = random.below(N / 2);
                if (s + len >= N / 2)
                    len = N / 2 - s - 1;
                len2 = (len >> 1) << 1;
                for (j = s; j < s + len / 2; j++) {
                    lyd2[j + j + chN] = lyd[j + j + chN];
                    lyd2[j + j + 1 + chN] = lyd[j + j + 1 + chN];

                    lyd[j + j + chN] = lyd[j + j + len2 + chN];
                    lyd[j + j + 1 + chN] = lyd[j + j + len2 + 1 + chN];

                    lyd[j + j + len2 + chN] = lyd2[j + j + chN];
                    lyd[j + j + len2 + 1 + chN] = lyd2[j + j + 1 + chN];
                }
            }
        }
    }
}

}
