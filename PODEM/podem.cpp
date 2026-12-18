// ============================================================
// ECE 6140 - Final Project
// PODEM: Path-Oriented Decision Making
// ============================================================

// Reuse the original netlist parser and deductive fault simulator
// without modifying the previous project's source code.

#define main original_simulator_main
#include "../Deductive_FS/part2_simulator.cpp"
#undef main


// ============================================================
// 1. Logic Representation
// ============================================================

// Logic values are represented using two rails:
//
// Logic 0 : (0, 0)
// Logic 1 : (1, 1)
// Logic X : (-1, -1)
// Logic D : (1, 0)
// Logic D': (0, 1)
//
// good = fault-free circuit value
// bad  = faulty circuit value

struct Rail
{
    int good;
    int bad;

    Rail(int g = -1, int b = -1)
        : good(g), bad(b)
    {
    }
};


// ============================================================
// 2. Three-Valued Logic Evaluation
// ============================================================

// Evaluates a gate using logic values 0, 1, and X.
// The unknown value X is represented by -1.

int tri(const string& type, const vector<int>& inputs)
{
    // Buffer
    if (type == "BUF")
    {
        return inputs[0];
    }

    // Inverter
    if (type == "INV" || type == "NOT")
    {
        return inputs[0] < 0 ? -1 : 1 - inputs[0];
    }

    // XOR and XNOR gates
    if (type == "XOR" || type == "XNOR")
    {
        int value = 0;

        for (int input : inputs)
        {
            if (input < 0)
            {
                return -1;
            }

            value ^= input;
        }

        return value ^ (type == "XNOR");
    }

    // AND, NAND, OR, and NOR gates
    bool isAndGate = (type == "AND" || type == "NAND");

    int controllingValue = isAndGate ? 0 : 1;
    int value = 1 - controllingValue;

    bool unknown = false;

    for (int input : inputs)
    {
        // A controlling input determines the gate output.
        if (input == controllingValue)
        {
            value = controllingValue;
            unknown = false;
            break;
        }

        if (input < 0)
        {
            unknown = true;
        }
    }

    if (unknown)
    {
        return -1;
    }

    // Invert the output for NAND and NOR.
    return value ^ (type == "NAND" || type == "NOR");
}


// ============================================================
// 3. PODEM Algorithm
// ============================================================

struct Podem
{
    Circuit& c;
    Fault fault;

    vector<int> pi;       // Primary input assignments
    vector<int> driver;   // Gate driving each net
    vector<Rail> val;     // Good and faulty net values

    long long visits = 0; // Number of search nodes visited


    // --------------------------------------------------------
    // Constructor
    // --------------------------------------------------------

    Podem(Circuit& circuit, Fault f)
        : c(circuit),
          fault(f),
          pi(c.nets.size(), -1),
          driver(c.nets.size(), -1),
          val(c.nets.size())
    {
        // Identify the gate driving every internal net.
        for (size_t i = 0; i < c.gates.size(); ++i)
        {
            driver[c.gates[i].output] = i;
        }
    }


    // --------------------------------------------------------
    // 3.1 Forward Implication
    // --------------------------------------------------------

    // Propagate the current primary input assignments
    // through the good and faulty circuits.

    void imply()
    {
        // Reset all net values to unknown.
        fill(val.begin(), val.end(), Rail{});

        // Assign primary input values.
        for (int net : c.inputs)
        {
            int goodValue = pi[net];

            int faultyValue = (net == fault.first)
                            ? fault.second
                            : pi[net];

            val[net] = Rail(goodValue, faultyValue);
        }

        // Evaluate gates in topological order.
        for (int gateIndex : c.evaluationOrder)
        {
            auto& gate = c.gates[gateIndex];

            vector<int> goodInputs;
            vector<int> faultyInputs;

            for (int net : gate.inputs)
            {
                goodInputs.push_back(val[net].good);
                faultyInputs.push_back(val[net].bad);
            }

            int goodOutput = tri(gate.type, goodInputs);

            int faultyOutput;

            // Inject the stuck-at fault at the target net.
            if (gate.output == fault.first)
            {
                faultyOutput = fault.second;
            }
            else
            {
                faultyOutput = tri(gate.type, faultyInputs);
            }

            val[gate.output] = Rail(goodOutput, faultyOutput);
        }
    }


    // --------------------------------------------------------
    // 3.2 Fault Effect Detection
    // --------------------------------------------------------

    // Returns true if a net contains D or D'.

    bool diff(int net)
    {
        return val[net].good >= 0 &&
               val[net].bad >= 0 &&
               val[net].good != val[net].bad;
    }


    // Returns true if either logic rail is unknown.

    bool uncertain(int net)
    {
        return val[net].good < 0 ||
               val[net].bad < 0;
    }


    // --------------------------------------------------------
    // 3.3 X-Path Check
    // --------------------------------------------------------

    // Checks whether a potential propagation path exists
    // from the specified net to a primary output.

    bool xpath(int start)
    {
        vector<bool> reachable(val.size(), false);

        reachable[start] = true;

        for (int gateIndex : c.evaluationOrder)
        {
            auto& gate = c.gates[gateIndex];

            // A fully determined output without a fault
            // effect cannot propagate the target fault.
            if (!uncertain(gate.output) &&
                !diff(gate.output))
            {
                continue;
            }

            // Mark the gate output as reachable if any
            // of its inputs is reachable.
            for (int net : gate.inputs)
            {
                if (reachable[net])
                {
                    reachable[gate.output] = true;
                }
            }
        }

        // Check if any primary output is reachable.
        for (int net : c.outputs)
        {
            if (reachable[net])
            {
                return true;
            }
        }

        return false;
    }


    // --------------------------------------------------------
    // 3.4 Objective Selection
    // --------------------------------------------------------

    // An objective consists of:
    //     (target net, desired logic value)

    pair<int, int> objective()
    {
        // Case 1: Fault has not yet been activated.
        // Assign the opposite of the stuck-at value.

        if (val[fault.first].good < 0)
        {
            return {fault.first, 1 - fault.second};
        }

        // Case 2: Fault propagation.
        // Search for a suitable gate in the D-frontier.

        for (int gateIndex : c.evaluationOrder)
        {
            auto& gate = c.gates[gateIndex];

            // Gate output must be unresolved and must
            // have a potential path to a primary output.

            if (!uncertain(gate.output) ||
                !xpath(gate.output))
            {
                continue;
            }

            bool hasFaultEffect = false;

            // A D-frontier gate has D or D' at an input.
            for (int net : gate.inputs)
            {
                if (diff(net))
                {
                    hasFaultEffect = true;
                }
            }

            if (!hasFaultEffect)
            {
                continue;
            }

            // Select the non-controlling value:
            //
            // AND / NAND : 1
            // OR  / NOR  : 0
            //
            // XOR / XNOR have no controlling value;
            // 0 is used as an initial search preference.

            int targetValue =
                (gate.type == "AND" || gate.type == "NAND")
                ? 1
                : 0;

            // Select an unknown input as the new objective.
            for (int net : gate.inputs)
            {
                if (val[net].good < 0)
                {
                    return {net, targetValue};
                }
            }
        }

        // No suitable objective was found.
        return {-1, 0};
    }


    // --------------------------------------------------------
    // 3.5 Backtrace
    // --------------------------------------------------------

    // Trace an internal objective backward through the
    // circuit until a primary input is reached.

    pair<int, int> backtrace(int net, int target)
    {
        while (net >= 0 && driver[net] >= 0)
        {
            auto& gate = c.gates[driver[net]];

            // Account for inverting gates.
            if (gate.type == "INV"  ||
                gate.type == "NOT"  ||
                gate.type == "NAND" ||
                gate.type == "NOR"  ||
                gate.type == "XNOR")
            {
                target ^= 1;
            }

            // Account for known XOR/XNOR input values.
            if (gate.type == "XOR" ||
                gate.type == "XNOR")
            {
                for (int input : gate.inputs)
                {
                    if (val[input].good >= 0)
                    {
                        target ^= val[input].good;
                    }
                }
            }

            // Select an unknown input of the current gate.
            int nextNet = -1;

            for (int input : gate.inputs)
            {
                if (val[input].good < 0)
                {
                    nextNet = input;
                    break;
                }
            }

            net = nextNet;
        }

        // Return the primary input and its desired value.
        return {net, target};
    }


    // --------------------------------------------------------
    // 3.6 Recursive PODEM Search
    // --------------------------------------------------------

    bool search()
    {
        ++visits;

        // Step 1: Perform forward implication.
        imply();

        // Step 2: Check whether the fault has reached
        // any primary output.

        for (int net : c.outputs)
        {
            if (diff(net))
            {
                return true;
            }
        }

        // Step 3: Check for an activation conflict.
        // The good value must differ from the stuck-at value.

        if (val[fault.first].good == fault.second)
        {
            return false;
        }

        // Step 4: Check whether fault propagation
        // to a primary output is still possible.

        if (!xpath(fault.first))
        {
            return false;
        }

        // Step 5: Select the next objective.

        pair<int, int> obj = objective();

        int net = obj.first;
        int value = obj.second;

        // Step 6: Backtrace the objective to a primary input.

        if (net >= 0)
        {
            obj = backtrace(net, value);

            net = obj.first;
            value = obj.second;
        }

        // Conservative fallback:
        // If no suitable objective is available, choose
        // an unassigned primary input.
        //
        // This prevents premature failure in cases involving
        // partially known rails and reconvergent paths.

        if (net < 0 || pi[net] >= 0)
        {
            net = -1;

            for (int input : c.inputs)
            {
                if (pi[input] < 0)
                {
                    net = input;
                    value = 0;
                    break;
                }
            }
        }

        // No unassigned primary inputs remain.
        if (net < 0)
        {
            return false;
        }

        // Step 7: Try the desired primary input assignment.

        pi[net] = value;

        if (search())
        {
            return true;
        }

        // Step 8: If unsuccessful, try the complement.

        pi[net] = 1 - value;

        if (search())
        {
            return true;
        }

        // Step 9: Both assignments failed.
        // Restore the primary input to X and backtrack.

        pi[net] = -1;

        return false;
    }


    // --------------------------------------------------------
    // 3.7 Test Vector Generation
    // --------------------------------------------------------

    // Generate a binary test vector in the exact primary
    // input order specified by the circuit netlist.
    //
    // Remaining don't-care inputs are assigned logic 0.

    string vectorBits()
    {
        string testVector;

        for (int net : c.inputs)
        {
            testVector += char('0' + max(0, pi[net]));
        }

        return testVector;
    }
};


// ============================================================
// 4. Main Program
// ============================================================

int main(int argc, char** argv)
{
    try
    {
        // Expected command-line arguments:
        //
        // podem.exe <netlist> <fault_net> <stuck_value>
        //
        // Example:
        // podem.exe s27.txt 16 0

        if (argc != 4)
        {
            cerr << "Usage: podem NETLIST NET STUCK_VALUE\n";

            return 1;
        }

        // Read the circuit netlist.

        Circuit c = readNetlist(argv[1]);

        // Read the target fault.

        Fault fault = {
            stoi(argv[2]),
            stoi(argv[3])
        };

        // Validate the fault specification.

        if (!c.usedNets.count(fault.first) ||
            (fault.second != 0 && fault.second != 1))
        {
            throw runtime_error("Invalid fault");
        }

        // Initialize and execute PODEM.

        Podem podem(c, fault);

        bool found = podem.search();

        cout << "Fault: "
             << fault.first
             << " SA"
             << fault.second
             << "\n";

        cout << "Search nodes: "
             << podem.visits
             << "\n";

        // Report an undetectable fault if no test exists.

        if (!found)
        {
            cout << "UNDETECTABLE\n";

            return 0;
        }

        // Generate the binary test vector.

        string bits = podem.vectorBits();

        // Verify the generated vector using the deductive
        // fault simulator implemented in Project Part 2.

        auto result = simulate(c, bits, {fault});

        bool verified = result.detected.count(fault);

        // Display the results.

        cout << "Vector: "
             << bits
             << "\n";

        cout << "Good outputs: "
             << result.output
             << "\n";

        cout << "Deductive verification: "
             << (verified ? "PASS" : "FAIL")
             << "\n";

        return verified ? 0 : 2;
    }

    catch (const exception& e)
    {
        cerr << e.what() << "\n";

        return 1;
    }
}