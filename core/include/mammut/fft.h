#pragma once

namespace mammut {

class Progress;

inline constexpr bool kForward = true;
inline constexpr bool kInverse = false;

// If forward is true, rfft replaces 2*N real data points in x with N complex
// values representing the positive frequency half of their Fourier spectrum,
// with x[1] replaced with the real part of the Nyquist frequency value. If
// forward is false, rfft expects x to contain a positive frequency spectrum
// arranged as before, and replaces it with 2*N real values. N MUST be a
// power of 2.
void rfft(float x[], int N, bool forward, Progress* progress = nullptr);

}
