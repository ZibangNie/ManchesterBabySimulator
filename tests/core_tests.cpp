#include "baby.h"
#include <filesystem>
#include <limits>

namespace fs = std::filesystem;

void check(bool condition, const char *message) {
    if (!condition) throw std::runtime_error(message);
}

template<class Action>
void mustThrow(Action action) {
    try { action(); }
    catch (const std::exception &) { return; }
    throw std::runtime_error("Expected an error");
}

void save(const std::string &code) {
    std::ofstream file("assemble.txt");
    file << code;
    check(file.good(), "Could not write test input");
}

void run(ManchesterBaby &baby) {
    for (int step = 0; step < 64 && !baby.isHalted(); ++step) {
        baby.fetch();
        baby.decodeAndExecute();
        baby.increment_ci();
    }
    check(baby.isHalted(), "Program did not halt");
}

int main() {
    // Never write to the user's working program, even when launched manually.
    const auto start = fs::current_path();
    const auto unique = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto sandbox = fs::temp_directory_path() / ("baby-tests-" + std::to_string(unique));
    check(fs::create_directory(sandbox), "Test directory already exists");
    fs::current_path(sandbox);
    ManchesterBaby baby;
    check(!baby.reload() && !baby.hasProgram(), "Missing source should fail");
    save("LDP #2\nADD #3\nSTP\n");
    check(baby.reload(), "Sample did not assemble");
    check(baby.memory[0].to_string() == "01000000000000001000000000000010", "LDP encoding");
    check(baby.memory[1].to_string() == "11000000000001001000000000000010", "ADD encoding");
    check(baby.memory[2].to_string() == "00000000000001110000000000000000", "STP encoding");
    run(baby);
    check(baby.convertInstruction(baby.accumulator) == 5 && baby.curRound == 3, "Sample result");
    save("BADOP\nSTP\n");
    check(!baby.reload() && !baby.hasProgram() && baby.isHalted(), "Stale output is runnable");
    mustThrow([&] { baby.fetch(); });
    save("LDP #4\nADD VALUE\nSTO TOTAL\nSTP\nVALUE: VAR 3\nTOTAL: VAR 0\n");
    check(baby.reload(), "Corrected source failed");
    run(baby);
    check(baby.convertInstruction(baby.memory[5]) == 7, "Incorrect store");
    baby.reset();
    check(baby.memory[5].none() && baby.ci == 0 && baby.accumulator.none(), "Reset failed");
    run(baby);
    check(baby.convertInstruction(baby.accumulator) == 7, "Repeat failed");
    std::string program;
    for (int i = 0; i < 31; ++i) program += "ADD #1\n";
    save(program + "STP\n");
    check(baby.reload(), "32 words rejected");
    run(baby);
    check(baby.ci == 0 && baby.curRound == 32, "CI wrap");
    save(program + "STP\nVAR 0\n");
    check(!baby.reload(), "33 words accepted");
    for (const auto *bad : {"LDP #8192", "VAR 2147483648", "VAR 3z", "ADD MISSING",
                            "STP #1", "STO #2", "LDP #", "X: STP\nX: STP", " ; only comment"}) {
        save(bad);
        check(!baby.reload(), "Invalid input accepted");
    }
    save("LDP N\nSTP\nN: VAR -2147483648\n");
    check(baby.reload(), "Minimum signed value rejected");
    run(baby);
    check(baby.binToDec(baby.convertInstruction(baby.accumulator)) == std::numeric_limits<int>::min(),
          "Signed conversion failed");
    save("DIV #0\nSTP");
    check(baby.reload(), "Divide program failed to assemble");
    mustThrow([&] { run(baby); });
    std::ofstream("output.txt") << "invalid";
    mustThrow([&] { baby.loadProgram("output.txt"); });
    check(!baby.hasProgram(), "Malformed binary kept old program");
    fs::remove("output.txt");
    fs::create_directory("output.txt");
    save("STP");
    check(!baby.reload() && !baby.hasProgram(), "Unwritable output accepted");
    fs::current_path(start);
    fs::remove_all(sandbox);
    std::cout << "Core regression tests passed\n";
}
