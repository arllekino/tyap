#pragma once
#include "../LL1TableGenerator/LL1TableGenerator.h"

class LL1Runner
{
public:
    explicit LL1Runner(const LL1TableGenerator& generator);

    void ParseChain(const std::string& inputStr) const;

private:
    const LL1TableGenerator& m_generator;
};