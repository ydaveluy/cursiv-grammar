// Unreal AngelScript: its AST. Names, nested-name-specifiers and
// pseudo-destructor spellings are kept as flat text rather than a structured
// path -- a formatter reads the spelling back, nothing here resolves scope.
#pragma once

#include "cursiv/syntax-tree/AstNode.hpp"

namespace unrealangelscript::ast {

// Anything a declaration list may hold: an import, a class member, a
// statement, a function definition. The grammar, not this type, keeps a
// function definition out of a place that wants only a statement.
struct Item : cursiv::Extends<cursiv::AstNode> {};
struct Stmt : cursiv::Extends<Item> {};
struct Expr : cursiv::Extends<cursiv::AstNode> {};

struct Specifiers;
struct UType;
struct UPropertyAnno;
struct UFunctionAnno;
struct CompoundStmt;
struct Declarator;

// -- Literals and names ----------------------------------------------------

// The spelling, not the value: kept as written since a converter would need
// to know the target's width. One class per lexical kind, so a type test
// replaces re-lexing.
struct IntLit : cursiv::Extends<Expr> {
  string_view text;
};

struct FloatLit : cursiv::Extends<Expr> {
  string_view text;
};

struct CharLit : cursiv::Extends<Expr> {
  string_view text;
};

// Kept verbatim, prefix (`n"`, `f"`, `"""`) included.
struct StringLit : cursiv::Extends<Expr> {
  string_view text;
};

struct BoolLit : cursiv::Extends<Expr> {
  boolean value;
};

struct NullLit : cursiv::Extends<Expr> {};

// One literal, or adjacent quoted pieces of a string constant.
struct LiteralSeq : cursiv::Extends<Expr> {
  vector<Expr*> items;
};

struct ThisExpr : cursiv::Extends<Expr> {};

struct ParenExpr : cursiv::Extends<Expr> {
  Expr* inner;
};

// A possibly qualified identifier or destructor spelling, captured as text.
struct IdExpr : cursiv::Extends<Expr> {
  string_view name;
};

// -- Types -------------------------------------------------------------

struct TypeSpec : cursiv::Extends<cursiv::AstNode> {};

// One type plus its qualifiers, retained in source order.
struct Specifiers : cursiv::Extends<cursiv::AstNode> {
  vector<TypeSpec*> parts;
};

struct BuiltinTypeSpec : cursiv::Extends<TypeSpec> {
  string_view keyword;  // int, float, bool, void, auto...
};

// Constness and parameter-reference qualifiers, in source order.
struct QualifierSpec : cursiv::Extends<TypeSpec> {
  string_view keyword;
};

// `nestedNameSpecifier? theTypeName`: a possibly-qualified type name.
struct NamedTypeSpec : cursiv::Extends<TypeSpec> {
  string_view name;
};

// `Identifier < simpleTypeSpecifierList >` -- each argument is itself a
// decl-specifier-seq, so `TMap<FString, TArray<int32>>` nests naturally.
struct GenericTypeSpec : cursiv::Extends<TypeSpec> {
  string_view name;
  vector<Specifiers*> args;
};

// How a class begins, declared or defined.
struct ClassHead : cursiv::Extends<TypeSpec> {
  string_view keyword;  // "class" | "struct"
  string_view name;
};

// `class`/`struct` naming a tag without defining it: `struct S`.
struct ElaboratedTypeSpec : cursiv::Extends<ClassHead> {};

// -- Classes and enums, stored in a declaration's specifier container ----

struct BaseSpecifier : cursiv::Extends<cursiv::AstNode> {
  string_view name;
};

struct ClassDef : cursiv::Extends<ClassHead> {
  UType* utype;
  boolean isFinal;
  vector<BaseSpecifier*> bases;
  vector<Item*> members;
};

struct Enumerator : cursiv::Extends<cursiv::AstNode> {
  string_view name;
  Expr* value;
};

struct EnumDef : cursiv::Extends<TypeSpec> {
  UType* utype;
  string_view name;
  Specifiers* base;  // enumbase, or null
  vector<Enumerator*> enumerators;
};

// `enum Color;` -- a forward reference to a tag, no member list.
struct EnumForwardDecl : cursiv::Extends<Item> {
  string_view name;
  Specifiers* base;
};

// -- UCLASS/USTRUCT/UPROPERTY/UFUNCTION annotations -------------------------

struct Annotation : cursiv::Extends<cursiv::AstNode> {
  string_view name;
  Expr* value;
  vector<Annotation*> items;  // `name = (a, b = c)`
};

struct UType : cursiv::Extends<cursiv::AstNode> {
  string_view keyword;  // "UCLASS" | "USTRUCT"
  vector<Annotation*> annotations;
};

struct UPropertyAnno : cursiv::Extends<cursiv::AstNode> {
  vector<Annotation*> annotations;
};

struct UFunctionAnno : cursiv::Extends<cursiv::AstNode> {
  vector<Annotation*> annotations;
};

// -- Initializers ------------------------------------------------------

struct Initializer : cursiv::Extends<cursiv::AstNode> {};

struct ExprInit : cursiv::Extends<Initializer> {
  Expr* value;
};

struct ListInit : cursiv::Extends<Initializer> {
  vector<Initializer*> items;
};

// -- Declarators ---------------------------------------------------------

struct Param : cursiv::Extends<cursiv::AstNode> {
  Specifiers* specifiers;
  string_view name;
  Initializer* defaultValue;
};

// `( parameter-list? ) const?`
struct Params : cursiv::Extends<cursiv::AstNode> {
  vector<Param*> params;
  boolean isConst;
};

// A function declarator: `Name(args) const &`, always ending in a mandatory
// parameter list, so this class covers only the function-shaped case; a
// plain data member is a bare Identifier (`MemberDeclarator::name`), not a
// Declarator.
struct Declarator : cursiv::Extends<cursiv::AstNode> {
  string_view name;
  Params* params;
};

struct InitDeclarator : cursiv::Extends<cursiv::AstNode> {
  string_view name;
  Initializer* init;              // braceOrEqualInitializer
  vector<Initializer*> callArgs;  // direct-init: `Name(args)`
};

// A property, or a function-shaped declarator.
struct MemberDeclarator : cursiv::Extends<InitDeclarator> {
  Declarator* declarator;
  vector<string_view> postSpecifiers;
};

// -- Expressions -----------------------------------------------------------

struct AssertExpr : cursiv::Extends<Expr> {
  string_view kind;  // "ensure" | "ensureAlways" | "check"
  vector<Initializer*> args;
};

// `Type(args)` / `Type{list}` -- construction of a builtin or generic type.
// A plain-name target (`Foo(1, 2)`) is a CallExpr instead: the two would
// otherwise parse the same tokens two ways.
struct ConstructExpr : cursiv::Extends<Expr> {
  TypeSpec* type;
  vector<Initializer*> args;
  ListInit* list;
};

// `Cast<T>(expr)`.
struct CastExpr : cursiv::Extends<Expr> {
  Specifiers* type;
  Expr* operand;
};

struct CallExpr : cursiv::Extends<Expr> {
  Expr* callee;
  vector<Initializer*> args;
};

struct IndexExpr : cursiv::Extends<Expr> {
  Expr* array;
  Expr* index;          // set for the plain-expression form
  ListInit* indexList;  // set for the rare bracedInitList form
};

// `s.field`: the member name is retained as text.
struct MemberExpr : cursiv::Extends<Expr> {
  Expr* object;
  string_view field;
};

struct PostfixOpExpr : cursiv::Extends<Expr> {
  string_view op;  // "++" | "--"
  Expr* operand;
};

struct PrefixExpr : cursiv::Extends<Expr> {
  string_view op;
  Expr* operand;
};

struct BinaryExpr : cursiv::Extends<Expr> {
  Expr* left;
  string_view op;
  Expr* right;
};

struct CondExpr : cursiv::Extends<Expr> {
  Expr* cond;
  Expr* thenValue;
  Expr* elseValue;
};

struct AssignExpr : cursiv::Extends<Expr> {
  Expr* target;
  string_view op;
  Initializer* value;
};

// -- Statements --------------------------------------------------------

struct ExprStmt : cursiv::Extends<Stmt> {
  Expr* value;
};

struct CompoundStmt : cursiv::Extends<Stmt> {
  vector<Item*> items;
};

struct IfStmt : cursiv::Extends<Stmt> {
  Expr* cond;
  Stmt* thenBranch;
  Stmt* elseBranch;
};

struct SwitchStmt : cursiv::Extends<Stmt> {
  Expr* value;
  Stmt* body;
};

struct WhileStmt : cursiv::Extends<Stmt> {
  Expr* cond;
  Stmt* body;
};

struct DoStmt : cursiv::Extends<Stmt> {
  Stmt* body;
  Expr* cond;
};

struct ForRangeDecl : cursiv::Extends<cursiv::AstNode> {
  Specifiers* specifiers;
  string_view name;
};

// Both the classic C-style clause and the range-based form, in one class:
// `rangeDecl` is set instead of `init`/`cond`/`step` for the range form.
struct ForStmt : cursiv::Extends<Stmt> {
  Item* init;
  Expr* cond;
  Expr* step;
  ForRangeDecl* rangeDecl;
  Initializer* rangeInit;
  Stmt* body;
};

struct CaseLabel : cursiv::Extends<Stmt> {
  Expr* value;
  Stmt* body;
};

struct DefaultLabel : cursiv::Extends<Stmt> {
  Stmt* body;
};

struct BreakStmt : cursiv::Extends<Stmt> {};
struct ContinueStmt : cursiv::Extends<Stmt> {};

struct ReturnStmt : cursiv::Extends<Stmt> {
  Expr* value;
  ListInit* list;
};

// -- Declarations --------------------------------------------------------

struct EmptyDecl : cursiv::Extends<Item> {};

// `import A.B.C;`
struct ModuleImport : cursiv::Extends<Item> {
  vector<string_view> path;
};

// `import <declarator> from "module";`
struct ImportFunction : cursiv::Extends<Item> {
  Specifiers* specifiers;
  Declarator* declarator;
  vector<string_view> postSpecifiers;
  string_view from;
};

struct NamespaceDef : cursiv::Extends<Item> {
  string_view name;
  vector<Item*> items;
};

// A variable declaration or the wrapper for a class/enum definition.
// Local declarations share the statement family required by statement bodies.
struct VarDecl : cursiv::Extends<Stmt> {
  Specifiers* specifiers;
  vector<InitDeclarator*> declarators;
  Expr* expr;
};

// How a function and a property both begin.
struct Member : cursiv::Extends<Item> {
  string_view access;
  Specifiers* specifiers;
};

struct FunctionDef : cursiv::Extends<Member> {
  UFunctionAnno* ufunction;
  boolean isMixin;
  Declarator* declarator;
  vector<string_view> postSpecifiers;
  CompoundStmt* body;
};

struct PropertyDef : cursiv::Extends<Member> {
  UPropertyAnno* uproperty;
  boolean isDefault;
  vector<MemberDeclarator*> declarators;
  Expr* expr;
};

struct DelegateDecl : cursiv::Extends<Item> {
  boolean isEvent;
  Specifiers* result;
  Declarator* declarator;
};

struct Script : cursiv::Extends<cursiv::AstNode> {
  vector<Item*> items;
};

}  // namespace unrealangelscript::ast
