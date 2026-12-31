// The Limbo language: its grammar. Basic types are keyword tokens,
// expression lists are comma-separated, and binary operators follow the
// language manual's precedence table.
#pragma once

#include "cursiv/grammar/GrammarSpec.hpp"
#include "limbo/ast.hpp"

namespace limbo {

struct Limbo : cursiv::GrammarSpec {
  struct WS : terminal<some(s)> {};
  struct COMMENT : terminal<lit<"#"> + many(cr<R"(^\r\n)">)> {};
  static constexpr auto identifierHead = cr<"a-zA-Z_\u00a1-\U0010ffff">;
  static constexpr auto word_boundary = identifierHead | d;
  static constexpr auto reserved =
      kw<"adt", "alt", "array", "big", "break", "byte", "case", "chan", "con",
         "continue", "cyclic", "do", "dynamic", "else", "exception", "exit",
         "fixed", "fn", "for", "hd", "if", "implement", "import", "include",
         "int", "len", "list", "load", "module", "nil", "of", "or", "pick",
         "raise", "raises", "real", "ref", "return", "self", "spawn", "string",
         "tagof", "tl", "to", "type", "while">;
  struct ID : terminal<!reserved + identifierHead + many(word_boundary)> {};
  static constexpr auto basedDigits = cr<"0-9A-Za-z_">;
  struct INT : terminal<(some(d) + cr<"rR"> + some(basedDigits)) | some(d)> {};
  static constexpr auto exponent = cr<"eE"> + option(cr<"+-">) + some(d);
  struct REAL
      : terminal<(some(d) + cr<"rR"> + many(basedDigits) + lit<"."> +
                  many(basedDigits)) |
                 (((some(d) + lit<"."> + many(d)) | (lit<"."> + some(d))) +
                  option(exponent)) |
                 (some(d) + exponent)> {};
  static constexpr auto escape =
      lit<"\\"> +
      (cr<R"(\\'"abtnvfr0)"> | (lit<"u"> + repeat<4>(cr<"0-9A-Fa-f">)));
  struct CHAR : terminal<lit<"'"> + (escape | cr<R"(^'\\)">)+lit<"'">> {};
  struct STRING
      : terminal<(lit<"\""> + many(escape | cr<R"(^"\\\n)">) + lit<"\"">) |
                 through(lit<"`">, lit<"`">)> {};

  static constexpr auto Assign = lit<"=">;
  static constexpr auto Colon = lit<":">;

  struct Item;
  struct Statement;
  struct Expression;
  struct MonadicExpr;
  struct Type;
  struct FixedType;
  struct Signature;
  struct AdtDecl;
  struct AdtField;
  struct GenericParameters;
  struct RaiseSpec;
  struct Qualifier;
  struct Export;
  struct ExportSequence;
  struct TypeArgument;

  template <auto Ptr>
  static constexpr auto IdentifierListFor =
      some(append<Ptr>(ref<ID>), lit<",">);
  template <auto Ptr>
  static constexpr auto ExpressionFor = append<Ptr>(ref<Expression>);
  static constexpr auto NilOrD = ref<ID> | kw<"nil">;
  template <auto First, auto Rest>
  static constexpr auto LabelFor = option(
      assign<First>(ref<ID>) + many(lit<","> + append<Rest>(ref<ID>)) + Colon);

  // -- Types ----

  struct PrimType : rule<assign<&ast::PrimType::keyword>(
                        kw<"byte", "int", "big", "real", "string">)> {};

  // A bare name (adt/module/type, `id2` empty) or a module-qualified one
  // (`Module->Type`, `id1` the module).
  struct NamedType
      : rule<assign<&ast::NamedType::id1>(ref<ID>) +
             option(lit<"->"> + assign<&ast::NamedType::id2>(ref<ID>)) +
             many(
                 nest<&ast::AppliedType::base>(
                     lit<"["> +
                     some(append<&ast::AppliedType::arguments>(
                              ref<TypeArgument>),
                          lit<",">) +
                     lit<"]">) |
                 nest<&ast::MemberType::base>(
                     assign<&ast::MemberType::separator>(lit<"."> | lit<"->">) +
                     assign<&ast::MemberType::member>(ref<ID>)))> {};

  struct RefType : rule<kw<"ref"> + assign<&ast::RefType::target>(ref<Type>)> {
  };

  struct TupleType
      : rule<lit<"("> +
             some(append<&ast::TupleType::elements>(ref<Type>), lit<",">) +
             lit<")">> {};

  struct ArrayOfType : rule<kw<"array"> + kw<"of"> +
                            assign<&ast::ArrayOfType::element>(ref<Type>)> {};

  struct ListOfType : rule<kw<"list"> + kw<"of"> +
                           assign<&ast::ListOfType::element>(ref<Type>)> {};

  struct ChanOfType : rule<kw<"chan"> + kw<"of"> +
                           assign<&ast::ChanOfType::element>(ref<Type>)> {};

  struct DataType : rule<ref<PrimType> | ref<TupleType> | ref<ArrayOfType> |
                         ref<ListOfType> | ref<ChanOfType> | ref<RefType> |
                         ref<NamedType> | ref<FixedType>> {};

  struct TypeArgument
      : rule<(kw<"cyclic"> + assign<&ast::CyclicType::base>(ref<Type>)) |
             ref<Type>> {};
  struct FnType
      : rule<kw<"fn"> +
             option(assign<&ast::FnType::parameters>(ref<GenericParameters>)) +
             assign<&ast::FnType::signature>(ref<Signature>) +
             option(assign<&ast::FnType::raises>(ref<RaiseSpec>))> {};

  struct Type : rule<ref<DataType> | ref<FnType>> {};

  struct FixedType : rule<kw<"fixed"> + lit<"("> +
                          append<&ast::FixedType::parameters>(ref<Expression>) +
                          option(lit<","> + append<&ast::FixedType::parameters>(
                                                ref<Expression>)) +
                          lit<")">> {};
  struct CastNamedType : rule<assign<&ast::NamedType::id1>(ref<ID>) +
                              !(lit<"+"> | lit<"-"> | lit<"*"> | lit<"<-"> |
                                lit<"++"> | lit<"--"> | lit<"(">)> {};
  struct CastArrayType
      : rule<kw<"array"> + kw<"of"> +
             assign<&ast::ArrayOfType::element>(ref<PrimType>)> {};
  struct CastLeadType : rule<ref<PrimType> | ref<CastNamedType> |
                             ref<CastArrayType> | ref<FixedType>> {};

  struct FormalArg
      : rule<flag<&ast::FormalArg::isWildcard>(lit<"*">)  //
             | (some(append<&ast::FormalArg::names>(NilOrD), lit<",">) + Colon +
                (assign<&ast::FormalArg::type>(ref<Type>)  //
                 | (flag<&ast::FormalArg::isSelf>(kw<"self">) +
                    option(flag<&ast::FormalArg::refopt>(kw<"ref">)) +
                    assign<&ast::FormalArg::selfTypeExpression>(
                        ref<NamedType>))))> {};

  struct GenericParameters
      : rule<lit<"["> + IdentifierListFor<&ast::GenericParameters::names> +
             lit<"]">> {};
  struct ConstraintArm
      : rule<IdentifierListFor<&ast::ConstraintArm::names> + lit<"=>"> +
             many(append<&ast::ConstraintArm::fields>(ref<AdtField>))> {};
  template <auto Ptr>
  static constexpr auto ConstraintsFor =
      kw<"for"> + lit<"{"> + some(append<Ptr>(ref<ConstraintArm>)) + lit<"}">;

  struct Signature
      : rule<lit<"("> +
             many(append<&ast::Signature::params>(ref<FormalArg>), lit<",">) +
             lit<")"> +
             option(Colon + assign<&ast::Signature::result>(ref<Type>)) +
             option(ConstraintsFor<&ast::Signature::constraints>)> {};

  // -- Expressions ----

  struct Identifier : rule<assign<&ast::Ident::name>(ref<ID>)> {};
  struct RaiseTarget
      : rule<ref<Identifier> | create<ast::NilExpr>(kw<"nil">) |
             (lit<"("> +
              some(append<&ast::ParenExpr::items>(ref<RaiseTarget>), lit<",">) +
              lit<")">)> {};
  struct RaiseSpec
      : rule<kw<"raises"> +
             ((flag<&ast::RaiseSpec::parenthesized>(lit<"(">) +
               some(append<&ast::RaiseSpec::exceptions>(ref<RaiseTarget>),
                    lit<",">) +
               lit<")">) |
              append<&ast::RaiseSpec::exceptions>(
                  ref<Identifier> | create<ast::NilExpr>(kw<"nil">)))> {};
  struct IntLiteral : rule<assign<&ast::IntLit::text>(ref<INT> | ref<CHAR>)> {};
  struct RealLiteral : rule<assign<&ast::RealLit::text>(ref<REAL>)> {};
  struct StrLiteral : rule<assign<&ast::StringLit::text>(ref<STRING>)> {};

  static constexpr auto field = nest<&ast::MemberExpr::object>(
      lit<"."> + assign<&ast::MemberExpr::field>(ref<ID>));
  // Field selection binds more tightly than module access.
  struct Member
      : rule<(ref<Identifier> | ref<RealLiteral> | ref<StrLiteral> |
              ref<IntLiteral> | create<ast::NilExpr>(kw<"nil">) |
              create<ast::ParenExpr>(
                  lit<"("> +
                  some(ExpressionFor<&ast::ParenExpr::items>, lit<",">) +
                  lit<")">)) +
             many(field)> {};

  struct Term
      : rule<ref<Member> +
             many(nest<&ast::ModAccessExpr::module_>(
                      lit<"->"> +
                      assign<&ast::ModAccessExpr::member>(ref<Member>)) |
                  ((nest<&ast::CallExpr::callee>(
                        lit<"("> +
                        many(ExpressionFor<&ast::CallExpr::args>, lit<",">) +
                        lit<")">) |
                    nest<&ast::IndexExpr::array>(
                        lit<"["> +
                        ((flag<&ast::IndexExpr::isSlice>(lit<":">) +
                          option(
                              assign<&ast::IndexExpr::high>(ref<Expression>))) |
                         (assign<&ast::IndexExpr::index>(ref<Expression>) +
                          flag<&ast::IndexExpr::isSlice>(lit<":">) +
                          option(
                              assign<&ast::IndexExpr::high>(ref<Expression>))) |
                         assign<&ast::IndexExpr::index>(ref<ExportSequence> |
                                                        ref<Export>)) +
                        lit<"]">)  //
                    |
                    nest<&ast::PostfixExpr::operand>(
                        assign<&ast::PostfixExpr::op>(lit<"++"> | lit<"--">))) +
                   many(field)))> {};

  struct ExportType
      : rule<assign<&ast::TypeExpr::type>(
            ref<PrimType> | ref<ArrayOfType> | ref<ListOfType> |
            create<ast::CyclicType>(
                kw<"cyclic"> + assign<&ast::CyclicType::base>(ref<Type>)))> {};
  struct Export : rule<ref<Expression> | ref<ExportType>> {};
  struct ExportSequence
      : rule<append<&ast::ExportSequence::values>(ref<Export>) +
             some(lit<","> +
                  append<&ast::ExportSequence::values>(ref<Export>))> {};

  static constexpr auto MonadicOp =
      lit<"++"> | lit<"--"> | lit<"+"> | lit<"-"> | lit<"!"> | lit<"~"> |
      kw<"ref"> | lit<"*"> | lit<"<-"> | kw<"hd", "tl", "len", "tagof">;

  struct InitElem
      : rule<(flag<&ast::InitElem::wildcardKey>(lit<"*">) + lit<"=>"> +
              assign<&ast::InitElem::b>(ref<Expression>))  //
             |
             (assign<&ast::InitElem::a>(ref<Expression>) +
              option(lit<"=>"> + assign<&ast::InitElem::b>(ref<Expression>))) |
             (some(append<&ast::InitElem::keys>(ref<Qualifier>), kw<"or">) +
              lit<"=>"> + assign<&ast::InitElem::b>(ref<Expression>))> {};

  struct CastExpr : rule<assign<&ast::CastExpr::type>(ref<CastLeadType>) +
                         assign<&ast::CastExpr::operand>(ref<MonadicExpr>)> {};

  struct MonadicExpr
      : rule<ref<Term>  //
             | (assign<&ast::PrefixExpr::op>(MonadicOp) +
                assign<&ast::PrefixExpr::operand>(ref<MonadicExpr>))  //
             | (kw<"array"> + lit<"["> +
                option(assign<&ast::ArrayExpr::size>(ref<Expression>)) +
                lit<"]"> + kw<"of"> +
                (assign<&ast::ArrayExpr::elemType>(ref<Type>)  //
                 | (flag<&ast::ArrayExpr::hasInit>(lit<"{">) +
                    some(append<&ast::ArrayExpr::elements>(ref<InitElem>),
                         lit<",">, trailing) +
                    lit<"}">)))  //
             | create<ast::ListLit>(kw<"list"> + kw<"of"> + lit<"{"> +
                                    some(ExpressionFor<&ast::ListLit::elements>,
                                         lit<",">,
                                         trailing) +
                                    lit<"}">)  //
             | (kw<"chan"> +
                option(lit<"["> +
                       assign<&ast::ChanOfExpr::size>(ref<Expression>) +
                       lit<"]">) +
                kw<"of"> + assign<&ast::ChanOfExpr::elemType>(ref<Type>))  //
             | ref<CastExpr>> {};

  static constexpr auto OpMul = lit<"*"> | lit<"/"> | lit<"%">;
  static constexpr auto OpAdd = lit<"+"> | lit<"-">;
  static constexpr auto OpShift = lit<"<<"> | lit<">>">;
  static constexpr auto OpRel = lit<"<="> | lit<">="> | lit<"<"> | lit<">">;
  static constexpr auto OpEq = lit<"=="> | lit<"!=">;
  static constexpr auto OpBitAnd = lit<"&">;
  static constexpr auto OpBitXor = lit<"^">;
  static constexpr auto OpBitOr = lit<"|">;
  static constexpr auto OpLogAnd = lit<"&&">;
  static constexpr auto OpLogOr = lit<"||">;
  static constexpr auto OpCons = lit<"::">;

  struct SendExpression
      : rule<(assign<&ast::SendExpr::target>(ref<MonadicExpr>) + lit<"<-"> +
              assign<&ast::SendExpr::value>(ref<SendExpression>)) |
             ref<MonadicExpr>> {};
  struct BinaryLadder
      : infix<SendExpression, ast::BinaryExpr,
              levels(right(lit<"**">), left(OpMul), left(OpAdd), left(OpShift),
                     left(OpRel), left(OpEq), left(OpBitAnd), left(OpBitXor),
                     left(OpBitOr), right(OpCons), left(OpLogAnd),
                     left(OpLogOr))> {};

  static constexpr auto AssignOp =
      lit<"<<="> | lit<">>="> | lit<"+="> | lit<"-="> | lit<"*="> | lit<"**="> |
      lit<"/="> | lit<"%="> | lit<"&="> | lit<"^="> | lit<"|="> | Assign;

  struct Expression
      : rule<(assign<&ast::AssignExpr::target>(ref<MonadicExpr>) +
              assign<&ast::AssignExpr::op>(AssignOp) +
              assign<&ast::AssignExpr::value>(ref<Expression>))  //
             | (assign<&ast::SendExpr::target>(ref<MonadicExpr>) + lit<"<-"> +
                flag<&ast::SendExpr::equals>(Assign) +
                assign<&ast::SendExpr::value>(ref<Expression>))  //
             |
             (assign<&ast::DeclareExpr::target>(ref<MonadicExpr>) + lit<":="> +
              assign<&ast::DeclareExpr::value>(ref<Expression>))  //
             | (kw<"load"> + assign<&ast::LoadExpr::module_>(ref<ID>) +
                assign<&ast::LoadExpr::path>(ref<Expression>))  //
             | ref<BinaryLadder>> {};

  // -- Declarations ----

  struct VarDecl
      : rule<IdentifierListFor<&ast::VarDecl::names> + Colon +
             assign<&ast::VarDecl::type>(ref<Type>) +
             option(Assign + assign<&ast::VarDecl::init>(ref<Expression>)) +
             lit<";">> {};

  struct ConDecl
      : rule<IdentifierListFor<&ast::ConDecl::names> + Colon + kw<"con"> +
             assign<&ast::ConDecl::value>(ref<Expression>) + lit<";">> {};

  struct ExceptionDecl
      : rule<IdentifierListFor<&ast::ExceptionDecl::names> + Colon +
             kw<"exception"> +
             option(lit<"("> +
                    some(append<&ast::ExceptionDecl::parameters>(ref<Type>),
                         lit<",">) +
                    lit<")">) +
             lit<";">> {};

  struct ImportDecl
      : rule<IdentifierListFor<&ast::ImportDecl::names> + Colon + kw<"import"> +
             assign<&ast::ImportDecl::moduleExpression>(ref<Expression>) +
             lit<";">> {};

  struct TypeDecl
      : rule<IdentifierListFor<&ast::TypeDecl::names> + Colon + kw<"type"> +
             assign<&ast::TypeDecl::type>(ref<Type>) + lit<";">> {};

  struct IncludeDecl
      : rule<kw<"include"> + assign<&ast::IncludeDecl::path>(ref<STRING>) +
             lit<";">> {};

  struct Declaration
      : rule<ref<ExceptionDecl> | ref<VarDecl> | ref<ConDecl> |
             ref<ImportDecl> | ref<TypeDecl> | ref<IncludeDecl>> {};

  struct TopAssignment
      : rule<assign<&ast::TopAssignment::target>(ref<RaiseTarget>) +
             assign<&ast::TopAssignment::op>(lit<":="> | Assign) +
             assign<&ast::TopAssignment::value>(ref<Expression>) + lit<";">> {};

  struct AdtField : rule<IdentifierListFor<&ast::AdtField::names> + Colon +
                         option(flag<&ast::AdtField::cyclic>(kw<"cyclic">)) +
                         assign<&ast::AdtField::type>(ref<Type>) + lit<";">> {};

  struct PickTagArm
      : rule<some(append<&ast::PickTagArm::tags>(ref<ID>), kw<"or">) +
             lit<"=>"> +
             many(append<&ast::PickTagArm::fields>(ref<AdtField>))> {};

  struct PickDecl
      : rule<kw<"pick"> + lit<"{"> +
             some(append<&ast::PickDecl::arms>(ref<PickTagArm>)) + lit<"}">> {};

  struct AdtMember : rule<ref<AdtField> | ref<ConDecl> | ref<PickDecl>> {};

  static constexpr auto AdtBody =
      lit<"{"> + many(append<&ast::AdtDecl::members>(ref<AdtMember>)) +
      lit<"}">;
  struct AdtDecl
      : rule<assign<&ast::AdtDecl::name>(ref<ID>) +
             many(lit<","> + append<&ast::AdtDecl::additionalNames>(ref<ID>)) +
             Colon + kw<"adt"> +
             option(assign<&ast::AdtDecl::parameters>(ref<GenericParameters>)) +
             ((ConstraintsFor<&ast::AdtDecl::constraints> + AdtBody) |
              (AdtBody + option(ConstraintsFor<&ast::AdtDecl::constraints>))) +
             lit<";">> {};

  struct ModMember : rule<ref<ExceptionDecl> | ref<VarDecl> | ref<ConDecl> |
                          ref<TypeDecl> | ref<AdtDecl>> {};

  struct ModuleDecl
      : rule<assign<&ast::ModuleDecl::name>(ref<ID>) +
             many(lit<","> +
                  append<&ast::ModuleDecl::additionalNames>(ref<ID>)) +
             Colon + kw<"module"> + lit<"{"> +
             many(append<&ast::ModuleDecl::members>(ref<ModMember>)) +
             lit<"}"> + lit<";">> {};

  // -- Statements ----

  struct ExprStmt
      : rule<option(assign<&ast::ExprStmt::value>(ref<Expression>)) +
             lit<";">> {};

  struct Block : rule<lit<"{"> + many(append<&ast::Block::stmts>(ref<Item>)) +
                      lit<"}">> {};

  struct IfStmt
      : rule<kw<"if"> + lit<"("> + assign<&ast::IfStmt::cond>(ref<Expression>) +
             lit<")"> + assign<&ast::IfStmt::thenBranch>(ref<Statement>) +
             option(kw<"else"> +
                    assign<&ast::IfStmt::elseBranch>(ref<Statement>))> {};

  struct WhileStmt
      : rule<LabelFor<&ast::WhileStmt::label,
                      &ast::WhileStmt::additionalLabels> +
             kw<"while"> + lit<"("> +
             option(assign<&ast::WhileStmt::cond>(ref<Expression>)) + lit<")"> +
             assign<&ast::WhileStmt::body>(ref<Statement>)> {};

  struct DoWhileStmt
      : rule<LabelFor<&ast::DoWhileStmt::label,
                      &ast::DoWhileStmt::additionalLabels> +
             kw<"do"> + assign<&ast::DoWhileStmt::body>(ref<Statement>) +
             kw<"while"> + lit<"("> +
             option(assign<&ast::DoWhileStmt::cond>(ref<Expression>)) +
             lit<")"> + lit<";">> {};

  struct ForStmt
      : rule<LabelFor<&ast::ForStmt::label, &ast::ForStmt::additionalLabels> +
             kw<"for"> + lit<"("> +
             option(assign<&ast::ForStmt::init>(ref<Expression>)) + lit<";"> +
             option(assign<&ast::ForStmt::cond>(ref<Expression>)) + lit<";"> +
             option(assign<&ast::ForStmt::post>(ref<Expression>)) + lit<")"> +
             assign<&ast::ForStmt::body>(ref<Statement>)> {};

  struct Qualifier
      : rule<flag<&ast::Qualifier::wildcard>(lit<"*">)  //
             |
             (assign<&ast::Qualifier::a>(ref<Expression>) +
              option(kw<"to"> + assign<&ast::Qualifier::b>(ref<Expression>)))> {
  };

  struct CaseArm
      : rule<some(append<&ast::CaseArm::labels>(ref<Qualifier>), kw<"or">) +
             lit<"=>"> + many(append<&ast::CaseArm::body>(ref<Item>))> {};

  struct CaseStmt
      : rule<LabelFor<&ast::CaseStmt::label, &ast::CaseStmt::additionalLabels> +
             kw<"case"> + assign<&ast::CaseStmt::value>(ref<Expression>) +
             lit<"{"> + some(append<&ast::CaseStmt::arms>(ref<CaseArm>)) +
             lit<"}">> {};

  struct AltStmt
      : rule<LabelFor<&ast::AltStmt::label, &ast::AltStmt::additionalLabels> +
             kw<"alt"> + lit<"{"> +
             some(append<&ast::AltStmt::arms>(ref<CaseArm>)) + lit<"}">> {};

  struct PickQual : rule<flag<&ast::PickQual::wildcard>(lit<"*">)  //
                         | assign<&ast::PickQual::tag>(ref<ID>)> {};

  struct PickArm
      : rule<some(append<&ast::PickArm::tags>(ref<PickQual>), kw<"or">) +
             lit<"=>"> + many(append<&ast::PickArm::body>(ref<Item>))> {};

  struct PickStmt
      : rule<LabelFor<&ast::PickStmt::label, &ast::PickStmt::additionalLabels> +
             kw<"pick"> + assign<&ast::PickStmt::varName>(ref<ID>) + lit<":="> +
             assign<&ast::PickStmt::value>(ref<Expression>) + lit<"{"> +
             some(append<&ast::PickStmt::arms>(ref<PickArm>)) + lit<"}">> {};

  struct TryStmt
      : rule<assign<&ast::TryStmt::body>(ref<Block>) + kw<"exception"> +
             option(assign<&ast::TryStmt::variable>(ref<ID>)) + lit<"{"> +
             some(append<&ast::TryStmt::handlers>(ref<CaseArm>)) + lit<"}">> {};
  struct RaiseStmt
      : rule<kw<"raise"> +
             option(assign<&ast::RaiseStmt::value>(ref<Expression>)) +
             lit<";">> {};

  struct BreakStmt
      : rule<kw<"break"> + option(assign<&ast::BreakStmt::label>(ref<ID>)) +
             lit<";">> {};

  struct ContinueStmt
      : rule<kw<"continue"> +
             option(assign<&ast::ContinueStmt::label>(ref<ID>)) + lit<";">> {};

  struct ReturnStmt
      : rule<kw<"return"> +
             option(assign<&ast::ReturnStmt::value>(ref<Expression>)) +
             lit<";">> {};

  struct SpawnStmt
      : rule<kw<"spawn"> +
             assign<&ast::SpawnStmt::expression>(ref<Expression>) + lit<";">> {
  };

  struct ExitStmt : rule<create<ast::ExitStmt>(kw<"exit"> + lit<";">)> {};

  struct Statement
      : rule<ref<TryStmt> | ref<RaiseStmt> | ref<Block> | ref<IfStmt> |
             ref<WhileStmt> | ref<DoWhileStmt> | ref<ForStmt> | ref<CaseStmt> |
             ref<AltStmt> | ref<PickStmt> | ref<BreakStmt> | ref<ContinueStmt> |
             ref<ReturnStmt> | ref<SpawnStmt> | ref<ExitStmt> | ref<ExprStmt>> {
  };

  struct Item : rule<ref<Declaration> | ref<Statement>> {};

  // -- Top level ----

  struct FunctionDef
      : rule<some(append<&ast::FunctionDef::nameParts>(ref<ID>) +
                      option(append<&ast::FunctionDef::typeParameters>(
                          ref<GenericParameters>)),
                  lit<".">) +
             assign<&ast::FunctionDef::signature>(ref<Signature>) +
             option(assign<&ast::FunctionDef::raises>(ref<RaiseSpec>)) +
             lit<"{"> + many(append<&ast::FunctionDef::body>(ref<Item>)) +
             lit<"}">> {};

  struct TopDecl : rule<ref<Declaration> | ref<TopAssignment> |
                        ref<ModuleDecl> | ref<FunctionDef> | ref<AdtDecl>> {};

  struct Program
      : rule<option(kw<"implement"> + assign<&ast::Program::name>(ref<ID>) +
                    many(lit<","> +
                         append<&ast::Program::additionalImplementations>(
                             ref<ID>)) +
                    lit<";">) +
             some(append<&ast::Program::decls>(ref<TopDecl>))> {};

  using entry = Program;
  using ignored = list<WS, COMMENT>;
};

}  // namespace limbo
