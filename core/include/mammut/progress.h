#pragma once

#include <atomic>
#include <cstdint>

namespace mammut {

// Progress of a long-running core operation.
//
// The operation runs on one thread and reports through begin_pass() and
// update(); any other thread may read fraction() at the same time.
class Progress {
public:
    // Starts pass `pass` of `passes`. Operations that work in several passes
    // (one per channel, for instance) call this before each pass.
    void begin_pass(int pass, int passes);

    // Sets the position within the current pass, value in [0, maximum].
    void update(std::int64_t value, std::int64_t maximum);

    // Overall progress in [0, 1].
    double fraction() const { return fraction_.load(std::memory_order_relaxed); }

    void reset();

private:
    int pass_ = 0;
    int passes_ = 1;
    std::atomic<double> fraction_{0.0};
};

}
