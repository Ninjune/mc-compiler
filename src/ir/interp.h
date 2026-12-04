#pragma once
#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>
#include "ir.h"

// Resolved view of one instruction, parallel to IRFunction::code.
struct ResolvedInstr
{
    int dstSlot = -1;           // Move/Neg/Bin/Call
    int aSlot = -1, bSlot = -1; // Atom slots; -1 for literals/unused
    std::vector<int> argSlots;  // Call arguments
    int jump1 = -1, jump2 = -1; // If/Goto targets (instruction indices)
    int calleeIdx = -1;         // >= 0 user function, -1 print, -2 read
};

// Resolved view of one function, parallel to IRProgram::funcs.
struct ResolvedFunction
{
    int numSlots = 0;                // frame size
    std::vector<ResolvedInstr> code; // parallel to IRFunction::code
};

class IRInterp
{
public:
    // Resolves variable names to frame slots and labels to instruction indices
    // into side tables; the program itself is never modified.
    IRInterp(const IRProgram& p, std::istream& in = std::cin,
             std::ostream& out = std::cout);

    // Runs main(); returns its value (the compiler ignores it).
    // Throws std::runtime_error on a run-time failure (e.g. division by zero).
    int run();
private:
    void resolve();
    int exec(int fn, const std::vector<int>& args);

    static int arith(BinOp op, int x, int y);
    static bool compare(RelOp op, int x, int y);
    static int slotOf(std::unordered_map<std::string, int>& slots,
                      const std::string& v);
    static int resolveAtom(std::unordered_map<std::string, int>& slots,
                           const Atom& a);
    static int labelTarget(const std::unordered_map<std::string, int>& labels,
                           const std::string& l);
    static int atomValue(const std::vector<int>& frame, const Atom& a,
                         int slot);

    const IRProgram& prog;
    std::vector<ResolvedFunction> resolved_funcs; // parallel to prog.funcs
    std::istream& is;
    std::ostream& os;
    int main_idx = -1;
};
