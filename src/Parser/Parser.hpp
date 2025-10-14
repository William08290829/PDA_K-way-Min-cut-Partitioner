#pragma once
#include <string>
#include "../Structure/Structure.hpp"

class Parser {
public:
    static bool parse(const std::string& filename, HyperGraph& hg);
};
    