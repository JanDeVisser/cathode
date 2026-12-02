/*
 * Copyright (c) 2025, Jan de Visser <jan@finiandarcy.com>
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <cstdint>
#include <expected>
#include <filesystem>
#include <ostream>
#include <string>
#include <variant>
#include <vector>

#include <Util/Logging.h>

#include <Lang/Operator.h>
#include <Lang/SyntaxNode.h>

namespace Lang::QBE {

using namespace Util;
namespace fs = std::filesystem;

#define QBE_ASSERT(expr, ctx)                                            \
    do {                                                                 \
        if (!(expr)) {                                                   \
            fatal("{}:{} Assertion failed: " #expr, __FILE__, __LINE__); \
        }                                                                \
    } while (0)

#define ILBASETYPES(S)     \
    S(V, 0x00, void, 0, 0) \
    S(B, 0x04, b, 1, 1)    \
    S(SB, 0x05, sb, 1, 1)  \
    S(UB, 0x06, ub, 1, 1)  \
    S(H, 0x08, h, 2, 2)    \
    S(SH, 0x09, sh, 2, 2)  \
    S(UH, 0x0A, uh, 2, 2)  \
    S(W, 0x10, w, 4, 4)    \
    S(SW, 0x11, sw, 4, 4)  \
    S(UW, 0x12, uw, 4, 4)  \
    S(L, 0x20, l, 8, 8)    \
    S(S, 0x40, s, 4, 4)    \
    S(D, 0x80, d, 8, 8)

enum class ILBaseType {
#undef S
#define S(T, Code, Str, Align, Size) T = Code,
    ILBASETYPES(S)
#undef S
};

using ILLayout = std::vector<ILBaseType>;

struct ILType {

    struct ILAggregate {
        std::wstring name;
        intptr_t     size_of;
        intptr_t     align_of;
        ILLayout     layout;

        ILAggregate(pType const &type);
    };

    std::variant<ILBaseType, ILAggregate> inner;

    ILType() = default;
    ILType(ILType const &) = default;
    ILType(pType const &type);

    ILType(ILBaseType const &bt)
        : inner(bt)
    {
    }
};

bool operator==(ILType const &type, ILBaseType other);
bool operator!=(ILType const &type, ILBaseType other);
bool operator==(ILBaseType const &type, ILType const &other);
bool operator!=(ILBaseType const &type, ILType const &other);

std::wostream &operator<<(std::wostream &os, ILBaseType const &type);
std::wostream &operator<<(std::wostream &os, ILType::ILAggregate const &aggregate);
std::wostream &operator<<(std::wostream &os, ILType const &type);

ILBaseType   basetype(ILType const &type);
ILBaseType   must_extend(ILType const &type);
ILBaseType   targettype(ILType const &type);
int          is_integer(ILBaseType type);
int          is_float(ILBaseType type);
int          align_of(ILBaseType const &type);
int          size_of(ILBaseType const &type);
int          align_of(ILType const &type);
int          size_of(ILType const &type);
std::wstring type_ref(pType const &type);
bool         qbe_first_class_type(pType const &type);
ILBaseType   qbe_type_code(pType const &type);
ILBaseType   qbe_load_code(pType const &type);
ILType       qbe_type(pType const &type);
ILLayout     flatten_type(pType const &type);

template<typename T>
ILBaseType il_type_for()
{
    fatal("Specialize il_type_for<{}>()", typeid(T).name());
}

template<>
inline ILBaseType il_type_for<bool>()
{
    return ILBaseType::W;
}

template<>
inline ILBaseType il_type_for<int8_t>()
{
    return ILBaseType::B;
}

template<>
inline ILBaseType il_type_for<uint8_t>()
{
    return ILBaseType::UB;
}

template<>
inline ILBaseType il_type_for<int16_t>()
{
    return ILBaseType::H;
}

template<>
inline ILBaseType il_type_for<uint16_t>()
{
    return ILBaseType::UH;
}

template<>
inline ILBaseType il_type_for<int32_t>()
{
    return ILBaseType::W;
}

template<>
inline ILBaseType il_type_for<uint32_t>()
{
    return ILBaseType::UW;
}

template<>
inline ILBaseType il_type_for<int64_t>()
{
    return ILBaseType::L;
}

template<>
inline ILBaseType il_type_for<uint64_t>()
{
    return ILBaseType::L;
}

#if 1

template<>
inline ILBaseType il_type_for<long>()
{
    return ILBaseType::L;
}

template<>
inline ILBaseType il_type_for<unsigned long>()
{
    return ILBaseType::L;
}

#endif

template<>
inline ILBaseType il_type_for<void *>()
{
    return ILBaseType::L;
}

template<>
inline ILBaseType il_type_for<float>()
{
    return ILBaseType::S;
}

template<>
inline ILBaseType il_type_for<double>()
{
    return ILBaseType::D;
}

enum class ILInstructionType {
    Alloc,
    Blit,
    Call,
    Cast,
    Copy,
    Expr,
    Hlt,
    Jmp,
    Jnz,
    Label,
    Load,
    Phi,
    Ret,
    Store,
    VaArg,
    VaStart,
};

#define ILOPERATIONS(S)                         \
    S(Add, add, Operator::Add)                  \
    S(And, and, Operator::BinaryAnd)            \
    S(Div, div, Operator::Divide)               \
    S(Mul, mul, Operator::Multiply)             \
    S(Neg, neg, Operator::Negate)               \
    S(Or, or, Operator::BinaryOr)               \
    S(Mod, rem, Operator::Modulo)               \
    S(Sar, sar, Operator::ShiftRight)           \
    S(Shl, shl, Operator::ShiftLeft)            \
    S(Shr, shr, Operator::ShiftRight)           \
    S(Sub, sub, Operator::Subtract)             \
    S(UDiv, udiv, Operator::Divide)             \
    S(UMod, urem, Operator::Modulo)             \
    S(Xor, xor, Operator::BinaryXor)            \
    S(Equals, eq, Operator::Equals)             \
    S(NotEqual, ne, Operator::NotEqual)         \
    S(GreaterEqual, ge, Operator::GreaterEqual) \
    S(Greater, gt, Operator::Greater)           \
    S(LessEqual, le, Operator::LessEqual)       \
    S(Less, lt, Operator::Less)

enum class ILOperation {
#undef S
#define S(Op, Str, LangOp) Op,
    ILOPERATIONS(S)
#undef S
};

struct ILValue {
    using ILValues = std::vector<ILValue>;

    struct Local {
        size_t var;
    };

    struct Variable {
        size_t index;
    };

    struct Parameter {
        size_t index;
    };

    struct ReturnValue {
    };

    struct BreakBlock {
    };

    struct Global {
        std::wstring name;
    };

    struct Temporary {
        size_t index;
    };

    using ILValueInner = std::variant<
        std::monostate,
        Local,
        Global,
        Temporary,
        Variable,
        Parameter,
        ReturnValue,
        BreakBlock,
        int64_t,
        double,
        std::wstring,
        ILValues>;

    ILValue()
        : type()
        , inner(0)
    {
    }

    ILValue(ILValue const &other)
        : type(other.type)
        , inner(other.inner)
    {
    }

    template<typename T>
    ILValue(ILType const &type, T const &value)
        : type(type)
        , inner(value)
    {
    }

    operator bool() const
    {
        return size_of(type) == 0;
    }

    template<typename TypeDesc>
    static ILValue local(size_t var, TypeDesc td)
    {
        ILType t { std::move(td) };
        return { t, Local { var } };
    }

    static ILValue pointer(size_t ptr)
    {
        return { ILType { ILBaseType::L }, Local { ptr } };
    }

    template<typename TypeDesc>
    static ILValue global(std::wstring name, TypeDesc td)
    {
        return { ILType { std::move(td) }, Global { std::move(name) } };
    }

    template<typename TypeDesc>
    static ILValue literal(std::wstring literal, TypeDesc td)
    {
        return { ILType { std::move(td) }, literal };
    }

    template<typename TypeDesc>
    static ILValue temporary(size_t index, TypeDesc td)
    {
        return { ILType { std::move(td) }, Temporary { index } };
    }

    template<typename TypeDesc>
    static ILValue variable(size_t index, TypeDesc td)
    {
        return { ILType { std::move(td) }, Variable { index } };
    }

    template<typename TypeDesc>
    static ILValue parameter(size_t index, TypeDesc td)
    {
        return { ILType { std::move(td) }, Parameter { index } };
    }

    static ILValue string(size_t str_id)
    {
        return global(std::format(L"str_{}", str_id), ILBaseType::L);
    }

    static ILValue cstring(size_t str_id)
    {
        return global(std::format(L"cstr_{}", str_id), ILBaseType::L);
    }

    template<typename TypeDesc>
    static ILValue float_val(double d, TypeDesc td)
    {
        ILType t { std::move(td) };
        return { t, d };
    }

    template<typename TypeDesc>
    static ILValue integer(int64_t i, TypeDesc td)
    {
        ILType  t { std::move(td) };
        ILValue ret { t, i };
        return ret;
    }

    static ILValue sequence(ILValues values, pType const &type)
    {
        return { ILType { type }, std::move(values) };
    }

    template<typename TypeDesc>
    static ILValue return_value(TypeDesc td)
    {
        return { ILType { std::move(td) }, ReturnValue { } };
    }

    static ILValue break_block()
    {
        return { ILType { ILBaseType::L }, BreakBlock { } };
    }

    static ILValue null()
    {
        return { ILType { }, std::monostate { } };
    }

    template<typename TypeDesc>
    static ILValue dummy(TypeDesc td)
    {
        return { ILType { std::move(td) }, std::monostate { } };
    }

    ILType       type { ILBaseType::V };
    ILValueInner inner;

    bool can_reference() const
    {
        return std::holds_alternative<Temporary>(inner)
            || std::holds_alternative<Variable>(inner)
            || std::holds_alternative<Parameter>(inner)
            || std::holds_alternative<Global>(inner);
    }
};

using ILValues = ILValue::ILValues;

std::wostream &operator<<(std::wostream &os, ILValue const &value);
std::wostream &operator<<(std::wostream &os, ILOperation const &op);

enum class LabelType {
    Begin,
    Top,
    Else,
    Bottom,
    End,
    Count,
};

struct QBELabel {
    LabelType type;
    ASTNode   node;

    QBELabel(LabelType type, ASTNode const &node)
        : type(type)
        , node(node)
    {
    }

    bool operator<(QBELabel const &other) const
    {
        if (node != other.node) {
            return node < other.node;
        }
        return static_cast<int>(type) < static_cast<int>(other.type);
    }

    bool operator==(QBELabel const &) const = default;
};

std::wostream &operator<<(std::wostream &os, LabelType t);
std::wostream &operator<<(std::wostream &os, QBELabel const &label);

struct AllocDef {
    size_t  alignment;
    size_t  bytes;
    ILValue target;

    friend std::wostream &operator<<(std::wostream &os, AllocDef const &impl);
};

struct BlitDef {
    ILValue  src;
    ILValue  dest;
    intptr_t bytes;

    friend std::wostream &operator<<(std::wostream &os, BlitDef const &impl);
};

struct CallDef {
    std::wstring         name;
    ILValue              target;
    std::vector<ILValue> args;

    friend std::wostream &operator<<(std::wostream &os, CallDef const &impl);
};

struct CastDef {
    ILValue expr;
    ILValue target;

    friend std::wostream &operator<<(std::wostream &os, CastDef const &impl);
};

struct CommentDef {
    std::wstring text;

    friend std::wostream &operator<<(std::wostream &os, CommentDef const &impl);
};

struct CopyDef {
    ILValue expr;
    ILValue target;

    friend std::wostream &operator<<(std::wostream &os, CopyDef const &impl);
};

struct DbgFile {
    std::wstring name;

    friend std::wostream &operator<<(std::wostream &os, DbgFile const &impl);
};

struct DbgLoc {
    size_t       line;
    size_t       column;
    std::wstring comment;

    friend std::wostream &operator<<(std::wostream &os, DbgLoc const &impl);
};

struct ExprDef {
    ILValue     lhs;
    ILValue     rhs;
    ILOperation op;
    ILValue     target;

    friend std::wostream &operator<<(std::wostream &os, ExprDef const &impl);
};

struct ExtDef {
    ILValue source;
    ILValue target;

    friend std::wostream &operator<<(std::wostream &os, ExtDef const &impl);
};

struct HltDef {
    friend std::wostream &operator<<(std::wostream &os, HltDef const &impl);
};

struct JmpDef {
    QBELabel label;

    JmpDef(LabelType type, ASTNode const &node)
        : label({ type, node })
    {
    }

    JmpDef(QBELabel label)
        : label(std::move(label))
    {
    }

    friend std::wostream &operator<<(std::wostream &os, JmpDef const &impl);
};

struct JnzDef {
    ILValue  expr;
    QBELabel on_true;
    QBELabel on_false;

    friend std::wostream &operator<<(std::wostream &os, JnzDef const &impl);
};

struct LabelDef {
    QBELabel label;

    LabelDef(LabelType type, ASTNode const &node)
        : label({ type, node })
    {
    }

    LabelDef(QBELabel label)
        : label(std::move(label))
    {
    }

    friend std::wostream &operator<<(std::wostream &os, LabelDef const &impl);
};

struct LoadDef {
    ILValue pointer;
    ILValue target;

    friend std::wostream &operator<<(std::wostream &os, LoadDef const &impl);
};

struct NegateDef {
    ILValue operand;
    ILValue target;

    friend std::wostream &operator<<(std::wostream &os, NegateDef const &impl);
};

struct PhiDef {
    struct PhiArgDef {
        int     come_from;
        ILValue expr;

        friend std::wostream &operator<<(std::wostream &os, PhiArgDef const &impl);
    };

    std::vector<PhiArgDef> args;
    ILBaseType             type;
    ILValue                target;

    friend std::wostream &operator<<(std::wostream &os, PhiDef const &impl);
};

struct RetDef {
    ILBaseType type;

    friend std::wostream &operator<<(std::wostream &os, RetDef const &impl);
};

struct StoreDef {
    ILValue expr;
    ILValue target;

    friend std::wostream &operator<<(std::wostream &os, StoreDef const &impl);
};

struct VaArgDef {
    std::wstring arglist;
    ILBaseType   type;
    ILValue      target;

    friend std::wostream &operator<<(std::wostream &os, VaArgDef const &impl);
};

struct VaStartDef {
    std::wstring arglist;

    friend std::wostream &operator<<(std::wostream &os, VaStartDef const &impl);
};

using ILInstructionImpl = std::variant<
    AllocDef,
    BlitDef,
    CallDef,
    CastDef,
    CommentDef,
    CopyDef,
    DbgFile,
    DbgLoc,
    ExprDef,
    ExtDef,
    HltDef,
    JmpDef,
    JnzDef,
    LabelDef,
    LoadDef,
    NegateDef,
    PhiDef,
    RetDef,
    StoreDef,
    VaArgDef,
    VaStartDef>;

struct ILInstruction {
    ILInstructionImpl impl;

    friend std::wostream &operator<<(std::wostream &os, ILInstruction const &instr)
    {
        std::visit([&os](auto const &impl) { os << impl << '\n'; }, instr.impl);
        return os;
    }
};

struct ILFunction;
struct ILFile;
struct ILProgram;

template<class N>
concept ir_node = std::is_same_v<N, ILFile>
    || std::is_same_v<N, ILFunction>;

struct ILBinding {
    std::wstring name;
    pType        type;
    int          index;
    ILValue      value;

    void store(uint8_t *destination) const;
};

struct ILParameter {
    std::wstring       name;
    pType              type;
    int                param_index;
    std::optional<int> var_index;
    ILType             il_type;
};

struct ILTemporary {
    int    index;
    pType  type;
    ILType il_type;
};

using ILLabel = std::array<size_t, static_cast<int>(LabelType::Count)>;

using ILBindings = std::vector<ILBinding>;
using ILParameters = std::vector<ILParameter>;

struct ILFunction {
    struct BlockFrame {
        ASTNode  block;
        QBELabel exit_label;
    };

    size_t                     file_id;
    std::wstring               name;
    pType                      return_type;
    bool                       exported { false };
    intptr_t                   ret_allocation { 0 };
    size_t                     id;
    ILParameters               parameters { };
    ILBindings                 variables { };
    std::vector<ILTemporary>   temps { };
    std::vector<ILInstruction> instructions { };
    std::vector<ILLabel>       labels { };
    std::vector<BlockFrame>    frames { };

    ILFunction(ILFile &file, std::wstring name, pType return_type, bool exported);
    ILBinding const      &add(std::wstring_view name, pType type);
    ILParameter const    &add_parameter(std::wstring_view name, pType const &type);
    ILTemporary const    &add_temporary(pType const &type, ILType il_type);
    friend std::wostream &operator<<(std::wostream &os, ILFunction const &function);
};

struct ILFile {
    std::wstring              name;
    size_t                    id;
    std::vector<pType>        types;
    std::vector<pType>        enumerations;
    std::vector<std::wstring> strings;
    std::vector<std::string>  cstrings;
    std::vector<ILFunction>   functions;
    ILBindings                globals { };
    bool                      has_exports { false };
    bool                      has_main { false };
    ILBinding const          &add(std::wstring_view name, pType type, ILValue init);
    friend std::wostream     &operator<<(std::wostream &os, ILFunction const &function);
};

struct ILProgram {
    std::wstring        name;
    std::vector<ILFile> files;
    Strings             libraries { };
};

struct QBEValue {
    ILBaseType                     type { ILBaseType::V };
    std::variant<intptr_t, double> payload;

    QBEValue() = default;
    QBEValue(QBEValue const &) = default;

    QBEValue(ILBaseType type, intptr_t value)
        : type(type)
        , payload(value)
    {
        assert(is_integer(type));
    }

    QBEValue(ILBaseType type, double value)
        : type(type)
        , payload(value)
    {
        assert(is_float(type));
    }

    template<typename T>
    QBEValue(T)
    {
        std::unreachable();
    }

    template<std::integral T>
    QBEValue(T val)
        : type(il_type_for<T>())
        , payload(static_cast<intptr_t>(val))
    {
    }

    template<std::floating_point T>
    QBEValue(T val)
        : type(il_type_for<T>())
        , payload(static_cast<double>(val))
    {
    }

    template<typename T>
    QBEValue(T const *val)
        : type(ILBaseType::L)
        , payload(reinterpret_cast<intptr_t>(val))
    {
    }

    template<typename T>
    QBEValue(T *val)
        : type(ILBaseType::L)
        , payload(reinterpret_cast<intptr_t>(val))
    {
    }

    operator intptr_t() const
    {
        assert(std::holds_alternative<intptr_t>(payload));
        return std::get<intptr_t>(payload);
    }

    operator double() const
    {
        assert(std::holds_alternative<double>(payload));
        return std::get<double>(payload);
    }

    template<std::integral T>
    operator T() const
    {
        return static_cast<T>(operator intptr_t());
    }

    operator float() const
    {
        return static_cast<float>(operator double());
    }

    operator bool() const
    {
        return static_cast<bool>(operator intptr_t());
    }

    template<typename T>
    operator T *() const
    {
        return reinterpret_cast<T *>(operator intptr_t());
    }

    template<typename T>
    operator T const *() const
    {
        return reinterpret_cast<T const *>(operator intptr_t());
    }

    operator std::wstring() const
    {
        Slice slice { *(reinterpret_cast<Slice *>(operator intptr_t())) };
        return std::wstring {
            reinterpret_cast<wchar_t *>(slice.ptr),
            static_cast<size_t>(slice.size)
        };
    }
};

QBEValue evaluate(QBEValue const &lhs, Operator op, QBEValue const &rhs);
QBEValue evaluate(Operator op, QBEValue const &operand);

using ILVariables = std::vector<QBEValue>;
using ILNamedVariables = std ::map<std::wstring, QBEValue>;

struct QBEContext {
    size_t    next_var;
    size_t    next_literal;
    fs::path  file_name;
    bool      is_export { false };
    ILProgram program { };
    size_t    current_file;
    size_t    current_function;
    ASTNodes  current_node { };

    ILFunction        &add_function(std::wstring name, pType return_type);
    ILValue            add_string(std::wstring_view s);
    ILValue            add_cstring(std::string_view s);
    ILValue            add_enumeration(pType const &enum_type);
    ILType             qbe_type(pType const &type);
    void               add_operation(ILInstructionImpl impl);
    ILBinding const   &add_global(std::wstring_view name, pType type, ILValue init);
    ILBinding const   &add(std::wstring_view name, pType type);
    ILParameter const &add_parameter(std::wstring_view name, pType const &type);
    ILTemporary const &add_temporary(pType const &type);
    void               push();
    void               pop();
    ILFunction        &function();
    ILFunction const  &function() const;
    ILFile            &file();
    ILFile const      &file() const;
    bool               in_global_scope() const;

    QBEContext &operator+=(ILInstructionImpl instruction)
    {
        add_operation(std::move(instruction));
        return *this;
    }

    QBEContext &operator,(ILInstructionImpl instruction)
    {
        add_operation(std::move(instruction));
        return *this;
    }
};

using QBEContexts = std::vector<QBEContext>;

struct Frame {
    struct VM        &vm;
    ILFile const     &file;
    ILFunction const &function;
    ILVariables       variables { };
    ILVariables       arguments { };
    QBEValue          return_value;
    QBEValue          break_block;
    ILVariables       locals { };
    ILVariables       temporaries { };
    size_t            ip { 0 };

    QBEValue allocate(size_t bytes, size_t alignment);
    QBEValue allocate(ILType const &type);
    void     release(QBEValue ptr);
    QBEValue make_from_buffer(ILValue target, QBEValue val);
    void     dump_frame() const;
};

using pFrame = Ptr<Frame, struct VM>;

struct VM {
    constexpr static size_t         STACK_SIZE = 64 * 1024;
    ILProgram const                &program;
    std::vector<Frame>              frames;
    std::vector<ILNamedVariables>   globals { };
    std::array<uint8_t, STACK_SIZE> stack;
    std::array<uint8_t, STACK_SIZE> data;
    size_t                          stack_pointer { 0 };
    size_t                          data_pointer { 0 };

    VM(ILProgram const &program);
    size_t       size() const;
    bool         empty() const;
    pFrame       new_frame(ILFile const &file, ILFunction const &function);
    void         release_frame();
    Frame const &operator[](size_t ix) const;
    Frame       &operator[](size_t ix);
    QBEValue     allocate(size_t bytes, size_t alignment);
    QBEValue     allocate(ILType const &type);
    void         release(QBEValue ptr);
    void         dump_stack() const;
    void         dump_globals() const;
};

using ExecutionResult = std::expected<QBEValue, std::wstring>;

struct QBEOperand {
    ASTNode node;
    pType   ptype;

    using GenResult = std::expected<QBEOperand, std::wstring>;

    QBEOperand() = default;
    QBEOperand(QBEOperand const &) = default;
    QBEOperand(ASTNode const &n, pType const &t)
        : node(n)
        , ptype(t)
    {
    }

    QBEOperand(ASTNode const &n, pType const &t, ILValue const &value)
        : node(n)
        , ptype(t)
        , value(value)
    {
    }

    QBEOperand(ASTNode const &n)
        : node(n)
        , ptype(n->bound_type)
    {
    }

    QBEOperand(ASTNode const &n, ILValue const &value, pType const &type = nullptr)
        : node(n)
        , ptype((type != nullptr) ? type : n->bound_type)
        , value(value)
    {
    }

    QBEOperand(QBEOperand const &op, ILValue value)
        : node(op.node)
        , ptype(op.ptype)
        , value(value)
    {
    }

    QBEOperand(QBEOperand const &op, pType const &type, ILValue value)
        : node(op.node)
        , ptype(type)
        , value(value)
    {
    }

    GenResult      get_value(QBEContext &ctx);
    GenResult      dereference(QBEContext &ctx) const;
    GenResult      materialize(QBEContext &ctx) const;
    ILValue const &get_value() const
    {
        assert(value.has_value());
        return *value;
    }

    void set_value(ILValue const &v)
    {
        value.emplace(v);
    }

private:
    std::optional<ILValue> value { };
};

struct QBEBinExpr {
    ASTNode    node;
    QBEOperand lhs;
    Operator   op;
    QBEOperand rhs;
};

using GenBinExpr = std::expected<QBEBinExpr, std::wstring>;

struct QBEUnaryExpr {
    ASTNode    node;
    Operator   op;
    QBEOperand operand;
};

#define TRY_DEREFERENCE(op, ctx)                            \
    (                                                       \
        {                                                   \
            QBEOperand __op;                                \
            if (auto __res = op.dereference(ctx); !__res) { \
                return std::unexpected(__res.error());      \
            } else {                                        \
                __op = (__res.value());                     \
            }                                               \
            (__op);                                         \
        })

#define TRY_MATERIALIZE(op, ctx)                            \
    (                                                       \
        {                                                   \
            QBEOperand __op;                                \
            if (auto __res = op.materialize(ctx); !__res) { \
                return std::unexpected(__res.error());      \
            } else {                                        \
                __op = (__res.value());                     \
            }                                               \
            (__op);                                         \
        })

#define TRY_GENERATE(n, ctx)                                \
    (                                                       \
        {                                                   \
            ASTNode    __n = (n);                           \
            QBEOperand __op { n, __n->bound_type };         \
            if (auto __res = __op.get_value(ctx); !__res) { \
                return std::unexpected(__res.error());      \
            }                                               \
            (__op);                                         \
        })

#define TRY_ENSURE_GENERATED(op, ctx)                       \
    (                                                       \
        {                                                   \
            QBEOperand __op { op };                         \
            if (auto __res = __op.get_value(ctx); !__res) { \
                return std::unexpected(__res.error());      \
            }                                               \
            (__op);                                         \
        })

#define TRY_GENERATE_NODES(n, ctx)                                     \
    (                                                                  \
        {                                                              \
            Alloc __var { };                                           \
            if (auto __res = generate_qbe_nodes((n), (ctx)); !__res) { \
                return __res;                                          \
            } else {                                                   \
                __var = __res.value();                                 \
            }                                                          \
            (__var);                                                   \
        })

#define TRY_GETVALUE(op, ctx)                             \
    (                                                     \
        {                                                 \
            QBEOperand __op;                              \
            if (auto __res = op.get_value(ctx); !__res) { \
                return __res;                             \
            } else {                                      \
                __op = __res.value();                     \
            }                                             \
            (__op);                                       \
        })

using GenResult = QBEOperand::GenResult;
using ILValueResult = std::expected<ILValue, std::wstring>;

void                                   qbe_abort(std::wstring_view const &message, QBEContext &ctx);
void                                   check_tagged_union(QBEOperand const &val, TaggedUnionType const &tagged_union, int64_t value, QBELabel const &value_not_ok, QBELabel const &value_ok, QBEContext &ctx);
GenResult                              unwrap_tagged_union(ASTNode const &unwrapped, QBEOperand const &result, QBEContext &ctx);
GenResult                              qbe_operator(QBEBinExpr const &expr, QBEContext &ctx);
GenResult                              qbe_operator(QBEUnaryExpr const &expr, QBEContext &ctx);
GenResult                              generate_qbe_node(ASTNode const &n, QBEContext &ctx);
std::expected<ILProgram, std::wstring> generate_qbe(ASTNode const &node);
std::expected<void, std::wstring>      compile_qbe(ILProgram const &program);
ExecutionResult                        execute_qbe(VM &vm, ILFile const &file, ILFunction const &function, std::vector<QBEValue> const &args);
ExecutionResult                        execute_qbe(VM &vm);
bool                                   native_call(std::string_view name, uint8_t *params, std::vector<ILType> const &types, uint8_t *return_value, ILType const &return_type);
std::wostream                         &operator<<(std::wostream &os, ILFunction const &function);
std::wostream                         &operator<<(std::wostream &os, ILFile const &file);
std::wostream                         &operator<<(std::wostream &os, QBEValue const &value);

}

template<>
struct std::formatter<Lang::QBE::ILBaseType, wchar_t> {

    template<class ParseContext>
    constexpr ParseContext::iterator parse(ParseContext &ctx)
    {
        auto it = ctx.begin();
        if (it == ctx.end() || *it == '}') {
            return it;
        }
        ++it;
        return it;
    }

    template<class FmtContext>
    FmtContext::iterator format(Lang::QBE::ILBaseType const &type, FmtContext &ctx) const
    {
        std::wostringstream out;
        out << type;
        return std::ranges::copy(std::move(out).str(), ctx.out()).out;
    }
};

template<>
struct std::formatter<Lang::QBE::ILType, wchar_t> {

    template<class ParseContext>
    constexpr ParseContext::iterator parse(ParseContext &ctx)
    {
        auto it = ctx.begin();
        if (it == ctx.end() || *it == '}') {
            return it;
        }
        ++it;
        return it;
    }

    template<class FmtContext>
    FmtContext::iterator format(Lang::QBE::ILType const &type, FmtContext &ctx) const
    {
        std::wostringstream out;
        std::visit(
            overloads {
                [&out](std::monostate const &) {
                    out << L"(void)";
                },
                [&out](auto const &inner) {
                    out << inner;
                } },
            type.inner);
        return std::ranges::copy(std::move(out).str(), ctx.out()).out;
    }
};

template<>
struct std::formatter<Lang::QBE::ILValue, wchar_t> {
    using ILValue = Lang::QBE::ILValue;

    bool with_type { false };

    template<class ParseContext>
    constexpr ParseContext::iterator parse(ParseContext &ctx)
    {
        auto it = ctx.begin();
        if (it == ctx.end() || *it == '}')
            return it;

        switch (*it) {
        case 't':
            with_type = true;
            break;
        default:
            throw std::format_error("Invalid format args for Value");
        }
        ++it;
        if (it != ctx.end() && *it != '}') {
            throw std::format_error("Invalid format args for Value");
        }
        return it;
    }

    template<class FmtContext>
    FmtContext::iterator format(ILValue const &value, FmtContext &ctx) const
    {
        std::wostringstream out;
        if (with_type) {
            std::visit(
                [&out](auto const &inner) {
                    out << demangle<decltype(inner)>() << ' ';
                },
                value.inner);
        }
        out << value;
        return std::ranges::copy(std::move(out).str(), ctx.out()).out;
    }
};

template<>
struct std::formatter<Lang::QBE::QBELabel, wchar_t> {

    template<class ParseContext>
    constexpr ParseContext::iterator parse(ParseContext &ctx)
    {
        auto it = ctx.begin();
        if (it == ctx.end() || *it == '}') {
            return it;
        }
        ++it;
        return it;
    }

    template<class FmtContext>
    FmtContext::iterator format(Lang::QBE::QBELabel const &label, FmtContext &ctx) const
    {
        std::wostringstream out;
        out << label;
        return std::ranges::copy(std::move(out).str(), ctx.out()).out;
    }
};

template<>
struct std::formatter<Lang::QBE::ILInstruction, wchar_t> {
    using ILInstruction = Lang::QBE::ILInstruction;

    template<class ParseContext>
    constexpr ParseContext::iterator parse(ParseContext &ctx)
    {
        auto it = ctx.begin();
        if (it == ctx.end() || *it == '}') {
            return it;
        }
        ++it;
        return it;
    }

    template<class FmtContext>
    FmtContext::iterator format(ILInstruction const &value, FmtContext &ctx) const
    {
        std::wostringstream out;
        out << value;
        return std::ranges::copy(std::move(out).str(), ctx.out()).out;
    }
};

template<>
struct std::formatter<Lang::QBE::QBEValue, wchar_t> {
    using QBEValue = Lang::QBE::QBEValue;

    bool with_type { false };
    int  radix { 10 };

    template<class ParseContext>
    constexpr ParseContext::iterator parse(ParseContext &ctx)
    {
        auto it = ctx.begin();
        while (it != ctx.end() && *it != '}') {
            switch (*it) {
            case 't':
                with_type = true;
                break;
            case 'x':
                radix = 16;
                break;
            default:
                throw std::format_error("Invalid format args for Value");
            }
            ++it;
        }
        return it;
    }

    template<class FmtContext>
    FmtContext::iterator format(QBEValue const &value, FmtContext &ctx) const
    {
        std::wostringstream out;
        if (with_type) {
            std::visit(
                [&out](auto const &payload) {
                    out << demangle<decltype(payload)>() << ' ';
                },
                value.payload);
        }
        switch (radix) {
        case 16:
            out << "0x" << std::hex << value;
            break;
        default:
            out << value;
            break;
        }
        return std::ranges::copy(std::move(out).str(), ctx.out()).out;
    }
};
