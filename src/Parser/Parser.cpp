#include "Parser.hpp"
#include <fstream>
#include <sstream>
#include <unordered_map>
#include <iostream>

bool Parser::parse(const std::string& inputFile, HyperGraph& hg) {
    std::ifstream fin(inputFile);
    if (!fin.is_open()) {
        std::cerr << "[Parser] Cannot open input file: " << inputFile << "\n";
        return false;
    }

    hg = HyperGraph{};  // 重置 HyperGraph
    std::string token;
    int numCells = 0, numNets = 0;

    // NumCells
    fin >> token >> numCells;
    if (token != "NumCells") {
        std::cerr << "[Parser] Expect 'NumCells' at the beginning.\n";
        return false;
    }
    hg.cells.reserve(numCells); // 預留空間
    hg.strToCell.reserve(numCells); // 預留 map 空間

    // Parse Cells
    for (int i = 0; i < numCells; i++) {
        std::string type, name;
        int size = 0;

        fin >> type >> name >> size;
        if (type != "Cell") {
            std::cerr << "[Parser] Expect 'Cell' line at cell " << i << "\n";   // 預期為 Cell 行
            return false;
        }

        std::unique_ptr<Cell> cell(new Cell());
        cell->id = i;    // id 從 0 開始 為CellName-1
        cell->name = name;
        cell->size = size;
        hg.totalCellSize += size;
        
        Cell* cellRawPtr = cell.get();    // 取得裸指標以存入 map
        hg.strToCell[name] = cellRawPtr;
        hg.cells.emplace_back(std::move(cell));
    }

    // NumNets
    fin >> token >> numNets;
    if (token != "NumNets") {
        std::cerr << "[Parser] Expect 'NumNets' after cells.\n";
        return false;
    }
    hg.nets.reserve(numNets); // 預留空間

    // Parse Nets
    for (int i = 0; i < numNets; i++) {
        std::string type, name;
        int pinCount;

        fin >> type >> name >> pinCount;
        if (type != "Net") {
            std::cerr << "[Parser] Expect 'Net' line at net " << i << "\n";    // 預期為 Net 行
            return false;
        }

        std::unique_ptr<Net> net(new Net());
        net->id = i;
        net->name = name;

        net->cells.reserve(pinCount);
        // Net* netRawPtr = net.get(); // 取得裸指標以存入 map
        // hg.netByName[name] = netRawPtr;

        // 讀取連接的 cell 名稱
        for (int j = 0; j < pinCount; j++) {
            std::string cellType, cellName;
            fin >> cellType >> cellName;
            if (cellType != "Cell") {
                std::cerr << "[Parser] Expect 'Cell' line inside net " << name << "\n";
                return false;
            }

            auto it = hg.strToCell.find(cellName);
            if (it == hg.strToCell.end()) {
                std::cerr << "[Parser] Unknown cell name: " << cellName << " in net " << name << "\n";
                return false;
            }
            Cell* cellRawPtr = it->second;
            net->cells.emplace_back(cellRawPtr);
            cellRawPtr->nets.emplace_back(net.get()); // 將net指標加入cell的nets中
        }

        hg.nets.emplace_back(std::move(net));
    }

    return true;

}

