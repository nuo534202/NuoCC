#include "utils/nuocc_symbol_table.hpp"

#include "utils/nuocc_error.hpp"

namespace nuocc
{

std::optional<Symbol> SymbolTable::FindSymbol(const std::string& name) const
{
    /* The most recent definition of a name wins. */
    for (auto it = symbols_.rbegin(); it != symbols_.rend(); ++it)
    {
        if (it->name == name)
            return *it;
    }

    return std::nullopt;
}

void SymbolTable::AddSymbol(const Symbol& symbol)
{
    symbols_.push_back(symbol);
}

const std::vector<Symbol>& SymbolTable::GetSymbols() const
{
    return symbols_;
}

bool SymbolTable::UpdateSymbol(const Symbol& symbol)
{
    for (auto it = symbols_.rbegin(); it != symbols_.rend(); ++it)
    {
        if (it->name == symbol.name)
        {
            *it = symbol;
            return true;
        }
    }

    return false;
}

void SymbolTable::AddTag(const std::shared_ptr<CompositeType>& type)
{
    if (!type)
        throw CompilerError("error: a symbol table tag cannot be empty");

    tags_.push_back(type);
}

std::shared_ptr<CompositeType> SymbolTable::FindTag(
    const std::string& name) const
{
    /* The most recent definition of a tag wins, as it does for a name. */
    for (auto it = tags_.rbegin(); it != tags_.rend(); ++it)
    {
        if ((*it)->name == name)
            return *it;
    }

    return nullptr;
}

SymbolTable::Checkpoint SymbolTable::Mark() const
{
    return {.symbols = symbols_.size(), .tags = tags_.size()};
}

void SymbolTable::Restore(const Checkpoint& checkpoint)
{
    if (checkpoint.symbols > symbols_.size() ||
        checkpoint.tags > tags_.size())
    {
        throw CompilerError(
            "error: cannot restore an invalid symbol table checkpoint");
    }

    symbols_.resize(checkpoint.symbols);
    tags_.resize(checkpoint.tags);
}

}   /* namespace nuocc */
