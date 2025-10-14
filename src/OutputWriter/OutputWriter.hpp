#pragma once
#include <string>
#include "../Structure/Structure.hpp"

//GroupA=group0, GroupB=group1
void writeOutput2Way(const std::string& outPath, const HyperGraph& hg, bool sortNames);

void writeOutput4Way(const std::string& outPath, const HyperGraph& hg, bool sortNames);

void writeOutputkWay(const std::string& outPath, const HyperGraph& hg, const int k);