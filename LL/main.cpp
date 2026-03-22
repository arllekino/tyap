#include <iostream>
#include <vector>
#include <string>
#include <map>
#include <set>
#include <iomanip>
#include <cctype>
#include <fstream>
#include <sstream>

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

class LL1TableGenerator
{
public:
    bool LoadFromFile(const std::string& filename)
    {
        std::ifstream file(filename);
        if (!file.is_open())
        {
            std::cerr << "Ошибка: Не удалось открыть файл '" << filename << "'\n";
            return false;
        }

        std::string line;
        while (std::getline(file, line))
        {
            if (line.empty() || line[0] == '#') {
                continue;
            }

            std::istringstream iss(line);
            std::string nt, arrow;

            if (!(iss >> nt >> arrow))
            {
                continue;
            }

            if (!m_grammar.contains(nt))
            {
                m_insertionOrder.push_back(nt);
            }

            std::vector<std::vector<std::string>> alternatives;
            std::vector<std::string> currentAlt;
            std::string token;

            while (iss >> token)
            {
                if (token == "/") {
                    break;
                }

                if (token == "|")
                {
                    if (!currentAlt.empty())
                    {
                        alternatives.push_back(currentAlt);
                        currentAlt.clear();
                    }
                }
                else
                {
                    currentAlt.push_back(token);
                }
            }
            if (!currentAlt.empty())
            {
                alternatives.push_back(currentAlt);
            }

            for (const auto& alt : alternatives)
            {
                m_grammar[nt].push_back(alt);
            }
        }

        file.close();
        return true;
    }

    void EliminateLeftRecursion()
    {
        std::map<std::string, std::vector<std::vector<std::string>>> newGrammar;
        std::vector<std::string> newInsertionOrder;

        for (const std::string& nt : m_insertionOrder)
        {
            std::vector<std::vector<std::string>> alphas, betas;
            for (auto& alt : m_grammar[nt])
            {
                if (alt[0] == nt)
                {
                    alphas.emplace_back(alt.begin() + 1, alt.end());
                }
                else
                {
                    betas.push_back(alt);
                }
            }

            if (!alphas.empty())
            {
                std::string newNt = nt + "_1";
                std::vector<std::vector<std::string>> currentNtRules, newNtRules;

                for (auto& beta : betas)
                {
                    beta.push_back(newNt);
                    currentNtRules.push_back(beta);
                }
                for (auto& alpha : alphas)
                {
                    alpha.push_back(newNt);
                    newNtRules.push_back(alpha);
                }
                newNtRules.push_back({"e"});

                newGrammar[nt] = currentNtRules;
                newGrammar[newNt] = newNtRules;

                newInsertionOrder.push_back(nt);
                newInsertionOrder.push_back(newNt);
            }
            else
            {
                newGrammar[nt] = m_grammar[nt];
                newInsertionOrder.push_back(nt);
            }
        }
        m_grammar = newGrammar;
        m_insertionOrder = newInsertionOrder;
    }

    void ComputeFirst()
    {
        bool changed = true;
        while (changed)
        {
            changed = false;
            for (auto& pair : m_grammar)
            {
                std::string nt = pair.first;
                for (auto& alt : pair.second)
                {
                    const std::string& sym = alt[0];
                    if (IsTerminal(sym))
                    {
                        if (m_firstSets[nt].insert(sym).second)
                            changed = true;
                    }
                    else
                    {
                        for (const std::string& s : m_firstSets[sym])
                        {
                            if (m_firstSets[nt].insert(s).second)
                                changed = true;
                        }
                    }
                }
            }
        }
    }

    void ComputeFollow()
    {
        if (!m_insertionOrder.empty())
        {
            m_followSets[m_insertionOrder[0]].insert("$");
        }

        bool changed = true;
        while (changed)
        {
            changed = false;
            for (auto& pair : m_grammar)
            {
                std::string nt = pair.first;
                for (auto& alt : pair.second)
                {
                    for (size_t i = 0; i < alt.size(); ++i)
                    {
                        const std::string& sym = alt[i];
                        if (!IsTerminal(sym))
                        {
                            bool nullable = true;
                            for (size_t j = i + 1; j < alt.size(); ++j)
                            {
                                const std::string& nextSym = alt[j];
                                if (IsTerminal(nextSym))
                                {
                                    if (nextSym != "e" && m_followSets[sym].insert(nextSym).second)
                                        changed = true;
                                    nullable = false;
                                    break;
                                }
                                else
                                {
                                    for (const auto& f : m_firstSets[nextSym])
                                    {
                                        if (f != "e" && m_followSets[sym].insert(f).second)
                                            changed = true;
                                    }
                                    if (!m_firstSets[nextSym].contains("e"))
                                    {
                                        nullable = false;
                                        break;
                                    }
                                }
                            }
                            if (nullable)
                            {
                                for (const auto& f : m_followSets[nt])
                                {
                                    if (m_followSets[sym].insert(f).second)
                                        changed = true;
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    void GenerateTable()
    {
        m_table.clear();
        std::map<std::string, int> ntToIdx;
        int currentIdx = 0;

        struct PendingBody
        {
            std::vector<std::string> Syms;
            int DispatchRow;
        };

        std::set<int> endOfRuleRows;

        bool hasExplicitEOF = false;
        for (const auto& pair : m_grammar) {
            for (const auto& alt : pair.second) {
                for (const auto& sym : alt) {
                    if (sym == "$")
                    {
                        hasExplicitEOF = true;
                        break;
                    }
                }
            }
        }

        std::string startSymbol = m_insertionOrder.empty() ? "" : m_insertionOrder[0];

        for (const std::string& nt : m_insertionOrder)
        {
            if (!m_grammar.contains(nt)) continue;

            ntToIdx[nt] = currentIdx;
            std::vector<PendingBody> bodies;

            bool isStartSymbol = (nt == startSymbol);

            for (size_t i = 0; i < m_grammar[nt].size(); ++i)
            {
                auto& alt = m_grammar[nt][i];
                TableRow r;
                r.id = currentIdx++;
                r.symbol = alt[0];
                r.guide = GetGuideSet(nt, alt);
                r.err = (i == m_grammar[nt].size() - 1) ? "1" : "0";
                r.shift = (IsTerminal(alt[0]) && alt[0] != "e") ? "1" : "0";

                bool isLastInRule = (alt.size() == 1);

                if (hasExplicitEOF)
                {
                    r.end = (alt[0] == "$") ? "1" : "0";
                }
                else
                {
                    r.end = (isStartSymbol && isLastInRule) ? "1" : "0";
                }

                if (isLastInRule) {
                    endOfRuleRows.insert(r.id);
                }

                m_table.push_back(r);

                if (alt.size() > 1)
                {
                    bodies.push_back({std::vector<std::string>(alt.begin() + 1, alt.end()), r.id});
                }
            }

            for (auto& body : bodies)
            {
                int bodyStart = currentIdx;
                m_table[body.DispatchRow].next = std::to_string(bodyStart);

                if (!IsTerminal(m_table[body.DispatchRow].symbol))
                {
                    m_table[body.DispatchRow].stack = std::to_string(bodyStart);
                }

                for (size_t i = 0; i < body.Syms.size(); ++i)
                {
                    TableRow r;
                    r.id = currentIdx++;
                    r.symbol = body.Syms[i];
                    r.guide = (IsTerminal(body.Syms[i]) && body.Syms[i] != "e") ? body.Syms[i] : "";
                    r.err = "1";
                    r.shift = (IsTerminal(body.Syms[i]) && body.Syms[i] != "e") ? "1" : "0";

                    bool isLastInRule = (i == body.Syms.size() - 1);

                    if (hasExplicitEOF) {
                        r.end = (body.Syms[i] == "$") ? "1" : "0";
                    } else {
                        r.end = (isStartSymbol && isLastInRule) ? "1" : "0";
                    }

                    if (isLastInRule) {
                        endOfRuleRows.insert(r.id);
                    }
                    m_table.push_back(r);
                }
            }
        }

        for (auto& r : m_table)
        {
            bool isEndOfRule = endOfRuleRows.contains(r.id);

            if (!IsTerminal(r.symbol) && r.symbol != "e")
            {
                r.next = std::to_string(ntToIdx[r.symbol]);
                if (!isEndOfRule && r.stack == "-")
                {
                    r.stack = std::to_string(r.id + 1);
                }
            }
            else if (IsTerminal(r.symbol) && r.symbol != "e")
            {
                if (!isEndOfRule && r.next == "-") {
                    r.next = std::to_string(r.id + 1);
                }
            }
        }
    }

    void PrintTable() const
    {
        if (m_table.empty())
        {
            std::cout << "Таблица пуста.\n";
            return;
        }

        std::cout << std::left << std::setw(4) << "Id" << " | "
                  << std::setw(10) << "Первый    " << " | "
                  << std::setw(10) << "Нап-щее мн-во" << " | "
                  << std::setw(11) << "Куда дальше" << " | "
                  << std::setw(3) << "Error" << " | "
                  << std::setw(5) << "Stack" << " | "
                  << std::setw(3) << "End" << " | "
                  << "Shift" << std::endl;
        std::cout << std::string(75, '-') << std::endl;

        for (const auto& r : m_table)
        {
            std::string symDisplay = r.symbol == "e" ? "<epsilon>" : r.symbol;
            std::cout << std::left << std::setw(4) << r.id << " | "
                      << std::setw(10) << symDisplay << " | "
                      << std::setw(10) << r.guide << " | "
                      << std::setw(11) << r.next << " | "
                      << std::setw(3) << r.err << " | "
                      << std::setw(5) << r.stack << " | "
                      << std::setw(3) << r.end << " | "
                      << r.shift << std::endl;
        }
    }

    void PrintGrammar() const
    {
        for (const std::string& nt : m_insertionOrder)
        {
            if (!m_grammar.contains(nt)) continue;

            std::cout << nt << " -> ";

            const auto& alternatives = m_grammar.at(nt);
            for (size_t i = 0; i < alternatives.size(); ++i)
            {
                for (size_t j = 0; j < alternatives[i].size(); ++j)
                {
                    std::cout << alternatives[i][j];
                    if (j + 1 < alternatives[i].size())
                    {
                        std::cout << " ";
                    }
                }

                if (i + 1 < alternatives.size())
                {
                    std::cout << " | ";
                }
            }
            std::cout << std::endl;
        }
    }
private:
    std::map<std::string, std::vector<std::vector<std::string>>> m_grammar;
    std::map<std::string, std::set<std::string>> m_firstSets;
    std::map<std::string, std::set<std::string>> m_followSets;
    std::vector<TableRow> m_table;
    std::vector<std::string> m_insertionOrder;

    static bool IsTerminal(const std::string& symbol)
    {
        if (symbol == "e") return true;
        if (symbol.empty()) return false;
        if (std::isupper(symbol[0])) return false;
        return true;
    }

    std::string GetGuideSet(const std::string& nt, const std::vector<std::string>& alt)
    {
        std::set<std::string> guide;

        if (IsTerminal(alt[0]) && alt[0] != "e")
        {
            guide.insert(alt[0]);
        }
        else if (alt[0] == "e")
        {
            guide = m_followSets[nt];
        }
        else
        {
            for (const auto& f : m_firstSets[alt[0]])
            {
                if (f != "e")
                {
                    guide.insert(f);
                }
            }
            if (m_firstSets[alt[0]].contains("e"))
            {
                for (const auto& f : m_followSets[nt])
                {
                    guide.insert(f);
                }
            }
        }

        std::string res;
        for (const auto & it : guide)
        {
            res += (res.empty() ? "" : ", ") + it;
        }
        return res;
    }
};

int main()
{
    LL1TableGenerator generator;
    std::string filename;

    std::cout << "Путь к файлу с грамматикой: ";
    std::getline(std::cin, filename);

    if (!generator.LoadFromFile(filename))
    {
        return 1;
    }

    generator.EliminateLeftRecursion();
    generator.ComputeFirst();
    generator.ComputeFollow();
    generator.GenerateTable();

    generator.PrintGrammar();

    std::cout << "\n LL(1) Таблица" << std::endl;
    generator.PrintTable();

    return 0;
}