#include "mammut/progress.h"

namespace mammut {

void Progress::begin_pass(int pass, int passes)
{
    pass_ = pass;
    passes_ = passes > 0 ? passes : 1;
    fraction_.store(static_cast<double>(pass_) / passes_, std::memory_order_relaxed);
}

void Progress::update(std::int64_t value, std::int64_t maximum)
{
    double within = maximum > 0 ? static_cast<double>(value) / static_cast<double>(maximum) : 0.0;
    fraction_.store((pass_ + within) / passes_, std::memory_order_relaxed);
}

void Progress::reset()
{
    pass_ = 0;
    passes_ = 1;
    fraction_.store(0.0, std::memory_order_relaxed);
}

}
