// src/Partitioner/Partitioner.hpp
#pragma once
#include "../Structure/Structure.hpp"
#include <random>
#include <vector>

class Timer;

// 初始化 2-way 分割
void initPartition2Way(HyperGraph& hg, int oldGroupIdx, int newGroupIdx, std::mt19937& seed, bool isInitial = false);

int setAllCellGainAndGetPmax(HyperGraph& hg, int gA, int gB);
void updateCellGains(HyperGraph& hg, Cell* baseCell, int toGroup);
void buildBuckets2Way(HyperGraph& hg, int gA, int gB);
Cell* getBaseCell(HyperGraph& hg, int gA, int gB, const double ratio1, const double ratio2);

int FM_2Way_pass(HyperGraph& hg, const int gA, const int gB, double ratio1, double ratio2);
void FM_2Way(HyperGraph& hg, int gA, int gB, double ratio1, double ratio2);

// k-way 分割（一次完整的初始分割 + FM）
// timer / deadlineSec：4-way 的全組對優化會在超過 deadline 時提早停止
void Partitioner_k_way(HyperGraph& hg, int k, std::mt19937& seed,
                       const Timer* timer = nullptr, double deadlineSec = 1e18);

// 4-way：反覆對全部 6 個 group 組合做 FM，直到 cut size 不再下降
void refine4WayAllPairs(HyperGraph& hg, const Timer* timer = nullptr, double deadlineSec = 1e18);

// ---- multi-start 用的輔助函式 ----
int computeCutSize(const HyperGraph& hg, int k);                 // 依目前各 net 的 count 計算 cut size
std::vector<int> saveAssignment(const HyperGraph& hg);           // 存下每顆 cell 的 group
void applyAssignment(HyperGraph& hg, const std::vector<int>& assign, int k); // 還原分組並重算 net count / group size
void resetPartition(HyperGraph& hg, int k);                      // 清空分組，準備下一次 multi-start
void setPartitionerVerbose(bool v);                              // 是否印出每個 FM pass 的資訊
