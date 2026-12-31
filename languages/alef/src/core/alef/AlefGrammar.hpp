// The alef language: its grammar.
#pragma once

#include "alef/ast.hpp"
#include "cursiv/grammar/GrammarSpec.hpp"

namespace alef {

struct Alef : cursiv::GrammarSpec {
  struct WS : terminal<some(s)> {};
  struct SL_COMMENT : terminal<lit<"//"> + many(cr<R"(^\r\n)">)> {};
  struct ML_COMMENT : terminal<through(lit<"/*">, lit<"*/">)> {};

  // A preprocessor line is skipped whole, not run. A trailing `\` splices the
  // next line into it.
  static constexpr auto LineSplice = lit<"\\"> + option(lit<"\r">) + lit<"\n">;
  struct Directive : terminal<lit<"#"> + many(LineSplice | cr<R"(^\n)">)> {};

  struct ID : terminal<cr<"a-zA-Z_"> + many(w)> {};

  static constexpr auto Escape = lit<"\\"> + any;
  struct STRING_CONST
      : terminal<lit<"\""> + many(Escape | cr<R"(^"\\\r\n)">) + lit<"\"">> {};
  struct CONSTANT
      : terminal<lit<"'"> + many(Escape | cr<R"(^'\\\r\n)">) + lit<"'">> {};
  static constexpr auto Exponent = cr<"eE"> + option(cr<"+-">) + some(d);
  struct ARITHMETIC_CONST
      : terminal<(lit<"0"> + cr<"xX"> + some(cr<"0-9a-fA-F">)) |
                 (some(d) + option(lit<"."> + many(d)) + option(Exponent)) |
                 (lit<"."> + some(d) + option(Exponent))> {};

  static constexpr auto SClassKw = kw<"extern", "intern", "private">;

  struct TypeCast;
  struct TName;
  struct NamedType;
  struct Arg;
  struct ArgListItem;
  struct RestArg;
  struct ArgList;
  struct ZElist;
  struct InitItem;
  struct Statement;
  struct Block;
  struct CaseBody;
  struct TypeCaseBody;
  struct Expr;
  struct CastExpr;
  struct Decl;

  struct Pointer : rule<create<ast::Pointer>(lit<"*">)> {};

  struct ArraySuffix
      : rule<lit<"["> + option(assign<&ast::ArraySuffix::size>(ref<Expr>)) +
             lit<"]">> {};

  // The two plain forms share `many(pointers)` (0 stars = the bare form);
  // the two parenthesised forms are a function-pointer declarator.
  struct Declarator
      : rule<(many(append<&ast::Declarator::pointers>(ref<Pointer>)) +
              assign<&ast::Declarator::name>(ref<ID>) +
              many(append<&ast::Declarator::dims>(ref<ArraySuffix>)))  //
             | (many(append<&ast::Declarator::pointers>(ref<Pointer>)) +
                flag<&ast::Declarator::isFuncPtr>(lit<"(">) +
                some(append<&ast::Declarator::innerPointers>(ref<Pointer>)) +
                assign<&ast::Declarator::name>(ref<ID>) +
                many(append<&ast::Declarator::dims>(ref<ArraySuffix>)) +
                lit<")"> + lit<"("> +
                option(assign<&ast::Declarator::funcPtrParams>(ref<ArgList>)) +
                lit<")">)> {};

  // `lint`/`ulint` join their five siblings here -- lexed, but otherwise
  // unreachable from any parser rule.
  struct Xtname
      : rule<assign<&ast::PrimType::keyword>(
                 kw<"int", "uint", "sint", "usint", "byte", "float", "void",
                    "lint", "ulint">)  //
             | (assign<&ast::ArrayOfType::name>(ref<ID>) + lit<"["> +
                some(append<&ast::ArrayOfType::args>(ref<TypeCast>),
                     lit<",">) +
                lit<"]">)  //
             | (kw<"chan"> + lit<"("> +
                some(append<&ast::ChanType::args>(ref<TypeCast>),
                     lit<",">) +
                lit<")"> +
                option(lit<"["> + assign<&ast::ChanType::bufSize>(ref<Expr>) +
                       lit<"]">))  //
             | assign<&ast::NamedType::name>(ref<ID>)> {};

  struct NamedType : rule<assign<&ast::NamedType::name>(ref<ID>)> {};

  struct TypeCast
      : rule<(assign<&ast::TypeCast::type>(ref<Xtname>) +
              many(append<&ast::TypeCast::pointers>(ref<Pointer>)))  //
             | (assign<&ast::TypeCast::type>(ref<Xtname>) +
                flag<&ast::TypeCast::isFuncType>(lit<"(">) +
                some(append<&ast::TypeCast::innerPointers>(ref<Pointer>)) +
                lit<")"> + lit<"("> +
                option(assign<&ast::TypeCast::params>(ref<ArgList>)) +
                lit<")">)  //
             | (kw<"tuple"> + assign<&ast::TypeCast::tuple>(ref<TName>))> {};

  struct TName
      : rule<(option(assign<&ast::TName::sclass>(SClassKw)) +
              assign<&ast::TName::type>(ref<Xtname>))  //
             | (option(assign<&ast::TName::sclass>(SClassKw)) +
                flag<&ast::TName::tupleKeyword>(kw<"tuple">) + lit<"("> +
                some(append<&ast::TName::tupleTypes>(ref<TypeCast>),
                     lit<",">) +
                lit<")">)  //
             | (option(assign<&ast::TName::sclass>(SClassKw)) + lit<"("> +
                some(append<&ast::TName::tupleTypes>(ref<TypeCast>), lit<",">) +
                lit<")">)> {};

  struct ArgList
      : rule<(many(append<&ast::ArgList::params>(ref<ArgListItem>) + lit<",">) +
              append<&ast::ArgList::params>(ref<Arg>)) |
             append<&ast::ArgList::params>(ref<RestArg>)> {};

  // `*Type` or `.Type`, which may also be the only parameter.
  struct RestArg : rule<(flag<&ast::Arg::isRestStar>(lit<"*">) +
                         assign<&ast::Arg::type>(ref<Xtname>))  //
                        | (flag<&ast::Arg::isRestDot>(lit<".">) +
                           assign<&ast::Arg::type>(ref<Xtname>))> {};

  struct ArgListItem : rule<ref<Arg> | ref<RestArg>> {};

  struct Arg
      : rule<(assign<&ast::Arg::type>(ref<Xtname>) +
              many(append<&ast::Arg::pointers>(ref<Pointer>)) +
              many(append<&ast::Arg::dims>(ref<ArraySuffix>)))  //
             | (assign<&ast::Arg::type>(ref<Xtname>) +
                many(append<&ast::Arg::pointers>(ref<Pointer>)) +
                flag<&ast::Arg::isFuncPtr>(lit<"(">) +
                some(append<&ast::Arg::innerPointers>(ref<Pointer>)) +
                lit<")"> + lit<"("> +
                option(assign<&ast::Arg::funcPtrParams>(ref<ArgList>)) +
                lit<")">)                                                //
             | (kw<"tuple"> + assign<&ast::Arg::tupleType>(ref<TName>))  //
             | (kw<"tuple"> + assign<&ast::Arg::tupleType>(ref<TName>) +
                flag<&ast::Arg::isFuncPtr>(lit<"(">) +
                some(append<&ast::Arg::innerPointers>(ref<Pointer>)) +
                lit<")"> + lit<"("> +
                option(assign<&ast::Arg::funcPtrParams>(ref<ArgList>)) +
                lit<")">)  //
             | (kw<"tuple"> + assign<&ast::Arg::tupleType>(ref<TName>) +
                assign<&ast::Arg::declarator>(ref<Declarator>))  //
             | (assign<&ast::Arg::type>(ref<Xtname>) +
                assign<&ast::Arg::declarator>(ref<Declarator>))  //
             | flag<&ast::Arg::isVariadic>(lit<"...">)> {};

  struct VarInit
      : rule<assign<&ast::VarInit::declarator>(ref<Declarator>) +
             option(lit<"="> + assign<&ast::VarInit::init>(ref<ZElist>))> {};

  // Empty initializer positions are real items. Each repeated tail also
  // consumes a comma, so even an empty item's position is retained.
  struct ZElist
      : rule<some(append<&ast::InitList::items>(ref<InitItem>), lit<",">)> {};

  struct InitItem
      : rule<(lit<"["> + assign<&ast::InitItem::index>(ref<Expr>) + lit<"]"> +
              lit<"{"> + assign<&ast::InitItem::braced>(ref<ZElist>) +
              lit<"}">)  //
             | (lit<"["> + assign<&ast::InitItem::index>(ref<Expr>) + lit<"]"> +
                assign<&ast::InitItem::indexedValue>(ref<Expr>))  //
             | (lit<"."> + assign<&ast::InitItem::field>(ref<ID>) +
                assign<&ast::InitItem::fieldValue>(ref<Expr>))  //
             | (lit<"{"> + assign<&ast::InitItem::braced>(ref<ZElist>) +
                lit<"}">)  //
             | assign<&ast::InitItem::value>(ref<Expr>) |
             create<ast::InitItem>> {};

  struct AutoDecl
      : rule<(assign<&ast::AutoDecl::type>(ref<Xtname>) +
              many(append<&ast::AutoDecl::vars>(ref<VarInit>),
                   lit<",">) +
              lit<";">)  //
             | (kw<"tuple"> + assign<&ast::AutoDecl::tupleType>(ref<TName>) +
                many(append<&ast::AutoDecl::vars>(ref<VarInit>), lit<",">) +
                lit<";">)> {};

  // -- expressions --

  struct Tcomp;
  struct BracedTuple
      : rule<flag<&ast::TupleExpr::braced>(lit<"{">) +
             many(append<&ast::TupleExpr::items>(ref<Tcomp>), lit<",">) +
             lit<"}">> {};
  struct Tcomp : rule<ref<Expr> | ref<BracedTuple>> {};

  struct TupleParen
      : rule<lit<"("> +
             some(append<&ast::TupleExpr::items>(ref<Tcomp>), lit<",">) +
             lit<")">> {};

  struct SizeofTypeExpr
      : rule<kw<"sizeof"> + lit<"("> +
             assign<&ast::SizeofTypeExpr::type>(ref<TypeCast>) + lit<")">> {};

  struct QualifiedRef
      : rule<lit<"."> + assign<&ast::QualifiedRef::scope>(ref<ID>) + lit<"."> +
             assign<&ast::QualifiedRef::field>(ref<ID>)> {};

  struct EllipsisExpr : rule<create<ast::EllipsisExpr>(lit<"...">)> {};
  struct NilExpr : rule<create<ast::NilExpr>(kw<"nil">)> {};
  struct Ident : rule<assign<&ast::Ident::name>(ref<ID>)> {};
  struct NumberLit
      : rule<assign<&ast::NumberLit::text>(ref<ARITHMETIC_CONST>)> {};
  struct CharLit : rule<assign<&ast::CharLit::text>(ref<CONSTANT>)> {};
  struct StringLit : rule<assign<&ast::StringLit::text>(ref<STRING_CONST>)> {};
  struct DollarString
      : rule<flag<&ast::StringLit::dollar>(lit<"$">) + gap::none +
             assign<&ast::StringLit::text>(ref<STRING_CONST>)> {};

  struct Primary : rule<ref<TupleParen>        //
                        | ref<SizeofTypeExpr>  //
                        | ref<QualifiedRef>    //
                        | ref<EllipsisExpr>    //
                        | ref<NilExpr>         //
                        | ref<NumberLit>       //
                        | ref<CharLit>         //
                        | ref<DollarString>    //
                        | ref<StringLit>       //
                        | ref<Ident>> {};

  struct Term
      : rule<ref<Primary> +
             many(nest<&ast::CallExpr::callee>(
                      lit<"("> +
                      many(append<&ast::CallExpr::args>(ref<Expr>),
                           lit<",">) +
                      lit<")">)  //
                  | nest<&ast::IndexExpr::array>(
                        lit<"["> + assign<&ast::IndexExpr::index>(ref<Expr>) +
                        lit<"]">)  //
                  | nest<&ast::MemberExpr::object>(
                        flag<&ast::MemberExpr::arrow>(lit<"->">) +
                        assign<&ast::MemberExpr::field>(ref<ID>))  //
                  | nest<&ast::MemberExpr::object>(
                        lit<"."> + assign<&ast::MemberExpr::field>(ref<ID>))  //
                  | nest<&ast::PostfixExpr::operand>(
                        assign<&ast::PostfixExpr::op>(lit<"--"> | lit<"++"> |
                                                      lit<"?">)))> {};

  struct MonExpr : rule<ref<Term>  //
                        | (assign<&ast::PrefixExpr::op>(lit<"*"> | lit<"&"> |
                                                        lit<"+"> | lit<"-">) +
                           assign<&ast::PrefixExpr::operand>(ref<CastExpr>))  //
                        | (assign<&ast::PrefixExpr::op>(lit<"--"> | lit<"++">) +
                           assign<&ast::PrefixExpr::operand>(ref<CastExpr>))  //
                        | (assign<&ast::PrefixExpr::op>(kw<"zerox">) +
                           assign<&ast::PrefixExpr::operand>(ref<CastExpr>))  //
                        | (assign<&ast::PrefixExpr::op>(lit<"!"> | lit<"~">) +
                           assign<&ast::PrefixExpr::operand>(ref<CastExpr>))  //
                        | (kw<"sizeof"> +
                           assign<&ast::SizeofExpr::operand>(ref<MonExpr>))  //
                        | (assign<&ast::PrefixExpr::op>(lit<"<-">) +
                           assign<&ast::PrefixExpr::operand>(ref<CastExpr>))  //
                        | (assign<&ast::PrefixExpr::op>(lit<"?">) +
                           assign<&ast::PrefixExpr::operand>(ref<CastExpr>))> {
  };

  struct CastExpr
      : rule<(lit<"("> + assign<&ast::CastExpr::type>(ref<TypeCast>) +
              lit<")"> + assign<&ast::CastExpr::operand>(ref<CastExpr>))  //
             | (lit<"("> + flag<&ast::CastExpr::isAlloc>(kw<"alloc">) +
                assign<&ast::CastExpr::type>(ref<TypeCast>) + lit<")"> +
                assign<&ast::CastExpr::operand>(ref<CastExpr>))  //
             | ref<MonExpr>> {};

  static constexpr auto OpMul =
      lit<"*", !lit<"=">> | lit<"/", !lit<"=">> | lit<"%", !lit<"=">>;
  static constexpr auto OpAdd = lit<"+", !lit<"=">> | lit<"-", !lit<"=">>;
  static constexpr auto OpShift = lit<"<<", !lit<"=">> | lit<">>", !lit<"=">>;
  static constexpr auto OpIterate = lit<"::">;
  static constexpr auto OpRel =
      lit<"<="> | lit<">="> | lit<"<", !cr<"<=">> | lit<">", !cr<">=">>;
  static constexpr auto OpEq = lit<"=="> | lit<"!=">;
  static constexpr auto OpBitAnd = lit<"&", !cr<"&=">>;
  static constexpr auto OpBitXor = lit<"^", !lit<"=">>;
  static constexpr auto OpBitOr = lit<"|", !cr<"|=">>;
  static constexpr auto OpLogAnd = lit<"&&">;
  static constexpr auto OpLogOr = lit<"||">;
  // The receive-assign operator is glued to one spelling: two separately
  // tokenized characters, `<-` then `=`, would let whitespace between them
  // (`a <- = b`) lex too, which no real Alef source writes.
  static constexpr auto OpAssign =
      lit<"=", !lit<"=">> | lit<":="> | lit<"<-="> | lit<"+="> | lit<"-="> |
      lit<"*="> | lit<"/="> | lit<"%="> | lit<">>="> | lit<"<<="> | lit<"&="> |
      lit<"|="> | lit<"^=">;

  // Alef's binary operators tier like a C family language: multiplicative,
  // additive, shift, the bounded-iteration `::`, relational, equality,
  // bitwise and/xor/or, logical and/or, then the thirteen assignment forms
  // lowest and right-associative.
  struct Expr : infix<CastExpr, ast::BinaryExpr,
                      levels(left(OpMul), left(OpAdd), left(OpShift),
                             right(OpIterate), left(OpRel), left(OpEq),
                             left(OpBitAnd), left(OpBitXor), left(OpBitOr),
                             left(OpLogAnd), left(OpLogOr), right(OpAssign))> {
  };

  // -- statements --

  struct ExprStmt
      : rule<option(assign<&ast::ExprStmt::value>(ref<Expr>)) + lit<";">> {};

  struct CheckStmt
      : rule<kw<"check"> + assign<&ast::CheckStmt::cond>(ref<Expr>) +
             option(lit<","> +
                    assign<&ast::CheckStmt::info>(ref<STRING_CONST>)) +
             lit<";">> {};

  struct AllocStmt
      : rule<kw<"alloc"> +
             some(append<&ast::AllocStmt::targets>(ref<Expr>), lit<",">) +
             lit<";">> {};
  struct UnallocStmt
      : rule<kw<"unalloc"> +
             some(append<&ast::UnallocStmt::targets>(ref<Expr>), lit<",">) +
             lit<";">> {};

  struct RescueStmt
      : rule<(kw<"rescue"> + assign<&ast::RescueStmt::body>(ref<Statement>))  //
             | (kw<"rescue"> + assign<&ast::RescueStmt::name>(ref<ID>) +
                assign<&ast::RescueStmt::namedBlock>(ref<Block>))> {};

  struct RaiseStmt
      : rule<kw<"raise"> + option(assign<&ast::RaiseStmt::label>(ref<ID>)) +
             lit<";">> {};

  struct GotoStmt
      : rule<kw<"goto"> + assign<&ast::GotoStmt::target>(ref<ID>) + lit<";">> {
  };

  struct ProcStmt
      : rule<kw<"proc"> +
             some(append<&ast::ProcStmt::args>(ref<Expr>), lit<",">) +
             lit<";">> {};
  struct TaskStmt
      : rule<kw<"task"> +
             some(append<&ast::TaskStmt::args>(ref<Expr>), lit<",">) +
             lit<";">> {};

  struct BecomeStmt
      : rule<kw<"become"> + assign<&ast::BecomeStmt::value>(ref<Expr>) +
             lit<";">> {};

  struct AltStmt
      : rule<kw<"alt"> + assign<&ast::AltStmt::body>(ref<CaseBody>)> {};

  struct ReturnStmt
      : rule<kw<"return"> + option(assign<&ast::ReturnStmt::value>(ref<Expr>)) +
             lit<";">> {};

  struct ForStmt
      : rule<kw<"for"> + lit<"("> +
             option(assign<&ast::ForStmt::init>(ref<Expr>)) + lit<";"> +
             option(assign<&ast::ForStmt::cond>(ref<Expr>)) + lit<";"> +
             option(assign<&ast::ForStmt::step>(ref<Expr>)) + lit<")"> +
             assign<&ast::ForStmt::body>(ref<Statement>)> {};

  struct WhileStmt
      : rule<kw<"while"> + lit<"("> + assign<&ast::WhileStmt::cond>(ref<Expr>) +
             lit<")"> + assign<&ast::WhileStmt::body>(ref<Statement>)> {};

  struct DoStmt : rule<kw<"do"> + assign<&ast::DoStmt::body>(ref<Statement>) +
                       kw<"while"> + lit<"("> +
                       assign<&ast::DoStmt::cond>(ref<Expr>) + lit<")">> {};

  struct IfStmt
      : rule<kw<"if"> + lit<"("> + assign<&ast::IfStmt::cond>(ref<Expr>) +
             lit<")"> + assign<&ast::IfStmt::thenBranch>(ref<Statement>) +
             option(commit(kw<"else">,
                           assign<&ast::IfStmt::elseBranch>(ref<Statement>)))> {
  };

  struct ParStmt : rule<kw<"par"> + assign<&ast::ParStmt::body>(ref<Block>)> {};

  struct SwitchStmt
      : rule<kw<"switch"> + assign<&ast::SwitchStmt::value>(ref<Expr>) +
             assign<&ast::SwitchStmt::body>(ref<CaseBody>)> {};

  struct TypeofStmt
      : rule<kw<"typeof"> + assign<&ast::TypeofStmt::value>(ref<Expr>) +
             assign<&ast::TypeofStmt::body>(ref<TypeCaseBody>)> {};

  struct ContinueStmt : rule<kw<"continue"> +
                             option(assign<&ast::ContinueStmt::level>(
                                 ref<ARITHMETIC_CONST> | ref<CONSTANT>)) +
                             lit<";">> {};
  struct BreakStmt : rule<kw<"break"> +
                          option(assign<&ast::BreakStmt::level>(
                              ref<ARITHMETIC_CONST> | ref<CONSTANT>)) +
                          lit<";">> {};

  struct NlStmnt : rule<ref<ExprStmt>        //
                        | ref<Block>         //
                        | ref<CheckStmt>     //
                        | ref<AllocStmt>     //
                        | ref<UnallocStmt>   //
                        | ref<RescueStmt>    //
                        | ref<RaiseStmt>     //
                        | ref<GotoStmt>      //
                        | ref<ProcStmt>      //
                        | ref<TaskStmt>      //
                        | ref<BecomeStmt>    //
                        | ref<AltStmt>       //
                        | ref<ReturnStmt>    //
                        | ref<ForStmt>       //
                        | ref<WhileStmt>     //
                        | ref<DoStmt>        //
                        | ref<IfStmt>        //
                        | ref<ParStmt>       //
                        | ref<SwitchStmt>    //
                        | ref<TypeofStmt>    //
                        | ref<ContinueStmt>  //
                        | ref<BreakStmt>> {};

  struct Statement : rule<(assign<&ast::LabeledStmt::name>(ref<ID>) + lit<":"> +
                           assign<&ast::LabeledStmt::body>(ref<Statement>))  //
                          | ref<NlStmnt>> {};

  struct CaseClause
      : rule<(kw<"case"> + assign<&ast::CaseClause::value>(ref<Expr>) +
              lit<":"> +
              many(append<&ast::CaseClause::stmts>(ref<Statement>)))  //
             | (flag<&ast::CaseClause::isDefault>(kw<"default">) + lit<":"> +
                many(append<&ast::CaseClause::stmts>(ref<Statement>)))> {};

  struct CaseBody
      : rule<option(flag<&ast::CaseBody::bang>(lit<"!">)) + lit<"{"> +
             many(append<&ast::CaseBody::cases>(ref<CaseClause>)) + lit<"}">> {
  };

  struct TypeCaseClause
      : rule<(kw<"case"> + assign<&ast::TypeCaseClause::type>(ref<TypeCast>) +
              lit<":"> +
              many(append<&ast::TypeCaseClause::stmts>(ref<Statement>)))  //
             |
             (flag<&ast::TypeCaseClause::isDefault>(kw<"default">) + lit<":"> +
              many(append<&ast::TypeCaseClause::stmts>(ref<Statement>)))> {};

  struct TypeCaseBody
      : rule<option(flag<&ast::TypeCaseBody::bang>(lit<"!">)) + lit<"{"> +
             many(append<&ast::TypeCaseBody::cases>(ref<TypeCaseClause>)) +
             lit<"}">> {};

  struct Block
      : rule<option(flag<&ast::Block::bang>(lit<"!">)) + lit<"{"> +
             many(append<&ast::Block::autos>(ref<AutoDecl>)) +
             many(append<&ast::Block::stmts>(ref<Statement>)) + lit<"}">> {};

  // -- declarations --

  struct VarDecl
      : rule<assign<&ast::VarDecl::type>(ref<TName>) +
             many(append<&ast::VarDecl::vars>(ref<VarInit>), lit<",">) +
             lit<";">> {};

  struct FuncDecl
      : rule<(assign<&ast::FuncDecl::returnType>(ref<TName>) +
              assign<&ast::FuncDecl::declarator>(ref<Declarator>) + lit<"("> +
              option(assign<&ast::FuncDecl::params>(ref<ArgList>)) + lit<")"> +
              (assign<&ast::FuncDecl::body>(ref<Block>) | lit<";">))  //
             | (assign<&ast::FuncDecl::returnType>(ref<TName>) +
                assign<&ast::FuncDecl::receiver>(ref<NamedType>) + lit<"."> +
                assign<&ast::FuncDecl::methodName>(ref<ID>) + lit<"("> +
                option(assign<&ast::FuncDecl::params>(ref<ArgList>)) +
                lit<")"> + assign<&ast::FuncDecl::body>(ref<Block>))  //
             | (assign<&ast::FuncDecl::returnType>(ref<TName>) +
                flag<&ast::FuncDecl::receiverIndirect>(some(lit<"*">)) +
                assign<&ast::FuncDecl::receiver>(ref<NamedType>) + lit<"."> +
                assign<&ast::FuncDecl::methodName>(ref<ID>) + lit<"("> +
                option(assign<&ast::FuncDecl::params>(ref<ArgList>)) +
                lit<")"> + assign<&ast::FuncDecl::body>(ref<Block>))> {};

  struct AggrType
      : rule<kw<"aggr"> + option(append<&ast::AggrType::tags>(ref<ID>)) +
             lit<"{"> + some(append<&ast::AggrType::members>(ref<Decl>)) +
             lit<"}"> + option(append<&ast::AggrType::tags>(ref<ID>))> {};

  struct UnionType
      : rule<kw<"union"> + option(append<&ast::UnionType::tags>(ref<ID>)) +
             lit<"{"> + some(append<&ast::UnionType::members>(ref<Decl>)) +
             lit<"}"> + option(append<&ast::UnionType::tags>(ref<ID>))> {};

  struct AdtType
      : rule<kw<"adt"> + option(append<&ast::AdtType::tags>(ref<ID>)) +
             option(lit<"["> +
                    some(append<&ast::AdtType::typeParams>(ref<ID>), lit<",">) +
                    lit<"]">) +
             lit<"{"> + some(append<&ast::AdtType::members>(ref<Decl>)) +
             lit<"}"> + option(append<&ast::AdtType::tags>(ref<ID>))> {};

  struct EnumMember
      : rule<assign<&ast::EnumMember::name>(ref<ID>) +
             option(lit<"="> + assign<&ast::EnumMember::value>(ref<Expr>))> {};

  // An enum member may be empty too (`enum{a, , b}`) -- same fix as the
  // initializer list above.
  struct EnumType
      : rule<kw<"enum"> + option(append<&ast::EnumType::tags>(ref<ID>)) +
             lit<"{"> +
             some(option(append<&ast::EnumType::members>(ref<EnumMember>)),
                  lit<",">) +
             lit<"}">> {};

  struct TypeSpec : rule<ref<AggrType>     //
                         | ref<UnionType>  //
                         | ref<AdtType>    //
                         | ref<EnumType>> {};

  struct TypeDecl
      : rule<assign<&ast::TypeDecl::type>(ref<TypeSpec>) + lit<";">> {};

  struct TypedefDecl
      : rule<(kw<"typedef"> + assign<&ast::TypedefDecl::type>(ref<TName>) +
              assign<&ast::TypedefDecl::declarator>(ref<Declarator>) +
              option(lit<"("> +
                     option(assign<&ast::TypedefDecl::params>(ref<ArgList>)) +
                     lit<")">) +
              lit<";">)  //
             | (kw<"typedef"> +
                assign<&ast::TypedefDecl::bareKeyword>(
                    kw<"aggr", "adt", "union">) +
                assign<&ast::TypedefDecl::declarator>(ref<Declarator>) +
                option(lit<"("> +
                       option(assign<&ast::TypedefDecl::params>(ref<ArgList>)) +
                       lit<")">) +
                lit<";">)  //
             | (kw<"typedef"> + assign<&ast::TypedefDecl::opaqueName>(ref<ID>) +
                lit<";">)> {};

  struct Decl : rule<ref<FuncDecl>    //
                     | ref<VarDecl>   //
                     | ref<TypeDecl>  //
                     | ref<TypedefDecl>> {};

  struct Program : rule<many(append<&ast::Program::decls>(ref<Decl>))> {};

  using entry = Program;
  using ignored = list<WS, Directive>;
  using hidden = list<SL_COMMENT, ML_COMMENT>;
};

}  // namespace alef
