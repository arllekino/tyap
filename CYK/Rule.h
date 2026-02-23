#pragma once
#include <string>
#include <vector>

struct Rule
{
    std::string lhs;
    std::vector<std::string> rhs;

    [[nodiscard]] bool IsTerminateRule() const
    {
        return rhs.size() == 1;
    }
};
