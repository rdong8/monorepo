/// @file
///
/// @copyright
/// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
/// See https://llvm.org/LICENSE.txt for license information.
/// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
///
/// Modified from MLIR Toy tutorial.

module;

#include <experimental/propagate_const>

#include <llvm/ADT/ArrayRef.h>
#include <llvm/ADT/SmallVector.h>
#include <llvm/ADT/StringRef.h>
#include <llvm/Support/raw_ostream.h>

export module toy:frontend.ast;

import std;

import :frontend.lexer;

export namespace toy
{

using Dimension = std::int64_t;
using Shape = llvm::SmallVector<Dimension, 4>;

struct VarType
{
    Shape shape{};
};

class ExprAST
{
    using Self = ExprAST;

  public:
    enum class Kind : std::uint8_t
    {
        VarDecl,
        Return,
        Num,
        Literal,
        Var,
        BinOp,
        Call,
        Print,
    };

    ExprAST(Kind kind, Location location)
        : kind{kind}
        , location_info{std::move(location)}
    {
    }

    virtual ~ExprAST() = default;

    [[nodiscard]]
    auto get_kind(this Self const &self) -> Kind
    {
        return self.kind;
    }

    [[nodiscard]]
    auto loc(this Self const &self [[clang::lifetimebound]]) -> Location const &
    {
        return self.location_info;
    }

  private:
    Kind kind;
    Location location_info;
};

template <typename T> using ASTPtr = std::experimental::propagate_const<std::unique_ptr<T>>;

/// A block-list of expressions
using ExprASTList = std::vector<ASTPtr<ExprAST>>;

/// Expression class for numeric literals like "1.0"
class NumberExprAST final : public ExprAST
{
    using Self = NumberExprAST;

  public:
    [[nodiscard]]
    static auto classof(ExprAST const *expr) -> bool
    {
        return expr->get_kind() == Kind::Num;
    }

    NumberExprAST(Location location, Value value)
        : ExprAST{Kind::Num, std::move(location)}
        , value{value}
    {
    }

    [[nodiscard]]
    auto get_value(this Self const &self) -> Value
    {
        return self.value;
    }

  private:
    Value value;
};

/// Expression class for a literal value
class LiteralExprAST final : public ExprAST
{
    using Self = LiteralExprAST;

  public:
    using Values = std::vector<ASTPtr<ExprAST>>;

    [[nodiscard]]
    static auto classof(ExprAST const *expr) -> bool
    {
        return expr->get_kind() == Kind::Literal;
    }

    LiteralExprAST(Location location, Values values, Shape dimensions)
        : ExprAST{Kind::Literal, std::move(location)}
        , values{std::move(values)}
        , dimensions{std::move(dimensions)}
    {
    }

    [[nodiscard]]
    auto get_values(this Self const &self [[clang::lifetimebound]]) -> llvm::ArrayRef<ASTPtr<ExprAST>>
    {
        return self.values;
    }

    [[nodiscard]]
    auto get_dims(this Self const &self [[clang::lifetimebound]]) -> llvm::ArrayRef<Dimension>
    {
        return self.dimensions;
    }

  private:
    Values values;
    Shape dimensions;
};

/// Expression class for referencing a variable, like "a"
class VariableExprAST final : public ExprAST
{
    using Self = VariableExprAST;

  public:
    [[nodiscard]]
    static auto classof(ExprAST const *expr) -> bool
    {
        return expr->get_kind() == Kind::Var;
    }

    VariableExprAST(Location location, std::string name)
        : ExprAST{Kind::Var, std::move(location)}
        , name{std::move(name)}
    {
    }

    [[nodiscard]]
    auto get_name(this Self const &self [[clang::lifetimebound]]) -> llvm::StringRef
    {
        return self.name;
    }

  private:
    std::string name;
};

/// Expression class for defining a variable
class VarDeclExprAST final : public ExprAST
{
    using Self = VarDeclExprAST;

  public:
    [[nodiscard]]
    static auto classof(ExprAST const *expr) -> bool
    {
        return expr->get_kind() == Kind::VarDecl;
    }

    VarDeclExprAST(Location location, std::string name, VarType type, ASTPtr<ExprAST> initial_value)
        : ExprAST{Kind::VarDecl, std::move(location)}
        , name{std::move(name)}
        , type{std::move(type)}
        , initial_value{std::move(initial_value)}
    {
    }

    [[nodiscard]]
    auto get_name(this Self const &self [[clang::lifetimebound]]) -> llvm::StringRef
    {
        return self.name;
    }

    // TODO: remove once libc++ annotates std::experimental::propagate_const::get with [[clang::lifetimebound]]
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wlifetime-safety-lifetimebound-violation"
    [[nodiscard]]
    auto get_initializer(this Self const &self [[clang::lifetimebound]]) -> ExprAST const *
    {
        return self.initial_value.get();
    }
#pragma clang diagnostic pop

    [[nodiscard]]
    auto get_type(this Self const &self) -> VarType
    {
        return self.type;
    }

  private:
    std::string name;
    VarType type;
    ASTPtr<ExprAST> initial_value;
};

/// Expression class for a return operator
class ReturnExprAST final : public ExprAST
{
    using Self = ReturnExprAST;

  public:
    [[nodiscard]]
    static auto classof(ExprAST const *expr) -> bool
    {
        return expr->get_kind() == Kind::Return;
    }

    ReturnExprAST(Location location, ASTPtr<ExprAST> expression)
        : ExprAST{Kind::Return, std::move(location)}
        , expression{std::move(expression)}
    {
    }

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wlifetime-safety-lifetimebound-violation"
    [[nodiscard]]
    auto get_expr(this Self const &self [[clang::lifetimebound]]) -> ExprAST const *
    {
        return self.expression.get();
    }
#pragma clang diagnostic pop

  private:
    ASTPtr<ExprAST> expression;
};

/// Expression class for binary operator
class BinaryExprAST final : public ExprAST
{
    using Self = BinaryExprAST;

  public:
    [[nodiscard]]
    static auto classof(ExprAST const *expr) -> bool
    {
        return expr->get_kind() == Kind::BinOp;
    }

    BinaryExprAST(Location location, char op, ASTPtr<ExprAST> lhs, ASTPtr<ExprAST> rhs)
        : ExprAST{Kind::BinOp, std::move(location)}
        , op{op}
        , lhs{std::move(lhs)}
        , rhs{std::move(rhs)}
    {
    }

    [[nodiscard]]
    auto get_op(this Self const &self) -> char
    {
        return self.op;
    }

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wlifetime-safety-lifetimebound-violation"
    [[nodiscard]]
    auto get_lhs(this Self const &self [[clang::lifetimebound]]) -> ExprAST const *
    {
        return self.lhs.get();
    }

    [[nodiscard]]
    auto get_rhs(this Self const &self [[clang::lifetimebound]]) -> ExprAST const *
    {
        return self.rhs.get();
    }
#pragma clang diagnostic pop

  private:
    char op;
    ASTPtr<ExprAST> lhs;
    ASTPtr<ExprAST> rhs;
};

/// Expression class for function calls
class CallExprAST final : public ExprAST
{
    using Self = CallExprAST;

  public:
    using Args = std::vector<ASTPtr<ExprAST>>;

    [[nodiscard]]
    static auto classof(ExprAST const *expr) -> bool
    {
        return expr->get_kind() == Kind::Call;
    }

    CallExprAST(Location location, std::string callee, Args arguments)
        : ExprAST{Kind::Call, std::move(location)}
        , callee{std::move(callee)}
        , arguments{std::move(arguments)}
    {
    }

    [[nodiscard]]
    auto get_callee(this Self const &self [[clang::lifetimebound]]) -> llvm::StringRef
    {
        return self.callee;
    }

    [[nodiscard]]
    auto get_args(this Self const &self [[clang::lifetimebound]]) -> llvm::ArrayRef<ASTPtr<ExprAST>>
    {
        return self.arguments;
    }

  private:
    std::string callee;
    Args arguments;
};

/// Expression class for builtin print calls
class PrintExprAST final : public ExprAST
{
    using Self = PrintExprAST;

  public:
    [[nodiscard]]
    static auto classof(ExprAST const *expr) -> bool
    {
        return expr->get_kind() == Kind::Print;
    }

    PrintExprAST(Location location, ASTPtr<ExprAST> argument)
        : ExprAST{Kind::Print, std::move(location)}
        , argument{std::move(argument)}
    {
    }

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wlifetime-safety-lifetimebound-violation"
    [[nodiscard]]
    auto get_arg(this Self const &self [[clang::lifetimebound]]) -> ExprAST const *
    {
        return self.argument.get();
    }
#pragma clang diagnostic pop

  private:
    ASTPtr<ExprAST> argument;
};

/// Represents the prototype of a function
class PrototypeAST final
{
    using Self = PrototypeAST;

  public:
    using Args = std::vector<ASTPtr<VariableExprAST>>;

    PrototypeAST(Location location, std::string name, Args arguments)
        : location_info{std::move(location)}
        , name{std::move(name)}
        , arguments{std::move(arguments)}
    {
    }

    [[nodiscard]]
    auto loc(this Self const &self [[clang::lifetimebound]]) -> Location const &
    {
        return self.location_info;
    }

    [[nodiscard]]
    auto get_name(this Self const &self [[clang::lifetimebound]]) -> llvm::StringRef
    {
        return self.name;
    }

    [[nodiscard]]
    auto get_args(this Self const &self [[clang::lifetimebound]]) -> llvm::ArrayRef<ASTPtr<VariableExprAST>>
    {
        return self.arguments;
    }

  private:
    Location location_info;
    std::string name;
    Args arguments;
};

/// Represents a function definition
class FunctionAST final
{
    using Self = FunctionAST;

  public:
    FunctionAST(ASTPtr<PrototypeAST> prototype, ASTPtr<ExprASTList> body)
        : prototype{std::move(prototype)}
        , body{std::move(body)}
    {
    }

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wlifetime-safety-lifetimebound-violation"
    [[nodiscard]]
    auto get_prototype(this Self const &self [[clang::lifetimebound]]) -> PrototypeAST const *
    {
        return self.prototype.get();
    }

    [[nodiscard]]
    auto get_body(this Self const &self [[clang::lifetimebound]]) -> ExprASTList const *
    {
        return self.body.get();
    }
#pragma clang diagnostic pop

  private:
    ASTPtr<PrototypeAST> prototype;
    ASTPtr<ExprASTList> body;
};

/// Represents a list of functions in a translation unit
class ModuleAST final
{
    using Self = ModuleAST;

  public:
    explicit ModuleAST(std::vector<FunctionAST> functions)
        : functions{std::move(functions)}
    {
    }

    [[nodiscard]]
    auto begin(this Self const &self [[clang::lifetimebound]]) -> auto
    {
        return self.functions.begin();
    }

    [[nodiscard]]
    auto end(this Self const &self [[clang::lifetimebound]]) -> auto
    {
        return self.functions.end();
    }

  private:
    std::vector<FunctionAST> functions;
};

auto dump(ModuleAST const &mod) -> void;
auto dump(llvm::raw_ostream &stream, ModuleAST const &mod) -> void;

} // namespace toy
