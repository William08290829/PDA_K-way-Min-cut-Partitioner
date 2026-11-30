#include "Parser/ArgumentParser.hpp"
#include "Parser/Parser.hpp"
#include "Partitioner/Partitioner.hpp"
#include "Partitioner/Multilevel.hpp"
#include "OutputWriter/OutputWriter.hpp"
#include "Timer/Timer.hpp"
#include <iostream>
#include <random>
#include <vector>
#include <climits>
using namespace std;

int main(int argc, char *argv[]) {
    ArgumentParser argParser;
    if (!argParser.argparse(argc, argv)) {
        return 1;
    }
    Timer timer(argParser.timeLimitSec);
    timer.startTotalTimer();

    cout << "Input File: " << argParser.inputFile << "\n";
    cout << "Output File: " << argParser.outputFile << "\n";
    cout << "Number of Partitions: " << argParser.k << "\n";

    HyperGraph hg;
    if (!Parser::parse(argParser.inputFile, hg)) {
        std::cerr << "Parse failed!\n";
        return 1;
    }

    std::cout << "Total cells: " << hg.cells.size() << "\n";
    std::cout << "Total nets:  " << hg.nets.size() << "\n";
    std::cout << "Total size:  " << hg.totalCellSize << "\n\n";

    // 時間預算：保留 10% 安全邊際，另外預留寫檔時間（約為讀檔時間的一半）
    const double parseSec = timer.totalElapsedSec();
    const double deadlineSec = argParser.timeLimitSec * 0.9 - 0.5 * parseSec;
    std::cout << "[Main] Time limit " << argParser.timeLimitSec << "s, parse " << parseSec
              << "s, deadline at " << deadlineSec << "s\n";

    // Multi-start：
    //   run 0：原本的流程（seed 187，直接在原圖上做初始分割 + FM），作為保底
    //   run 1, 2, ...：multilevel V-cycle，每次換一個 seed
    // 只要「已用時間 + 上一次所花時間 × 1.2」還在 deadline 內就再跑一次，保留 cut size 最小（且平衡）的結果
    const int BaseSeed = 187;
    MultilevelConfig mlConfig;
    std::vector<int> bestAssign;
    int bestCut = INT_MAX, bestRun = -1, runs = 0;
    double lastRunSec = 0.0;
    while (true) {
        if (runs > 0) {
            if (timer.totalElapsedSec() + lastRunSec * 1.2 > deadlineSec) break;
            resetPartition(hg, argParser.k);
            setPartitionerVerbose(false);
        }
        std::mt19937 seed(BaseSeed + runs);
        const double t0 = timer.totalElapsedSec();
        int cut;
        if (runs == 0) {
            Partitioner_k_way(hg, argParser.k, seed, &timer, deadlineSec);
            cut = isPartitionBalanced(hg, argParser.k) ? computeCutSize(hg, argParser.k) : -1;
        } else {
            cut = multilevelPartition(hg, argParser.k, seed, mlConfig, &timer, deadlineSec);
        }
        lastRunSec = timer.totalElapsedSec() - t0;

        if (cut >= 0 && cut < bestCut) {
            bestCut = cut;
            bestRun = runs;
            bestAssign = saveAssignment(hg);
            std::cout << "[MultiStart] run " << runs << (runs == 0 ? " (flat" : " (multilevel")
                      << ", seed " << BaseSeed + runs << "): cut " << cut
                      << "  <- best, t=" << timer.totalElapsedSec() << "s\n";
        }
        ++runs;
    }
    applyAssignment(hg, bestAssign, argParser.k);
    std::cout << "[MultiStart] " << runs << " runs, best cut " << bestCut << " from run " << bestRun
              << " (seed " << BaseSeed + bestRun << ")\n";

    writeOutputkWay(argParser.outputFile, hg, argParser.k);

    timer.stopTotalTimer();
    timer.printTotal();
    return 0;
}
