#include "OutputWriter.hpp"
#include <fstream>
#include <iostream>
#include <algorithm>

static inline int computeCutSize2Way(const HyperGraph& hg, int gX, int gY) {
    int cut = 0;
    for (const auto& upN : hg.nets) {
        const Net& n = *upN.get();
        if (n.countRef(gX) > 0 && n.countRef(gY) > 0) cut++;
    }
    return cut;
}

static inline int computeCutSize4Way(const HyperGraph& hg) {
    int cut = 0;
    for (const auto& upN : hg.nets) {
        const Net& n = *upN.get();
        int kinds = 0;
        if (n.count[0] > 0) ++kinds;
        if (n.count[1] > 0) ++kinds;
        if (n.count[2] > 0) ++kinds;
        if (n.count[3] > 0) ++kinds;
        if (kinds >= 2) ++cut;
    }
    return cut;
}


static void collectGroup(const HyperGraph& hg, int g, std::vector<const Cell*>& out) {
    out.clear();
    out.reserve(hg.cells.size());
    for (const auto& up : hg.cells) {
        const Cell* c = up.get();
        if (c->group == g) out.push_back(c);
    }
}

void writeOutput2Way(const std::string& outPath, const HyperGraph& hg, bool sortNames = false) {
    // 分組
    std::vector<const Cell*> GA, GB;
    collectGroup(hg, 0, GA);
    collectGroup(hg, 1, GB);

    if (sortNames) {
        auto byName = [](const Cell* a, const Cell* b){ return a->name < b->name; };
        std::sort(GA.begin(), GA.end(), byName);
        std::sort(GB.begin(), GB.end(), byName);
    }

    const int cutsize = computeCutSize2Way(hg, 0, 1);

    std::ofstream fout(outPath.c_str());
    if (!fout.is_open()) {
        std::cerr << "[Writer] Cannot open \"" << outPath << "\" for write.\n";
    }

    fout << "CutSize " << cutsize << "\n";

    fout << "GroupA " << GA.size() << "\n";
    for (const Cell* c : GA) fout << c->name << "\n";

    fout << "GroupB " << GB.size() << "\n";
    for (const Cell* c : GB) fout << c->name << "\n";

    // 輸出已寫入的檔案
    std::cout << "[Writer] Output written to \"" << outPath << "\"\n";

}

void writeOutput4Way(const std::string& outPath, const HyperGraph& hg, bool sortNames = false) {
    std::vector<const Cell*> G0, G1, G2, G3;
    collectGroup(hg, 0, G0);
    collectGroup(hg, 1, G1);
    collectGroup(hg, 2, G2);
    collectGroup(hg, 3, G3);

    if (sortNames) {
        auto byName = [](const Cell* a, const Cell* b){ return a->name < b->name; };
        std::sort(G0.begin(), G0.end(), byName);
        std::sort(G1.begin(), G1.end(), byName);
        std::sort(G2.begin(), G2.end(), byName);
        std::sort(G3.begin(), G3.end(), byName);
    }

    const int cutsize = computeCutSize4Way(hg);

    std::ofstream fout(outPath.c_str());
    if (!fout) {
        std::cerr << "[Writer] Cannot open \"" << outPath << "\" for write.\n";
    }

    // 格式：CutSize / GroupA / GroupB / GroupC / GroupD
    fout << "CutSize " << cutsize << "\n";

    fout << "GroupA " << G0.size() << "\n";
    for (const Cell* c : G0) fout << c->name << "\n";

    fout << "GroupB " << G1.size() << "\n";
    for (const Cell* c : G1) fout << c->name << "\n";

    // 下面兩段只有在助教允許輸出 C/D 時才加
    fout << "GroupC " << G2.size() << "\n";
    for (const Cell* c : G2) fout << c->name << "\n";

    fout << "GroupD " << G3.size() << "\n";
    for (const Cell* c : G3) fout << c->name << "\n";

    std::cout << "[Writer] Output written to \"" << outPath << "\"\n";
}

void writeOutputkWay(const std::string& outPath, const HyperGraph& hg, const int k) {
    if (k == 2) writeOutput2Way(outPath, hg);
    else writeOutput4Way(outPath, hg);
}
