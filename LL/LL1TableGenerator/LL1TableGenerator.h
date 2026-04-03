#pragma once
#include <vector>
#include <string>
#include <map>
#include <set>
#include "../LLStructures.h"

class LL1TableGenerator
{
public:
    bool LoadFromFile(const std::string& filename);
    void EliminateLeftRecursion();
    void ComputeFirst();
    void ComputeFollow();
    void GenerateTable();
    void PrintTable() const;
    void PrintGrammar() const;

    const std::map<std::string, std::vector<std::vector<std::string>>>& GetGrammar() const { return m_grammar; }
    const std::vector<std::string>& GetInsertionOrder() const { return m_insertionOrder; }
    
    bool IsTerminal(const std::string& symbol) const;
    std::set<std::string> GetGuideSetAsSet(const std::string& nt, const std::vector<std::string>& alt) const;

private:
    std::map<std::string, std::vector<std::vector<std::string>>> m_grammar;
    std::map<std::string, std::set<std::string>> m_firstSets;
    std::map<std::string, std::set<std::string>> m_followSets;
    std::vector<TableRow> m_table;
    std::vector<std::string> m_insertionOrder;

    std::string GetGuideSet(const std::string& nt, const std::vector<std::string>& alt) const;
};
