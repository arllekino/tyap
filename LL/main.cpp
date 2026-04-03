#include <iostream>
#include <string>
#include "./LL1TableGenerator/LL1TableGenerator.h"
#include "./LL1Runner/LL1Runner.h"

int main()
{
    LL1TableGenerator generator;
    std::string filename;

    std::cout << "Путь к файлу с грамматикой: ";
    std::getline(std::cin, filename);

    if (!generator.LoadFromFile(filename))
        return 1;

    generator.EliminateLeftRecursion();
    generator.ComputeFirst();
    generator.ComputeFollow();
    generator.GenerateTable();

    generator.PrintGrammar();

    std::cout << "\n LL(1) Таблица" << std::endl;
    generator.PrintTable();

    std::cout << "\nЦепочка для разбора: ";
    std::string chain;
    std::getline(std::cin, chain);

    LL1Runner runner(generator);
    runner.ParseChain(chain);

    return 0;
}