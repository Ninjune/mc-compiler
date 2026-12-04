// File: codegen.cpp
#include "codegen.h"
#include <stdexcept>


std::string Codegen::run()
{
    std::string out = ".text\n"
                      "        jal ra, fn_main\n"
                      "        li a7, 10\n"
                      "        ecall\n";

    for (const auto& f : prog->funcs)
        genFunction(f, out);

    return out;
}


void Codegen::genFunction(const IRFunction& f, std::string& out)
{
    // params occupy the first slots, remaining vars get slots on first
    // appearance (same order the interpreter resolves them in)
    std::unordered_map<std::string, int> slots;

    for (const std::string& p : f.params)
        slotOf(slots, p);
    for (const Instr& instr : f.code)
        resolveInstr(instr, slots);

    const int n = frameSize(static_cast<int>(slots.size()));

    out += "fn_" + f.name + ":\n";
    out += "        addi sp, sp, -" + std::to_string(n) + "\n";
    out += "        sw ra, " + std::to_string(n - 4) + "(sp)\n";
    out += "        sw s0, " + std::to_string(n - 8) + "(sp)\n";
    out += "        addi s0, sp, " + std::to_string(n) + "\n";

    for (size_t i = 0; i < f.params.size(); i++)
        out += "        sw a" + std::to_string(i) + ", " +
               offsetOf(static_cast<int>(i)) + "\n";

    int scratch = 0; // fresh counter per function

    for (const Instr& instr : f.code)
    {
        switch (instr.kind)
        {
        case InstrKind::LABEL: out += mangle(f.name, instr.l1) + ":\n"; break;

        case InstrKind::MOVE:
            loadAtom(instr.a, "t0", slots, out);
            storeVar(instr.dst, "t0", slots, out);
            break;

        case InstrKind::NEG:
            loadAtom(instr.a, "t0", slots, out);
            out += "        neg t0, t0\n";
            storeVar(instr.dst, "t0", slots, out);
            break;

        case InstrKind::BIN:
        {
            // native add/sub/mul/div/rem wrap two's-complement and truncate
            // toward zero, matching the interpreter
            static const char* const BIN_OPS[] = {"add", "sub", "mul", "div",
                                                  "rem"};
            loadAtom(instr.a, "t0", slots, out);
            loadAtom(instr.b, "t1", slots, out);
            out += std::string("        ") +
                   BIN_OPS[static_cast<int>(instr.bop)] + " t0, t0, t1\n";
            storeVar(instr.dst, "t0", slots, out);
            break;
        }

        case InstrKind::IF:
        {
            static const char* const BRANCHES[] = {"beq", "bne", "blt",
                                                   "ble", "bgt", "bge"};
            const std::string cond =
                mangle(f.name, "b" + std::to_string(++scratch));

            loadAtom(instr.a, "t0", slots, out);
            loadAtom(instr.b, "t1", slots, out);

            // range-safe pattern: the conditional branch only ever targets the
            // adjacent scratch label; both real targets are reached with `j`
            out += std::string("        ") +
                   BRANCHES[static_cast<int>(instr.rop)] + " t0, t1, " + cond +
                   "\n";
            out += "        j " + mangle(f.name, instr.l2) + "\n"; // ELSE
            out += cond + ":\n";
            out += "        j " + mangle(f.name, instr.l1) + "\n"; // THEN
            break;
        }

        case InstrKind::CALL:
            if (instr.callee == "print")
            {
                loadAtom(instr.args[0], "a0", slots, out);
                out += "        li a7, 1\n"
                       "        ecall\n"
                       "        li a0, 10\n"
                       "        li a7, 11\n"
                       "        ecall\n";
            }
            else if (instr.callee == "read")
            {
                out += "        li a7, 5\n"
                       "        ecall\n";
                storeVar(instr.dst, "a0", slots, out);
            }
            else
            {
                static const char* const ARG_REGS[] = {"a0", "a1", "a2", "a3",
                                                       "a4", "a5", "a6", "a7"};

                if (instr.args.size() > 8)
                    throw std::runtime_error("too many arguments in call to " +
                                             instr.callee);

                for (size_t k = 0; k < instr.args.size(); k++)
                    loadAtom(instr.args[k], ARG_REGS[k], slots, out);
                out += "        jal ra, fn_" + instr.callee + "\n";
                storeVar(instr.dst, "a0", slots, out);
            }
            break;

        case InstrKind::GOTO:
            out += "        j " + mangle(f.name, instr.l1) + "\n";
            break;

        case InstrKind::RETURN:
            loadAtom(instr.a, "a0", slots, out);
            out += "        lw ra, -4(s0)\n"
                   "        mv sp, s0\n"
                   "        lw s0, -8(sp)\n"
                   "        ret\n";
            break;
        }
    }
}


void Codegen::resolveInstr(const Instr& instr,
                           std::unordered_map<std::string, int>& slots)
{
    switch (instr.kind)
    {
    case InstrKind::LABEL: break;
    case InstrKind::MOVE:
    case InstrKind::NEG:
        slotOf(slots, instr.dst);
        resolveAtom(instr.a, slots);
        break;
    case InstrKind::BIN:
        slotOf(slots, instr.dst);
        resolveAtom(instr.a, slots);
        resolveAtom(instr.b, slots);
        break;
    case InstrKind::CALL:
        slotOf(slots, instr.dst);
        for (const Atom& arg : instr.args)
            resolveAtom(arg, slots);
        break;
    case InstrKind::IF:
        resolveAtom(instr.a, slots);
        resolveAtom(instr.b, slots);
        break;
    case InstrKind::GOTO:   break;
    case InstrKind::RETURN: resolveAtom(instr.a, slots); break;
    }
}


void Codegen::resolveAtom(const Atom& a,
                          std::unordered_map<std::string, int>& slots)
{
    if (std::holds_alternative<int>(a))
        return;
    slotOf(slots, std::get<std::string>(a));
}


int Codegen::slotOf(std::unordered_map<std::string, int>& slots,
                    const std::string& var)
{
    auto it = slots.find(var);

    if (it != slots.end())
        return it->second;

    // assign var to a new slot
    int slot = static_cast<int>(slots.size());
    slots[var] = slot;

    return slot;
}


std::string Codegen::mangle(const std::string& fn, const std::string& label)
{
    return "L_" + fn + "_" + label;
}


// N = 8 + 4 * num_vars, rounded up to a multiple of 16
int Codegen::frameSize(int num_vars)
{
    const int bytes = 8 + 4 * num_vars;
    return (bytes + 15) / 16 * 16;
}


// slot i lives at offset -(12 + 4*i) from s0
std::string Codegen::offsetOf(int slot)
{
    return "-" + std::to_string(12 + 4 * slot) + "(s0)";
}


void Codegen::loadAtom(const Atom& a, const std::string& reg,
                       const std::unordered_map<std::string, int>& slots,
                       std::string& out)
{
    if (std::holds_alternative<int>(a))
        out += "        li " + reg + ", " + a.str() + "\n";
    else
        out += "        lw " + reg + ", " +
               offsetOf(slots.at(std::get<std::string>(a))) + "\n";
}


void Codegen::storeVar(const std::string& var, const std::string& reg,
                       const std::unordered_map<std::string, int>& slots,
                       std::string& out)
{
    out += "        sw " + reg + ", " + offsetOf(slots.at(var)) + "\n";
}
