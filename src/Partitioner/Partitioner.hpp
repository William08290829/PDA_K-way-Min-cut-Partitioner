// src/Partitioner/Partitioner.hpp
#pragma once
#include "../Structure/Structure.hpp"
#include <random>

// 初始化 2-way 分割
void initPartition2Way(HyperGraph& hg, int oldGroupIdx, int newGroupIdx, std::mt19937& seed, bool isInitial = false);

int setAllCellGainAndGetPmax(HyperGraph& hg, int gA, int gB);
void updateCellGains(HyperGraph& hg, Cell* baseCell, int toGroup);
void buildBuckets2Way(HyperGraph& hg, int gA, int gB);
Cell* getBaseCell(HyperGraph& hg, int gA, int gB, const double ratio1, const double ratio2);

int FM_2Way_pass(HyperGraph& hg, const int gA, const int gB, double ratio1, double ratio2);
void FM_2Way(HyperGraph& hg, int gA, int gB, double ratio1, double ratio2);

// k-way 分割
void Partitioner_k_way(HyperGraph& hg, int k, std::mt19937& seed);
