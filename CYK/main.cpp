#include <iostream>
#include <string>
#include "CykParser.h"
#include "CNFConverter.h"

int main()
{
    std::string filename;
    std::cout << "Введите путь к файлу с грамматикой (или нажмите Enter для 'grammar.txt'): ";
    std::getline(std::cin, filename);
    if (filename.empty()) return 1;

    CNFConverter converter;
    Grammar g = converter.LoadAndConvert(filename);

    if (g.start.empty())
    {
        std::cerr << "Ошибка: грамматика не загружена или пуста.\n";
        return 1;
    }

    CykParser parser(g);

    std::string word;
    std::cout << "Введите слово для проверки (или 'exit' для выхода):\n";
    while (true)
    {
        std::cout << "> ";
        std::getline(std::cin, word);

        if (word == "exit") break;
        if (word.empty()) continue;

        bool result = parser.Parse(word);
        std::cout << "Результат: " << (result ? "true" : "false") << "\n\n";
    }

    return 0;
}