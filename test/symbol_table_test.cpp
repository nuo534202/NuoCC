#include <iostream>
#include <memory>
#include <string>

#include "utils/nuocc_error.hpp"
#include "utils/nuocc_symbol_table.hpp"

namespace
{

void ReportFailure(const std::string& message)
{
    std::cerr << message << std::endl;
}

nuocc::Symbol NamedSymbol(const std::string& name)
{
    return {.name = name,
            .type = nuocc::PrimitiveType::kInt,
            .stype = nuocc::StructuralType::kVariable};
}

std::shared_ptr<nuocc::CompositeType> NamedTag(const std::string& name)
{
    auto tag = std::make_shared<nuocc::CompositeType>();
    tag->name = name;
    return tag;
}

bool RejectsNullTag()
{
    nuocc::SymbolTable table;

    try
    {
        table.AddTag(nullptr);
    }
    catch (const nuocc::CompilerError&)
    {
        return true;
    }

    return false;
}

bool RejectsFutureCheckpoint()
{
    nuocc::SymbolTable table;
    table.AddSymbol(NamedSymbol("value"));
    table.AddTag(NamedTag("box"));

    try
    {
        table.Restore({.symbols = 2, .tags = 1});
    }
    catch (const nuocc::CompilerError&)
    {
        return table.FindSymbol("value").has_value() &&
               table.FindTag("box") != nullptr;
    }

    return false;
}

}   /* namespace */

int main()
{
    if (!RejectsNullTag())
    {
        ReportFailure("a null tag was accepted");
        return 1;
    }

    nuocc::SymbolTable table;
    table.AddSymbol(NamedSymbol("outer"));
    table.AddTag(NamedTag("outer_tag"));
    const nuocc::SymbolTable::Checkpoint outer = table.Mark();

    table.AddSymbol(NamedSymbol("inner"));
    table.AddTag(NamedTag("inner_tag"));
    table.Restore(outer);

    if (table.FindSymbol("inner").has_value() ||
        table.FindTag("inner_tag") != nullptr ||
        !table.FindSymbol("outer").has_value() ||
        table.FindTag("outer_tag") == nullptr)
    {
        ReportFailure("restoring a checkpoint did not restore both namespaces");
        return 1;
    }

    if (!RejectsFutureCheckpoint())
    {
        ReportFailure("an invalid checkpoint changed the table or was accepted");
        return 1;
    }

    return 0;
}
