#include <iostream>
#include <string>

#include "nodes/nuocc_ast_nodes.hpp"
#include "nodes/nuocc_scanner_nodes.hpp"

namespace nuocc
{

const TypeSizes& TargetSizes()
{
    static const TypeSizes sizes{1, 2, 4, 8, 8};
    return sizes;
}

}   /* namespace nuocc */

namespace
{

class DefaultAstNode : public nuocc::AstNode
{
public:
    DefaultAstNode() = default;
};

void ReportFailure(const std::string& message)
{
    std::cerr << message << std::endl;
}

}   /* namespace */

int main()
{
    const nuocc::Node node;
    if (node.GetNodeTag() != nuocc::T_UnknownToken)
    {
        ReportFailure("Node did not initialize its tag");
        return 1;
    }

    const DefaultAstNode tree;
    if (tree.GetAstNodeTag() != nuocc::A_AstNode ||
        tree.GetType() != nuocc::PrimitiveType::kNone ||
        tree.GetLeft() || tree.GetMid() || tree.GetRight() ||
        tree.GetComposite())
    {
        ReportFailure("AstNode did not initialize its complete state");
        return 1;
    }

    const nuocc::Literal<int, nuocc::T_IntLit> number;
    if (number.GetValue() != 0 || number.GetNodeTag() != nuocc::T_IntLit)
    {
        ReportFailure("integer Literal did not initialize its value");
        return 1;
    }

    const nuocc::Literal<std::string, nuocc::T_StrLit> text;
    if (!text.GetValue().empty() || text.GetNodeTag() != nuocc::T_StrLit)
    {
        ReportFailure("string Literal did not initialize its value");
        return 1;
    }

    const nuocc::KeyWord keyword;
    if (keyword.GetWord() != nuocc::T_UnknownToken ||
        keyword.GetNodeTag() != nuocc::T_KeyWord)
    {
        ReportFailure("KeyWord did not initialize its word");
        return 1;
    }

    return 0;
}
