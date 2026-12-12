find_package(SndFile CONFIG REQUIRED)

add_library(mammut_core STATIC
    include/mammut/document.h
    include/mammut/error.h
    include/mammut/fft.h
    include/mammut/progress.h
    include/mammut/random.h
    include/mammut/registry.h
    include/mammut/sound_io.h
    include/mammut/transforms.h
    include/mammut/undo_stack.h
    src/document.cpp
    src/fft.cpp
    src/progress.cpp
    src/registry.cpp
    src/sound_io.cpp
    src/undo_stack.cpp
    src/transforms/common.h
    src/transforms/amplitude_phase.cpp
    src/transforms/block_swap.cpp
    src/transforms/comb_split.cpp
    src/transforms/crossover.cpp
    src/transforms/derivate_amp.cpp
    src/transforms/filter.cpp
    src/transforms/gain.cpp
    src/transforms/invert.cpp
    src/transforms/keep_peaks.cpp
    src/transforms/mirror.cpp
    src/transforms/multiply_phase.cpp
    src/transforms/phase_swap.cpp
    src/transforms/spectrum_shift.cpp
    src/transforms/split_real_imag.cpp
    src/transforms/stretch.cpp
    src/transforms/threshold.cpp
    src/transforms/wobble.cpp
)
add_library(mammut::core ALIAS mammut_core)

target_include_directories(mammut_core PUBLIC include)
target_link_libraries(mammut_core PRIVATE SndFile::sndfile)
target_compile_features(mammut_core PUBLIC cxx_std_20)

if(MSVC)
    target_compile_options(mammut_core PRIVATE /W4)
    target_compile_definitions(mammut_core PRIVATE _USE_MATH_DEFINES)
else()
    target_compile_options(mammut_core PRIVATE -Wall -Wextra)
endif()
