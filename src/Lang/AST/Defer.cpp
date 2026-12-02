/*
 * Copyright (c) 2025, Jan de Visser <jan@finiandarcy.com>
 *
 * SPDX-License-Identifier: MIT
 */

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

DeferStatement::DeferStatement(ASTNode statement)
    : statement(std::move(statement))
{
}

ASTNode DeferStatement::normalized(ASTNode const &n) const
{
    return make_node<DeferStatement>(n, normalize(statement));
}

BindResult DeferStatement::bind(ASTNode const &) const
{
    TRY_BIND(statement);
    return TypeRegistry::void_;
}

template<>
ASTNode lower(ASTNode n, DeferStatement &impl)
{
    impl.statement = TRY_LOWER(impl.statement);
    return n;
}
}
