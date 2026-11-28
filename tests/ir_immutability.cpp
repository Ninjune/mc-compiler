// Regression driver for the immutable-IR refactor (Task 01).
//
// The static_asserts below are the compile-time part of the test: they only
// compile once the interpreter-populated fields are gone from the IR structs.
// The constructor call in main() only compiles once IRInterp accepts a const
// IRProgram&. The runtime part checks that running the interpreter neither
// changes the generated IR text nor the program's printed output.

#include "../src/ir/ir.h"
#include "../src/ir/interp.h"

#include <iostream>
#include <sstream>
#include <string>
#include <type_traits>
#include <utility>

// SFINAE probe for a named member; no test framework required.
#define DEFINE_HAS_MEMBER(trait, member)                                        \
    template <typename T, typename = void>                                      \
    struct trait : std::false_type                                              \
    {};                                                                        \
    template <typename T>                                                       \
    struct trait<T, std::void_t<decltype(std::declval<T>().member)>>            \
        : std::true_type                                                        \
    {};

DEFINE_HAS_MEMBER(HasSlot, slot)
DEFINE_HAS_MEMBER(HasDstSlot, dstSlot)
DEFINE_HAS_MEMBER(HasJump1, jump1)
DEFINE_HAS_MEMBER(HasJump2, jump2)
DEFINE_HAS_MEMBER(HasCalleeIdx, calleeIdx)
DEFINE_HAS_MEMBER(HasNumSlots, numSlots)

#undef DEFINE_HAS_MEMBER

static_assert(!HasSlot<Atom>::value, "Atom::slot must be removed");
static_assert(!HasDstSlot<Instr>::value, "Instr::dstSlot must be removed");
static_assert(!HasJump1<Instr>::value, "Instr::jump1 must be removed");
static_assert(!HasJump2<Instr>::value, "Instr::jump2 must be removed");
static_assert(!HasCalleeIdx<Instr>::value, "Instr::calleeIdx must be removed");
static_assert(!HasNumSlots<IRFunction>::value,
              "IRFunction::numSlots must be removed");

namespace
{
IRProgram smallProgram()
{
    IRFunction mainFn;
    mainFn.name = "main";
    mainFn.code.push_back(Instr::move("x", Atom::num(40)));
    mainFn.code.push_back(
        Instr::bin("y", Atom::variable("x"), BinOp::Add, Atom::num(2)));
    mainFn.code.push_back(Instr::call("unused", "print", {Atom::variable("y")}));
    mainFn.code.push_back(Instr::ret(Atom::num(0)));

    IRProgram program;
    program.funcs.push_back(std::move(mainFn));
    return program;
}

int failures = 0;

void check(bool ok, const std::string& name, const std::string& detail = {})
{
    if (ok)
        std::cout << "PASS " << name << '\n';
    else
    {
        std::cout << "FAIL " << name;
        if (!detail.empty())
            std::cout << " -- " << detail;
        std::cout << '\n';
        ++failures;
    }
}

std::string escape(const std::string& s)
{
    std::string result;
    for (char c : s)
    {
        if (c == '\n')
            result += "\\n";
        else
            result += c;
    }
    return result;
}
} // namespace

int main()
{
    // Compiling this line is the const-construction check: IRInterp must bind
    // to a const IRProgram& and must not write through it.
    const IRProgram program = smallProgram();
    const std::string before = program.toString();

    std::istringstream input;
    std::ostringstream output;
    IRInterp interp(program, input, output);
    check(true, "ir_immutability compile-time member-absence checks and const-construction check");

    interp.run();
    check(program.toString() == before,
          "ir_immutability run-time snapshot: toString() before == after run()",
          "before=" + escape(before) + " after=" + escape(program.toString()));
    check(output.str() == "42\n", "ir_immutability run-time output",
          "expected=\"42\\n\" got=\"" + escape(output.str()) + "\"");

    return failures == 0 ? 0 : 1;
}
