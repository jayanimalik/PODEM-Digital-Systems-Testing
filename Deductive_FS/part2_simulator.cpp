// ECE 6140 Project 2 - Deductive Fault Simulator
// Build: g++ -std=c++17 -O2 -Wall -Wextra part2_simulator.cpp -o part2_simulator.exe
#include <algorithm>
#include <cctype>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <random>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
using namespace std;

using Fault = pair<int, int>; // (net number, stuck-at value)
struct Gate { string type; vector<int> inputs; int output; };
struct Net { int value = -1; set<Fault> faults; };
struct Circuit {
    vector<Gate> gates;
    vector<Net> nets;
    vector<int> inputs, outputs;
    set<int> usedNets;
    vector<int> evaluationOrder;
};

string upper(string s) {
    for (char& c : s) c = static_cast<char>(toupper(static_cast<unsigned char>(c)));
    return s;
}

int evaluate(const string& type, const vector<int>& values) {
    if (values.empty()) throw runtime_error("Gate with no inputs");
    if (type == "INV" || type == "NOT") {
        if (values.size() != 1) throw runtime_error("INV requires one input");
        return 1 - values[0];
    }
    if (type == "BUF") {
        if (values.size() != 1) throw runtime_error("BUF requires one input");
        return values[0];
    }
    if (type == "AND" || type == "NAND") {
        int v = 1;
        for (int x : values) v &= x;
        return type == "NAND" ? 1 - v : v;
    }
    if (type == "OR" || type == "NOR") {
        int v = 0;
        for (int x : values) v |= x;
        return type == "NOR" ? 1 - v : v;
    }
    if (type == "XOR" || type == "XNOR") {
        int v = 0;
        for (int x : values) v ^= x;
        return type == "XNOR" ? 1 - v : v;
    }
    throw runtime_error("Unsupported gate: " + type);
}

Circuit readNetlist(const string& name) {
    ifstream in(name);
    if (!in) throw runtime_error("Cannot open circuit file: " + name);
    Circuit c;
    string line;
    int lineNo = 0;
    while (getline(in, line)) {
        ++lineNo;
        const auto comment = line.find('#');
        if (comment != string::npos) line.erase(comment);
        istringstream ss(line);
        string op;
        if (!(ss >> op)) continue;
        op = upper(op);
        vector<int> nums;
        int x;
        while (ss >> x) nums.push_back(x);
        if (!ss.eof()) throw runtime_error("Invalid number on netlist line " + to_string(lineNo));
        if (op == "INPUT" || op == "OUTPUT") {
            auto& dest = (op == "INPUT") ? c.inputs : c.outputs;
            for (int n : nums) {
                if (n == -1) break;
                if (n < 0) throw runtime_error("Negative net on line " + to_string(lineNo));
                dest.push_back(n);
                c.usedNets.insert(n);
            }
        } else {
            if (nums.size() < 2) throw runtime_error("Malformed gate on line " + to_string(lineNo));
            for (int n : nums) {
                if (n < 0) throw runtime_error("Negative gate net on line " + to_string(lineNo));
                c.usedNets.insert(n);
            }
            Gate gate{op, vector<int>(nums.begin(), nums.end() - 1), nums.back()};
            vector<int> example(gate.inputs.size(), 0);
            evaluate(op, example); // validate gate type/arity
            c.gates.push_back(move(gate));
        }
    }
    if (c.inputs.empty() || c.outputs.empty()) throw runtime_error("Missing INPUT or OUTPUT line");
    c.nets.resize(*c.usedNets.rbegin() + 1);

    // Create a topological evaluation order (not dependent on file gate order).
    set<int> known(c.inputs.begin(), c.inputs.end());
    vector<bool> done(c.gates.size(), false);
    while (c.evaluationOrder.size() < c.gates.size()) {
        bool advanced = false;
        for (size_t i = 0; i < c.gates.size(); ++i) {
            if (done[i]) continue;
            bool ready = true;
            for (int n : c.gates[i].inputs) if (!known.count(n)) ready = false;
            if (ready) {
                if (known.count(c.gates[i].output))
                    throw runtime_error("Net has multiple drivers: " + to_string(c.gates[i].output));
                c.evaluationOrder.push_back(static_cast<int>(i));
                known.insert(c.gates[i].output);
                done[i] = true;
                advanced = true;
            }
        }
        if (!advanced) throw runtime_error("Circuit has a cycle or an undriven gate input");
    }
    for (int n : c.outputs) if (!known.count(n))
        throw runtime_error("Undriven primary output: " + to_string(n));
    return c;
}

set<Fault> allFaults(const Circuit& c) {
    set<Fault> result;
    for (int n : c.usedNets) {
        result.insert({n, 0});
        result.insert({n, 1});
    }
    return result;
}

set<Fault> readFaults(const string& filename, const Circuit& c) {
    ifstream in(filename);
    if (!in) throw runtime_error("Cannot open fault file: " + filename);
    set<Fault> faults;
    string line;
    int lineNo = 0;
    while (getline(in, line)) {
        ++lineNo;
        const auto comment = line.find('#');
        if (comment != string::npos) line.erase(comment);
        for (char& ch : line) if (ch == ',' || ch == ':') ch = ' ';
        istringstream ss(line);
        int n, stuck;
        if (!(ss >> n)) continue;
        string token;
        if (!(ss >> token)) throw runtime_error("Fault line " + to_string(lineNo) + ": use 'net 0' or 'net 1'");
        if (token == "0" || token == "1") stuck = token[0] - '0';
        else {
            string t = upper(token);
            if (t == "STUCK-AT-0" || t == "SA0") stuck = 0;
            else if (t == "STUCK-AT-1" || t == "SA1") stuck = 1;
            else if (t == "STUCK-AT" && (ss >> stuck) && (stuck == 0 || stuck == 1)) {}
            else throw runtime_error("Bad fault format on line " + to_string(lineNo));
        }
        string extra;
        if (ss >> extra) throw runtime_error("Unexpected text on fault line " + to_string(lineNo));
        if (!c.usedNets.count(n)) throw runtime_error("Fault references unused net " + to_string(n));
        faults.insert({n, stuck});
    }
    return faults;
}

// Fault-list propagation by simultaneous input toggling. Handles reconvergent paths.
// For each candidate fault, flip exactly the gate inputs where that fault is present.
// It propagates when the faulty gate value differs from the fault-free value.
set<Fault> propagate(const Gate& gate, const Circuit& c, int goodOutput,
                     const set<Fault>& allowed) {
    set<Fault> candidates, result;
    vector<int> good;
    for (int n : gate.inputs) {
        good.push_back(c.nets[n].value);
        candidates.insert(c.nets[n].faults.begin(), c.nets[n].faults.end());
    }
    for (const Fault& fault : candidates) {
        vector<int> changed = good;
        for (size_t j = 0; j < gate.inputs.size(); ++j)
            if (c.nets[gate.inputs[j]].faults.count(fault)) changed[j] ^= 1;
        if (evaluate(gate.type, changed) != goodOutput) result.insert(fault);
    }
    Fault local{gate.output, 1 - goodOutput};
    if (allowed.count(local)) result.insert(local);
    return result;
}

struct Result { string output; set<Fault> detected; };
Result simulate(Circuit& c, const string& bits, const set<Fault>& allowed) {
    if (bits.size() != c.inputs.size()) throw runtime_error("Wrong input length for: " + bits);
    for (char b : bits) if (b != '0' && b != '1')
        throw runtime_error("Input vector must contain only 0 and 1");
    for (Net& n : c.nets) { n.value = -1; n.faults.clear(); }
    for (size_t i = 0; i < c.inputs.size(); ++i) {
        int n = c.inputs[i];
        c.nets[n].value = bits[i] - '0';
        Fault local{n, 1 - c.nets[n].value};
        if (allowed.count(local)) c.nets[n].faults.insert(local);
    }
    for (int gi : c.evaluationOrder) {
        const Gate& gate = c.gates[gi];
        vector<int> vals;
        for (int n : gate.inputs) vals.push_back(c.nets[n].value);
        int good = evaluate(gate.type, vals);
        // Compute before updating the output net.
        set<Fault> propagated = propagate(gate, c, good, allowed);
        c.nets[gate.output].value = good;
        c.nets[gate.output].faults = move(propagated);
    }
    Result r;
    for (int n : c.outputs) {
        r.output += char('0' + c.nets[n].value);
        r.detected.insert(c.nets[n].faults.begin(), c.nets[n].faults.end());
    }
    return r;
}

string randomVector(size_t bits, mt19937& rng) {
    uniform_int_distribution<int> bit(0, 1);
    string s;
    for (size_t i = 0; i < bits; ++i) s += char('0' + bit(rng));
    return s;
}

void writeFaults(ostream& out, const set<Fault>& faults)
{
    for (const auto& fault : faults)
    {
        out << fault.first
            << " stuck-at-"
            << fault.second
            << "\n";
    }

    out << "Number of detected faults: "
        << faults.size()
        << "\n";
}

int main() {
    try {
        cout << "ECE 6140 - Project 2 Deductive Fault Simulator\n";
        cout << "Circuit filename (e.g. s27.txt): ";
        string name;
        getline(cin, name);
        Circuit c = readNetlist(name);
        cout << "Loaded " << c.gates.size() << " gates, " << c.inputs.size()
             << " inputs, " << c.outputs.size() << " outputs, " << c.usedNets.size() << " nets.\n";
        cout << "Fault mode: 1 = all net faults, 2 = fault list file: ";
        string choice;
        getline(cin, choice);
        set<Fault> allowed;
        if (choice == "1") allowed = allFaults(c);
        else if (choice == "2") {
            cout << "Fault-list filename: ";
            string file;
            getline(cin, file);
            allowed = readFaults(file, c);
        } else throw runtime_error("Choose fault mode 1 or 2");
        cout << "Faults considered: " << allowed.size() << '\n';
        cout << "Experiment: 1 = specified vectors, 2 = random coverage: ";
        getline(cin, choice);
        if (choice == "1") {
            cout << "How many vectors? ";
            string countText;
            getline(cin, countText);
            int count = stoi(countText);
            if (count <= 0) throw runtime_error("Vector count must be positive");
            ofstream out("detected_faults.txt");
            if (!out) throw runtime_error("Cannot create detected_faults.txt");
            set<Fault> cumulative;
            for (int i = 0; i < count; ++i) {
                cout << "Input vector " << (i + 1) << ": ";
                string bits;
                getline(cin, bits);
                Result r = simulate(c, bits, allowed);
                cumulative.insert(r.detected.begin(), r.detected.end());
                out << "Input: " << bits << "  Output: " << r.output << '\n';
                out << "Faults detected by this vector:\n";
                writeFaults(out, r.detected);
                out << '\n';
                cout << "Output=" << r.output << ", detected=" << r.detected.size() << '\n';
            }
            out << "UNIQUE FAULTS DETECTED ACROSS ALL VECTORS:\n";
            writeFaults(out, cumulative);
            cout << "Wrote detected_faults.txt (total unique detected: " << cumulative.size() << ")\n";
        } else if (choice == "2") {
            cout << "Maximum number of random vectors (e.g. 10000): ";
            string countText;
            getline(cin, countText);
            int count = stoi(countText);
            if (count <= 0) throw runtime_error("Vector count must be positive");
            cout << "Random seed (integer, e.g. 6140): ";
            string seedText;
            getline(cin, seedText);
            mt19937 rng(static_cast<mt19937::result_type>(stoul(seedText)));
            ofstream csv("coverage.csv");
            if (!csv) throw runtime_error("Cannot create coverage.csv");
            csv << "test_count,detected_faults,total_faults,coverage_percent\n";
            set<Fault> cumulative;
            int over75 = -1, over90 = -1;
            for (int i = 1; i <= count; ++i) {
                Result r = simulate(c, randomVector(c.inputs.size(), rng), allowed);
                cumulative.insert(r.detected.begin(), r.detected.end());
                double coverage = allowed.empty() ? 0.0 :
                    100.0 * cumulative.size() / allowed.size();
                csv << i << ',' << cumulative.size() << ',' << allowed.size() << ','
                    << fixed << setprecision(4) << coverage << '\n';
                if (coverage > 75.0 && over75 < 0) over75 = i;
                if (coverage > 90.0 && over90 < 0) over90 = i;
            }
            ofstream report("coverage_summary.txt");
            report << "Circuit: " << name << "\nTests: " << count << "\n"
                   << "Faults considered: " << allowed.size() << "\n"
                   << "Unique detected: " << cumulative.size() << "\n"
                   << "First test >75%: " << over75 << " (-1 = not reached)\n"
                   << "First test >90%: " << over90 << " (-1 = not reached)\n";
            report << "Final detected fault list:\n";
            writeFaults(report, cumulative);
            cout << "Wrote coverage.csv and coverage_summary.txt\n";
            cout << "Unique detected: " << cumulative.size() << '/' << allowed.size() << '\n';
            cout << "First test >75%: " << over75 << " (-1 = not reached)\n";
            cout << "First test >90%: " << over90 << " (-1 = not reached)\n";
        } else throw runtime_error("Choose experiment 1 or 2");
    } catch (const exception& e) {
        cerr << "ERROR: " << e.what() << '\n';
        return 1;
    }
    return 0;
}
