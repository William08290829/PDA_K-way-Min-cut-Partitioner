#include "Partitioner.hpp"
#include <iostream>
#include <algorithm>
#include <random>
#include <cstdlib>

// 2-way: 0.45, 0.55
// 4-way: 0.225, 0.275
static inline bool isBalanced(long long A_size, long long total_size, double ratio1, double ratio2) {
    return (A_size >= (total_size * ratio1)) && (A_size <= (total_size * ratio2));
}

void initPartition2Way(HyperGraph& hg, double ratio, int oldGroupIdx, int newGroupIdx, bool isInitial) {
    std::vector<int> idx;
    idx.reserve(hg.cells.size());
    for (size_t i = 0; i < hg.cells.size(); i++) {
        if (hg.cells[i]->group == oldGroupIdx) {
            idx.push_back((int)i);
        }
    }
    if (idx.empty()) {
        hg.groups[oldGroupIdx].size = 0; // 沒東西可切
        return;
    }
    
    // 依照 cell size 由大到小排序
    std::sort(idx.begin(), idx.end(), [&hg](int a, int b) {
        return hg.cells[a]->size > hg.cells[b]->size;
    });

    // 隨機打亂同等大小的 cell（避免固定排序偏差）
    // 給定種子
    std::mt19937 seed(42);
    for (size_t i = 0; i < idx.size();) {
        size_t j = i + 1;
        while (j < idx.size() && hg.cells[idx[j]]->size == hg.cells[idx[i]]->size) j++;
        std::shuffle(idx.begin() + i, idx.begin() + j, seed);
        i = j;
    }

    // idx: cell id 由大到小排序
    long long oldGroup_size = 0, newGroup_size = 0;
    long long totalSize = hg.totalCellSize;
    for (int i : idx) {
        Cell* c = hg.cells[i].get();
        const int w = c->size;

        // 看哪邊比較小就放哪邊
        if (oldGroup_size <= newGroup_size) {
            // 放舊組
            c->group = oldGroupIdx; 
            oldGroup_size += w;
            
            if (isInitial) {
                for (auto* n : c->nets) {
                    n->countRef(oldGroupIdx)++;
                    // std::cout << n->name << " oldGroupIdx=" << oldGroupIdx << " count=" << n->countRef(oldGroupIdx) << "\n";
                }
            }

        } else {
            // 放新組
            c->group = newGroupIdx; 
            newGroup_size += w;
            for (auto* n : c->nets) {
                n->countRef(newGroupIdx)++;
                // std::cout << n->name << " newGroupIdx=" << newGroupIdx << " count=" << n->countRef(newGroupIdx) << "\n";
                if (!isInitial) {
                    n->countRef(oldGroupIdx)--; // 從舊組扣掉
                }
            }
        }
    }

    hg.groups[oldGroupIdx].size = oldGroup_size;
    hg.groups[newGroupIdx].size = newGroup_size;
}

void buildBuckets2Way(HyperGraph& hg, int gA, int gB) {

    const int Pmax = setAllCellGainAndGetPmax(hg, gA, gB);  // Gain可能可以不用從新算，但Pmax需要
    // 準備兩邊 bucket
    // if ((int)hg.groups.size() <= std::max(gA, gB))
    //     hg.groups.resize(std::max(gA, gB) + 1);
    
    hg.groups[gA].init(Pmax);
    hg.groups[gB].init(Pmax);

    // 把屬於這兩組的 cell 放入對應桶
    for (auto& up : hg.cells) {
        Cell* v = up.get();
        if (v->group != gA && v->group != gB) {
            continue;
        }

        // 夾在範圍內 (保險)
        // if (v->gain >  hg.groups[v->group].Pmax) 
        //     v->gain =  hg.groups[v->group].Pmax;
        // if (v->gain < -hg.groups[v->group].Pmax) 
        //     v->gain = -hg.groups[v->group].Pmax;

        // 插入自己目前所在 group 的桶
        hg.groups[v->group].insert(v);
    }
}

inline void computeGain(Cell* v, int gA, int gB) {
    v->gain = 0;
    const bool inA = (v->group == gA);

    for (const Net* n : v->nets) {
        int cA = n->countRef(gA);
        int cB = n->countRef(gB);

        if (inA) {  // 目前在A
            // move A->B
            if (cA == 1) v->gain++;
            if (cB == 0) v->gain--;
        } else {
            // move B->A
            if (cB == 1) v->gain++;
            if (cA == 0) v->gain--;
        }
    }
}


int setAllCellGainAndGetPmax(HyperGraph& hg, int gA, int gB) {
    int Pmax = 0;
    for (auto& up : hg.cells) {
        Cell* v = up.get();

        if (v->group != gA && v->group != gB) {
            continue;
        }
        v->resetState();    // clear prev/next, gain, locked
        computeGain(v, gA, gB);
        Pmax = std::max(Pmax, static_cast<int>(up->nets.size())); // Pmax 最多連接的 net 數
    }
    return Pmax;
}

// 更新 baseCell 移動後，其他 cell 的 gain. O(P)
void updateCellGains(HyperGraph& hg, Cell* baseCell, int toGroup) {
    const int fromGroup = baseCell->group;

    baseCell->locked = true;    // Lock baseCell
    hg.groups[fromGroup].remove(baseCell); // 從 fromGroup 桶移除
    baseCell->group = toGroup;
    hg.groups[fromGroup].size -= baseCell->size;
    hg.groups[toGroup].size += baseCell->size;

    for (Net* n : baseCell->nets) {
        const int From = n->countRef(fromGroup);
        const int To = n->countRef(toGroup);

        // 更新其他 cell gain
        if (To == 0) { // To 那邊no cell，其他 cell gain +1
            for (Cell* u : n->cells) {
                if (u->group == fromGroup && !u->locked) {
                    hg.groups[fromGroup].moveToGain(u, u->gain + 1);
                }
            }
        }
        else if (To == 1) { // To 那邊只有一個cell，其cell gain -1
            for (Cell* u : n->cells) {
                if (u->group == toGroup && !u->locked) {
                    hg.groups[toGroup].moveToGain(u, u->gain - 1);
                    break; // 只會有一個
                }
            }
        }

        n->countRef(fromGroup)--;
        n->countRef(toGroup)++;

        if (From == 1) { // baseCell 是 From 唯一的 cell，其他 cell gain -1
            for (Cell* u : n->cells) {
                if (u->group == toGroup && !u->locked) {
                    hg.groups[toGroup].moveToGain(u, u->gain - 1);
                }
            }
        }
        else if (From == 2) { // baseCell 是 From 的其中一個 cell，From的唯一cell gain +1
            for (Cell* u : n->cells) {
                if (u->group == fromGroup && !u->locked) {
                    hg.groups[fromGroup].moveToGain(u, u->gain + 1);
                    break; // 只會有一個
                }
            }
        }
    }
}

Cell* getBaseCell(HyperGraph& hg, int gA, int gB, const double ratio1, const double ratio2) {

    auto topBase = [&](int from, int to)->Cell*{
        // 從 from 的bucketList由高到低掃，找到第一個cell可行的
        auto& gp = hg.groups[from];
        if (gp.empty()) return nullptr;
        for (int p = gp.Pmax; p >= -gp.Pmax; --p) {
            Node& head = gp.bucketList[gp.idx(p)];

            for (Cell* c = static_cast<Cell*>(head.next); c; c = static_cast<Cell*>(c->next)) {
                if (c->locked) continue;
                long long newToSize = hg.groups[to].size + c->size;
                long long newFromSize = hg.groups[from].size - c->size;
                if (isBalanced(newToSize, hg.totalCellSize, ratio1, ratio2) &&
                    isBalanced(newFromSize, hg.totalCellSize, ratio1, ratio2)) {
                    return c;
                }
            }
        }
        return nullptr;
    };

    if (hg.groups[gA].size > hg.groups[gB].size) {
        Cell* a = topBase(gA, gB);
        return a;
    } else {
        Cell* b = topBase(gB, gA);
        return b;
    }
    // Cell* a = topBase(gA, gB);
    // Cell* b = topBase(gB, gA);
    // if (!a) return b;
    // if (!b) return a;
    // return (a->gain >= b->gain ? a : b);
}


int FM_2Way_pass(HyperGraph& hg, const int gA, const int gB, double ratio1, double ratio2) {
    buildBuckets2Way(hg, gA, gB);   // 建立bucket list 包含重新計算所有 cell gain和 Pmax
    int partialSum = 0, maxPartialSum = 0;
    int bestStep = 0;
    std::vector<Cell*> stepRecord; // 紀錄移動過的 cell
    stepRecord.reserve(hg.cells.size());

    int stepCount = 0;

    while (!hg.groups[gA].empty() || !hg.groups[gB].empty()) {  // 改過從size -> empty
        // std::cout << "getBaseCell\n";
        Cell* baseCell = getBaseCell(hg, gA, gB, ratio1, ratio2);
        // std::cout << "Got baseCell\n";
        if (!baseCell) break; // 沒有可移動的cell
        stepRecord.push_back(baseCell);
        ++stepCount;
        if (stepCount % 10000 == 0) { // 防止無限迴圈
            // std::cout << "Step " << stepCount << ", partialSum=" << partialSum << ", maxPartialSum=" << maxPartialSum << "\n";
        }
        // std::cout << "Move baseCell " << baseCell->name << " gain=" << baseCell->gain 
        //           << " from group " << baseCell->group << " to group " << (baseCell->group == gA ? gB : gA) << "\n";

        const int gain = baseCell->gain;
        partialSum += gain;

        // 更新其他 cell gain 且會Lock baseCell
        updateCellGains(hg, baseCell, (baseCell->group == gA ? gB : gA));
        if (partialSum > maxPartialSum) {
            maxPartialSum = partialSum;
            bestStep = (int)stepRecord.size();
        }
    }

    // 回復到best step
    for (int i = (int)stepRecord.size() - 1; i >= bestStep; --i) {
        Cell* c = stepRecord[i];
        const int currentGroup = c->group;
        const int previousGroup = (currentGroup == gA ? gB : gA);

        hg.groups[currentGroup].size -= c->size;
        c->group = previousGroup;
        hg.groups[previousGroup].size += c->size;

        // 回復 net count
        for (Net* n : c->nets) {
            n->countRef(previousGroup)++;
            n->countRef(currentGroup)--;
        }
        c->locked = false;
    }

    return maxPartialSum;
}

void FM_2Way(HyperGraph& hg, int gA, int gB, double ratio1, double ratio2) {
    int passCount = 0;
    std::cout << "----FM 2-Way Optimization Start----\n";
    while (true) {
        int maxPartialSum = FM_2Way_pass(hg, gA, gB, ratio1, ratio2);
        std::cout << "----PASS " << passCount + 1 << " complete----\n";
        std::cout << "Max Partial Sum: " << maxPartialSum << "\n";
        if (maxPartialSum <= 0) break;  // 無增益，結束
        passCount++;
    }
}

void Partitioner_k_way(HyperGraph& hg, int k) {
    if (k == 2) {
        hg.groups.resize(2);
        initPartition2Way(hg, 
                         static_cast<double>(0.45 + 0.55)/2,
                         0, 1, true);

        std::cout << "===== Initial Partition =====\n";
        std::cout << "Group A size: " << hg.groups[0].size << "\n";
        std::cout << "Group B size: " << hg.groups[1].size << "\n";
        std::cout << "Group A ratio: " << static_cast<double>(hg.groups[0].size) / hg.totalCellSize << "\n";
        std::cout << "Group B ratio: " << static_cast<double>(hg.groups[1].size) / hg.totalCellSize << "\n";
        std::cout << "=============================\n\n";

        FM_2Way(hg, 0, 1, 0.45, 0.55);
        std::cout << "2-way Pmax: " << hg.groups[0].Pmax << "\n";
    } else {    
        // 4-way
        hg.groups.resize(4);

        // 2-way 切分 (0,1)
        initPartition2Way(hg, 
                         static_cast<double>(0.45 + 0.55)/2,
                         0, 1, true);
        std::cout << "===== Initial Partition =====\n";
        std::cout << "Group A size: " << hg.groups[0].size << "\n";
        std::cout << "Group B size: " << hg.groups[1].size << "\n";
        std::cout << "Group A ratio: " << static_cast<double>(hg.groups[0].size) / hg.totalCellSize << "\n";
        std::cout << "Group B ratio: " << static_cast<double>(hg.groups[1].size) / hg.totalCellSize << "\n";
        std::cout << "=============================\n\n";
        FM_2Way(hg, 0, 1, 0.45, 0.55);
        std::cout << "2-way Pmax: " << hg.groups[0].Pmax << "\n";
        
        // 2-way 切分 (2,3)
        initPartition2Way(hg,
                         static_cast<double>(0.225 + 0.275)/2,
                         0, 2);  
        initPartition2Way(hg,
                         static_cast<double>(0.225 + 0.275)/2,
                         1, 3);
        std::cout << "===== Initial Partition =====\n";
        std::cout << "Group A size: " << hg.groups[0].size << "\n";
        std::cout << "Group B size: " << hg.groups[1].size << "\n";
        std::cout << "Group C size: " << hg.groups[2].size << "\n";
        std::cout << "Group D size: " << hg.groups[3].size << "\n";
        std::cout << "Group A ratio: " << static_cast<double>(hg.groups[0].size) / hg.totalCellSize << "\n";
        std::cout << "Group B ratio: " << static_cast<double>(hg.groups[1].size) / hg.totalCellSize << "\n";
        std::cout << "Group C ratio: " << static_cast<double>(hg.groups[2].size) / hg.totalCellSize << "\n";
        std::cout << "Group D ratio: " << static_cast<double>(hg.groups[3].size) / hg.totalCellSize << "\n";
        std::cout << "=============================\n\n";
        FM_2Way(hg, 2, 3, 0.225, 0.275);
        std::cout << "2nd 2-way Pmax: " << hg.groups[0].Pmax << ", " << hg.groups[1].Pmax << "\n";
        
        // 再次優化
        // 2-way 切分 (0,2)
        std::cout << "===== 2nd Round Optimization =====\n";
        FM_2Way(hg, 0, 2, 0.225, 0.275);
        // 2-way 切分 (1,3)
        FM_2Way(hg, 1, 3, 0.225, 0.275);
    }
}
