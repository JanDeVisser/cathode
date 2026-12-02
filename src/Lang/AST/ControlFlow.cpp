/*
 * Copyright (c) 2025, Jan de Visser <jan@finiandarcy.com>
 *
 * SPDX-License-Identifier: MIT
 */

#include <string>

#include <Util/StringUtil.h>
#include <Util/Utf8.h>

#include <Lang/Lower.h>
#include <Lang/Operator.h>
#include <Lang/Parser.h>
#include <Lang/QBE/QBE.h>
#include <Lang/SyntaxNode.h>
#include <Lang/Type.h>

namespace Lang {

using namespace std::literals;

Abort::Abort(std::wstring message)
    : message(std::move(message))
{
}

BindResult Abort::bind(ASTNode const &) const
{
    return TypeRegistry::no_return;
}

Block::Block(ASTNodes statements, Label label)
    : statements(std::move(statements))
    , label(std::move(label))
{
}

ASTNode Block::normalized(ASTNode const &n) const
{
    n->init_namespace();
    auto ret = make_node<Block>(n, normalize(statements));
    return ret;
}

BindResult Block::bind(ASTNode const &) const
{
    auto types = try_bind_nodes(statements);
    if (!types.empty()) {
        return types.back();
    }
    return TypeRegistry::void_;
}

template<>
ASTNode lower(ASTNode n, Block &impl)
{
    for (auto ix = 0ul; ix < impl.statements.size(); ++ix) {
        impl.statements[ix] = TRY_LOWER(impl.statements[ix]);
    }
    return n;
}

Break::Break(Label label, ASTNode block)
    : label(std::move(label))
    , block(std::move(block))
{
}

ASTNode Break::normalized(ASTNode const &n) const
{
    Parser &parser { *(n.repo) };
    if (parser.namespaces.empty()) {
        n.error("`break` statement cannot appear at this level");
        return n;
    }
    ASTNode block { nullptr };
    for (NSNode const &ns : parser.namespaces | std::ranges::views::reverse) {
        auto matches {
            std::visit(
                overloads {
                    [this](Breakable auto const &b) -> bool {
                        return !label || (label == b.label);
                    },
                    [](auto const &) -> bool {
                        return false;
                    } },
                ns->node->node)
        };
        if (matches) {
            return make_node<Break>(n, label, ns->node);
        }
    }
    n.error(L"Block `{}` not found", *label);
    return n;
}

BindResult Break::bind(ASTNode const &) const
{
    return TypeRegistry::void_;
}

Continue::Continue(Label label)
    : label(std::move(label))
{
}

BindResult Continue::bind(ASTNode const &) const
{
    return TypeRegistry::void_;
}

ForStatement::ForStatement(std::wstring var, ASTNode expr, ASTNode statement, Label label)
    : range_variable(std::move(var))
    , range_expr(std::move(expr))
    , statement(statement)
    , label(std::move(label))
{
    assert(this->range_expr != nullptr);
    assert(this->statement != nullptr);
}

ASTNode ForStatement::normalized(ASTNode const &n) const
{
    n->init_namespace();
    return make_node<ForStatement>(n, range_variable, normalize(range_expr), normalize(statement));
}

BindResult ForStatement::bind(ASTNode const &n) const
{
    TRY_BIND(range_expr);
    auto range_type = range_expr->bound_type;
    if (n->ns && !n->ns->has_variable_here(range_variable)) {
        if (!is<RangeType>(range_type)
            && !is<SliceType>(range_type)
            && !(is<TypeType>(range_type) && is<EnumType>(get<TypeType>(range_type).type))) {
            return n.bind_error(L"`for` loop range expression is a `{}`, not a range", range_type->to_string());
        }
        ASTNode variable_node { nullptr };
        if (is<TypeType>(range_type)) {
            auto enum_type { get<TypeType>(range_type).type };
            auto enum_descr { get<EnumType>(enum_type) };
            variable_node = (n.repo)->make_node<Tag>(n->location, enum_descr.values[0].value);
            variable_node->bound_type = enum_type;
            variable_node->status = ASTStatus::Bound;
        } else if (is<SliceType>(range_type)) {
            auto slice_type = get<SliceType>(range_type);
            variable_node = (n.repo)->make_node<SliceIterator>(n->location, range_expr);
            variable_node->bound_type = TypeRegistry::the().referencing(slice_type.slice_of);
            variable_node->status = ASTStatus::Bound;
        } else {
            variable_node = range_expr;
            variable_node->bound_type = get<BinaryExpression>(range_expr).lhs->bound_type;
            variable_node->status = ASTStatus::Bound;
        }
        n->ns->register_variable(range_variable, variable_node);
    }
    TRY_BIND(statement);
    return statement->bound_type;
}

template<>
ASTNode lower(ASTNode n, ForStatement &impl)
{
    impl.range_expr = TRY_LOWER(impl.range_expr);
    impl.statement = TRY_LOWER(impl.statement);
    return n;
}

IfStatement::IfStatement(ASTNode condition, ASTNode if_branch, ASTNode else_branch, Label label)
    : condition(condition)
    , if_branch(if_branch)
    , else_branch(else_branch)
    , label(std::move(label))
{
    assert(condition != nullptr && if_branch != nullptr);
}

ASTNode IfStatement::normalized(ASTNode const &n) const
{
    n->init_namespace();
    return make_node<IfStatement>(
        n,
        normalize(condition),
        normalize(if_branch),
        normalize(else_branch));
}

BindResult IfStatement::bind(ASTNode const &n) const
{
    TRY_BIND(condition);
    if (!condition->bound_type->assignable_to(TypeRegistry::boolean)) {
        return n.bind_error(
            "`if` loop condition is a `{}`, not a boolean",
            as_utf8(condition->bound_type->name));
    }
    TRY_BIND(if_branch);
    if (else_branch != nullptr) {
        TRY_BIND(else_branch);
    }
    auto if_type = if_branch->bound_type;
    if (else_branch == nullptr || else_branch->bound_type == if_type) {
        return if_type;
    }
    return BindError { ASTStatus::Ambiguous };
}

template<>
ASTNode lower(ASTNode n, IfStatement &impl)
{
    impl.condition = TRY_LOWER(impl.condition);
    impl.if_branch = TRY_LOWER(impl.if_branch);
    impl.else_branch = (impl.else_branch) ? TRY_LOWER(impl.else_branch) : nullptr;
    return n;
}

LoopStatement::LoopStatement(Label label, ASTNode statement)
    : label(std::move(label))
    , statement(std::move(statement))
{
    assert(this->statement != nullptr);
}

ASTNode LoopStatement::normalized(ASTNode const &n) const
{
    n->init_namespace();
    return make_node<LoopStatement>(n, label, normalize(statement));
}

BindResult LoopStatement::bind(ASTNode const &) const
{
    return TRY_BIND(statement);
}

template<>
ASTNode lower(ASTNode n, LoopStatement &impl)
{
    impl.statement = TRY_LOWER(impl.statement);
    return n;
}

Return::Return(ASTNode expression)
    : expression(std::move(expression))
{
}

ASTNode Return::normalized(ASTNode const &n) const
{
    return make_node<Return>(n, normalize(expression));
}

BindResult Return::bind(ASTNode const &n) const
{
    TRY_BIND(expression);
    auto &parser { *(n.repo) };
    auto  func = parser.current_function();
    assert(func != nullptr && is<FunctionDefinition>(func));
    auto func_signature = get<FunctionDefinition>(func).declaration->bound_type;
    assert(is<FunctionType>(func_signature));
    auto return_type = get<FunctionType>(func_signature).result;
    if (expression != nullptr && !expression->bound_type->compatible(return_type) && !expression->bound_type->assignable_to(return_type)) {
        return n.bind_error(
            L"`return` expression is a `{}` and is not assignable to a `{}`",
            expression->bound_type->name, return_type->name);
    }
    if (expression == nullptr && return_type != TypeRegistry::void_) {
        return n.bind_error(
            L"`return` requires an expression of type `{}`",
            return_type->name);
    }
    if (expression != nullptr && return_type == TypeRegistry::void_) {
        return n.bind_error(
            "`return` returns from a function returning `void` and therefore cannot return a value");
    }
    return return_type;
}

template<>
ASTNode lower(ASTNode n, Return &impl)
{
    if (impl.expression) {
        impl.expression = TRY_LOWER(impl.expression);
    }
    return n;
}

SliceIterator::SliceIterator(ASTNode slice)
    : slice(std::move(slice))
{
}

WhileStatement::WhileStatement(Label label, ASTNode condition, ASTNode statement)
    : label(std::move(label))
    , condition(std::move(condition))
    , statement(std::move(statement))
{
    assert(this->condition != nullptr && this->statement != nullptr);
}

ASTNode WhileStatement::normalized(ASTNode const &n) const
{
    n->init_namespace();
    return make_node<WhileStatement>(n, label, normalize(condition), normalize(statement));
}

BindResult WhileStatement::bind(ASTNode const &n) const
{
    TRY_BIND(condition);
    pType t = condition->bound_type;
    if (!is<BoolType>(t)) {
        return n.bind_error("`while` loop condition is a `{}`, not a boolean", as_utf8(t->name));
    }
    return TRY_BIND(statement);
}

template<>
ASTNode lower(ASTNode n, WhileStatement &impl)
{
    impl.condition = TRY_LOWER(impl.condition);
    impl.statement = TRY_LOWER(impl.statement);
    return n;
}

Yield::Yield(Label label, ASTNode statement)
    : label(std::move(label))
    , statement(std::move(statement))
{
}

ASTNode Yield::normalized(ASTNode const &n) const
{
    return make_node<Yield>(n, label, normalize(statement));
}

BindResult Yield::bind(ASTNode const &) const
{
    return TRY_BIND(statement);
}

template<>
ASTNode lower(ASTNode n, Yield &impl)
{
    impl.statement = TRY_LOWER(impl.statement);
    return n;
}
}
