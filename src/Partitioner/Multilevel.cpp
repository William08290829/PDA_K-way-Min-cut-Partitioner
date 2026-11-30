// src/Partitioner/Multilevel.cpp
#include "Multilevel.hpp"
#include "Partitioner.hpp"
#include "LegacyRandom.hpp"
#include "../Timer/Timer.hpp"
#include <algorithm>
#include <climits>

// ============================================================
// Coarsening 步驟 1：配對
// ============================================================
int matchCells(const HyperGraph& fine, std::mt19937& rng, long long maxClusterSize,
               int maxNetSize, std::vector<int>& fineToCoarse) {
    const int n = (int)fine.cells.size();
    fineToCoarse.assign(n, -1);

    // 隨機拜訪順序（用 legacyShuffle，確保不同編譯器結果一致）
    std::vector<int> order(n);
    for (int i = 0; i < n; ++i) order[i] = i;
    legacyShuffle(order.begin(), order.end(), rng);

    std::vector<double> score(n, 0.0);
    std::vector<int> touched;
    int numCoarse = 0;

    for (int ui : order) {
        if (fineToCoarse[ui] != -1) continue;   // 已經配對過
        const Cell* u = fine.cells[ui].get();

        // 累加每個候選鄰居的分數
        touched.clear();
        for (const Net* net : u->nets) {
            const int sz = (int)net->cells.size();
            if (sz < 2 || sz > maxNetSize) continue;
            const double w = 1.0 / (sz - 1);
            for (const Cell* v : net->cells) {
                if (v == u || fineToCoarse[v->id] != -1) continue;
                if ((long long)u->size + v->size > maxClusterSize) continue;
                if (score[v->id] == 0.0) touched.push_back(v->id);
                score[v->id] += w;
            }
        }

        // 依 cluster 大小正規化：rating = score / (size(u) × size(v))，
        // 讓小 cluster 優先合併、避免大 cluster 互相合併（hMETIS 的 heavy-edge rating）
        for (int vi : touched)
            score[vi] /= (double)u->size * (double)fine.cells[vi]->size;

        // 選 rating 最高的；同分時選 size 較小的（對平衡較有利），再同分選先遇到的
        int best = -1;
        for (int vi : touched) {
            if (best == -1 || score[vi] > score[best] ||
                (score[vi] == score[best] && fine.cells[vi]->size < fine.cells[best]->size)) {
                best = vi;
            }
        }
        for (int vi : touched) score[vi] = 0.0;

        fineToCoarse[ui] = numCoarse;
        if (best != -1) fineToCoarse[best] = numCoarse;   // 找不到鄰居就自己單獨一顆
        ++numCoarse;
    }
    return numCoarse;
}

// ============================================================
// Coarsening 步驟 2、3：建粗一層的 cell 與 net
// ============================================================
std::unique_ptr<HyperGraph> buildCoarse(const HyperGraph& fine, const std::vector<int>& fineToCoarse,
                                        int numCoarse, int k) {
    std::unique_ptr<HyperGraph> cg(new HyperGraph());
    cg->cells.reserve(numCoarse);
    for (int i = 0; i < numCoarse; ++i) {
        std::unique_ptr<Cell> c(new Cell());
        c->id = i;
        c->size = 0;
        cg->cells.emplace_back(std::move(c));
    }
    for (size_t i = 0; i < fine.cells.size(); ++i)
        cg->cells[fineToCoarse[i]]->size += fine.cells[i]->size;
    cg->totalCellSize = fine.totalCellSize;

    // net：換成粗 cell 並去重（stamp 記錄這顆粗 cell 最後被加進哪條 net）
    std::vector<int> stamp(numCoarse, -1);
    std::vector<int> members;
    cg->nets.reserve(fine.nets.size());
    for (size_t j = 0; j < fine.nets.size(); ++j) {
        members.clear();
        for (const Cell* c : fine.nets[j]->cells) {
            const int cc = fineToCoarse[c->id];
            if (stamp[cc] != (int)j) {
                stamp[cc] = (int)j;
                members.push_back(cc);
            }
        }
        if (members.size() < 2) continue;   // 只剩 1 顆 cell，永遠不會被切 → 刪除

        std::unique_ptr<Net> net(new Net());
        net->id = (int)cg->nets.size();
        net->cells.reserve(members.size());
        for (int cc : members) {
            Cell* c = cg->cells[cc].get();
            net->cells.push_back(c);
            c->nets.push_back(net.get());
        }
        cg->nets.emplace_back(std::move(net));
    }
    cg->groups.resize(k);
    return cg;
}

// ============================================================
// Uncoarsening：投影
// ============================================================
void projectPartition(const HyperGraph& coarse, HyperGraph& fine,
                      const std::vector<int>& fineToCoarse, int k) {
    std::vector<int> assign(fine.cells.size());
    for (size_t i = 0; i < fine.cells.size(); ++i)
        assign[i] = coarse.cells[fineToCoarse[i]]->group;
    applyAssignment(fine, assign, k);   // 重算 net count 與 group size
}

bool isPartitionBalanced(const HyperGraph& hg, int k) {
    const double lo = (k == 2) ? 0.45 : 0.225;
    const double hi = (k == 2) ? 0.55 : 0.275;
    std::vector<long long> sz(k, 0);
    for (const auto& up : hg.cells) sz[up->group] += up->size;
    for (int g = 0; g < k; ++g) {
        if (sz[g] < hg.totalCellSize * lo || sz[g] > hg.totalCellSize * hi) return false;
    }
    return true;
}

// ============================================================
// 一次完整的 V-cycle
// ============================================================
int multilevelPartition(HyperGraph& hg, int k, std::mt19937& rng, const MultilevelConfig& cfg,
                        const Timer* timer, double deadlineSec) {
    hg.groups.resize(k);

    // ---- Coarsening ----
    std::vector<HyperGraph*> levels(1, &hg);                 // levels[0] = 原圖
    std::vector<std::unique_ptr<HyperGraph>> owned;          // 粗層的擁有者
    std::vector<std::vector<int>> maps;                      // maps[l]: levels[l] → levels[l+1]
    const long long maxClusterSize = std::max<long long>(
        1, (long long)(cfg.clusterSizeFactor * hg.totalCellSize / cfg.coarsestTarget));

    while ((int)levels.back()->cells.size() > cfg.coarsestTarget) {
        const HyperGraph& fine = *levels.back();
        std::vector<int> f2c;
        const int numCoarse = matchCells(fine, rng, maxClusterSize, cfg.maxNetSize, f2c);
        if (numCoarse > cfg.minShrink * fine.cells.size()) break;   // 縮不下去
        owned.push_back(buildCoarse(fine, f2c, numCoarse, k));
        maps.push_back(std::move(f2c));
        levels.push_back(owned.back().get());
    }

    // ---- 最粗層初始分割：跑多次取最好（只考慮平衡的結果）----
    HyperGraph& coarsest = *levels.back();
    std::vector<int> bestAssign;
    int bestCut = INT_MAX;
    for (int t = 0; t < cfg.initialTries; ++t) {
        resetPartition(coarsest, k);
        std::mt19937 seed((unsigned)rng());
        Partitioner_k_way(coarsest, k, seed, timer, deadlineSec);
        if (!isPartitionBalanced(coarsest, k)) continue;
        const int cut = computeCutSize(coarsest, k);
        if (cut < bestCut) {
            bestCut = cut;
            bestAssign = saveAssignment(coarsest);
        }
    }
    if (bestAssign.empty()) return -1;   // 最粗層找不到平衡的分割
    applyAssignment(coarsest, bestAssign, k);

    // ---- Uncoarsening：逐層投影 + FM 微調 ----
    for (int l = (int)levels.size() - 2; l >= 0; --l) {
        projectPartition(*levels[l + 1], *levels[l], maps[l], k);
        if (k == 2) FM_2Way(*levels[l], 0, 1, 0.45, 0.55);
        else refine4WayAllPairs(*levels[l], timer, deadlineSec);
    }

    if (!isPartitionBalanced(hg, k)) return -1;
    return computeCutSize(hg, k);
}
