// File: interp.cpp
#include "interp.h"
#include <istream>
#include <ostream>
#include <stdexcept>
#include <unordered_map>


IRInterp::IRInterp(const IRProgram& p, std::istream& in, std::ostream& out)
    : prog(p), is(in), os(out)
{
    resolve();
}


int IRInterp::run()
{
    int r = exec(main_idx, {});

    os.flush();
    return r;
}


void IRInterp::resolve()
{
    std::unordered_map<std::string, int> ftable;

    for (size_t i = 0; i < prog.funcs.size(); i++)
        ftable[prog.funcs[i].name] = static_cast<int>(i);

    if (!ftable.count("main"))
        throw std::runtime_error("no main function");

    main_idx = ftable["main"];
    resolved_funcs.resize(prog.funcs.size());

    for (size_t fi = 0; fi < prog.funcs.size(); fi++)
    {
        const IRFunction& f = prog.funcs[fi];
        ResolvedFunction& rf = resolved_funcs[fi];
        rf.code.resize(f.code.size());

        std::unordered_map<std::string, int> slots;

        for (const std::string& p : f.params) // parameters occupy slots 0..n-1
            slotOf(slots, p);

        std::unordered_map<std::string, int> labels;
        for (size_t i = 0; i < f.code.size(); i++)
            if (f.code[i].kind == InstrKind::LABEL)
                labels[f.code[i].l1] = static_cast<int>(i);

        for (size_t i = 0; i < f.code.size(); i++)
        {
            const Instr& instr = f.code[i];
            ResolvedInstr& ri = rf.code[i];

            switch (instr.kind)
            {
            case InstrKind::LABEL: break;
            case InstrKind::MOVE:
            case InstrKind::NEG:
                ri.dstSlot = slotOf(slots, instr.dst);
                ri.aSlot = resolveAtom(slots, instr.a);
                break;
            case InstrKind::BIN:
                ri.dstSlot = slotOf(slots, instr.dst);
                ri.aSlot = resolveAtom(slots, instr.a);
                ri.bSlot = resolveAtom(slots, instr.b);
                break;
            case InstrKind::CALL:
                ri.dstSlot = slotOf(slots, instr.dst);
                ri.argSlots.resize(instr.args.size());
                for (size_t k = 0; k < instr.args.size(); k++)
                    ri.argSlots[k] = resolveAtom(slots, instr.args[k]);
                if (instr.callee == "print")
                    ri.calleeIdx = -1;
                else if (instr.callee == "read")
                    ri.calleeIdx = -2;
                else
                {
                    auto it = ftable.find(instr.callee);
                    if (it == ftable.end())
                        throw std::runtime_error("undefined function " +
                                                 instr.callee);
                    ri.calleeIdx = it->second;
                }
                break;
            case InstrKind::IF:
                ri.aSlot = resolveAtom(slots, instr.a);
                ri.bSlot = resolveAtom(slots, instr.b);
                ri.jump1 = labelTarget(labels, instr.l1);
                ri.jump2 = labelTarget(labels, instr.l2);
                break;
            case InstrKind::GOTO:
                ri.jump1 = labelTarget(labels, instr.l1);
                break;
            case InstrKind::RETURN:
                ri.aSlot = resolveAtom(slots, instr.a);
                break;
            }
        }
        rf.numSlots = static_cast<int>(slots.size());
    }
}


int IRInterp::exec(int fn, const std::vector<int>& args)
{
    const IRFunction& function = prog.funcs[fn];
    const ResolvedFunction& rfunction = resolved_funcs[fn];
    std::vector<int> frame(rfunction.numSlots, 0);

    for (size_t i = 0; i < args.size(); i++)
        frame[i] = args[i];

    size_t pc = 0;
    while (pc < function.code.size())
    {
        const Instr& instr = function.code[pc];
        const ResolvedInstr& rinstr = rfunction.code[pc];
        switch (instr.kind)
        {
        case InstrKind::LABEL: pc++; break;
        case InstrKind::MOVE:
            frame[rinstr.dstSlot] = atomValue(frame, instr.a, rinstr.aSlot);
            pc++;
            break;
        case InstrKind::NEG:
        {
            int val = atomValue(frame, instr.a, rinstr.aSlot);
            uint negval = 0u - static_cast<uint>(val);

            frame[rinstr.dstSlot] = static_cast<int>(negval);
            pc++;
            break;
        }
        case InstrKind::BIN:
        {
            int aval = atomValue(frame, instr.a, rinstr.aSlot);
            int bval = atomValue(frame, instr.b, rinstr.bSlot);

            frame[rinstr.dstSlot] = arith(instr.bop, aval, bval);
            pc++;

            break;
        }
        case InstrKind::CALL:
        {
            int result = 0;

            if (rinstr.calleeIdx == -1) // print
                os << atomValue(frame, instr.args[0], rinstr.argSlots[0])
                   << '\n';

            else if (rinstr.calleeIdx == -2) // read
            {
                if (!(is >> result))
                    throw std::runtime_error("read past end of input");
            }
            else // user function
            {
                std::vector<int> argvals;
                argvals.reserve(instr.args.size());

                // pass by copy
                for (size_t k = 0; k < instr.args.size(); k++)
                    argvals.push_back(
                        atomValue(frame, instr.args[k],
                                  rinstr.argSlots[k])); // first to last

                result = exec(rinstr.calleeIdx, argvals);
            }
            frame[rinstr.dstSlot] = result;
            pc++;
            break;
        }
        case InstrKind::IF:
            pc = compare(instr.rop, atomValue(frame, instr.a, rinstr.aSlot),
                         atomValue(frame, instr.b, rinstr.bSlot))
                     ? rinstr.jump1
                     : rinstr.jump2;
            break;
        case InstrKind::GOTO:   pc = rinstr.jump1; break;
        case InstrKind::RETURN: return atomValue(frame, instr.a, rinstr.aSlot);
        }
    }
    return 0;
}


// Signed overflow is undefined in C++, so + - * and negation go through uint.
// INT_MIN / -1 and INT_MIN % -1 trap on x86-64, so a divisor of -1 is handled
// apart.
int IRInterp::arith(BinOp op, int x, int y)
{
    uint ux = static_cast<uint>(x), uy = static_cast<uint>(y);

    switch (op)
    {
    case BinOp::ADD: return static_cast<int>(ux + uy);
    case BinOp::SUB: return static_cast<int>(ux - uy);
    case BinOp::MUL: return static_cast<int>(ux * uy);
    case BinOp::DIV:
        if (y == 0)
            throw std::runtime_error("division by zero");
        if (y == -1)
            return -x;
        return x / y;
    case BinOp::REM:
        if (y == 0)
            throw std::runtime_error("division by zero");
        if (y == -1)
            return 0;
        return x % y;
    }

    return 0;
}


bool IRInterp::compare(RelOp op, int x, int y)
{
    switch (op)
    {
    case RelOp::EQ: return x == y;
    case RelOp::NE: return x != y;
    case RelOp::LT: return x < y;
    case RelOp::LE: return x <= y;
    case RelOp::GT: return x > y;
    case RelOp::GE: return x >= y;
    }
    return false;
}


int IRInterp::slotOf(std::unordered_map<std::string, int>& slots,
                     const std::string& value)
{
    auto it = slots.find(value);

    if (it != slots.end())
        return it->second;

    // assign v to a new slot
    int slot = static_cast<int>(slots.size());
    slots[value] = slot;

    return slot;
}


int IRInterp::resolveAtom(std::unordered_map<std::string, int>& slots,
                          const Atom& a)
{
    if (std::holds_alternative<int>(a))
        return -1;
    return slotOf(slots, std::get<std::string>(a));
}


int IRInterp::labelTarget(const std::unordered_map<std::string, int>& labels,
                          const std::string& l)
{
    auto it = labels.find(l);

    if (it == labels.end())
        throw std::runtime_error("undefined label " + l);

    return it->second;
}


// resolves a variable to its value via its slot or just gets the value of num
int IRInterp::atomValue(const std::vector<int>& frame, const Atom& a, int slot)
{
    return std::holds_alternative<int>(a) ? std::get<int>(a) : frame[slot];
}
