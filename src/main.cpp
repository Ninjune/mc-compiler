// File: main.cpp
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <unordered_set>
#include <utility>
#include "astgraph/astgraph.h"
#include "codegen/codegen.h"
#include "ir/interp.h"
#include "ir/ir.h"
#include "lexer/lexer.h"
#include "parser/parser.h"
#include "typechkr/typechkr.h"
#include "util.h"

std::string parse_flag(char* arg);
int tokens(std::string input_file);
int tables();
int ast(std::string input_file);
int check(std::string input_file);
int ir(std::string input_file);
int runir(std::string input_file);
int asmgen(const std::string& input_file, const std::string& output_file);


int main(int argc, char** argv)
{
    std::string input_file = "tests/part1/bad_char.mc";
    std::string output_file;
    std::unordered_set<std::string> flags;

    // Parse arguments
    argc--; // ignore first arg
    if (argc < 1)
    {
        std::cerr << "Invalid arguments!" << "\n";

        return 1;
    }

    for (int i = 1; i <= argc; i++)
    {
        if (std::string(argv[i]) == "-o")
        {
            if (i + 1 > argc)
            {
                std::cerr << "Invalid arguments!" << "\n";

                return 1;
            }

            output_file = argv[++i];
        }
        else if (argv[i][0] == '-' && argv[i][1] == '-')
            flags.insert(parse_flag(argv[i]));
        else
            input_file = argv[i];
    }

    // Run program based on flags
    if (flags.count("tokens"))
        return tokens(input_file);
    if (flags.count("tables"))
        return tables();
    if (flags.count("ast"))
        return ast(input_file);
    if (flags.count("check"))
        return check(input_file);
    if (flags.count("ir"))
        return ir(input_file);
    if (flags.count("run-ir"))
        return runir(input_file);

    if (!output_file.empty())
        return asmgen(input_file, output_file);

    // TODO: ...

    return 0;
}

int tokens(std::string input_file)
{
    std::queue<Token>* tokens = Lexer(std::move(input_file)).getTokens();

    if (tokens == nullptr)
        return 1;

    std::string output = "";
    while (!tokens->empty())
    {
        const Token& t = tokens->front();

        std::string line;
        line = std::to_string(t.line) + " " + t.kindName();
        if (t.value != "")
            line += " " + t.value;
        line += '\n';

        output += line;

        tokens->pop();
    }

    delete tokens;

    std::cout << output << "\n";
    return 0;
}

int tables()
{
    std::cout << "First: \n";
    for (auto& r : GRAMMAR.getFirst())
    {
        std::cout << symToStr(r.first) << ": {";
        bool first = true;
        for (auto& a : r.second)
        {
            if (!first)
                std::cout << ", ";
            std::cout << symToStr(a);
            first = false;
        }
        std::cout << "}\n";
    }

    std::cout << "\nFollow: \n";
    for (auto& r : GRAMMAR.getFollow())
    {
        std::cout << symToStr(r.first) << ": {";
        bool first = true;
        for (auto& a : r.second)
        {
            if (!first)
                std::cout << ", ";
            std::cout << symToStr(a);
            first = false;
        }
        std::cout << "}\n";
    }

    std::cout << "\nParse table: \n";
    for (auto& n_term : GRAMMAR.getParse())
    {
        for (auto& term : n_term.second)
        {
            if (term.second.empty())
                continue;
            std::string a = symToStr(term.first);

            std::cout << "M(" << a << ", " << a << "): {";
            bool first_alt = true;
            for (auto& alternate : term.second)
            {
                if (!first_alt)
                    std::cout << ", ";
                std::cout << "[";
                bool first_sym = true;

                if (alternate.empty())
                    std::cout << "ε";

                for (auto& sym : alternate)
                {
                    if (!first_sym)
                        std::cout << " ";
                    std::cout << symToStr(sym);
                    first_sym = false;
                }
                std::cout << "]";
                first_alt = false;
            }
            std::cout << "}\n";
        }
    }
    return 0;
}

int ast(std::string input_file)
{
    auto* tokens = Lexer(std::move(input_file)).getTokens();

    if (tokens == nullptr)
        return 1;

    auto p = Parser(tokens);
    Node* tree = p.getTree();

    if (tree == nullptr)
        return 1;

#ifdef BUILD_GRAPHVIZ
    if (!ASTGraph::render(tree, "ast.svg", "svg"))
        std::cerr << "failed to write ast.svg\n";
#endif

    std::cout << p.getString() << '\n';

    delete tree;

    return 0;
}

int check(std::string input_file)
{
    auto* tokens = Lexer(std::move(input_file)).getTokens();

    if (tokens == nullptr)
        return 1;

    Node* tree = Parser(tokens).getTree();

    if (tree == nullptr)
        return 1;

    bool err = TypeChecker(tree).getError();

    if (!err)
        std::cout << "OK\n";
    else
        return 1;

    delete tree;

    return 0;
}

int ir(std::string input_file)
{
    auto* tokens = Lexer(std::move(input_file)).getTokens();

    if (tokens == nullptr)
        return 1;

    Node* tree = Parser(tokens).getTree();

    if (tree == nullptr)
        return 1;

    bool err = TypeChecker(tree).getError();

    if (err)
        return 1;

    auto* irprog = IR(tree).program();

    std::cout << irprog->toString();

    delete irprog;
    delete tree;
    return 0;
}

int runir(std::string input_file)
{
    auto* tokens = Lexer(std::move(input_file)).getTokens();

    if (tokens == nullptr)
        return 1;

    Node* tree = Parser(tokens).getTree();

    if (tree == nullptr)
        return 1;

    bool err = TypeChecker(tree).getError();

    if (err)
        return 1;

    auto* irprog = IR(tree).program();

    IRInterp(*irprog).run();

    delete irprog;
    delete tree;

    return 0;
}

int asmgen(const std::string& input_file, const std::string& output_file)
{
    auto* tokens = Lexer(input_file).getTokens();

    if (tokens == nullptr)
        return 1;

    Node* tree = Parser(tokens).getTree();

    if (tree == nullptr)
        return 1;

    bool err = TypeChecker(tree).getError();

    if (err)
        return 1;

    auto* irprog = IR(tree).program();

    std::string asmtext;

    try
    {
        asmtext = Codegen(irprog).run();
    }
    catch (const std::runtime_error& e)
    {
        error(e.what(), -1);
        delete irprog;
        delete tree;
        return 1;
    }

    std::ofstream out(output_file);

    if (!out)
    {
        delete irprog;
        delete tree;
        return 1;
    }

    out << asmtext;

    delete irprog;
    delete tree;

    return 0;
}

std::string parse_flag(char* arg)
{
    std::string temp;

    for (int i = 2; arg[i] != '\0'; i++)
        temp += arg[i];

    return temp;
}
