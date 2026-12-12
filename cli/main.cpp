// mammut-cli: analyze a sound, apply spectral transforms and resynthesize it.

#include <mammut/document.h>
#include <mammut/error.h>
#include <mammut/progress.h>
#include <mammut/registry.h>
#include <mammut/sound_io.h>

#include <chrono>
#include <cstdlib>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace {

void print_usage(std::ostream& os)
{
    os << "Usage: mammut-cli [options] INPUT OUTPUT\n"
          "\n"
          "Analyzes INPUT with one FFT over the whole sound, applies the transforms\n"
          "in the order given and writes the resynthesized sound to OUTPUT.\n"
          "\n"
          "Options:\n"
          "  -t, --transform NAME[:PARAM=VALUE,...]  Apply a transform (repeatable).\n"
          "  -m, --multiply FILE[:MODE]   Load FILE and multiply spectra. MODE is one of\n"
          "                               convolve (default), correlate, fun, a^b, phase-amp.\n"
          "  -d, --doubling N             Duration doublings (0-4) before analysis.\n"
          "  -n, --normalize              Normalize the output gain.\n"
          "  -s, --seed N                 Seed for transforms with random output.\n"
          "  -l, --list                   List transforms and their parameters.\n"
          "  -h, --help                   Show this help.\n";
}

void list_transforms()
{
    for (const auto& t : mammut::transforms()) {
        std::cout << t.id;
        if (t.stereo_only)
            std::cout << " (stereo only)";
        if (t.writes_files)
            std::cout << " (writes extra files)";
        std::cout << "\n";
        for (const auto& p : t.parameters) {
            std::cout << "    " << p.id << "=";
            if (p.type == mammut::ParameterType::Boolean)
                std::cout << (p.default_value != 0 ? "true" : "false");
            else
                std::cout << p.default_value << "  [" << p.minimum << ", " << p.maximum << "]";
            std::cout << "  " << p.label << "\n";
        }
    }
}

[[noreturn]] void fail(const std::string& message)
{
    std::cerr << "mammut-cli: " << message << "\n";
    std::exit(1);
}

struct Step {
    const mammut::TransformInfo* transform = nullptr;
    mammut::ParameterValues values;
    std::string multiply_file;
    mammut::MultiplyMode multiply_mode = mammut::MultiplyMode::Convolve;
};

double parse_value(const mammut::ParameterInfo& param, const std::string& text)
{
    if (param.type == mammut::ParameterType::Boolean) {
        if (text == "true" || text == "1" || text == "yes")
            return 1;
        if (text == "false" || text == "0" || text == "no")
            return 0;
        fail("invalid boolean '" + text + "' for parameter '" + param.id + "'");
    }
    char* end = nullptr;
    double value = std::strtod(text.c_str(), &end);
    if (text.empty() || *end != '\0')
        fail("invalid value '" + text + "' for parameter '" + param.id + "'");
    if (param.type == mammut::ParameterType::Integer && value != static_cast<long>(value))
        fail("parameter '" + param.id + "' must be an integer");
    return value;
}

Step parse_transform(std::string_view spec)
{
    Step step;
    auto colon = spec.find(':');
    auto name = spec.substr(0, colon);
    step.transform = mammut::find_transform(name);
    if (!step.transform)
        fail("unknown transform '" + std::string(name) + "' (use --list)");
    step.values = step.transform->defaults();
    if (colon == std::string_view::npos)
        return step;

    auto rest = spec.substr(colon + 1);
    while (!rest.empty()) {
        auto comma = rest.find(',');
        auto item = rest.substr(0, comma);
        auto eq = item.find('=');
        if (eq == std::string_view::npos)
            fail("expected PARAM=VALUE in '" + std::string(item) + "'");
        auto id = item.substr(0, eq);
        int index = step.transform->parameter_index(id);
        if (index < 0)
            fail("transform '" + step.transform->id + "' has no parameter '" + std::string(id) + "'");
        step.values[static_cast<size_t>(index)] =
            parse_value(step.transform->parameters[static_cast<size_t>(index)], std::string(item.substr(eq + 1)));
        rest = comma == std::string_view::npos ? std::string_view() : rest.substr(comma + 1);
    }
    return step;
}

Step parse_multiply(std::string_view spec)
{
    static const std::pair<std::string_view, mammut::MultiplyMode> modes[] = {
        {"convolve", mammut::MultiplyMode::Convolve},
        {"correlate", mammut::MultiplyMode::Correlate},
        {"fun", mammut::MultiplyMode::Fun},
        {"a^b", mammut::MultiplyMode::AToTheB},
        {"phase-amp", mammut::MultiplyMode::PhaseAmp},
    };
    Step step;
    auto colon = spec.rfind(':');
    if (colon != std::string_view::npos) {
        for (auto [name, mode] : modes) {
            if (name == spec.substr(colon + 1)) {
                step.multiply_mode = mode;
                spec = spec.substr(0, colon);
                break;
            }
        }
    }
    step.multiply_file = std::string(spec);
    return step;
}

}

int main(int argc, char** argv)
{
    std::vector<Step> steps;
    std::vector<std::string> files;
    mammut::AnalysisSettings analysis;
    mammut::SaveSettings save_settings;
    std::optional<std::uint64_t> seed;

    for (int i = 1; i < argc; ++i) {
        std::string_view arg = argv[i];
        auto next = [&]() -> std::string {
            if (i + 1 >= argc)
                fail("missing value for " + std::string(arg));
            return argv[++i];
        };
        if (arg == "-h" || arg == "--help") {
            print_usage(std::cout);
            return 0;
        } else if (arg == "-l" || arg == "--list") {
            list_transforms();
            return 0;
        } else if (arg == "-t" || arg == "--transform") {
            steps.push_back(parse_transform(next()));
        } else if (arg == "-m" || arg == "--multiply") {
            steps.push_back(parse_multiply(next()));
        } else if (arg == "-d" || arg == "--doubling") {
            analysis.duration_doublings = std::atoi(next().c_str());
        } else if (arg == "-n" || arg == "--normalize") {
            save_settings.normalize = true;
        } else if (arg == "-s" || arg == "--seed") {
            seed = std::strtoull(next().c_str(), nullptr, 10);
        } else if (!arg.empty() && arg[0] == '-') {
            fail("unknown option " + std::string(arg));
        } else {
            files.emplace_back(arg);
        }
    }

    if (files.size() != 2) {
        print_usage(std::cerr);
        return 1;
    }

    if (!seed)
        seed = static_cast<std::uint64_t>(std::chrono::system_clock::now().time_since_epoch().count());

    try {
        mammut::Progress progress;
        auto doc = mammut::analyze(files[0], analysis, progress);

        for (const auto& step : steps) {
            progress.reset();
            if (!step.transform) {
                mammut::load_and_multiply(doc, step.multiply_file, step.multiply_mode, progress);
                continue;
            }
            if (step.transform->stereo_only && doc.channels() != 2)
                fail("transform '" + step.transform->id + "' requires a stereo sound");
            mammut::TransformContext context{progress, (*seed)++, save_settings.normalize};
            step.transform->apply(doc, step.values, context);
        }

        progress.reset();
        mammut::save(doc, files[1], save_settings, progress);
    } catch (const mammut::Error& e) {
        fail(e.what());
    }
    return 0;
}
