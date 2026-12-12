find_package(Catch2 3 CONFIG REQUIRED)

add_executable(mammut_tests core_tests.cpp test_support.cpp test_support.h)
target_link_libraries(mammut_tests PRIVATE mammut::core Catch2::Catch2WithMain)
# The tests write and read test signals with libsndfile, which the static
# core library already links.
find_package(SndFile CONFIG REQUIRED)
target_include_directories(mammut_tests PRIVATE
    $<TARGET_PROPERTY:SndFile::sndfile,INTERFACE_INCLUDE_DIRECTORIES>)
target_compile_definitions(mammut_tests PRIVATE
    MAMMUT_GOLDEN_DIR="${CMAKE_CURRENT_SOURCE_DIR}/golden"
    _USE_MATH_DEFINES)

include(Catch)
catch_discover_tests(mammut_tests)
