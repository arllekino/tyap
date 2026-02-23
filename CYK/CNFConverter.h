#pragma once
#include <string>
#include <vector>
#include <map>
#include <fstream>
#include <sstream>
#include <iostream>
#include "Grammar.h"

class CNFConverter {
public:
    Grammar LoadAndConvert(const std::string& filename)
    {
        std::ifstream file(filename);
        Grammar g("");
        
        if (!file.is_open())
        {
            std::cerr << "Не удалось открыть файл: " << filename << "\n";
            return g;
        }

        std::string line;
        bool isFirstRule = true;

        struct RawRule {
            std::string lhs;
            std::vector<std::string> rhs;
        };
        std::vector<RawRule> rawRules;

        while (std::getline(file, line)) {
            std::string cleanLine;
            for (char c : line)
            {
                if (c != ' ' && c != '\t' && c != '\r') cleanLine += c;
            }
            if (cleanLine.empty()) continue;

            size_t eqPos = cleanLine.find('=');
            if (eqPos == std::string::npos) continue;

            std::string lhs = cleanLine.substr(0, eqPos);
            if (isFirstRule)
            {
                g.start = lhs;
                isFirstRule = false;
            }

            std::string rhsStr = cleanLine.substr(eqPos + 1);
            std::stringstream ss(rhsStr);
            std::string option;
            
            while (std::getline(ss, option, '|'))
            {
                std::vector<std::string> symbols;
                for (char c : option)
                {
                    symbols.emplace_back(1, c);
                }
                rawRules.push_back({lhs, symbols});
            }
        }

        for (const auto& rule : rawRules)
        {
            if (rule.rhs.size() == 1)
            {
                g.AddRule(rule.lhs, rule.rhs);
                continue;
            }

            std::vector<std::string> currentRhs;
            for (const std::string& sym : rule.rhs)
            {
                if (sym.length() == 1 && isTerminal(sym[0]))
                {
                    char t = sym[0];
                    if (!m_terminalMap.contains(t))
                    {
                        std::string tName = "T_" + std::string(1, t);
                        m_terminalMap[t] = tName;
                        g.AddRule(tName, {std::string(1, t)});
                    }
                    currentRhs.push_back(m_terminalMap[t]);
                }
                else
                {
                    currentRhs.push_back(sym);
                }
            }

            std::string currentLhs = rule.lhs;
            if (currentRhs.size() == 2)
            {
                g.AddRule(currentLhs, {currentRhs[0], currentRhs[1]});
            }
            else if (currentRhs.size() > 2)
            {
                for (size_t i = 0; i < currentRhs.size() - 2; ++i)
                {
                    std::string newVar = getNewVar();
                    g.AddRule(currentLhs, {currentRhs[i], newVar});
                    currentLhs = newVar;
                }
                g.AddRule(currentLhs, {currentRhs[currentRhs.size() - 2], currentRhs[currentRhs.size() - 1]});
            }
        }
        return g;
    }
private:
    int m_varCounter = 1;
    std::map<char, std::string> m_terminalMap;

    std::string getNewVar() {
        return "V" + std::to_string(m_varCounter++);
    }

    static bool isTerminal(const char c)
    {
        return islower(c) || c == '+' || c == '*' || c == '(' || c == ')';
    }
};