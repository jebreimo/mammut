#include "test_support.h"

#include <mammut/document.h>
#include <mammut/error.h>
#include <mammut/progress.h>
#include <mammut/registry.h>
#include <mammut/sound_io.h>
#include <mammut/transforms.h>
#include <mammut/undo_stack.h>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/generators/catch_generators_range.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <utility>
#include <vector>

using namespace mammut;

namespace {

constexpr int kFrames = 4096;
constexpr std::uint64_t kSeed = 42;

std::filesystem::path stereo_signal()
{
    static auto path = test::write_test_signal("stereo.wav", 2, kFrames, 44100, 1);
    return path;
}

Document load(const std::filesystem::path& path, int doublings = 0)
{
    Progress progress;
    return analyze(path, AnalysisSettings{doublings}, progress);
}

void apply(Document& doc, const TransformInfo& transform, const ParameterValues& values)
{
    Progress progress;
    TransformContext context{progress, kSeed, false};
    transform.apply(doc, values, context);
}

}

TEST_CASE("Analysis and resynthesis reproduce the input", "[core]")
{
    auto in = stereo_signal();
    auto doc = load(in);
    CHECK(doc.channels() == 2);
    CHECK(doc.size() == kFrames);
    CHECK(doc.sample_rate() == 44100);
    CHECK(doc.path() == in);

    auto out = test::temp_dir() / "roundtrip.wav";
    Progress progress;
    save(doc, out, SaveSettings{}, progress);

    auto original = test::read_samples(in);
    int channels = 0;
    auto result = test::read_samples(out, &channels);
    REQUIRE(channels == 2);
    REQUIRE(result.size() >= original.size());
    for (size_t i = 0; i < original.size(); ++i)
        REQUIRE_THAT(result[i], Catch::Matchers::WithinAbs(original[i], 1e-5));
}

TEST_CASE("Saving with normalize scales the peak to 0.9", "[core]")
{
    auto doc = load(stereo_signal());
    auto out = test::temp_dir() / "normalized.wav";
    Progress progress;
    save(doc, out, SaveSettings{true}, progress);
    float peak = 0;
    for (float v : test::read_samples(out))
        peak = std::max(peak, std::abs(v));
    CHECK_THAT(peak, Catch::Matchers::WithinAbs(0.9, 1e-5));
}

TEST_CASE("Analysis reports progress", "[core]")
{
    Progress progress;
    analyze(stereo_signal(), {}, progress);
    CHECK(progress.fraction() > 0.5);
    CHECK(progress.fraction() <= 1.0);
}

TEST_CASE("Duration doubling zero-pads the analysis", "[core]")
{
    CHECK(load(stereo_signal(), 2).size() == kFrames * 4);
    CHECK(load(stereo_signal(), 0).size() == kFrames);
}

TEST_CASE("Loading a missing file throws", "[core]")
{
    CHECK_THROWS_AS(load(test::temp_dir() / "does-not-exist.wav"), Error);
}

TEST_CASE("Transforms match golden output", "[golden]")
{
    auto index = GENERATE(Catch::Generators::range<size_t>(0, transforms().size()));
    const auto& transform = transforms()[index];

    DYNAMIC_SECTION(transform.id)
    {
        auto doc = load(stereo_signal());
        apply(doc, transform, transform.defaults());
        auto message = test::check_golden(transform.id, doc.samples());
        INFO(message);
        CHECK(message.empty());
    }
}

TEST_CASE("Transforms with non-default parameters match golden output", "[golden]")
{
    struct Case {
        const char* golden;
        const char* transform;
        std::vector<std::pair<const char*, double>> params;
    };
    auto c = GENERATE(values<Case>({
        {"multiply-phase-x3", "multiply-phase", {{"multiplier", 3}}},
        {"multiply-phase-random", "multiply-phase", {{"random", 1}}},
        {"block-swap-old", "block-swap", {{"old-version", 1}, {"swaps", 50}}},
        {"threshold-above", "threshold", {{"remove-above", 1}}},
        {"crossover-often", "crossover", {{"probability", 0.2}}},
        {"stretch-0.7", "stretch", {{"exponent", 0.7}}},
    }));

    DYNAMIC_SECTION(c.golden)
    {
        const auto* transform = find_transform(c.transform);
        REQUIRE(transform != nullptr);
        auto values = transform->defaults();
        for (auto [id, value] : c.params) {
            int i = transform->parameter_index(id);
            REQUIRE(i >= 0);
            values[static_cast<size_t>(i)] = value;
        }
        auto doc = load(stereo_signal());
        apply(doc, *transform, values);
        auto message = test::check_golden(c.golden, doc.samples());
        INFO(message);
        CHECK(message.empty());
    }
}

TEST_CASE("Load and multiply matches golden output", "[golden]")
{
    auto [name, mode] = GENERATE(std::pair{"convolve", MultiplyMode::Convolve},
                                 std::pair{"correlate", MultiplyMode::Correlate},
                                 std::pair{"fun", MultiplyMode::Fun},
                                 std::pair{"a_b", MultiplyMode::AToTheB},
                                 std::pair{"phase_amp", MultiplyMode::PhaseAmp});

    DYNAMIC_SECTION(name)
    {
        static auto other = test::write_test_signal("other.wav", 2, kFrames / 2, 44100, 2);
        auto doc = load(stereo_signal());
        Progress progress;
        load_and_multiply(doc, other, mode, progress);
        auto message = test::check_golden(std::string("multiply-") + name, doc.samples());
        INFO(message);
        CHECK(message.empty());
    }
}

TEST_CASE("Load and multiply with a longer stereo sound uses both of its channels", "[core]")
{
    // The original read the second sound's channels at the wrong offset when
    // it was longer than the first one.
    auto longer = test::write_test_signal("longer.wav", 2, kFrames * 2, 44100, 3);
    auto doc = load(stereo_signal());
    auto other = load(longer);
    Progress progress;
    load_and_multiply(doc, longer, MultiplyMode::PhaseAmp, progress);
    // Phase/amp keeps the phases of the second sound, so the result's second
    // channel must have the phases of the second sound's second channel.
    const float* a = doc.channel(1).data();
    const float* b = other.channel(1).data();
    for (long i = 1; i < 100; ++i) {
        double pa = std::atan2(a[2 * i + 1], a[2 * i]);
        double pb = std::atan2(b[2 * i + 1], b[2 * i]);
        REQUIRE_THAT(pa, Catch::Matchers::WithinAbs(pb, 1e-3));
    }
}

TEST_CASE("Load and multiply rejects a channel mismatch", "[core]")
{
    auto mono = test::write_test_signal("mono.wav", 1, kFrames);
    auto doc = load(stereo_signal());
    Progress progress;
    CHECK_THROWS_AS(load_and_multiply(doc, mono, MultiplyMode::Convolve, progress), Error);
}

TEST_CASE("Transforms that write files leave the spectrum unchanged", "[core]")
{
    auto copy = test::temp_dir() / "split.wav";
    std::filesystem::copy_file(stereo_signal(), copy, std::filesystem::copy_options::overwrite_existing);
    auto doc = load(copy);
    auto before = doc.samples();

    apply(doc, *find_transform("split-real-imag"), {});
    CHECK(doc.samples() == before);
    CHECK(std::filesystem::exists(test::temp_dir() / "split-0.wav"));
    CHECK(std::filesystem::exists(test::temp_dir() / "split-1.wav"));

    apply(doc, *find_transform("comb-split"), {10, 3});
    CHECK(doc.samples() == before);
    CHECK(std::filesystem::exists(test::temp_dir() / "split-2.wav"));
}

TEST_CASE("Undo and redo restore the spectrum", "[undo]")
{
    auto doc = load(stereo_signal());
    UndoStack undo;
    Progress progress;

    auto original = doc.samples();
    undo.push(doc);
    gain(doc, {2.0}, progress);
    auto gained = doc.samples();
    REQUIRE(gained != original);

    CHECK(undo.can_undo());
    undo.undo(doc);
    CHECK(doc.samples() == original);
    CHECK_FALSE(undo.can_undo());

    CHECK(undo.can_redo());
    undo.redo(doc);
    CHECK(doc.samples() == gained);
    CHECK_FALSE(undo.can_redo());

    undo.undo(doc);
    undo.push(doc);  // Discards the redo step.
    CHECK_FALSE(undo.can_redo());
    CHECK(undo.undo_count() == 1);
}

TEST_CASE("Discarding the last undo step keeps the document", "[undo]")
{
    auto doc = load(stereo_signal());
    UndoStack undo;
    Progress progress;
    undo.push(doc);
    gain(doc, {2.0}, progress);
    auto gained = doc.samples();
    undo.push(doc);
    undo.discard_last();
    CHECK(doc.samples() == gained);
    CHECK(undo.undo_count() == 1);
    CHECK(undo.size() == 1);
    undo.undo(doc);
    CHECK(doc.samples() != gained);
}

TEST_CASE("The undo limit drops the oldest steps", "[undo]")
{
    auto doc = load(stereo_signal());
    UndoStack undo;
    undo.set_limit(2);
    Progress progress;
    for (int i = 0; i < 5; ++i) {
        undo.push(doc);
        gain(doc, {2.0}, progress);
    }
    CHECK(undo.undo_count() == 2);
}

TEST_CASE("Numbered paths keep the extension", "[core]")
{
    CHECK(numbered_path("/a/b/sound.wav", 3) == std::filesystem::path("/a/b/sound-3.wav"));
    CHECK(numbered_path("/a.dir/sound", 0) == std::filesystem::path("/a.dir/sound-0"));
    CHECK(numbered_path("sound", 12) == std::filesystem::path("sound-12"));
}

TEST_CASE("The registry is consistent", "[registry]")
{
    for (const auto& t : transforms()) {
        INFO(t.id);
        CHECK(t.apply != nullptr);
        CHECK(find_transform(t.id) == &t);
        for (const auto& p : t.parameters) {
            CHECK(p.minimum <= p.default_value);
            CHECK(p.default_value <= p.maximum);
        }
    }
}
