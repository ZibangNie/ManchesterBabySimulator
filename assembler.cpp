#include "assembler.h"
#include "baby.h"

#include <charconv>
#include <cstdint>
#include <sstream>
#include <stdexcept>

using namespace std;

namespace {
struct SourceLine {
    int number;
    string statement;
};

string trim(const string &s) {
    const auto start = s.find_first_not_of(" \t\r");
    return start == string::npos ? "" : s.substr(start, s.find_last_not_of(" \t\r") - start + 1);
}

int parseInteger(const string &token) {
    int value = 0;
    const char *end = token.data() + token.size();
    auto parsed = from_chars(token.data(), end, value);
    if (parsed.ec != errc{} || parsed.ptr != end)
        throw invalid_argument("Invalid 32-bit decimal value: " + token);
    return value;
}

string encode(const string &statement, SymbolTable &table) {
    istringstream line(statement);
    string op, operand, extra;
    line >> op >> operand;
    if (line >> extra) throw invalid_argument("Unexpected token: " + extra);

    uint32_t word = 0;
    if (op == "VAR") {
        word = static_cast<uint32_t>(parseInteger(operand));
    } else {
        const int code = Assembler::getOpCode(op);
        word = static_cast<uint32_t>(code) << 13;
        const bool noOperand = op == "CMP" || op == "STP" || op == "LNT" ||
                               op == "SHL" || op == "SHR";
        if (noOperand && !operand.empty()) throw invalid_argument(op + " takes no operand");
        if (!noOperand && operand.empty()) throw invalid_argument("Missing operand for " + op);
        if (!operand.empty() && operand[0] == '#') {
            if (op == "STO" || op == "LAN" || op == "LOR")
                throw invalid_argument(op + " needs a memory label");
            const int value = parseInteger(operand.substr(1));
            if (value < 0 || value > 8191)
                throw invalid_argument("Immediate operand must fit in 13 bits (0..8191)");
            word |= (1u << 30) | static_cast<uint32_t>(value);
        } else if (!noOperand) {
            const int address = table.searchLabel(operand);
            if (address < 0) throw invalid_argument("Undefined label: " + operand);
            word |= static_cast<uint32_t>(address);
        }
    }
    // The machine displays the least significant bit first.
    string bits = bitset<SIZE_32_BIT>(word).to_string();
    reverse(bits.begin(), bits.end());
    return bits;
}
} // namespace

bool Assembler::assemble(const SymbolTable &table) {
    vector<string> log{"Assembling assemble.txt"};
    try {
        const auto words = processAssembleCode(table, log);
        exportToFile(words);
    } catch (const exception &error) {
        log.push_back(string("Error: ") + error.what());
        exportToLog(log);
        return false;
    }
    log.emplace_back("Assembly complete.");
    exportToLog(log);
    return true;
}

vector<string> Assembler::processAssembleCode(SymbolTable table, vector<string> &log) {
    ifstream file("assemble.txt");
    if (!file) throw runtime_error("Cannot read assemble.txt");
    vector<SourceLine> lines;
    string line;
    int number = 0;
    while (getline(file, line)) {
        ++number;
        if (number == 1 && line.compare(0, 3, "\xEF\xBB\xBF") == 0) line.erase(0, 3);
        line = trim(line.substr(0, line.find(';')));
        if (line.empty()) continue;
        const string where = "Line " + to_string(number) + ": ";
        if (lines.size() >= SIZE_32_BIT)
            throw invalid_argument(where + "Program exceeds the 32-word store");
        const auto colon = line.find(':');
        if (colon != string::npos) {
            string label = trim(line.substr(0, colon));
            if (label.empty() || label.find_first_of(" \t#") != string::npos)
                throw invalid_argument(where + "Invalid label: " + label);
            if (table.searchLabel(label) >= 0)
                throw invalid_argument(where + "Duplicate label: " + label);
            table.addLabel(label, static_cast<int>(lines.size()));
            line = trim(line.substr(colon + 1));
            if (line.empty()) throw invalid_argument(where + "Missing instruction after label");
        }
        lines.push_back({number, line});
    }
    if (file.bad()) throw runtime_error("Failed while reading assemble.txt");
    if (lines.empty()) throw invalid_argument("assemble.txt contains no instructions");
    vector<string> words;
    for (const auto &source : lines) {
        const string where = "Line " + to_string(source.number) + ": ";
        try {
            words.push_back(encode(source.statement, table));
            log.push_back(where + source.statement + "  " + words.back());
        } catch (const exception &error) {
            throw invalid_argument(where + error.what());
        }
    }
    return words;
}

int Assembler::getOpCode(const std::string &instruction) {
    if (instruction == "JMP")
        return Assembler::JMP;
    else if (instruction == "JRP")
        return Assembler::JRP;
    else if (instruction == "CMP")
        return Assembler::CMP;
    else if (instruction == "LDN")
        return Assembler::LDN;
    else if (instruction == "SUB")
        return Assembler::SUB;
    else if (instruction == "STO")
        return Assembler::STO;
    else if (instruction == "STP")
        return Assembler::STP;
    else if (instruction == "VAR")
        return Assembler::VAR;
    else if (instruction == "LDP")
        return Assembler::LDP;
    else if (instruction == "ADD")
        return Assembler::ADD;
    else if (instruction == "DIV")
        return Assembler::DIV;
    else if (instruction == "MOD")
        return Assembler::MOD;
    else if (instruction == "LAN")
        return Assembler::LAN;
    else if (instruction == "LOR")
        return Assembler::LOR;
    else if (instruction == "LNT")
        return Assembler::LNT;
    else if (instruction == "SHL")
        return Assembler::SHL;
    else if (instruction == "SHR")
        return Assembler::SHR;
    else
        throw std::invalid_argument("Unknown instruction: " + instruction);
}

// Function to export binary code to a file
void Assembler::exportToFile(const std::vector <std::string> &binaryCode) {
    // Open the output file for writing
    std::ofstream outputFile("output.txt");
    if (!outputFile.is_open()) {
        throw std::runtime_error("Cannot open output.txt for writing.");
    }
    // Write each line of binary code to the file
    for (const string &line: binaryCode) {
        outputFile << line << '\n';
    }
    outputFile.close();
    if (!outputFile) throw runtime_error("Cannot finish writing output.txt");
}

// Function to export log messages to a file
void Assembler::exportToLog(const std::vector <std::string> &log) {
    // Open the log file for writing
    std::ofstream outputFile("log.txt");
    if (!outputFile.is_open()) {
        throw std::runtime_error("Cannot open log.txt for writing.");
    }

    // Write each log message to the file
    for (const string &line: log) {
        outputFile << line << '\n';
    }

    outputFile.close();
    if (!outputFile) throw runtime_error("Cannot finish writing log.txt");
}

// Default constructor for the Assembler class
Assembler::Assembler() = default;

// Default destructor for the Assembler class
Assembler::~Assembler() = default;

// Function to add a label and its corresponding address to the symbol table
void SymbolTable::addLabel(const std::string &label, int address) {
    table[label] = address;
}

// Function to search for a label in the symbol table and return its address
int SymbolTable::searchLabel(const std::string &label) {
    if (table.count(label) != 0) {
        return table[label];
    } else {
        return -1;
    }
}

// Default constructor for the SymbolTable class
SymbolTable::SymbolTable() = default;

// Default destructor for the SymbolTable class
SymbolTable::~SymbolTable() = default;
