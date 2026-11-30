#include <cerrno>
#include <cstdio>
#include <csignal>
#include <iostream>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include <sys/wait.h>
#include <unistd.h>

#include "nodes/nuocc_ast_nodes.hpp"
#include "nodes/nuocc_scanner_nodes.hpp"
#include "utils/nuocc_type_check.hpp"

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

bool CheckScannerMoves()
{
    nuocc::Literal<std::string, nuocc::T_StrLit> text("text");
    nuocc::Literal<std::string, nuocc::T_StrLit> moved_text(std::move(text));
    if (moved_text.GetValue() != "text")
    {
        ReportFailure("string Literal did not move its value");
        return false;
    }

    nuocc::KeyWord keyword(nuocc::T_Int);
    nuocc::KeyWord moved_keyword(std::move(keyword));
    if (moved_keyword.GetWord() != nuocc::T_Int)
    {
        ReportFailure("KeyWord did not move its word");
        return false;
    }

    nuocc::Identifier identifier("value");
    nuocc::Identifier moved_identifier(std::move(identifier));
    if (moved_identifier.GetName() != "value")
    {
        ReportFailure("Identifier did not move its name");
        return false;
    }

    return true;
}

bool CheckAstOwnership()
{
    nuocc::AstNodePtr left = std::make_unique<nuocc::AstIntLit>(
        nullptr, nullptr, 1, nuocc::PrimitiveType::kInt);
    nuocc::AstNodePtr right = std::make_unique<nuocc::AstIntLit>(
        nullptr, nullptr, 2, nuocc::PrimitiveType::kInt);
    nuocc::AstOperator sum(std::move(left),
                           std::move(right),
                           nuocc::T_Plus,
                           nuocc::PrimitiveType::kInt);
    if (left || right || !sum.GetLeft() || !sum.GetRight())
    {
        ReportFailure("AstOperator did not take ownership of its children");
        return false;
    }

    nuocc::AstUnary negation(
        std::make_unique<nuocc::AstIntLit>(
            nullptr, nullptr, 3, nuocc::PrimitiveType::kInt),
        nuocc::A_AstNegate,
        nuocc::PrimitiveType::kInt);
    if (!negation.GetLeft())
    {
        ReportFailure("AstUnary did not accept a temporary child");
        return false;
    }

    nuocc::Symbol function;
    function.name = "identity";
    function.type = nuocc::PrimitiveType::kInt;
    function.stype = nuocc::StructuralType::kFunction;

    std::vector<nuocc::Symbol> parameters{function};
    nuocc::AstNodePtr body = std::make_unique<nuocc::AstIntLit>(
        nullptr, nullptr, 4, nuocc::PrimitiveType::kInt);
    nuocc::AstFunction function_node(
        std::move(body), function, 0, std::move(parameters));
    if (body || !function_node.GetLeft() ||
        function_node.GetParameters().size() != 1)
    {
        ReportFailure("AstFunction did not take ownership of its containers");
        return false;
    }

    std::vector<nuocc::AstNodePtr> arguments;
    arguments.push_back(std::make_unique<nuocc::AstIntLit>(
        nullptr, nullptr, 5, nuocc::PrimitiveType::kInt));
    nuocc::AstFuncCall call(std::move(arguments), function);
    if (call.GetArguments().size() != 1)
    {
        ReportFailure("AstFuncCall did not take ownership of its arguments");
        return false;
    }

    std::vector<nuocc::AstNodePtr> cases;
    cases.push_back(std::make_unique<nuocc::AstCase>(nullptr, 1, false));
    nuocc::AstNodePtr selector = std::make_unique<nuocc::AstIntLit>(
        nullptr, nullptr, 1, nuocc::PrimitiveType::kInt);
    nuocc::AstSwitch selection_statement(
        std::move(selector), std::move(cases));
    if (selector || selection_statement.GetCases().size() != 1)
    {
        ReportFailure("AstSwitch did not take ownership of its cases");
        return false;
    }

    nuocc::Symbol variable;
    variable.name = "item";
    variable.type = nuocc::PrimitiveType::kInt;
    nuocc::AstIncDec increment(
        std::make_unique<nuocc::AstIdentifier>(
            nullptr, nullptr, variable),
        1,
        false);
    if (!increment.GetPlace())
    {
        ReportFailure("AstIncDec did not prepare its place");
        return false;
    }

    nuocc::AstAddressExpr address(
        std::make_unique<nuocc::AstIdentifier>(
            nullptr, nullptr, variable));
    if (address.GetType() != nuocc::PointerTo(nuocc::PrimitiveType::kInt))
    {
        ReportFailure("AstAddressExpr did not derive its pointer type");
        return false;
    }

    nuocc::AstNodePtr condition = std::make_unique<nuocc::AstIntLit>(
        nullptr, nullptr, 1, nuocc::PrimitiveType::kInt);
    nuocc::AstIf selection(std::move(condition), nullptr, nullptr, false);
    if (condition || !selection.GetLeft() || selection.GetRight())
    {
        ReportFailure("AstIf did not preserve its nullable branches");
        return false;
    }

    const nuocc::AstReturn empty_return(nullptr);
    if (empty_return.GetLeft())
    {
        ReportFailure("AstReturn did not preserve its empty value");
        return false;
    }

    return true;
}

bool CheckMandatoryChildAssertion()
{
#ifndef NDEBUG
    const pid_t child = fork();
    if (child == -1)
    {
        ReportFailure("could not start the null-child invariant check");
        return false;
    }
    if (child == 0)
    {
        if (std::freopen("/dev/null", "w", stderr) == nullptr)
            _exit(2);
        const nuocc::AstPrint invalid(nullptr);
        static_cast<void>(invalid);
        _exit(0);
    }

    int status = 0;
    while (waitpid(child, &status, 0) == -1)
    {
        if (errno == EINTR)
            continue;
        ReportFailure("could not wait for the null-child invariant check");
        return false;
    }

    if (!WIFSIGNALED(status) || WTERMSIG(status) != SIGABRT)
    {
        ReportFailure("a missing mandatory child did not assert");
        return false;
    }
#endif

    return true;
}

}   /* namespace */

static_assert(!std::is_convertible_v<nuocc::NodeTag, nuocc::Node>);
static_assert(!std::is_copy_constructible_v<nuocc::Node>);
static_assert(!std::is_move_constructible_v<nuocc::Node>);
static_assert(!std::is_copy_assignable_v<nuocc::Node>);
static_assert(!std::is_move_assignable_v<nuocc::Node>);
static_assert(std::is_copy_constructible_v<
              nuocc::Literal<int, nuocc::T_IntLit>>);
static_assert(std::is_copy_assignable_v<
              nuocc::Literal<int, nuocc::T_IntLit>>);
static_assert(std::is_move_constructible_v<
              nuocc::Literal<int, nuocc::T_IntLit>>);
static_assert(std::is_move_assignable_v<
              nuocc::Literal<int, nuocc::T_IntLit>>);
static_assert(std::is_move_constructible_v<nuocc::KeyWord>);
static_assert(std::is_move_assignable_v<nuocc::KeyWord>);
static_assert(std::is_copy_assignable_v<nuocc::KeyWord>);
static_assert(std::is_move_constructible_v<nuocc::Identifier>);
static_assert(std::is_move_assignable_v<nuocc::Identifier>);
static_assert(std::is_copy_assignable_v<nuocc::Identifier>);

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

    if (!CheckScannerMoves() || !CheckAstOwnership() ||
        !CheckMandatoryChildAssertion())
        return 1;

    return 0;
}
