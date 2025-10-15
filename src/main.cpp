#include "Parser/ArgumentParser.hpp"
#include "Parser/Parser.hpp"
#include "Partitioner/Partitioner.hpp"
#include "OutputWriter/OutputWriter.hpp"
#include <iostream>
#include <random>
using namespace std;

int main(int argc, char *argv[]) {
    ArgumentParser argParser;
    if (!argParser.argparse(argc, argv)) {
        return 1;
    }
    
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

    std::mt19937 seed(261);
    Partitioner_k_way(hg, argParser.k, seed);
    writeOutputkWay(argParser.outputFile, hg, argParser.k);
    return 0;
} 