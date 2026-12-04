#pragma once
#include <string>
#include <utility>
#include <variant>
#include <vector>
#include "../node.h"
#include "../stable.h"

// An atom is a variable or an integer constant.
struct Atom : std::variant<int, std::string>
{
    using variant = std::variant<int, std::string>;
    using variant::variant; // inherit base constructors

    [[nodiscard]] std::string str() const
    {
        return std::holds_alternative<int>(*this)
                   ? std::to_string(std::get<int>(*this))
                   : std::get<std::string>(*this);
    }
};

enum class BinOp { ADD, SUB, MUL, DIV, REM };
enum class RelOp { EQ, NE, LT, LE, GT, GE };
enum class InstrKind { LABEL, MOVE, NEG, BIN, CALL, IF, GOTO, RETURN };

struct Instr
{
    Instr(InstrKind kind)
        : kind(kind)
    {}
    InstrKind kind = InstrKind::LABEL;
    std::string dst; // Move, Neg, Bin, Call
    Atom a, b;       // operands (a is always a variable for Bin and If)
    BinOp bop = BinOp::ADD;
    RelOp rop = RelOp::EQ;
    std::string l1, l2;     // Label/Goto: l1.  If: l1 = THEN, l2 = ELSE
    std::string callee;     // Call
    std::vector<Atom> args; // Call

    static Instr label(const std::string& l)
    {
        Instr i(InstrKind::LABEL);
        i.l1 = l;
        return i;
    }

    // move the value of a into symbol x
    static Instr move(const std::string& x, Atom a)
    {
        Instr i(InstrKind::MOVE);
        i.dst = x;
        i.a = std::move(a);
        return i;
    }

    static Instr neg(const std::string& x, Atom a)
    {
        Instr i(InstrKind::NEG);
        i.dst = x;
        i.a = std::move(a);
        return i;
    }

    // binary operation
    static Instr bin(const std::string& x, Atom y, BinOp op, Atom z)
    {
        Instr i(InstrKind::BIN);
        i.dst = x;
        i.a = std::move(y);
        i.bop = op;
        i.b = std::move(z);
        return i;
    }

    // call function
    static Instr call(const std::string& x, const std::string& f,
                      std::vector<Atom> args)
    {
        Instr i(InstrKind::CALL);
        i.dst = x;
        i.callee = f;
        i.args = std::move(args);
        return i;
    }

    // if/else
    static Instr cond(Atom x, RelOp op, Atom y, const std::string& t,
                      const std::string& f)
    {
        Instr i(InstrKind::IF);
        i.a = std::move(x);
        i.rop = op;
        i.b = std::move(y);
        i.l1 = t;
        i.l2 = f;
        return i;
    }

    // goto
    static Instr jump(const std::string& l)
    {
        Instr i(InstrKind::GOTO);
        i.l1 = l;
        return i;
    }

    static Instr ret(Atom a)
    {
        Instr i(InstrKind::RETURN);
        i.a = std::move(a);
        return i;
    }
};

struct IRFunction
{
    std::string name;
    std::vector<std::string> params;
    std::vector<Instr> code;
};

struct IRProgram
{
    std::vector<IRFunction> funcs;

    [[nodiscard]] std::string toString() const;
};

class IR
{
public:
    explicit IR(Node* in)
        : prog(in), out(new IRProgram())
    {
        run();
    }

    IRProgram* program() { return out; }
private:
    void run() { transProgram(); }

    [[noreturn]] static void internalError(const Node* n,
                                           const std::string& msg);

    std::string newvar() { return "t" + std::to_string(++tmp_count); }
    std::string newlabel() { return "L" + std::to_string(++lbl_count); }
    // translates a var to ir name
    std::string rename()
    {
        return newvar();
        // return src + "_" + std::to_string(++varCount);
    }

    void write(Instr i) { current_function.code.push_back(std::move(i)); }
    Atom toVar(Atom a); // makes sure an atom is a variable (needed on the left
                        // of binop / relop)

    void transProgram();
    void transFun(Node* f);
    void transStmt(Node* s);
    Atom transExp(Node* e);
    Atom transCall(Node* c);
    void transCond(Node* e, const std::string& lt, const std::string& lf);

    Node* prog;
    IRProgram* out;
    IRFunction current_function;
    STable<std::string> vtable; // source variable -> IR name
    int tmp_count = 0, lbl_count = 0, var_count = 0;
};
