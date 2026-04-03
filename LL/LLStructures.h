#pragma once
#include <string>

struct TableRow
{
    int id{};
    std::string symbol;
    std::string guide;
    std::string next = "-";
    std::string err = "0";
    std::string stack = "-";
    std::string end = "0";
    std::string shift = "0";
};

struct TraceRow
{
    int step{};
    std::string stackStr;
    std::string action;
    std::string inputStr;
};