// src/Partitioner/Multilevel.hpp
#pragma once
#include "../Structure/Structure.hpp"
#include <memory>
#include <random>
#include <vector>

class Timer;

// Multilevel 參數
struct MultilevelConfig {
    int coarsestTarget = 200;      // cell 數不超過這個值就停止 coarsening
    int maxNetSize = 50;           // 超過這個 pin 數的 net 不參與配對評分
    double minShrink = 0.9;        // 這一層縮小後仍超過 0.9 倍就停止（合併不下去）
    double clusterSizeFactor = 1.5;// 合併大小上限 = factor × 總面積 / coarsestTarget
    int initialTries = 10;         // 最粗層做幾次初始分割，取最好
};

// Coarsening 步驟 1：隨機順序配對（rating = Σ 1/(|n|-1) ÷ (size(u)·size(v))）。
// 回傳粗一層的 cell 數；fineToCoarse[i] = 細層 cell i 所屬的粗 cell 編號
int matchCells(const HyperGraph& fine, std::mt19937& rng, long long maxClusterSize,
               int maxNetSize, std::vector<int>& fineToCoarse);

// Coarsening 步驟 2、3：依 fineToCoarse 建出粗一層的 HyperGraph
// （size 相加；net 換成粗 cell 並去重；只剩 1 顆 cell 的 net 刪除；相同的 net 保留成多條）
std::unique_ptr<HyperGraph> buildCoarse(const HyperGraph& fine, const std::vector<int>& fineToCoarse,
                                        int numCoarse, int k);

// Uncoarsening 投影：細層 cell 沿用所屬粗 cell 的組別，並重算 net count / group size
void projectPartition(const HyperGraph& coarse, HyperGraph& fine,
                      const std::vector<int>& fineToCoarse, int k);

// 每組大小是否都在平衡範圍內（2-way: 0.45~0.55，4-way: 0.225~0.275）
bool isPartitionBalanced(const HyperGraph& hg, int k);

// 一次完整的 multilevel V-cycle：coarsen → 最粗層初始分割 → 逐層投影 + FM 微調。
// 結果寫回 hg 的分組；回傳 cut size，若結果不平衡則回傳 -1
int multilevelPartition(HyperGraph& hg, int k, std::mt19937& rng, const MultilevelConfig& cfg,
                        const Timer* timer = nullptr, double deadlineSec = 1e18);
