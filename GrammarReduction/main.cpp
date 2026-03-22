#include <iostream>
#include <string>
#include "../CYK/CNFConverter.h"
#include "../CYK/Grammar.h"
#include "../CYK/Rule.h"

void PrintGrammar(const Grammar& g)
{
    if (g.start.empty() && g.rules.empty()) {
        std::cerr << "Grammar empty\n";
        return;
    }

    std::cout << std::endl;
    std::cout << "Start symbol: " << g.start << "\n";
    
    std::cout << "Rules count: " << g.rules.size() << "\n";
    std::cout << "--------------------------------\n";

    for (const auto& rule : g.rules)
    {
        std::cout << rule.lhs << " ->";
        for (const auto& sym : rule.rhs)
        {
            std::cout << " " << sym;
        }
        std::cout << "\n";
    }
    std::cout << "--------------------------------\n";
}

int main()
{
    std::string filename;
    std::cout << "Имя файла с грамматикой: ";
    
    std::getline(std::cin, filename);
    if (filename.empty())
    {
        filename = "grammar.txt";
    }

    CNFConverter converter;
    
    Grammar cnfGrammar = converter.LoadAndConvert(filename);

    PrintGrammar(cnfGrammar);

    return 0;
}