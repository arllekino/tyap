#include <iostream>
#include <sstream>
#include <string>
#include "LL1Runner.h"

#include <iomanip>

#include "../LLStructures.h"

LL1Runner::LL1Runner(const LL1TableGenerator& generator) 
    : m_generator(generator)
{}

void LL1Runner::ParseChain(const std::string& inputStr) const
{
    std::vector<std::string> tokens;
    std::istringstream iss(inputStr);
    std::string t;
    while (iss >> t) tokens.push_back(t);
    if (tokens.empty() || tokens.back() != "$") tokens.emplace_back("$");

    std::vector<std::string> stack;
    stack.emplace_back("$");
    
    const auto& insertionOrder = m_generator.GetInsertionOrder();
    if (!insertionOrder.empty())
    {
        stack.push_back(insertionOrder[0]);
    }

    std::vector<TraceRow> trace;
    int step = 1;
    size_t inputPtr = 0;
    bool hasError = false;
    std::string errorMsg, errorTop, errorInput;

    const auto& grammar = m_generator.GetGrammar();

    while (!stack.empty())
    {
        std::string top = stack.back();
        std::string currentInput = (inputPtr < tokens.size()) ? tokens[inputPtr] : "$";

        TraceRow row;
        row.step = step++;

        std::string s_stack;
        for (size_t i = 0; i < stack.size(); ++i)
        {
            s_stack += stack[i] + (i + 1 == stack.size() ? "" : " ");
        }
        row.stackStr = s_stack;

        std::string sInput;
        for (size_t i = inputPtr; i < tokens.size(); ++i)
        {
            sInput += tokens[i] + (i + 1 == tokens.size() ? "" : " ");
        }
        row.inputStr = sInput;

        if (top == "$" && currentInput == "$") {
            row.action = "Допуск";
            trace.push_back(row);
            stack.pop_back();
            break;
        }

        if (top == currentInput)
        {
            row.action = "Сдвиг";
            trace.push_back(row);
            stack.pop_back();
            inputPtr++;
        }
        else if (m_generator.IsTerminal(top))
        {
            row.action = "Ошибка";
            trace.push_back(row);
            hasError = true;
            errorTop = top;
            errorInput = currentInput;
            errorMsg = "Несовпадение терминалов";
            break;
        }
        else
        {
            bool foundRule = false;
            std::vector<std::string> ruleRHS;

            if (grammar.contains(top))
            {
                for (const auto& alt : grammar.at(top))
                {
                    std::set<std::string> guide = m_generator.GetGuideSetAsSet(top, alt);
                    if (guide.contains(currentInput))
                    {
                        foundRule = true;
                        ruleRHS = alt;
                        break;
                    }
                }
            }

            if (foundRule)
            {
                std::string rhsStr;
                for (size_t i = 0; i < ruleRHS.size(); ++i)
                {
                    rhsStr += ruleRHS[i] + (i + 1 == ruleRHS.size() ? "" : " ");
                }
                row.action = top + " -> " + rhsStr;
                trace.push_back(row);

                stack.pop_back();
                if (!(ruleRHS.size() == 1 && ruleRHS[0] == "eps"))
                {
                    for (int i = static_cast<int>(ruleRHS.size()) - 1; i >= 0; --i)
                    {
                        stack.push_back(ruleRHS[i]);
                    }
                }
            }
            else
            {
                row.action = "Ошибка";
                trace.push_back(row);
                hasError = true;
                errorTop = top;
                errorInput = currentInput;
                errorMsg = "Отсутствует правило разбора";
                break;
            }
        }
    }

    std::cout << "\nТаблица разбора цепочки:\n";
    std::cout << std::left
              << std::setw(5) << "Шаг" << " | "
              << std::setw(40) << "Стек" << " | "
              << std::setw(25) << "Правило/Сдвиг" << " | "
              << "Цепочка" << "\n";
    std::cout << std::string(95, '-') << "\n";

    for (const auto& r : trace)
    {
        std::cout << std::left
                  << std::setw(5) << r.step << " | "
                  << std::setw(40) << r.stackStr << " | "
                  << std::setw(25) << r.action << " | "
                  << r.inputStr << "\n";
    }

    if (hasError)
    {
        std::cout << "\n[!] Ошибка разбора!\n";
        std::cout << "Шаг: " << trace.back().step << "\n";
        std::cout << "Состояние стека: " << trace.back().stackStr << "\n";
        std::cout << "Ожидалось (на вершине стека): " << errorTop << "\n";
        std::cout << "Поступило (в цепочке): " << errorInput << "\n";
        std::cout << "Причина: " << errorMsg << "\n";
    }
    else
    {
        std::cout << "\nЦепочка разобрана!\n";
    }
}