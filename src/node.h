// File: node.h
#pragma once
#include <optional>
#include "grammar.h"
#include "stable.h"

class Node
{
public:
    Node(int line, Symbol s)
        : line_num(line), symbol(s)
    {}

    ~Node()
    {
        for (auto& i : children)
            delete i;
    }

    [[nodiscard]] bool isSymbol(Symbol a) const { return symbol == a; }

    Node(const Node&) = delete;
    Node& operator=(const Node&) = delete;

    std::vector<Node*> children;
    int line_num;
    Symbol symbol;
    std::optional<Token> token; // only has if its a terminal
};
