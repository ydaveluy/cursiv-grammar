// The pike language: its grammar.
#pragma once

#include <charconv>
#include <cstdint>
#include <string_view>

#include "cursiv/grammar/GrammarSpec.hpp"
#include "pike/ast.hpp"

namespace pike {

struct Pike : cursiv::GrammarSpec {
  struct WS : terminal<some(s)> {};

  static constexpr auto Letter = cr<"a-zA-Z_">;
  // `` `foo ``, `` `foo= `` and `` `->foo `` name a getter or a setter; one to
  // three backticks before an operator name its overload, longest first.
  static constexpr auto IdSymbol =
      (lit<"`"> + option(lit<"->">) + some(Letter | d) + option(lit<"=">)) |
      (repeat<1, 3>(lit<"`">) +
       (lit<"->="> | lit<"->"> | lit<"**"> | lit<"*"> | lit<"+="> | lit<"+"> |
        lit<"<<"> | lit<"<="> | lit<"<"> | lit<">>"> | lit<">="> | lit<">"> |
        lit<"=="> | lit<"="> | lit<"!="> | lit<"!"> | lit<"()"> | lit<"[..]"> |
        lit<"[]="> | lit<"[]"> | lit<"/"> | lit<"%"> | lit<"&"> | lit<"|"> |
        lit<"^"> | lit<"~"> | lit<"-">));

  static constexpr auto reserved =
      kw<"if", "else", "for", "foreach", "while", "do", "switch", "case",
         "default", "break", "continue", "return", "catch", "gauge", "sscanf",
         "class", "constant", "inherit", "import", "lambda", "private",
         "public", "protected", "static", "nomask", "inline", "final", "extern",
         "optional", "local", "variant", "int", "float", "string", "void",
         "mixed", "program", "object", "array", "mapping", "multiset",
         "function", "enum", "typedef", "typeof">;
  static constexpr auto IdentifierBody = IdSymbol | (Letter + many(Letter | d));
  struct ID : terminal<!reserved + IdentifierBody> {};
  struct HASHBANG : terminal<lit<"#!"> + many(cr<R"(^\r\n)">)> {};
  struct MEMBER_ID : terminal<IdentifierBody> {};

  struct NUMBER : terminal<(lit<"0"> + cr<"xX"> + some(cr<"0-9a-fA-F">)) |
                           (lit<"0"> + cr<"bB"> + some(cr<"01">)) | some(d)> {};
  static constexpr auto Exponent = cr<"eE"> + option(cr<"+-">) + some(d);
  struct FLOAT : terminal<as<double>(((option(some(d)) + lit<"."> + some(d)) +
                                      option(Exponent)) |
                                     (some(d) + Exponent))> {};
  struct STRING
      : terminal<lit<"\""> + many((lit<"\\"> + any) | cr<R"(^"\\\r\n)">) +
                 lit<"\"">> {};
  struct CHAR
      : terminal<lit<"'"> + some((lit<"\\"> + any) | cr<R"(^'\\\x00)">) +
                 lit<"'">> {};

  struct OBJECTTYPE : terminal<kw<"object">> {};
  struct MAPPINGTYPE : terminal<kw<"mapping">> {};
  struct ARRAYTYPE : terminal<kw<"array">> {};
  struct MULTISETTYPE : terminal<kw<"multiset">> {};
  struct FUNCTIONTYPE : terminal<kw<"function">> {};

  // One terminal per modifier, each denoting its own constant -- `op` holds
  // what it means rather than what it spelled.
  struct PRIVATE : terminal<as<ast::Modifier::Private>(kw<"private">)> {};
  struct PUBLIC : terminal<as<ast::Modifier::Public>(kw<"public">)> {};

  static constexpr auto ModifierWord =
      as<ast::Modifier::Static>(kw<"static">) | ref<PRIVATE> |
      as<ast::Modifier::Nomask>(kw<"nomask">) | ref<PUBLIC> |
      as<ast::Modifier::Protected>(kw<"protected">) |
      as<ast::Modifier::Inline>(kw<"inline">) |
      as<ast::Modifier::Final>(kw<"final">) |
      as<ast::Modifier::Extern>(kw<"extern">) |
      as<ast::Modifier::Optional>(kw<"optional">) |
      as<ast::Modifier::Local>(kw<"local">) |
      as<ast::Modifier::Variant>(kw<"variant">);

  // Assignment operators, longest spelling first per level so `<<=` never
  // lexes as `<<`.

  static constexpr auto AssignOp = as<ast::AssignOp::ShiftLeft>(lit<"<<=">) |
                                   as<ast::AssignOp::ShiftRight>(lit<">>=">) |
                                   as<ast::AssignOp::Add>(lit<"+=">) |
                                   as<ast::AssignOp::Multiply>(lit<"*=">) |
                                   as<ast::AssignOp::Divide>(lit<"/=">) |
                                   as<ast::AssignOp::BitAnd>(lit<"&=">) |
                                   as<ast::AssignOp::BitOr>(lit<"|=">) |
                                   as<ast::AssignOp::BitXor>(lit<"^=">) |
                                   as<ast::AssignOp::Modulo>(lit<"%=">) |
                                   as<ast::AssignOp::Subtract>(lit<"-=">) |
                                   as<ast::AssignOp::Assign>(lit<"=">);

  // Longest spelling first: `||`/`&&` before `|`/`&`, `==`/`!=` before
  // nothing shorter, `<=`/`<<` and `>=`/`>>` before `<`/`>`.
  struct PLUS : terminal<as<ast::BinOp::Add>(lit<"+">)> {};

  // Pike's own precedence table, tightest first.
  static constexpr auto BinaryOpLevels = levels(
      left(as<ast::BinOp::Multiply>(lit<"*">) |
           as<ast::BinOp::Divide>(lit<"/">) | as<ast::BinOp::Modulo>(lit<"%">)),
      left(ref<PLUS> | as<ast::BinOp::Subtract>(lit<"-">)),
      left(as<ast::BinOp::ShiftRight>(lit<">>">) |
           as<ast::BinOp::ShiftLeft>(lit<"<<">)),
      left(as<ast::BinOp::Greater>(lit<">">) |
           as<ast::BinOp::GreaterEqual>(lit<">=">) |
           as<ast::BinOp::Less>(lit<"<">) |
           as<ast::BinOp::LessEqual>(lit<"<=">)),
      left(as<ast::BinOp::Equal>(lit<"==">) |
           as<ast::BinOp::NotEqual>(lit<"!=">)),
      left(as<ast::BinOp::BitAnd>(lit<"&">)),
      left(as<ast::BinOp::BitXor>(lit<"^">)),
      left(as<ast::BinOp::BitOr>(lit<"|">)),
      left(as<ast::BinOp::And>(lit<"&&">)),
      left(as<ast::BinOp::Or>(lit<"||">)));

  struct TypeRule;
  struct Block;
  struct Statement;
  struct DeclAssignment;
  struct Expr2;
  struct Expr3;
  struct Expr4;
  struct Expr5;
  struct Expr6;
  struct Primary;
  struct LValue;
  struct Program;
  struct Definition;
  struct Variables;
  struct Import;
  struct Constant;
  struct LocalFunction;

  // A dotted name, shared by imports, inheritance targets and bare-name
  // expressions.
  struct ConstantIdentifier
      : rule<some(append<&ast::ConstantIdentifier::parts>(ref<ID>), lit<".">)> {
  };

  // Inlined into `TypeRule`'s `FUNCTIONTYPE` branch rather than its own
  // rule: its `append`/`flag` target `FunctionType`, so a separate
  // rule would deduce that class itself and create a second node.
  static constexpr auto FunctionTypeTail =
      lit<"("> +
      many(append<&ast::FunctionType::params>(ref<TypeRule>), lit<",">) +
      option(flag<&ast::FunctionType::variadic>(lit<"...">) | lit<",">) +
      lit<":"> + assign<&ast::FunctionType::returnType>(ref<TypeRule>) +
      lit<")">;

  // The trailing `*`s collapse to one flag, written by every branch itself
  // (`Type::pointer` sits on the base, but a choice inside a further
  // sequence may not create more than once).
  static constexpr auto Stars =
      option(flag<&ast::Type::pointer>(some(lit<"*">)));

  struct TypeBound : rule<option(lit<"-">) + ref<NUMBER>> {};
  static constexpr auto IntRange =
      lit<"("> + option(assign<&ast::SimpleType::lower>(ref<TypeBound>)) +
      flag<&ast::SimpleType::hasRange>(lit<"..">) +
      option(assign<&ast::SimpleType::upper>(ref<TypeBound>)) + lit<")">;

  struct BuiltinType
      : rule<(assign<&ast::SimpleType::kind>(
                  as<ast::SimpleTypeKind::Int>(kw<"int">)) +
              option(IntRange) + Stars) |
             (assign<&ast::SimpleType::kind>(
                  as<ast::SimpleTypeKind::Float>(kw<"float">) |
                  as<ast::SimpleTypeKind::String>(kw<"string">) |
                  as<ast::SimpleTypeKind::Program>(kw<"program">) |
                  as<ast::SimpleTypeKind::Void>(kw<"void">) |
                  as<ast::SimpleTypeKind::Mixed>(kw<"mixed">)) +
              Stars)  //
             | (ref<OBJECTTYPE> +
                option(
                    lit<"("> +
                    assign<&ast::ObjectType::program>(ref<ConstantIdentifier>) +
                    lit<")">) +
                Stars)  //
             | (ref<MAPPINGTYPE> +
                option(
                    lit<"("> + assign<&ast::MappingType::key>(ref<TypeRule>) +
                    lit<":"> + assign<&ast::MappingType::value>(ref<TypeRule>) +
                    lit<")">) +
                Stars)  //
             | (ref<ARRAYTYPE> +
                option(lit<"("> +
                       assign<&ast::ArrayType::element>(ref<TypeRule>) +
                       lit<")">) +
                Stars)  //
             | (ref<MULTISETTYPE> +
                option(lit<"("> +
                       assign<&ast::MultisetType::element>(ref<TypeRule>) +
                       lit<")">) +
                Stars)  //
             | (ref<FUNCTIONTYPE> + option(FunctionTypeTail) + Stars)> {};

  struct NamedType
      : rule<assign<&ast::NamedType::name>(ref<ConstantIdentifier>)> {};
  struct TypeAtom : rule<ref<BuiltinType> | ref<NamedType>> {};
  struct TypeUnion : terminal<lit<"|">> {};
  static constexpr auto TypeUnionTail = many(nest<&ast::UnionType::left>(
      ref<TypeUnion> + assign<&ast::UnionType::right>(ref<TypeAtom>)));
  struct TypeRule : rule<ref<TypeAtom> + TypeUnionTail> {};
  // Native casts use `type`, which must begin with a builtin type. Named
  // full types belong in declarations, not in `(E)value` or `(x)+1` casts.
  struct CastType : rule<ref<BuiltinType> + TypeUnionTail> {};

  struct Argument : rule<assign<&ast::Argument::type>(ref<TypeRule>) +
                         option(flag<&ast::Argument::variadic>(lit<"...">)) +
                         option(assign<&ast::Argument::name>(ref<ID>))> {};
  // The last comma needs no parameter before it: `void f(,) {}`.
  template <auto Params>
  static constexpr auto Parameters =
      lit<"("> + many(append<Params>(ref<Argument>), lit<",">) +
      option(lit<",">) + lit<")">;

  struct ArgItem : rule<option(flag<&ast::ArgItem::splice>(lit<"@">)) +
                        assign<&ast::ArgItem::value>(ref<Expr2>)> {};

  // Always a `CommaExpr`, even for one item, so every caller reads one
  // uniform class.
  struct PlainExpression
      : rule<some(append<&ast::CommaExpr::items>(ref<Expr2>), lit<",">)> {};
  // An item may declare a variable, as in `if (int x = f())`.
  struct Expression : rule<some(append<&ast::CommaExpr::items>(
                                    ref<DeclAssignment> | ref<Expr2>),
                                lit<",">)> {};

  struct DeclaredName : rule<assign<&ast::DeclLValue::type>(ref<TypeRule>) +
                             assign<&ast::DeclLValue::name>(ref<ID>)> {};
  struct AssignTarget
      : rule<(kw<"lambda"> + assign<&ast::LambdaLValue::target>(ref<Expr6>))  //
             | assign<&ast::TargetLValue::target>(ref<Expr6>)> {};
  // `...`, `... x` or `int... x`: what is left of an array pattern.
  struct RestName : rule<assign<&ast::DeclLValue::type>(ref<TypeRule>) +
                         lit<"..."> + assign<&ast::DeclLValue::name>(ref<ID>)> {
  };
  struct RestLValue
      : rule<assign<&ast::RestLValue::target>(ref<RestName>) |
             (lit<"..."> +
              option(assign<&ast::RestLValue::target>(ref<LValue>)))> {};
  // `[a, int b]`, which takes an array apart.
  struct ArrayPattern
      : rule<lit<"["> +
             many(append<&ast::ArrayLValue::items>(ref<LValue>) + lit<",">) +
             append<&ast::ArrayLValue::items>(ref<LValue> | ref<RestLValue>) +
             lit<"]">> {};
  struct LValue
      : rule<ref<DeclaredName> | ref<AssignTarget> | ref<ArrayPattern>> {};

  struct DeclAssignment
      : rule<assign<&ast::Assignment::lvalue>(ref<DeclaredName>) +
             assign<&ast::Assignment::op>(AssignOp) +
             assign<&ast::Assignment::right>(ref<Expr2>)> {};

  // Right recursion: zero or more `lvalue op` pairs before a final Expr3.
  struct Expr2 : rule<(assign<&ast::Assignment::lvalue>(ref<AssignTarget> |
                                                        ref<ArrayPattern>) +
                       assign<&ast::Assignment::op>(AssignOp) +
                       assign<&ast::Assignment::right>(ref<Expr2>))  //
                      | ref<Expr3>> {};

  struct Expr3 : rule<(assign<&ast::Ternary::cond>(ref<Expr4>) + lit<"?"> +
                       assign<&ast::Ternary::then>(ref<Expr3>) + lit<":"> +
                       assign<&ast::Ternary::else_>(ref<Expr3>))  //
                      | ref<Expr4>> {};

  struct Expr4 : infix<Expr5, ast::BinaryExpr, BinaryOpLevels> {};

  struct Expr5
      : rule<(lit<"("> + assign<&ast::CastExpr::type>(ref<CastType>) +
              lit<")"> + assign<&ast::CastExpr::operand>(ref<Expr5>))  //
             | (assign<&ast::UnaryExpr::op>(lit<"--"> | lit<"++">) +
                assign<&ast::UnaryExpr::operand>(ref<Expr6>))  //
             | (assign<&ast::UnaryExpr::op>(lit<"~"> | lit<"-"> | lit<"!">) +
                assign<&ast::UnaryExpr::operand>(ref<Expr5>))  //
             | (ref<Expr6> +
                option(nest<&ast::UnaryExpr::operand>(
                    assign<&ast::UnaryExpr::op>(lit<"--"> | lit<"++">))))> {};

  struct Expr6
      : rule<ref<Primary> +
             many(nest<&ast::CallExpr::callee>(
                      lit<"("> +
                      many(append<&ast::CallExpr::args>(ref<ArgItem>), lit<",">,
                           trailing) +
                      lit<")"> +
                      option(assign<&ast::CallExpr::block>(ref<Block>)))  //
                  | nest<&ast::MemberExpr::object>(
                        lit<"->"> +
                        assign<&ast::MemberExpr::field>(ref<MEMBER_ID>))  //
                  | nest<&ast::IndexExpr::object>(
                        lit<"["> +
                        ((assign<&ast::IndexExpr::index>(ref<Expression>) +
                          option(flag<&ast::IndexExpr::range>(lit<"..">) +
                                 option(assign<&ast::IndexExpr::rangeEnd>(
                                     ref<Expression>)))) |
                         (flag<&ast::IndexExpr::range>(lit<"..">) +
                          option(assign<&ast::IndexExpr::rangeEnd>(
                              ref<Expression>)))) +
                        lit<"]">))> {};

  struct Catch
      : rule<kw<"catch"> + (assign<&ast::CatchExpr::body>(
                                lit<"("> + ref<Expression> + lit<")">)  //
                            | assign<&ast::CatchExpr::body>(ref<Block>))> {};

  struct Gauge
      : rule<kw<"gauge"> + (assign<&ast::GaugeExpr::body>(
                                lit<"("> + ref<Expression> + lit<")">)  //
                            | assign<&ast::GaugeExpr::body>(ref<Block>))> {};

  struct Sscanf
      : rule<kw<"sscanf"> + lit<"("> +
             assign<&ast::SscanfExpr::input>(ref<Expr2>) + lit<","> +
             assign<&ast::SscanfExpr::format>(ref<Expr2>) +
             many(lit<","> + append<&ast::SscanfExpr::targets>(ref<LValue>)) +
             lit<")">> {};

  struct Lambda : rule<kw<"lambda"> + Parameters<&ast::LambdaExpr::args> +
                       assign<&ast::LambdaExpr::body>(ref<Block>)> {};

  template <auto Params, auto Present>
  static constexpr auto ConstructorParams =
      option(flag<Present>(Parameters<Params>));

  // `class_implementation: 'class' identifier? '{' program '}'`, reachable
  // only as an expression (never from `definition`; see ast.hpp).
  struct ClassImplementation
      : rule<kw<"class"> + option(assign<&ast::ClassExpr::name>(ref<ID>)) +
             ConstructorParams<&ast::ClassExpr::constructorParams,
                               &ast::ClassExpr::hasConstructorParams> +
             lit<"{"> + assign<&ast::ClassExpr::body>(ref<Program>) +
             lit<"}">> {};

  struct EnumEntry
      : rule<assign<&ast::EnumEntry::name>(ref<ID>) +
             option(lit<"="> + assign<&ast::EnumEntry::value>(ref<Expr2>))> {};
  struct EnumExpression
      : rule<kw<"enum"> + option(assign<&ast::EnumExpr::name>(ref<ID>)) +
             lit<"{"> +
             some(option(append<&ast::EnumExpr::entries>(ref<EnumEntry>)),
                  lit<",">) +
             lit<"}">> {};

  struct MapEntry
      : rule<assign<&ast::MapEntry::key>(ref<Expression>) + lit<":"> +
             assign<&ast::MapEntry::value>(ref<Expression>)> {};

  // `([` is two tokens: `([a] = x)` opens a parenthesis and a pattern.
  struct Mapping : rule<lit<"("> + lit<"["> +
                        many(append<&ast::MappingLit::entries>(ref<MapEntry>),
                             lit<",">, trailing) +
                        lit<"]"> + lit<")">> {};

  struct Multiset : rule<lit<"(<"> +
                         many(append<&ast::MultisetLit::items>(ref<ArgItem>),
                              lit<",">, trailing) +
                         lit<">)">> {};

  struct Array : rule<lit<"({"> +
                      many(append<&ast::ArrayLit::items>(ref<ArgItem>),
                           lit<",">, trailing) +
                      lit<"})">> {};

  struct Paren
      : rule<lit<"("> + assign<&ast::ParenExpr::inner>(ref<Expression>) +
             lit<")">> {};

  struct StringLiteral
      : rule<some(append<&ast::StringLit::pieces>(ref<STRING>))> {};

  struct Primary
      : rule<ref<StringLiteral> | assign<&ast::CharLit::text>(ref<CHAR>)  //
             | assign<&ast::NumberLit::value>(ref<NUMBER>)                //
             | assign<&ast::FloatLit::value>(ref<FLOAT>)                  //
             | ref<Catch>                                                 //
             | ref<Gauge>                                                 //
             | ref<Sscanf>                                                //
             | ref<Lambda>                                                //
             | ref<ClassImplementation>                                   //
             | ref<EnumExpression>                                        //
             | ref<ConstantIdentifier>                                    //
             | ref<Mapping>                                               //
             | ref<Multiset>                                              //
             | ref<Array>                                                 //
             | ref<Paren>> {};

  struct Block
      : rule<lit<"{"> + many(append<&ast::Block::statements>(ref<Statement>)) +
             lit<"}">> {};

  struct If
      : rule<kw<"if"> + lit<"("> + assign<&ast::If::cond>(ref<Expression>) +
             lit<")"> + assign<&ast::If::then>(ref<Statement>) +
             option(commit(kw<"else">,
                           assign<&ast::If::else_>(ref<Statement>)))> {};

  struct While : rule<kw<"while"> + lit<"("> +
                      assign<&ast::While::cond>(ref<Expression>) + lit<")"> +
                      assign<&ast::While::body>(ref<Statement>)> {};

  struct DoWhile : rule<kw<"do"> + assign<&ast::DoWhile::body>(ref<Statement>) +
                        kw<"while"> + lit<"("> +
                        assign<&ast::DoWhile::cond>(ref<Expression>) +
                        lit<")"> + lit<";">> {};

  struct For
      : rule<kw<"for"> + lit<"("> +
             option(assign<&ast::For::init>(ref<Expression>)) + lit<";"> +
             option(assign<&ast::For::cond>(ref<Expression>)) + lit<";"> +
             option(assign<&ast::For::step>(ref<Expression>)) + lit<")"> +
             assign<&ast::For::body>(ref<Statement>)> {};

  struct Switch : rule<kw<"switch"> + lit<"("> +
                       assign<&ast::Switch::value>(ref<Expression>) + lit<")"> +
                       assign<&ast::Switch::body>(ref<Block>)> {};

  struct Case
      : rule<kw<"case"> + assign<&ast::Case::value>(ref<Expression>) +
             option(lit<".."> + assign<&ast::Case::rangeEnd>(ref<Expression>)) +
             lit<":">> {};

  struct Default : rule<create<ast::Default> + kw<"default"> + lit<":">> {};

  struct Foreach
      : rule<kw<"foreach"> + lit<"("> +
             assign<&ast::Foreach::collection>(ref<Expr2>) +
             ((lit<","> + assign<&ast::Foreach::variable>(ref<LValue>)) |
              (lit<";"> + option(assign<&ast::Foreach::key>(ref<LValue>)) +
               lit<";"> +
               option(assign<&ast::Foreach::variable>(ref<LValue>)))) +
             lit<")"> + assign<&ast::Foreach::body>(ref<Statement>)> {};

  struct Break : rule<create<ast::Break> + kw<"break"> + lit<";">> {};
  struct Continue : rule<create<ast::Continue> + kw<"continue"> + lit<";">> {};

  struct Return
      : rule<kw<"return"> +
             option(assign<&ast::Return::value>(ref<Expression>)) + lit<";">> {
  };

  struct LocalDeclaration : rule<assign<&ast::LocalDeclaration::declaration>(
                                ref<Variables> | ref<Import> | ref<Constant> |
                                ref<LocalFunction>)> {};

  struct Statement
      : rule<ref<LocalDeclaration> |
             (assign<&ast::ExprStatement::expr>(ref<PlainExpression>) +
              lit<";">)       //
             | ref<If>        //
             | ref<While>     //
             | ref<DoWhile>   //
             | ref<For>       //
             | ref<Switch>    //
             | ref<Case>      //
             | ref<Default>   //
             | ref<Block>     //
             | ref<Return>    //
             | ref<Foreach>   //
             | ref<Break>     //
             | ref<Continue>  //
             | (create<ast::EmptyStatement> + lit<";">)> {};

  struct Import
      : rule<many(append<&ast::Definition::modifiers>(ModifierWord)) +
             kw<"import"> +
             assign<&ast::Import::path>(ref<ConstantIdentifier>) + lit<";">> {};

  struct Inheritance
      : rule<many(append<&ast::Definition::modifiers>(ModifierWord)) +
             kw<"inherit"> +
             assign<&ast::Inheritance::program>(ref<ConstantIdentifier> |
                                                ref<StringLiteral>) +
             option(lit<":"> + assign<&ast::Inheritance::alias>(ref<ID>)) +
             lit<";">> {};

  static constexpr auto FunctionTail =
      assign<&ast::Function::returnType>(ref<TypeRule>) +
      assign<&ast::Function::name>(ref<ID>) + Parameters<&ast::Function::args> +
      (create<ast::FunctionDeclaration>(lit<";">) |
       create<ast::FunctionDefinition>(
           assign<&ast::FunctionDefinition::body>(ref<Block>)));
  struct Function
      : rule<many(append<&ast::Definition::modifiers>(ModifierWord)) +
             FunctionTail> {};
  // Among statements, a function takes no modifier.
  struct LocalFunction : rule<FunctionTail> {};

  struct VariableDecl
      : rule<option(flag<&ast::VariableDecl::pointer>(some(lit<"*">))) +
             assign<&ast::VariableDecl::name>(ref<ID>) +
             option(lit<"="> + assign<&ast::VariableDecl::init>(ref<Expr2>))> {
  };

  struct Variables
      : rule<many(append<&ast::Definition::modifiers>(ModifierWord)) +
             assign<&ast::Variables::type>(ref<TypeRule>) +
             some(append<&ast::Variables::names>(ref<VariableDecl>), lit<",">) +
             lit<";">> {};

  struct ConstantDecl
      : rule<assign<&ast::ConstantDecl::name>(ref<ID>) + lit<"="> +
             assign<&ast::ConstantDecl::value>(ref<Expr2>)> {};

  struct Constant
      : rule<many(append<&ast::Definition::modifiers>(ModifierWord)) +
             kw<"constant"> +
             some(append<&ast::Constant::names>(ref<ConstantDecl>), lit<",">) +
             lit<";">> {};

  struct Typedef
      : rule<many(append<&ast::Definition::modifiers>(ModifierWord)) +
             kw<"typedef"> + assign<&ast::Typedef::type>(ref<TypeRule>) +
             assign<&ast::Typedef::name>(ref<ID>) + lit<";">> {};

  struct EnumDefinition
      : rule<many(append<&ast::Definition::modifiers>(ModifierWord)) +
             assign<&ast::EnumDefinition::value>(ref<EnumExpression>)> {};

  struct ClassDef
      : rule<many(append<&ast::Definition::modifiers>(ModifierWord)) +
             kw<"class"> + option(assign<&ast::ClassDef::name>(ref<ID>)) +
             ConstructorParams<&ast::ClassDef::constructorParams,
                               &ast::ClassDef::hasConstructorParams> +
             lit<"{"> + assign<&ast::ClassDef::body>(ref<Program>) + lit<"}"> +
             option(lit<";">)> {};

  struct Definition
      : rule<ref<Import>         //
             | ref<Inheritance>  //
             | ref<Function>     //
             | ref<Variables>    //
             | ref<Constant>     //
             | ref<ClassDef> | ref<Typedef> | ref<EnumDefinition>> {};

  static constexpr auto Definitions =
      many(lit<";"> | append<&ast::Program::definitions>(ref<Definition>));
  struct Program : rule<Definitions> {};
  // A file, which a script opens with its `#!` line.
  struct Script : rule<option(assign<&ast::Program::hashbang>(ref<HASHBANG>)) +
                       Definitions> {};

  using entry = Script;
  struct LINE_COMMENT : terminal<lit<"//"> + many(cr<R"(^\r\n)">)> {};
  struct BLOCK_COMMENT : terminal<through(lit<"/*">, lit<"*/">)> {};
  using ignored = WS;
  using hidden = list<LINE_COMMENT, BLOCK_COMMENT>;
};

}  // namespace pike
