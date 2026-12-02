/*
 * Copyright (c) 2025, Jan de Visser <jan@finiandarcy.com>
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <Lang/SyntaxNode.h>

namespace Lang {

template<typename T>
ASTNode lower(ASTNode n, T &)
{
    return n;
}

template<>
ASTNode lower(ASTNode n, ArgumentList &impl);
template<>
ASTNode lower(ASTNode n, BinaryExpression &impl);
template<>
ASTNode lower(ASTNode n, Block &impl);
template<>
ASTNode lower(ASTNode n, Call &impl);
template<>
ASTNode lower(ASTNode n, DeferStatement &impl);
template<>
ASTNode lower(ASTNode n, ExpressionList &impl);
template<>
ASTNode lower(ASTNode n, ForStatement &impl);
template<>
ASTNode lower(ASTNode n, FunctionDefinition &impl);
template<>
ASTNode lower(ASTNode n, IfStatement &impl);
template<>
ASTNode lower(ASTNode n, LoopStatement &impl);
template<>
ASTNode lower(ASTNode n, Module &impl);
template<>
ASTNode lower(ASTNode n, Program &impl);
template<>
ASTNode lower(ASTNode n, Return &impl);
template<>
ASTNode lower(ASTNode n, SwitchStatement &impl);
template<>
ASTNode lower(ASTNode n, UnaryExpression &impl);
template<>
ASTNode lower(ASTNode n, VariableDeclaration &impl);
template<>
ASTNode lower(ASTNode n, WhileStatement &impl);
template<>
ASTNode lower(ASTNode n, Yield &impl);

}
