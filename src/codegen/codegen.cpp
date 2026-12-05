// File: codegen.cpp
#include "codegen.h"
#include <stdexcept>


std::string Codegen::run()
{
    std::vector<std::string> lines = {
        indent(0) + ".text", indent(1) + "jal ra, fn_main",
        indent(1) + "li a7, 10", indent(1) + "ecall"
    };

    for (const auto& f : prog->funcs)
        genFunction(f, lines);

    // one '\n' after every line, including the last
    std::string out;
    for (const std::string& line : lines)
        out += line + '\n';

    return out;
}


void Codegen::genFunction(const IRFunction& f, std::vector<std::string>& out)
{
    // params occupy the first slots, remaining vars get slots on first
    // appearance (same order the interpreter resolves them in)
    std::unordered_map<std::string, int> slots;

    for (const std::string& p : f.params)
        slotOf(slots, p);
    for (const Instr& instr : f.code)
        resolveInstr(instr, slots);

    const int n = frameSize(static_cast<int>(slots.size()));

    out.push_back("fn_" + f.name + ":");
    out.push_back(indent(1) + "addi sp, sp, -" + std::to_string(n));
    out.push_back(indent(1) + "sw ra, " + std::to_string(n - 4) + "(sp)");
    out.push_back(indent(1) + "sw s0, " + std::to_string(n - 8) + "(sp)");
    out.push_back(indent(1) + "addi s0, sp, " + std::to_string(n));

    for (size_t i = 0; i < f.params.size(); i++)
        out.push_back(indent(1) + "sw a" + std::to_string(i) + ", " +
                      offsetOf(static_cast<int>(i)));

    int scratch = 0; // fresh counter per function

    for (const Instr& instr : f.code)
    {
        switch (instr.kind)
        {
        case InstrKind::LABEL:
            out.push_back(fn_name(f.name, instr.l1) + ":");
            break;

        case InstrKind::MOVE:
            loadAtom(instr.a, "t0", slots, out);
            storeVar(instr.dst, "t0", slots, out);
            break;

        case InstrKind::NEG:
            loadAtom(instr.a, "t0", slots, out);
            out.push_back(indent(1) + "neg t0, t0");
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
            out.push_back(indent(1) + BIN_OPS[static_cast<int>(instr.bop)] +
                          " t0, t0, t1");
            storeVar(instr.dst, "t0", slots, out);
            break;
        }

        case InstrKind::IF:
        {
            static const char* const BRANCHES[] = {"beq", "bne", "blt",
                                                   "ble", "bgt", "bge"};
            const std::string cond =
                fn_name(f.name, "b" + std::to_string(++scratch));

            loadAtom(instr.a, "t0", slots, out);
            loadAtom(instr.b, "t1", slots, out);

            // range-safe pattern: the conditional branch only ever targets the
            // adjacent scratch label; both real targets are reached with `j`
            out.push_back(indent(1) + BRANCHES[static_cast<int>(instr.rop)] +
                          " t0, t1, " + cond);
            out.push_back(indent(1) + "j " + fn_name(f.name, instr.l2)); // ELSE
            out.push_back(cond + ":");
            out.push_back(indent(1) + "j " + fn_name(f.name, instr.l1)); // THEN
            break;
        }

        case InstrKind::CALL:
            if (instr.callee == "print")
            {
                loadAtom(instr.args[0], "a0", slots, out);
                out.push_back(indent(1) + "li a7, 1");
                out.push_back(indent(1) + "ecall");
                out.push_back(indent(1) + "li a0, 10");
                out.push_back(indent(1) + "li a7, 11");
                out.push_back(indent(1) + "ecall");
            }
            else if (instr.callee == "read")
            {
                out.push_back(indent(1) + "li a7, 5");
                out.push_back(indent(1) + "ecall");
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
                out.push_back(indent(1) + "jal ra, fn_" + instr.callee);
                storeVar(instr.dst, "a0", slots, out);
            }
            break;

        case InstrKind::GOTO:
            out.push_back(indent(1) + "j " + fn_name(f.name, instr.l1));
            break;

        case InstrKind::RETURN:
            loadAtom(instr.a, "a0", slots, out);
            out.push_back(indent(1) + "lw ra, -4(s0)");
            out.push_back(indent(1) + "mv sp, s0");
            out.push_back(indent(1) + "lw s0, -8(sp)");
            out.push_back(indent(1) + "ret");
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


std::string Codegen::fn_name(const std::string& fn, const std::string& label)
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


std::string Codegen::indent(int depth)
{
    std::string spaces(static_cast<std::string::size_type>(depth) * 8, ' ');
    return spaces;
}


void Codegen::loadAtom(const Atom& a, const std::string& reg,
                       const std::unordered_map<std::string, int>& slots,
                       std::vector<std::string>& out)
{
    if (std::holds_alternative<int>(a))
        out.push_back(indent(1) + "li " + reg + ", " + a.str());
    else
        out.push_back(indent(1) + "lw " + reg + ", " +
                      offsetOf(slots.at(std::get<std::string>(a))));
}


void Codegen::storeVar(const std::string& var, const std::string& reg,
                       const std::unordered_map<std::string, int>& slots,
                       std::vector<std::string>& out)
{
    out.push_back(indent(1) + "sw " + reg + ", " + offsetOf(slots.at(var)));
}
