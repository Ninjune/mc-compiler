// File: lexer.cpp
#include "lexer.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <unordered_map>
#include "../util.h"

static const std::unordered_map<std::string, TokenKind> KEYWORDS = {
    {"int", INT},     {"bool", BOOL},     {"if", IF},     {"else", ELSE},
    {"while", WHILE}, {"return", RETURN}, {"true", TRUE}, {"false", FALSE},
    {"print", PRINT}, {"read", READ},
};
static const std::unordered_map<std::string, TokenKind> TWO_CHAR_OPS = {
    {"<=", LE}, {">=", GE}, {"==", EQ}, {"!=", NE}, {"&&", AND}, {"||", OR},
};
static const std::unordered_map<char, TokenKind> ONE_CHAR_OPS = {
    {'+', PLUS},   {'-', MINUS},  {'*', STAR},   {'/', SLASH},  {'%', PERCENT},
    {'<', LT},     {'>', GT},     {'!', NOT},    {'=', ASSIGN}, {'(', LPAREN},
    {')', RPAREN}, {'{', LBRACE}, {'}', RBRACE}, {',', COMMA},  {';', SEMI},
};


int Lexer::run()
{
    if (readFile())
        return 1;

    output = new std::queue<Token>();

    while (true)
    {
        if (!skipTrivia())
        {
            delete output;
            output = nullptr;
            return 1;
        }
        if (atEnd())
            break;
        if (!scanToken())
        {
            delete output;
            output = nullptr;
            return 1;
        }
    }
    addToken(_EOF);

    return 0;
}

bool Lexer::skipTrivia()
{
    while (!atEnd())
    {
        char c = peek();
        if (c == '\n')
        {
            line++;
            cur_i++;
        }
        else if (isspace((unsigned char)c))
        {
            cur_i++;
        }
        else if (c == '/' && peek(1) == '/')
            while (!atEnd() && peek() != '\n')
                cur_i++; // newline handled next loop
        else if (c == '/' && peek(1) == '*')
        {
            int start_line = line;
            cur_i += 2;
            while (!(peek() == '*' && peek(1) == '/'))
            {
                if (atEnd())
                {
                    line = start_line;
                    error("unended comment", line);
                    return false;
                }
                if (peek() == '\n')
                    line++;
                cur_i++;
            }
            cur_i += 2;
        }
        else
            break;
    }
    return true;
}

bool Lexer::scanToken()
{
    unsigned start = cur_i;
    char c = peek();

    if (isalpha((unsigned char)c) || c == '_')
    {
        while (isalnum((unsigned char)peek()) || peek() == '_')
            cur_i++;
        std::string word = input.substr(start, cur_i - start);
        auto it = KEYWORDS.find(word);
        if (it != KEYWORDS.end())
            addToken(it->second);
        else
            addToken(IDENT, word);
        return true;
    }

    if (isdigit((unsigned char)c))
    {
        while (isdigit((unsigned char)peek()))
            cur_i++;
        std::string digits = input.substr(start, cur_i - start);
        try
        {
            addToken(NUM, std::to_string(std::stoi(digits)));
        }
        catch (const std::out_of_range&)
        {
            error("integer literal too large: " + digits, line);
            return false;
        }
        return true;
    }

    auto two = TWO_CHAR_OPS.find(input.substr(cur_i, 2));
    if (two != TWO_CHAR_OPS.end())
    {
        addToken(two->second);
        cur_i += 2;
        return true;
    }

    auto one = ONE_CHAR_OPS.find(c);
    if (one != ONE_CHAR_OPS.end())
    {
        addToken(one->second);
        cur_i++;
        return true;
    }

    error(std::string("unexpected character '") + c + "'", line);
    return false;
}


int Lexer::readFile()
{
    std::ifstream file(input_file_path);

    if (!file.is_open())
    {
        std::cerr << "Could not open the input file! Path: " << input_file_path;
        return 1;
    }

    std::stringstream ss;

    ss << file.rdbuf();
    input = ss.str();

    file.close();

    return 0;
}


void Lexer::addToken(TokenKind kind, const std::string& value)
{
    output->emplace(line, kind, value);
}
