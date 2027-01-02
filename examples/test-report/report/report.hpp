#pragma once

#include <iosfwd>
#include <string>

namespace report {

struct Summary {
    std::string text;
    bool passed;
};

Summary summarize(std::istream& input);

} // namespace report
