#pragma once
#include <set>

#include "Grammar.h"

class CykParser
{
public:
    explicit CykParser(Grammar  grammar) : m_grammar(std::move(grammar))
    {
    }

    [[nodiscard]] bool Parse(const std::string& word) const
    {
        int n = static_cast<int>(word.length());
        if (n == 0) return false;

        std::vector<std::vector<std::set<std::string>>> table(n + 1, std::vector<std::set<std::string>>(n));

        for (int i = 0; i < n; i++)
        {
            std::string terminal(1, word[i]);
            for (const auto& rule : m_grammar.rules)
            {
                if (rule.IsTerminateRule() && rule.rhs[0] == terminal)
                {
                    table[1][i].insert(rule.lhs);
                }
            }
        }

        for (int l = 2; l <= n; l++)
        {
            for (int i = 0; i <= n - l; i++)
            {
                for (int k = 1; k < l; k++)
                {
                    const std::set<std::string>& leftSet = table[k][i];
                    const std::set<std::string>& rightSet = table[l - k][i + k];

                    for (const auto& leftNT : leftSet)
                    {
                        for (const auto& rightNT : rightSet)
                        {
                            for (const auto& rule : m_grammar.rules)
                            {
                                if (!rule.IsTerminateRule()
                                    && rule.rhs[0] == leftNT
                                    && rule.rhs[1] == rightNT)
                                {
                                    table[l][i].insert(rule.lhs);
                                }
                            }
                        }
                    }
                }
            }
        }
        return table[n][0].contains(m_grammar.start);
    }
private:
    Grammar m_grammar;
};
