/*
 * Copyright (c) 2025, Jan de Visser <jan@finiandarcy.com>
 *
 * SPDX-License-Identifier: MIT
 */

#include <span>
#include <string_view>

#include <Util/Logging.h>
#include <Util/StringUtil.h>
#include <Util/Utf8.h>

#include <Lang/Lower.h>
#include <Lang/Operator.h>
#include <Lang/Parser.h>
#include <Lang/QBE/QBE.h>
#include <Lang/SyntaxNode.h>
#include <Lang/Type.h>

namespace Lang {

ASTNode parse_switch(Parser &parser)
{
    auto &lexer { parser.lexer };
    Label label;
    auto  location { lexer.peek().location };
    if (lexer.has_lookback(1)
        && lexer.lookback(0).matches_symbol(':')
        && lexer.lookback(1).matches(TokenKind::Identifier)) {
        label = parser.text_of(lexer.lookback(1));
        location = lexer.lookback(1).location;
    }
    lexer.lex();
    auto switch_value = parser.parse_expression();
    if (switch_value == nullptr) {
        return nullptr;
    }
    if (!lexer.expect_symbol('{')) {
        parser.append(lexer.last_location, "Expected `{` opening `switch` statement");
        return nullptr;
    }
    ASTNodes cases;
    ASTNode  default_case { nullptr };
    if (!lexer.accept_symbol('}')) {
        do {
            auto value { parser.parse_expression() };
            if (value == nullptr) {
                return nullptr;
            }
            std::visit(
                overloads {
                    [&location, &lexer, &value, &parser](ExpressionList const &list) -> void {
                        for (auto const e : list.expressions) {
                            if (is<Identifier>(e) && get<Identifier>(e).identifier == L"_") {
                                value = parser.make_node<DefaultSwitchValue>(location + lexer.last_location);
                                break;
                            }
                        }
                    },
                    [&location, &lexer, &value, &parser](Identifier const &id) -> void {
                        if (id.identifier == L"_") {
                            value = parser.make_node<DefaultSwitchValue>(location + lexer.last_location);
                        }
                    },
                    [](auto const &)
                        -> void {} },
                value->node);
            std::wstring capture {};
            if (lexer.accept_symbol('{')) {
                if (auto res { lexer.expect_identifier() }; !res) {
                    parser.append(res.error(), "Expected captured payload name");
                    return nullptr;
                } else {
                    capture = parser.text_of(res.value());
                }
                if (!lexer.expect_symbol('}')) {
                    parser.append(lexer.last_location, L"Expected `}}` to terminate the captured payload `{}`", capture);
                }
            }
            if (auto res { lexer.expect_keyword(LangKeyword::SwitchCase) }; !res) {
                parser.append(res.error().location, "Expected `=>` in switch case");
                return nullptr;
            }
            auto statement { parser.parse_statement() };
            if (statement == nullptr) {
                return nullptr;
            }
            if (auto res { lexer.expect_symbol(';') }; !res) {
                parser.append(lexer.last_location, "Expected `;` terminating switch case");
                return nullptr;
            }
            cases.emplace_back(parser.make_node<SwitchCase>(value->location + lexer.last_location, value, capture, statement));
        } while (!lexer.accept_symbol('}'));
    }
    return parser.make_node<SwitchStatement>(location + lexer.last_location, label, switch_value, cases);
}

BindResult DefaultSwitchValue::bind(ASTNode const &) const
{
    return TypeRegistry::void_;
}

SwitchCase::SwitchCase(ASTNode case_value, std::wstring capture, ASTNode statement)
    : case_value(std::move(case_value))
    , capture(std::move(capture))
    , statement(std::move(statement))
{
}

SwitchCase::SwitchCase(ASTNode case_value, ASTNode capture, ASTNode statement)
    : case_value(std::move(case_value))
    , capture(std::move(capture))
    , statement(std::move(statement))
{
}

ASTNode SwitchCase::normalized(ASTNode const &n) const
{
    n->init_namespace();
    return make_node<SwitchCase>(n, normalize(case_value), std::get<std::wstring>(capture), normalize(statement));
}

BindResult SwitchCase::bind(ASTNode const &n) const
{
    TRY_BIND(case_value);
    auto const &capture_name { std::get<std::wstring>(capture) };
    if (!capture_name.empty()) {
        if (!is<TaggedUnionType>(case_value->bound_type)) {
            return n.bind_error("Switch type `{}` does not allow a payload capture", as_utf8(case_value->bound_type->name));
        }
        if (!is<Tag>(case_value)) {
            return n.bind_error("Switch case must be a constant tag value to capture a payload");
        }
        auto const &tag { get<Tag>(case_value) };
        auto const &tagged_union { get<TaggedUnionType>(case_value->bound_type) };
        auto        payload_type = tagged_union.payload_for(tag.tag_value);
        if (payload_type == nullptr || payload_type == TypeRegistry::void_) {
            return n.bind_error(L"Switch value `{}` does not allow a payload capture", tag.tag_value);
        }
        auto var_decl = n.repo->make_node<VariableDeclaration>(n->location, capture_name, nullptr, nullptr, false);
        var_decl->status = ASTStatus::Bound;
        var_decl->bound_type = TypeRegistry::the().referencing(payload_type);
        n.repo->register_variable(capture_name, var_decl);
        make_node<SwitchCase>(n, case_value, var_decl, statement);
    }
    TRY_BIND(statement);
    return statement->bound_type;
}

SwitchStatement::SwitchStatement(Label label, ASTNode switch_value, ASTNodes switch_cases)
    : label(std::move(label))
    , switch_value(std::move(switch_value))
    , switch_cases(std::move(switch_cases))
{
}

ASTNode SwitchStatement::normalized(ASTNode const &n) const
{
    return make_node<SwitchStatement>(n, label, normalize(switch_value), normalize(switch_cases));
}

BindResult SwitchStatement::bind(ASTNode const &n) const
{
    TRY_BIND(switch_value);
    try_bind_nodes(switch_cases);

    auto   switch_type { switch_value->bound_type };
    size_t cases { 0 };
    auto   has_default { false };
    for (auto const &c : switch_cases) {
        auto const &switch_case { get<SwitchCase>(c) };
        pType       binding_type { nullptr };
        auto const &case_value { switch_case.case_value };
        auto        matches { std::visit(
            overloads {
                [&switch_type, &cases](ExpressionList const &impl) -> bool {
                    cases += impl.expressions.size();
                    return std::ranges::all_of(
                        impl.expressions,
                        [&switch_type](auto const &e) -> bool {
                            return e->bound_type == switch_type;
                        });
                },
                [&switch_type, &c, &has_default, &cases](DefaultSwitchValue const &) -> bool {
                    c->bound_type = switch_type;
                    c->status = ASTStatus::Bound;
                    has_default = true;
                    cases += 1;
                    return true;
                },
                [&switch_type, &case_value, &cases](auto const &) -> bool {
                    cases += 1;
                    return case_value->bound_type == switch_type;
                } },
            switch_case.case_value->node) };
        if (!matches) {
            return c.bind_error(
                L"Switch case value type `{}` different from switch value `{}`",
                case_value->bound_type->name, switch_type->name);
        }
    }
    if (has_default)
        --cases;
    if (auto cardi { cardinality(switch_type) }; cardi) {
        if (cases < cardi.value() && !has_default) {
            return n.bind_error(
                L"Not all switch values of type `{}` are handled",
                switch_type->name);
        }
        if (cases > cardi.value() || (has_default && cardi.value() == cases)) {
            return n.bind_error(
                L"There is a duplicate handler for a value of switch value type `{}`",
                switch_type->name);
        }
    } else {
        if (!has_default) {
            return n.bind_error(
                L"Switch statement with switch type `{}` should handle the default `_` case",
                switch_type->name);
        }
    }

    if (switch_cases.empty()) {
        return TypeRegistry::void_;
    }
    return switch_cases[0]->bound_type;
}

ASTNode make_branch(Parser &parser, std::span<ASTNode const> switch_cases, std::wstring &var, ASTNode default_case = nullptr)
{
    if (switch_cases.empty()) {
        if (default_case != nullptr) {
            auto const &default_impl { get<SwitchCase>(default_case) };
            return default_impl.statement;
        }
        return nullptr;
    }
    auto const &switch_case = switch_cases.front();
    auto        switch_case_value { get<SwitchCase>(switch_case) };
    if (is<DefaultSwitchValue>(switch_case_value.case_value)) {
        return make_branch(parser, switch_cases.subspan(1), var, switch_case);
    }
    ASTNode condition { nullptr };
    auto    make_or = [&parser, &switch_case, &var](this auto const &self, std::span<ASTNode const> expressions) -> ASTNode {
        assert(!expressions.empty());
        auto lhs = parser.make_node<BinaryExpression>(
            switch_case->location,
            parser.make_node<Identifier>(switch_case->location, var),
            Operator::Equals,
            expressions[0]);
        if (expressions.size() == 1) {
            return lhs;
        }
        return parser.make_node<BinaryExpression>(
            switch_case->location,
            lhs,
            Operator::LogicalOr,
            self(expressions.subspan(1)));
    };
    auto expressions = std::visit(
        overloads {
            [](ExpressionList const &list) -> std::span<ASTNode const> {
                return list.expressions;
            },
            [&switch_case_value](auto const &) -> std::span<ASTNode const> {
                return { &switch_case_value.case_value, 1 };
            } },
        switch_case_value.case_value->node);
    condition = make_or(expressions);
    ASTNode if_branch { nullptr };
    auto    stmt { TRY_LOWER(switch_case_value.statement) };
    if (auto *var_decl = std::get_if<ASTNode>(&switch_case_value.capture); var_decl != nullptr) {
        ASTNodes    if_statements;
        auto const &decl { get<VariableDeclaration>(*var_decl) };
        auto        unwrap = normalize(
            parser.make_node<BinaryExpression>(
                (*var_decl)->location,
                parser.make_node<Identifier>(
                    (*var_decl)->location,
                    var),
                Operator::UnconditionalUnwrap,
                switch_case_value.case_value));
        if_statements.push_back(make_node<VariableDeclaration>(*var_decl, decl.name, nullptr, unwrap, decl.is_const));
        if_statements.push_back(stmt);
        if_branch = parser.make_node<Block>(stmt->location, if_statements);
    } else {
        if_branch = stmt;
    }
    auto else_branch = make_branch(parser, switch_cases.subspan(1), var, default_case);
    auto ret = parser.make_node<IfStatement>(
        switch_case->location,
        condition,
        if_branch,
        else_branch);
    return ret;
}

template<>
ASTNode lower(ASTNode n, SwitchStatement &impl)
{
    auto    &parser { *(n.repo) };
    ASTNodes block {};
    auto     var { std::format(L"$switch_{}", *(n.id)) };
    auto     var_node { make_bound_node<VariableDeclaration>(
        parser,
        n->location,
        TypeRegistry::the().referencing(impl.switch_value->bound_type),
        var,
        nullptr,
        TRY_LOWER(impl.switch_value),
        true) };
    parser.register_variable(var, var_node);
    block.push_back(var_node);
    block.push_back(make_branch(parser, impl.switch_cases, var));
    auto block_node { normalize(make_node<Block>(n, block)) };
    if (auto res = bind(block_node); !res.has_value()) {
        for (auto const &err : parser.errors) {
            log_error("{}:{} {}", err.location.line + 1, err.location.column + 1, err.message);
        }
        fatal(L"Unexpected error lowering switch statement: {}", res.error());
    }
    return block_node;
}
}
