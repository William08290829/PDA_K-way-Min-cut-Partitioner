// #include "Parser/ArgumentParser.hpp"
// #include "Timer/Timer.hpp"
// #include <thread>              // this_thread::sleep_for
// using namespace std;

// int main(int argc, char *argv[]) {
//     ArgumentParser argParser;
//     if (!argParser.parse(argc, argv)) {
//         return 1;
//     }
    
//     cout << "Input File: " << argParser.inputFile << "\n";
//     cout << "Output File: " << argParser.outputFile << "\n";
//     cout << "Number of Partitions: " << argParser.k << "\n";

//     Timer t(/*tL=*/3);

//     // 1) 啟動總計時
//     t.startTotalTimer();

//     // 2) 區段 A：模擬工作 800ms
//     t.startTimer("Parse");
//     std::this_thread::sleep_for(std::chrono::milliseconds(800));
//     t.stopTimer("Parse");
//     t.printTimer("Parse");     // 應該 ~0.8 s

//     // 3) 區段 B：在跑的過程中查 elapsedSec()
//     t.startTimer("FM-Pass1");
//     std::this_thread::sleep_for(std::chrono::milliseconds(500));
//     std::cout << "[ELAPSED mid] FM-Pass1 = "
//               << t.elapsedSec("FM-Pass1") << " s\n";  // 約 0.5 s
//     std::this_thread::sleep_for(std::chrono::milliseconds(600));
//     t.stopTimer("FM-Pass1");
//     t.printTimer("FM-Pass1");  // 約 1.1 s

//     // 4) 測試錯誤：未 start 就 stop/print
//     t.stopTimer("NeverStarted");   // 會印錯誤訊息
//     t.printTimer("NeverStarted");  // 會印錯誤訊息

//     // 5) 模擬長一點的工作並檢查超時
//     t.startTimer("LongWork");
//     for (int i = 0; i < 10; ++i) {
//         std::this_thread::sleep_for(std::chrono::milliseconds(250));
//         if (t.isOverTime()) {
//             std::cout << "[WARNING] Over time! Total elapsed = "
//                       << t.totalElapsedSec() << " s\n";
//             break; // 提早結束
//         }
//     }
//     t.stopTimer("LongWork");       // 如果已超時也能正常停
//     t.printTimer("LongWork");

//     // 6) 總結
//     t.stopTotalTimer();
//     t.printTotal();
//     t.printAllTimers();

//     return 0;
// } 