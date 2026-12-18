# Digital systems testing with PODEM

How do you choose inputs that make a single stuck-at fault visible at a circuit output? This C++ project combines a logic simulator, a deductive fault simulator and a PODEM test generator. PODEM uses the same netlist parser and fault simulator as the standalone checker.

## Reproduce a test

From the repository root in PowerShell with GCC installed, run

~~~powershell
g++ -std=c++11 simulator.cpp -o simulator.exe
g++ -std=c++11 Deductive_FS/part2_simulator.cpp -o Deductive_FS/part2_simulator.exe
cd PODEM
g++ -std=c++11 podem.cpp -o podem.exe
./podem.exe s27.txt 16 0
./run_all.ps1
~~~

For net 16 stuck at zero in s27, PODEM found input 0001000 in five search nodes. The fault-free circuit produced 0100 and deductive simulation confirmed detection. All 32 cases in required_faults.txt passed verification. This count describes the supplied test set, not exhaustive fault coverage.

## Explore the project

- [PODEM](PODEM/) explains objective selection, backtrace, implication and backtracking.
- [Deductive fault simulation](Deductive_FS/) documents input formats and random-vector experiments.
- [Coverage plots](coverage/) contains four recorded CSV files. Run python plot_fault_coverage.py from that directory with Matplotlib installed to regenerate the charts.
- [Logic simulator](simulator.cpp) evaluates binary vectors against a gate-level netlist.
