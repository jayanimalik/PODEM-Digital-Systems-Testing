#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <stack>

using namespace std;


// --------------------------------------------------
// Structure representing one logic gate
// --------------------------------------------------
struct Gate
{
    string type;          // AND, OR, NAND, NOR, INV, BUF, XOR
    vector<int> inputs;   // input net numbers
    int output;           // output net number

    bool evaluated;       // true after gate has been simulated
    bool inStack;         // prevents same gate being pushed twice
};


// --------------------------------------------------
// Structure representing one net
// --------------------------------------------------
struct Net
{
    int value;            // -1 = unassigned, 0 = logic 0, 1 = logic 1
};


// --------------------------------------------------
// Global circuit information
// --------------------------------------------------
vector<Gate> gates;
vector<Net> nets;

vector<int> primaryInputs;
vector<int> primaryOutputs;


// --------------------------------------------------
// Evaluate one logic gate
// --------------------------------------------------
int evaluateGate(const Gate& gate)
{
    if (gate.type == "AND")
    {
        int result = 1;

        for (int netNumber : gate.inputs)
        {
            result = result && nets[netNumber].value;
        }

        return result;
    }

    else if (gate.type == "OR")
    {
        int result = 0;

        for (int netNumber : gate.inputs)
        {
            result = result || nets[netNumber].value;
        }

        return result;
    }

    else if (gate.type == "NAND")
    {
        int result = 1;

        for (int netNumber : gate.inputs)
        {
            result = result && nets[netNumber].value;
        }

        return !result;
    }

    else if (gate.type == "NOR")
    {
        int result = 0;

        for (int netNumber : gate.inputs)
        {
            result = result || nets[netNumber].value;
        }

        return !result;
    }

    else if (gate.type == "INV")
    {
        return !nets[gate.inputs[0]].value;
    }

    else if (gate.type == "BUF")
    {
        return nets[gate.inputs[0]].value;
    }

    else if (gate.type == "XOR")
    {
        int result = 0;

        for (int netNumber : gate.inputs)
        {
            result ^= nets[netNumber].value;
        }

        return result;
    }

    cerr << "Unknown gate type: " << gate.type << endl;

    return -1;
}


// --------------------------------------------------
// Check whether every input of a gate has a value
// --------------------------------------------------
bool allInputsAssigned(const Gate& gate)
{
    for (int netNumber : gate.inputs)
    {
        if (nets[netNumber].value == -1)
        {
            return false;
        }
    }

    return true;
}


// --------------------------------------------------
// Read the circuit/netlist file
// --------------------------------------------------
bool readNetlist(const string& filename)
{
    ifstream file(filename);

    if (!file)
    {
        cerr << "Could not open file: " << filename << endl;
        return false;
    }

    gates.clear();
    primaryInputs.clear();
    primaryOutputs.clear();

    string line;

    int largestNet = 0;

    while (getline(file, line))
    {
        if (line.empty())
            continue;

        stringstream ss(line);

        string word;
        ss >> word;

        // ------------------------------------------
        // INPUT line
        // ------------------------------------------
        if (word == "INPUT")
        {
            int netNumber;

            while (ss >> netNumber)
            {
                if (netNumber == -1)
                    break;

                primaryInputs.push_back(netNumber);

                if (netNumber > largestNet)
                    largestNet = netNumber;
            }
        }

        // ------------------------------------------
        // OUTPUT line
        // ------------------------------------------
        else if (word == "OUTPUT")
        {
            int netNumber;

            while (ss >> netNumber)
            {
                if (netNumber == -1)
                    break;

                primaryOutputs.push_back(netNumber);

                if (netNumber > largestNet)
                    largestNet = netNumber;
            }
        }

        // ------------------------------------------
        // Gate line
        // ------------------------------------------
        else
        {
            Gate gate;

            gate.type = word;
            gate.evaluated = false;
            gate.inStack = false;

            vector<int> numbers;

            int number;

            while (ss >> number)
            {
                numbers.push_back(number);

                if (number > largestNet)
                    largestNet = number;
            }

            /*
                For gate lines:

                AND 1 2 4

                1 and 2 = inputs
                4       = output

                INV 9 5

                9 = input
                5 = output
            */

            gate.output = numbers.back();

            numbers.pop_back();

            gate.inputs = numbers;

            gates.push_back(gate);
        }
    }

    // Allocate enough space for every possible net number
    nets.resize(largestNet + 1);

    cout << "Circuit loaded successfully." << endl;
    cout << "Number of gates   : " << gates.size() << endl;
    cout << "Number of inputs  : " << primaryInputs.size() << endl;
    cout << "Number of outputs : " << primaryOutputs.size() << endl;

    return true;
}


// --------------------------------------------------
// Simulate one input vector
// --------------------------------------------------
string simulate(const string& inputVector)
{
    // ----------------------------------------------
    // Check input length
    // ----------------------------------------------
    if (inputVector.length() != primaryInputs.size())
    {
        cerr << "Input vector has incorrect length." << endl;
        return "";
    }


    // ----------------------------------------------
    // STEP 1:
    // Mark all nets as unassigned
    // ----------------------------------------------
    for (Net& net : nets)
    {
        net.value = -1;
    }


    // Reset gates for a new simulation
    for (Gate& gate : gates)
    {
        gate.evaluated = false;
        gate.inStack = false;
    }


    // ----------------------------------------------
    // STEP 2:
    // Assign input vector values to primary inputs
    // ----------------------------------------------
    for (int i = 0; i < primaryInputs.size(); i++)
    {
        int netNumber = primaryInputs[i];

        nets[netNumber].value = inputVector[i] - '0';
    }


    // ----------------------------------------------
    // STEP 3:
    // Put all initially ready gates onto the stack
    // ----------------------------------------------
    stack<int> readyGates;

    for (int i = 0; i < gates.size(); i++)
    {
        if (allInputsAssigned(gates[i]))
        {
            readyGates.push(i);
            gates[i].inStack = true;
        }
    }


    // ----------------------------------------------
    // STEP 4:
    // Process gates until stack becomes empty
    // ----------------------------------------------
    while (!readyGates.empty())
    {
        int gateNumber = readyGates.top();
        readyGates.pop();

        Gate& currentGate = gates[gateNumber];

        // Calculate output value
        int outputValue = evaluateGate(currentGate);

        // Assign output value to corresponding net
        nets[currentGate.output].value = outputValue;

        currentGate.evaluated = true;


        // ------------------------------------------
        // Look for newly ready gates
        // ------------------------------------------
        for (int i = 0; i < gates.size(); i++)
        {
            if (!gates[i].evaluated &&
                !gates[i].inStack &&
                allInputsAssigned(gates[i]))
            {
                readyGates.push(i);

                gates[i].inStack = true;
            }
        }
    }


    // ----------------------------------------------
    // STEP 5:
    // Construct output vector
    // ----------------------------------------------
    string outputVector = "";

    for (int netNumber : primaryOutputs)
    {
        if (nets[netNumber].value == -1)
        {
            outputVector += "X";
        }
        else
        {
            outputVector += to_string(nets[netNumber].value);
        }
    }

    return outputVector;
}


// --------------------------------------------------
// Main
// --------------------------------------------------
int main()
{
    string filename;

    cout << "Enter circuit file name: ";
    cin >> filename;


    if (!readNetlist(filename))
    {
        return 1;
    }


    cout << endl;

    cout << "Primary input nets: ";

    for (int netNumber : primaryInputs)
    {
        cout << netNumber << " ";
    }

    cout << endl;


    cout << "Primary output nets: ";

    for (int netNumber : primaryOutputs)
    {
        cout << netNumber << " ";
    }

    cout << endl << endl;


    int numberOfVectors;

    cout << "How many input vectors? ";
    cin >> numberOfVectors;

    cout << endl;


    cout << "INPUT\tOUTPUT" << endl;
    cout << "------------------------------" << endl;


    for (int i = 0; i < numberOfVectors; i++)
    {
        string inputVector;

        cin >> inputVector;

        string outputVector = simulate(inputVector);

        cout << inputVector
             << "\t"
             << outputVector
             << endl;
    }


    return 0;
}