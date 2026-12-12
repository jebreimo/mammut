#pragma once

// Describes every transform and its parameters, so hosts (GUI, CLI, tests)
// can present and run them generically.

#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace mammut {

class Document;
class Progress;

enum class ParameterType { Real, Integer, Boolean };

struct ParameterInfo {
    std::string id;     // e.g. "block-size"
    std::string label;  // e.g. "Block size (%)"
    ParameterType type = ParameterType::Real;
    double default_value = 0;
    double minimum = 0;
    double maximum = 1;
};

// Values for a transform's parameters, in the order of TransformInfo::parameters.
// Booleans are 0 or 1.
using ParameterValues = std::vector<double>;

struct TransformContext {
    Progress& progress;
    std::uint64_t seed = 0;  // Used by transforms with random output.
    bool normalize = false;  // Used by transforms that write files.
};

struct TransformInfo {
    std::string id;    // e.g. "block-swap"
    std::string name;  // e.g. "Block Swap"
    std::string description;
    std::vector<ParameterInfo> parameters;
    bool stereo_only = false;
    bool writes_files = false;
    bool random = false;
    void (*apply)(Document&, std::span<const double>, TransformContext&) = nullptr;

    ParameterValues defaults() const;
    // Index of the parameter with the given id, or -1.
    int parameter_index(std::string_view parameter_id) const;
};

const std::vector<TransformInfo>& transforms();
const TransformInfo* find_transform(std::string_view id);

}
