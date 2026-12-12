#include "common.h"

namespace mammut {

void invert(Document& doc, const InvertParams& params, Progress& progress)
{
    auto [lyd, N, samps_per_frame, binfreq] = detail::Spectrum(doc);
    auto lyd2 = detail::scratch(doc);
    long i, j, s, e, num, len;
    double size;
    int ch, chN;

    size = params.block_size;
    if (!(size > 0))
        return;  // The original divided by zero here.
    len = (long)(size * N / 200.);
    num = (long)(100. / size);

    const long progress_max = samps_per_frame * num;

    for (ch = 0; ch < samps_per_frame; ch++) {
        chN = ch * N;
        s = 0;
        for (i = 0; i < num; i++) {
            progress.update(ch * num + i, progress_max);
            for (j = s; j < s + len / 2; j++) {
                e = s + s + len - j - 1;
                lyd2[j + j + chN] = lyd[j + j + chN];
                lyd2[j + j + 1 + chN] = lyd[j + j + 1 + chN];
                lyd[j + j + chN] = lyd[e + e + chN];
                lyd[j + j + 1 + chN] = -lyd[e + e + 1 + chN];
                lyd[e + e + chN] = lyd2[j + j + chN];
                lyd[e + e + 1 + chN] = -lyd2[j + j + 1 + chN];
            }
            s += len;
        }
    }
}

}
