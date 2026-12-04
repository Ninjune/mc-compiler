#pragma once
#include <string>
#include <unordered_map>
#include <vector>
#include "../ir/ir.h"

// Translates an IRProgram into RV32IM assembly (spec §7, design.md).
// Pure function of the IR: no I/O. Only ra and s0 are saved; every other
// value lives in the frame.
class Codegen
{
public:
    explicit Codegen(IRProgram* prog)
        : prog(prog)
    {}

    // Full assembly text: the .text entry stub followed by every function.
    // Throws std::runtime_error on a call shape that cannot be encoded.
    std::string run();
private:
    void genFunction(const IRFunction& f, std::vector<std::string>& out);
    static void resolveInstr(const Instr& instr,
                             std::unordered_map<std::string, int>& slots);
    static void resolveAtom(const Atom& a,
                            std::unordered_map<std::string, int>& slots);
    static int slotOf(std::unordered_map<std::string, int>& slots,
                      const std::string& var);
    static std::string mangle(const std::string& fn, const std::string& label);
    static int frameSize(int num_vars);
    static std::string offsetOf(int slot);
    // leading whitespace for a nesting level; instruction bodies sit one
    // level in, labels and function headers at level 0
    static std::string indent(int depth);
    static void loadAtom(const Atom& a, const std::string& reg,
                         const std::unordered_map<std::string, int>& slots,
                         std::vector<std::string>& out);
    static void storeVar(const std::string& var, const std::string& reg,
                         const std::unordered_map<std::string, int>& slots,
                         std::vector<std::string>& out);

    IRProgram* prog;
};
