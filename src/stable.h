// File: stable.h
#pragma once
#include <list>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>


// Symbol Table (ftable or vtable)
template <typename T> class STable
{
public:
    bool bind(const std::string& symbol, T value)
    {
        if (table.front().count(symbol))
            return false;

        table.front()[symbol] = std::move(value);

        return true;
    }

    // lookup a symbol in the table
    std::optional<T> lookup(const std::string& symbol)
    {
        for (std::unordered_map<std::string, T>& r : table)
            if (r.count(symbol))
                return r[symbol];

        return std::nullopt;
    }

    // enter scope
    void enter() { table.push_front(std::unordered_map<std::string, T>()); }

    // exit scope
    void exit() { table.pop_front(); }
private:
    // list of maps based on scope
    std::list<std::unordered_map<std::string, T>> table;
};
