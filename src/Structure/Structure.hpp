#pragma once
#include <memory>
#include <string>
#include <vector>
#include <unordered_map>
#include <limits>

struct Node {
    Node* prev;
    Node* next;
    Node() : prev(nullptr), next(nullptr) {}
    void unlink() { prev = next = nullptr; }
};

struct Net; // 前置聲明

struct Cell : Node {
    int id{};
    std::string name;
    int size{};
    int group{0};      // 2-way: 0/1, 4-way: 0..3
    bool locked{false};

    std::vector<Net* > nets;
    int gain{0};
    
    void resetState() {
        locked = false;
        gain = 0;
        unlink();
    }
};

struct Net {
    int id{};
    std::string name;
    std::vector<Cell*> cells;  
    
    int count[4] = {0, 0, 0, 0};   // 各組（A/B/C/D）在這條 net 上的 cell 數量

    // 直接用陣列索引，避免 switch 分支（updateCellGains 的熱點）
    inline int& countRef(int g) { return count[g]; }
    inline const int& countRef(int g) const { return count[g]; }
};

struct Group {
    long long size{0};
    int Pmax{0};    // 最大範圍 [-Pmax, Pmax]
    std::vector<Node> bucketList;   // 第一個Node為空桶頂   大小為 2*Pmax+1
    int cellCount{0};   // 目前在 bucket 裡的 cell 數，讓 empty() 變成 O(1)
    int maxIdx{-1};     // 最高非空 bucket 的 index 上界（insert 時更新，掃描時往下修正）

    // gain -> bucketList index
    inline int idx(int gain) const {
        return gain + Pmax; // gain範圍 [-Pmax, Pmax]
    }

    void init(int P) {
        Pmax = P;
        bucketList.assign(2 * P + 1, Node{}); // 每個 head 的 prev/next 皆為 nullptr
        cellCount = 0;
        maxIdx = -1;
    }

    // 將 cell 插入對應 gain 的桶中 O(1)
    void insert(Cell* c) {
        const int g = c->gain;
        Node* head = &bucketList[idx(g)];
        c->prev = head;
        c->next = head->next;
        if (head->next) head->next->prev = c;   // 如果 head 後面有東西，更新 next 的 prev
        head->next = c;
        ++cellCount;
        if (idx(g) > maxIdx) maxIdx = idx(g);
    }

    // 從桶中移除 cell O(1)
    void remove(Cell* c) {
        if (!c->prev && !c->next) return;  // 視為不在桶內
        if (c->prev) {   // 如果cell在list中
            c->prev->next = c->next;
        }
        if (c->next) {   // 如果cell不為尾巴
            c->next->prev = c->prev;
        }

        c->unlink();
        --cellCount;
    }

    // 將 cell 從一個 gain 桶移動到另一個 gain 桶 O(1)
    void moveToGain(Cell* c, int newGain) {
        remove(c);
        c->gain = newGain;
        insert(c);
    }

    // 取得最大 gain 的 cell，若無則回傳 nullptr O(1)
    Cell* getMaxGainCell() {
        int MaxGain = maxIdx - Pmax;   // 從最高非空 bucket 的上界開始
        while (MaxGain >= -Pmax) {
            Node& head = bucketList[idx(MaxGain)];
            Cell* first = static_cast<Cell*>(head.next);
            if (first == nullptr) { --MaxGain; continue; }
            remove(first);  // 會順帶維護 MaxGain
            return first;
        }
        return nullptr; // 無可移動 cell
    }

    bool empty() const { return cellCount == 0; }
};

struct HyperGraph {
    // HyperGraph 結束生命週期，unique_ptr 會自動刪除物件
    std::vector<std::unique_ptr<Cell>> cells;
    std::vector<std::unique_ptr<Net>>  nets;

    std::unordered_map<std::string, Cell*> strToCell;

    long long totalCellSize{0};

    std::vector<Group> groups;
};
