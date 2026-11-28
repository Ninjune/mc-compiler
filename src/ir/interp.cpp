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
    int r = exec(mainIdx, {});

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

    mainIdx = ftable["main"];
    resolved_.resize(prog.funcs.size());

    for (size_t fi = 0; fi < prog.funcs.size(); fi++)
    {
        const IRFunction& f = prog.funcs[fi];
        ResolvedFunction& rf = resolved_[fi];
        rf.code.resize(f.code.size());

        std::unordered_map<std::string, int> slots;

        for (const std::string& p : f.params) // parameters occupy slots 0..n-1
            slotOf(slots, p);

        std::unordered_map<std::string, int> labels;
        for (size_t i = 0; i < f.code.size(); i++)
            if (f.code[i].kind == InstrKind::Label)
                labels[f.code[i].l1] = static_cast<int>(i);

        for (size_t i = 0; i < f.code.size(); i++)
        {
            const Instr& instr = f.code[i];
            ResolvedInstr& ri = rf.code[i];
            switch (instr.kind)
            {
            case InstrKind::Label: break;
            case InstrKind::Move:
            case InstrKind::Neg:
                ri.dstSlot = slotOf(slots, instr.dst);
                resolveAtom(slots, instr.a, ri.aSlot);
                break;
            case InstrKind::Bin:
                ri.dstSlot = slotOf(slots, instr.dst);
                resolveAtom(slots, instr.a, ri.aSlot);
                resolveAtom(slots, instr.b, ri.bSlot);
                break;
            case InstrKind::Call:
                ri.dstSlot = slotOf(slots, instr.dst);
                ri.argSlots.resize(instr.args.size());
                for (size_t k = 0; k < instr.args.size(); k++)
                    resolveAtom(slots, instr.args[k], ri.argSlots[k]);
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
            case InstrKind::If:
                resolveAtom(slots, instr.a, ri.aSlot);
                resolveAtom(slots, instr.b, ri.bSlot);
                ri.jump1 = labelTarget(labels, instr.l1);
                ri.jump2 = labelTarget(labels, instr.l2);
                break;
            case InstrKind::Goto:
                ri.jump1 = labelTarget(labels, instr.l1);
                break;
            case InstrKind::Return:
                resolveAtom(slots, instr.a, ri.aSlot);
                break;
            }
        }
        rf.numSlots = static_cast<int>(slots.size());
    }
}


int IRInterp::exec(int fn, const std::vector<int>& args)
{
    const IRFunction& f = prog.funcs[fn];
    const ResolvedFunction& rf = resolved_[fn];
    std::vector<int> loc(rf.numSlots, 0);
    for (size_t i = 0; i < args.size(); i++)
        loc[i] = args[i];

    size_t pc = 0;
    while (pc < f.code.size())
    {
        const Instr& i = f.code[pc];
        const ResolvedInstr& ri = rf.code[pc];
        switch (i.kind)
        {
        case InstrKind::Label: pc++; break;
        case InstrKind::Move:
            loc[ri.dstSlot] = atomValue(loc, i.a, ri.aSlot);
            pc++;
            break;
        case InstrKind::Neg:
            loc[ri.dstSlot] = static_cast<int>(
                0u - static_cast<uint>(atomValue(loc, i.a, ri.aSlot)));
            pc++;
            break;
        case InstrKind::Bin:
            loc[ri.dstSlot] =
                arith(i.bop, atomValue(loc, i.a, ri.aSlot),
                      atomValue(loc, i.b, ri.bSlot));
            pc++;
            break;
        case InstrKind::Call:
        {
            int result = 0;
            if (ri.calleeIdx == -1)
                os << atomValue(loc, i.args[0], ri.argSlots[0]) << '\n';
            else if (ri.calleeIdx == -2)
            {
                if (!(is >> result))
                    throw std::runtime_error("read past end of input");
            }
            else
            {
                std::vector<int> av;
                av.reserve(i.args.size());
                for (size_t k = 0; k < i.args.size(); k++)
                    av.push_back(atomValue(loc, i.args[k], ri.argSlots[k])); // first to last
                result = exec(ri.calleeIdx, av);
            }
            loc[ri.dstSlot] = result;
            pc++;
            break;
        }
        case InstrKind::If:
            pc = compare(i.rop, atomValue(loc, i.a, ri.aSlot),
                         atomValue(loc, i.b, ri.bSlot))
                     ? ri.jump1
                     : ri.jump2;
            break;
        case InstrKind::Goto:   pc = ri.jump1; break;
        case InstrKind::Return: return atomValue(loc, i.a, ri.aSlot);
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
    case BinOp::Add: return static_cast<int>(ux + uy);
    case BinOp::Sub: return static_cast<int>(ux - uy);
    case BinOp::Mul: return static_cast<int>(ux * uy);
    case BinOp::Div:
        if (y == 0)
            throw std::runtime_error("division by zero");
        if (y == -1)
            return -x;
        return x / y;
    case BinOp::Rem:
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
    case RelOp::Eq: return x == y;
    case RelOp::Ne: return x != y;
    case RelOp::Lt: return x < y;
    case RelOp::Le: return x <= y;
    case RelOp::Gt: return x > y;
    case RelOp::Ge: return x >= y;
    }
    return false;
}


int IRInterp::slotOf(std::unordered_map<std::string, int>& slots,
                     const std::string& v)
{
    auto it = slots.find(v);

    if (it != slots.end())
        return it->second;

    int s = static_cast<int>(slots.size());
    slots[v] = s;

    return s;
}


void IRInterp::resolveAtom(std::unordered_map<std::string, int>& slots,
                           const Atom& a, int& outSlot)
{
    outSlot = a.isNum ? -1 : slotOf(slots, a.var);
}


int IRInterp::labelTarget(const std::unordered_map<std::string, int>& labels,
                          const std::string& l)
{
    auto it = labels.find(l);

    if (it == labels.end())
        throw std::runtime_error("undefined label " + l);

    return it->second;
}


int IRInterp::atomValue(const std::vector<int>& loc, const Atom& a, int slot)
{
    return a.isNum ? a.value : loc[slot];
}
