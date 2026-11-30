#pragma once    // 避免重複 include 相當於 #ifndef/#define/#endif。
#include <iostream>
#include <string>
#include <unistd.h>  // getopt
#include <cstdlib>   // atoi


// 用來解析 <net file> <cell file> <output file>
class ArgumentParser {
public:
    std::string inputFile, outputFile;
    int k = -1;
    int timeLimitSec = 100;   // -t <sec>：時間上限（預設 100 秒，與 spec 相同）

    bool argparse(int argc, char* argv[]) {
        int opt;
        // 允許"-h" 參數: 印出用法
        while ((opt = getopt(argc, argv, "ht:")) != -1) {
            switch (opt) {
                case 't':
                    timeLimitSec = std::atoi(optarg);
                    if (timeLimitSec <= 0) {
                        std::cerr << "[Error] -t <sec> must be a positive integer.\n";
                        return false;
                    }
                    break;
                case 'h':
                default:
                    printUsage(argv[0]);
                    return false;
            }
        }

        // 預期剩下 3 個位置參數
        // optind 是 getopt 的全域變數，指向"第一個非選項參數"的位置
        if (argc - optind != 3) {
            printUsage(argv[0]);
            return false;
        }

        inputFile = argv[optind];
        outputFile = argv[optind + 1];
        k = std::atoi(argv[optind + 2]);

        if (k != 2 && k != 4) {
            std::cerr << "[Error] <number of partitions> must be 2 or 4.\n";
            printUsage(argv[0]);
            return false;
        }
        return true;
    }

    // 印出用法
    static void printUsage(const char* prog_name) {
        std::cerr << "Usage: " << prog_name << " [-t <time limit sec>] <input file> <output file> <number of partitions>\n"
                  << "Example:\n"
                  << "    " << prog_name << " ../testcase/public1.txt ../output/public1.2way.out 2\n";
    }
};
