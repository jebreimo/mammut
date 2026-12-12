#pragma once

#include <stdexcept>

namespace mammut {

// Thrown by core operations that fail, with a message for the user.
class Error : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

}
