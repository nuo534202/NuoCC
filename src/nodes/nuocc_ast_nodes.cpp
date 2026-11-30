#include "nodes/nuocc_ast_nodes.hpp"

#include <cassert>
#include <utility>

#include "utils/nuocc_type_check.hpp"

namespace nuocc
{

namespace
{

void RequireChild(const AstNodePtr& child)
{
    assert(child != nullptr);
}

}   /* namespace */

/* AstNode */
AstNode::AstNode(AstNodeTag node_type, PrimitiveType type)
    : left_(nullptr),
      mid_(nullptr),
      right_(nullptr),
      node_type_(node_type),
      type_(type) {}

AstNode::AstNode(AstNodeTag node_type, PrimitiveType type, AstNodePtr left)
    : left_(std::move(left)),
      mid_(nullptr),
      right_(nullptr),
      node_type_(node_type),
      type_(type) {}

AstNode::AstNode(AstNodeTag node_type,
    PrimitiveType type,
    AstNodePtr left,
    AstNodePtr right)
    : left_(std::move(left)),
      mid_(nullptr),
      right_(std::move(right)),
      node_type_(node_type),
      type_(type) {}

AstNode::AstNode(AstNodeTag node_type,
    PrimitiveType type,
    AstNodePtr left,
    AstNodePtr mid,
    AstNodePtr right)
    : left_(std::move(left)),
      mid_(std::move(mid)),
      right_(std::move(right)),
      node_type_(node_type),
      type_(type) {}

const AstNodePtr& AstNode::GetLeft() const
{
    return left_;
}

const AstNodePtr& AstNode::GetMid() const
{
    return mid_;
}

const AstNodePtr& AstNode::GetRight() const
{
    return right_;
}

AstNodePtr& AstNode::GetLeft()
{
    return left_;
}

AstNodePtr& AstNode::GetMid()
{
    return mid_;
}

AstNodePtr& AstNode::GetRight()
{
    return right_;
}

AstNodePtr AstNode::ReleaseLeft()
{
    return std::move(left_);
}

AstNodePtr AstNode::ReleaseRight()
{
    return std::move(right_);
}

AstNodeTag AstNode::GetAstNodeTag() const
{
    return node_type_;
}

PrimitiveType AstNode::GetType() const
{
    return type_;
}

const std::shared_ptr<CompositeType>& AstNode::GetComposite() const
{
    return composite_;
}

void AstNode::SetComposite(const std::shared_ptr<CompositeType>& composite)
{
    composite_ = composite;
}

/* AstOperator */
AstOperator::AstOperator(AstNodePtr left,
    AstNodePtr right,
    NodeTag op_type,
    PrimitiveType type)
    : AstNode(A_AstOperator, type, std::move(left), std::move(right)),
      op_type_(op_type)
{
    RequireChild(GetLeft());
    RequireChild(GetRight());
    if (BaseType(type) == PrimitiveType::kComposite)
    {
        SetComposite(GetLeft()->GetComposite()
                         ? GetLeft()->GetComposite()
                         : GetRight()->GetComposite());
    }
}

NodeTag AstOperator::GetOpType() const
{
    return op_type_;
}

/* AstIntLit */
AstIntLit::AstIntLit(AstNodePtr left,
    AstNodePtr right,
    int32 value,
    PrimitiveType type)
    : AstNode(A_AstIntLit, type, std::move(left), std::move(right)),
      value_(value) {}

int32 AstIntLit::GetValue() const
{
    return value_;
}

/* AstStrLit */
AstStrLit::AstStrLit(const std::string& text)
    : AstNode(A_AstStrLit, PointerTo(PrimitiveType::kChar)),
      text_(text) {}

const std::string& AstStrLit::GetText() const
{
    return text_;
}

/* AstIdentifier */
AstIdentifier::AstIdentifier(AstNodePtr left,
    AstNodePtr right,
    const Symbol& symbol)
    : AstNode(A_AstIdentifier,
              symbol.type,
              std::move(left),
              std::move(right)),
      symbol_(symbol)
{
    SetComposite(symbol.composite);
}

const Symbol& AstIdentifier::GetSymbol() const
{
    return symbol_;
}

/* AstPrint */
AstPrint::AstPrint(AstNodePtr expression)
    : AstNode(A_AstPrint, PrimitiveType::kNone, std::move(expression))
{
    RequireChild(GetLeft());
}

/* AstGlue */
AstGlue::AstGlue(AstNodePtr left, AstNodePtr right)
    : AstNode(A_AstGlue,
              PrimitiveType::kNone,
              std::move(left),
              std::move(right))
{
    RequireChild(GetLeft());
    RequireChild(GetRight());
}

/* AstIf */
AstIf::AstIf(AstNodePtr condition,
    AstNodePtr true_branch,
    AstNodePtr false_branch,
    bool has_else)
    : AstNode(A_AstIf,
              PrimitiveType::kNone,
              std::move(condition),
              std::move(true_branch),
              std::move(false_branch)),
      has_else_(has_else)
{
    RequireChild(GetLeft());
}

bool AstIf::HasElse() const
{
    return has_else_;
}

/* AstWhile */
AstWhile::AstWhile(AstNodePtr condition, AstNodePtr body)
    : AstNode(A_AstWhile,
              PrimitiveType::kNone,
              std::move(condition),
              std::move(body))
{
    RequireChild(GetLeft());
}

/* AstDoWhile */
AstDoWhile::AstDoWhile(AstNodePtr condition, AstNodePtr body)
    : AstNode(A_AstDoWhile,
              PrimitiveType::kNone,
              std::move(condition),
              std::move(body))
{
    RequireChild(GetLeft());
}

/* AstFor */
AstFor::AstFor(AstNodePtr condition, AstNodePtr body, AstNodePtr post)
    : AstNode(A_AstFor,
              PrimitiveType::kNone,
              std::move(condition),
              std::move(body),
              std::move(post))
{
    RequireChild(GetLeft());
}

/* AstBreak */
AstBreak::AstBreak() : AstNode(A_AstBreak, PrimitiveType::kNone) {}

/* AstContinue */
AstContinue::AstContinue() : AstNode(A_AstContinue, PrimitiveType::kNone) {}

/* AstGoto */
AstGoto::AstGoto(const std::string& name)
    : AstNode(A_AstGoto, PrimitiveType::kNone),
      name_(name) {}

const std::string& AstGoto::GetName() const
{
    return name_;
}

/* AstLabel */
AstLabel::AstLabel(AstNodePtr statement, const std::string& name)
    : AstNode(A_AstLabel,
              PrimitiveType::kNone,
              std::move(statement)),
      name_(name) {}

const std::string& AstLabel::GetName() const
{
    return name_;
}

/* AstCase */
AstCase::AstCase(AstNodePtr body, int32 value, bool is_default)
    : AstNode(A_AstCase, PrimitiveType::kNone, std::move(body)),
      value_(value),
      is_default_(is_default) {}

int32 AstCase::GetValue() const
{
    return value_;
}

bool AstCase::IsDefault() const
{
    return is_default_;
}

/* AstSwitch */
AstSwitch::AstSwitch(AstNodePtr expression, std::vector<AstNodePtr> cases)
    : AstNode(A_AstSwitch,
              PrimitiveType::kNone,
              std::move(expression)),
      cases_(std::move(cases))
{
    RequireChild(GetLeft());
}

const std::vector<AstNodePtr>& AstSwitch::GetCases() const
{
    return cases_;
}

std::vector<AstNodePtr>& AstSwitch::GetCases()
{
    return cases_;
}

/* AstDeclare */
AstDeclare::AstDeclare(const Symbol& symbol)
    : AstNode(A_AstDeclare, PrimitiveType::kNone),
      symbol_(symbol) {}

const Symbol& AstDeclare::GetSymbol() const
{
    return symbol_;
}

/* AstFunction */
AstFunction::AstFunction(AstNodePtr body,
    const Symbol& symbol,
    int32 local_size,
    std::vector<Symbol> parameters)
    : AstNode(A_AstFunction,
              PrimitiveType::kNone,
              std::move(body)),
      symbol_(symbol),
      local_size_(local_size),
      parameters_(std::move(parameters)) {}

const Symbol& AstFunction::GetSymbol() const
{
    return symbol_;
}

int32 AstFunction::GetLocalSize() const
{
    return local_size_;
}

const std::vector<Symbol>& AstFunction::GetParameters() const
{
    return parameters_;
}

/* AstWiden */
AstWiden::AstWiden(AstNodePtr expression, PrimitiveType type)
    : AstNode(A_AstWiden, type, std::move(expression))
{
    RequireChild(GetLeft());
}

/* AstScale */
AstScale::AstScale(AstNodePtr expression, PrimitiveType type, int32 size)
    : AstNode(A_AstScale, type, std::move(expression)),
      size_(size)
{
    RequireChild(GetLeft());
}

int32 AstScale::GetSize() const
{
    return size_;
}

/* AstReturn */
AstReturn::AstReturn(AstNodePtr expression)
    : AstNode(A_AstReturn, PrimitiveType::kNone, std::move(expression)) {}

/* AstFuncCall */
AstFuncCall::AstFuncCall(std::vector<AstNodePtr> arguments,
    const Symbol& symbol)
    : AstNode(A_AstFuncCall, symbol.type),
      symbol_(symbol),
      arguments_(std::move(arguments))
{
    SetComposite(symbol.composite);
}

const Symbol& AstFuncCall::GetSymbol() const
{
    return symbol_;
}

const std::vector<AstNodePtr>& AstFuncCall::GetArguments() const
{
    return arguments_;
}

std::vector<AstNodePtr>& AstFuncCall::GetArguments()
{
    return arguments_;
}

/* AstAddress */
AstAddress::AstAddress(const Symbol& symbol)
    : AstNode(A_AstAddress, PointerTo(symbol.type)),
      symbol_(symbol)
{
    SetComposite(symbol.composite);
}

const Symbol& AstAddress::GetSymbol() const
{
    return symbol_;
}

/* AstDeref */
AstDeref::AstDeref(AstNodePtr pointer, PrimitiveType type)
    : AstNode(A_AstDeref, type, std::move(pointer))
{
    RequireChild(GetLeft());
    if (BaseType(type) == PrimitiveType::kComposite)
        SetComposite(GetLeft()->GetComposite());
}

/* AstMember */
AstMember::AstMember(AstNodePtr base, const Symbol& member,
    bool through_pointer)
    : AstNode(A_AstMember,
              member.stype == StructuralType::kArray
                  ? PointerTo(member.type) : member.type,
              std::move(base)),
      member_(member),
      through_pointer_(through_pointer)
{
    RequireChild(GetLeft());
    SetComposite(member.composite);
}

const Symbol& AstMember::GetMember() const
{
    return member_;
}

bool AstMember::IsThroughPointer() const
{
    return through_pointer_;
}

/* AstAddressExpr */
struct AstAddressExpr::Prepared
{
    PrimitiveType type;
    AstNodePtr node;
};

AstAddressExpr::Prepared AstAddressExpr::Prepare(AstNodePtr lvalue)
{
    RequireChild(lvalue);
    return {PointerTo(lvalue->GetType()), std::move(lvalue)};
}

AstAddressExpr::AstAddressExpr(Prepared prepared)
    : AstNode(A_AstAddressExpr, prepared.type, std::move(prepared.node))
{
    RequireChild(GetLeft());
    if (BaseType(prepared.type) == PrimitiveType::kComposite)
        SetComposite(GetLeft()->GetComposite());
}

AstAddressExpr::AstAddressExpr(AstNodePtr lvalue)
    : AstAddressExpr(Prepare(std::move(lvalue)))
{
}

/* AstTernary */
AstTernary::AstTernary(AstNodePtr condition,
    AstNodePtr when_true,
    AstNodePtr when_false,
    PrimitiveType type,
    const std::shared_ptr<CompositeType>& composite)
    : AstNode(A_AstTernary,
              type,
              std::move(condition),
              std::move(when_true),
              std::move(when_false))
{
    RequireChild(GetLeft());
    RequireChild(GetMid());
    RequireChild(GetRight());
    SetComposite(composite);
}

/* AstCast */
AstCast::AstCast(AstNodePtr expression, const TypeRef& type)
    : AstNode(A_AstCast, type.type, std::move(expression))
{
    RequireChild(GetLeft());
    SetComposite(type.composite);
}

/* AstUnary */
AstUnary::AstUnary(AstNodePtr expression, AstNodeTag tag, PrimitiveType type)
    : AstNode(tag, type, std::move(expression))
{
    RequireChild(GetLeft());
}

/* AstIncDec */
struct AstIncDec::Prepared
{
    PrimitiveType type;
    AstNodePtr node;
};

AstIncDec::Prepared AstIncDec::Prepare(AstNodePtr place)
{
    RequireChild(place);
    return {place->GetType(), std::move(place)};
}

AstIncDec::AstIncDec(Prepared prepared, int32 delta, bool post)
    : AstNode(A_AstIncDec, prepared.type, std::move(prepared.node)),
      delta_(delta),
      post_(post)
{
    RequireChild(GetLeft());
    if (BaseType(prepared.type) == PrimitiveType::kComposite)
        SetComposite(GetLeft()->GetComposite());
}

AstIncDec::AstIncDec(AstNodePtr place, int32 delta, bool post)
    : AstIncDec(Prepare(std::move(place)), delta, post)
{
}

const AstNodePtr& AstIncDec::GetPlace() const
{
    return GetLeft();
}

int32 AstIncDec::GetDelta() const
{
    return delta_;
}

bool AstIncDec::IsPost() const
{
    return post_;
}

}   /* namespace nuocc*/
