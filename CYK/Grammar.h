#pragma once
#include <vector>
#include "Rule.h"

struct Grammar
{
    std::vector<Rule> rules;
    std::string start;
    bool generatesEmpty = false;

    explicit Grammar(std::string  start) : start(std::move(start))
    {
    }

    void AddRule(const std::string& lhs, const std::vector<std::string>& rhs)
    {
        rules.emplace_back(lhs, rhs);
    }
};
