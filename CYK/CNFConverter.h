#pragma once
#include <string>
#include <vector>
#include <map>
#include <set>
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

        while (std::getline(file, line))
        {
            std::string cleanLine;
            for (char c : line)
                if (c != ' ' && c != '\t' && c != '\r') cleanLine += c;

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
                if (option == "e")
                {
                    symbols.emplace_back("e");
                }
                else
                {
                    for (char c : option) {
                        symbols.emplace_back(1, c);
                    }
                }
                rawRules.push_back({lhs, symbols});
            }
        }

        std::set<std::string> nullable;
        bool changed = true;
        while (changed) {
            changed = false;
            for (const auto& rule : rawRules) {
                if (nullable.contains(rule.lhs)) continue;

                bool isNullable = true;
                for (const auto& sym : rule.rhs) {
                    if (sym != "e" && !nullable.contains(sym)) {
                        isNullable = false;
                        break;
                    }
                }
                if (isNullable) {
                    nullable.insert(rule.lhs);
                    changed = true;
                }
            }
        }

        if (nullable.contains(g.start)) {
            g.generatesEmpty = true;
        }

        std::vector<RawRule> noEpsilonRules;
        for (const auto& rule : rawRules) {
            if (rule.rhs.size() == 1 && rule.rhs[0] == "e") continue;

            std::vector<int> nullableIndices;
            for (int i = 0; i < rule.rhs.size(); ++i) {
                if (nullable.contains(rule.rhs[i])) nullableIndices.push_back(i);
            }

            int combinations = static_cast<int>(std::pow(2, nullableIndices.size()));
            for (int mask = 0; mask < combinations; ++mask) {
                std::vector<std::string> newRhs;
                int nullIdx = 0;
                for (int i = 0; i < rule.rhs.size(); ++i) {
                    if (nullIdx < nullableIndices.size() && nullableIndices[nullIdx] == i) {
                        if ((mask & (1 << nullIdx)) == 0) {
                            newRhs.push_back(rule.rhs[i]);
                        }
                        nullIdx++;
                    } else {
                        newRhs.push_back(rule.rhs[i]);
                    }
                }
                if (!newRhs.empty()) {
                    noEpsilonRules.push_back({rule.lhs, newRhs});
                }
            }
        }

        std::set<std::string> allVars;
        for (const auto& r : noEpsilonRules) {
            allVars.insert(r.lhs);
            for (const auto& sym : r.rhs) {
                if (isNonTerminal(sym)) allVars.insert(sym);
            }
        }

        std::set<std::pair<std::string, std::string>> unitPairs;
        for (const auto& v : allVars) {
            unitPairs.insert({v, v});
        }

        for (const auto& rule : noEpsilonRules) {
            if (rule.rhs.size() == 1 && isNonTerminal(rule.rhs[0])) {
                unitPairs.insert({rule.lhs, rule.rhs[0]});
            }
        }

        bool changedPairs = true;
        while (changedPairs) {
            changedPairs = false;
            std::set<std::pair<std::string, std::string>> newPairs;
            for (const auto& p1 : unitPairs) {
                for (const auto& p2 : unitPairs) {
                    if (p1.second == p2.first) {
                        std::pair<std::string, std::string> trans = {p1.first, p2.second};
                        if (!unitPairs.contains(trans) && !newPairs.contains(trans)) {
                            newPairs.insert(trans);
                            changedPairs = true;
                        }
                    }
                }
            }
            for (const auto& p : newPairs) {
                unitPairs.insert(p);
            }
        }

        std::vector<RawRule> noUnitRules;
        std::set<std::string> addedRulesCache;
        auto getRuleStr = [](const std::string& l, const std::vector<std::string>& r) {
            std::string res = l + "->";
            for (const auto& s : r) res += s;
            return res;
        };

        for (const auto& pair : unitPairs) {
            std::string A = pair.first;
            std::string B = pair.second;

            for (const auto& rule : noEpsilonRules) {
                if (rule.lhs == B) {
                    bool isUnit = (rule.rhs.size() == 1 && isNonTerminal(rule.rhs[0]));
                    if (!isUnit) {
                        std::string rStr = getRuleStr(A, rule.rhs);
                        if (!addedRulesCache.contains(rStr)) {
                            noUnitRules.push_back({A, rule.rhs});
                            addedRulesCache.insert(rStr);
                        }
                    }
                }
            }
        }

        std::set<std::string> generating;
        for (const auto& r : noUnitRules) {
            for (const auto& sym : r.rhs) {
                if (sym.length() == 1 && isTerminal(sym[0]))
                {
                    generating.insert(sym);
                }
            }
        }

        bool genChanged = true;
        while (genChanged) {
            genChanged = false;
            for (const auto& r : noUnitRules) {
                if (!generating.contains(r.lhs)) {
                    bool allGenerating = true;
                    for (const auto& sym : r.rhs) {
                        if (!generating.contains(sym))
                        {
                            allGenerating = false;
                            break;
                        }
                    }
                    if (allGenerating) {
                        generating.insert(r.lhs);
                        genChanged = true;
                    }
                }
            }
        }

        std::vector<RawRule> generatingRules;
        for (const auto& r : noUnitRules) {
            if (!generating.contains(r.lhs)) continue;
            bool keep = true;
            for (const auto& sym : r.rhs) {
                if (!generating.contains(sym)) {
                    keep = false;
                    break;
                }
            }
            if (keep) generatingRules.push_back(r);
        }

        std::set<std::string> reachable;
        reachable.insert(g.start);

        bool reachChanged = true;
        while (reachChanged) {
            reachChanged = false;
            for (const auto& r : generatingRules) {
                if (reachable.contains(r.lhs)) {
                    for (const auto& sym : r.rhs) {
                        if (isNonTerminal(sym) && !reachable.contains(sym)) {
                            reachable.insert(sym);
                            reachChanged = true;
                        }
                    }
                }
            }
        }

        std::vector<RawRule> reducedRules;
        for (const auto& r : generatingRules) {
            if (reachable.contains(r.lhs)) {
                reducedRules.push_back(r);
            }
        }

        for (const auto& rule : reducedRules)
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
        return (islower(c) && c != 'e') || c == '+' || c == '-' || c == '*' || c == '(' || c == ')';
    }

    static bool isNonTerminal(const std::string& sym) {
        return !(sym.length() == 1 && isTerminal(sym[0]));
    }
};