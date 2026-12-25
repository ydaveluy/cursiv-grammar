// The Squirrel language: its grammar.
#pragma once

#include <string_view>

#include "cursiv/grammar/GrammarSpec.hpp"
#include "squirrel/ast.hpp"

namespace squirrel {

inline constexpr auto unquote_string = [](std::string_view t) {
  return t.front() == '@' ? t.substr(2, t.size() - 3)
                          : t.substr(1, t.size() - 2);
};

struct Squirrel : cursiv::GrammarSpec {
  struct WS : terminal<some(cr<R"( \t\r\n)">)> {};
  struct SL_COMMENT : terminal<(lit<"//"> | lit<"#">)+many(cr<R"(^\n)">)> {};
  struct ML_COMMENT : terminal<through(lit<"/*">, lit<"*/">)> {};
  // No line ends between the two tokens. A line break inside a block comment
  // does not end the line.
  static constexpr auto SameLine =
      gap::is(many(cr<R"( \t\r)"> |
                   (lit<"/*"> + many(cr<"^*"> | (some(lit<"*">) + cr<"^*/">)) +
                    some(lit<"*">) + lit<"/">)));

  // Expect(TK_IDENTIFIER) explicitly accepts constructor in the native
  // compiler. Every other keyword remains reserved in all name contexts.
  static constexpr auto reserved =
      kw<"while"> | kw<"do"> | kw<"if"> | kw<"else"> | kw<"break"> |
      kw<"continue"> | kw<"return"> | kw<"null"> | kw<"function"> |
      kw<"local"> | kw<"for"> | kw<"foreach"> | kw<"in"> | kw<"typeof"> |
      kw<"base"> | kw<"delete"> | kw<"try"> | kw<"catch"> | kw<"throw"> |
      kw<"clone"> | kw<"yield"> | kw<"resume"> | kw<"switch"> | kw<"case"> |
      kw<"default"> | kw<"this"> | kw<"class"> | kw<"extends"> |
      kw<"instanceof"> | kw<"true"> | kw<"false"> | kw<"static"> | kw<"enum"> |
      kw<"const"> | kw<"__LINE__"> | kw<"__FILE__"> | kw<"rawcall">;
  struct IDENT : terminal<!reserved + cr<"a-zA-Z_"> + many(w)> {};

  static constexpr auto Hex = cr<"0-9a-fA-F">;
  static constexpr auto Escape =
      lit<"\\"> + (cr<R"(tabnrvf0\\"')"> | (lit<"x"> + repeat<1, 2>(Hex)) |
                   (lit<"u"> + repeat<1, 4>(Hex)) |
                   (lit<"U"> + repeat<1, 8>(Hex)));
  static constexpr auto IntBody =
      (lit<"0"> + some(cr<"0-7">))                          //
      | (lit<"0"> + cr<"xX"> + some(Hex))                   //
      | (lit<"'"> + (Escape | cr<R"(^'\\\r\n)">)+lit<"'">)  //
      | lit<"0">                                            //
      | (cr<"1-9"> + many(d));
  struct INT : terminal<IntBody> {};
  // Only reachable from a `const`/`enum` value: see `ConstLiteral`.
  struct SIGNED_INT : terminal<option(lit<"-">) + IntBody> {};

  static constexpr auto FloatExp = cr<"eE"> + option(cr<"+-">) + some(d);
  static constexpr auto FloatBody =
      ((some(d) + lit<"."> + many(d)) + option(FloatExp))  //
      | (some(d) + FloatExp);
  struct FLOAT : terminal<FloatBody> {};
  struct SIGNED_FLOAT : terminal<option(lit<"-">) + FloatBody> {};

  struct STRING
      : terminal<as<unquote_string>(
            lit<"\""> + many(Escape | cr<R"(^"\\\r\n)">) + lit<"\"">)> {};
  struct VERBATIM_STRING
      : terminal<as<unquote_string>(
            lit<"@\""> + many(cr<R"(^")"> | lit<"\"\"">) + lit<"\"">)> {};

  struct BOOLK : terminal<as<bool>(kw<"true"> | kw<"false">)> {};

  static constexpr auto MulOp = lit<"*"> | lit<"/"> | lit<"%">;
  static constexpr auto AddOp = lit<"+", !lit<"+">> | lit<"-", !lit<"-">>;
  static constexpr auto ShiftOp = lit<"<<"> | lit<">>>"> | lit<">>">;
  static constexpr auto RelOp =
      lit<"<="> | lit<">="> | lit<"<"> | lit<">"> | kw<"instanceof"> | kw<"in">;
  static constexpr auto EqOp = lit<"=="> | lit<"!="> | lit<"<=>">;
  static constexpr auto AssignOp = lit<"<-"> | lit<"*="> | lit<"/="> |
                                   lit<"%="> | lit<"+="> | lit<"-="> |
                                   lit<"=", !cr<"=">>;
  static constexpr auto UnaryOp = lit<"-"> | lit<"!"> | lit<"~">;
  static constexpr auto UnaryAction =
      kw<"typeof"> | kw<"clone"> | kw<"delete"> | kw<"resume">;

  // Where a statement may end without a `;`.
  static constexpr auto LineEnd = (!SameLine) | &lit<"}"> | eof;
  // The statement ends here, with or without a `;`.
  static constexpr auto StatementEnd = LineEnd | &lit<";">;
  // A line only ends a statement that the next line cannot continue.
  static constexpr auto StatementSep =
      implied(lit<";">, LineEnd) + many(lit<";">);
  static constexpr auto LeadingSeps = many(lit<";">);

  // Forward declarations: the expression and statement grammars are
  // mutually recursive.
  struct Expression;
  struct AssignExpr;
  struct ClosedStatement;
  struct ClosedBody;
  struct OpenStatement;
  struct StatementOrEmpty;
  struct ClassMember;
  template <class Last>
  struct FunctionDecl;
  struct ConstructorDecl;
  struct BlockStmt;
  struct ClassDecl;
  struct EnumDecl;
  struct PostfixExpr;

  // ---- literals and names ----

  struct StringExpr
      : rule<create<ast::StringLit>(
            flag<&ast::StringLit::verbatim>(
                assign<&ast::StringLit::value>(ref<VERBATIM_STRING>)) |
            assign<&ast::StringLit::value>(ref<STRING>))> {};

  struct LiteralExpr
      : rule<create<ast::IntLit>(assign<&ast::IntLit::text>(ref<INT>))  //
             |
             create<ast::FloatLit>(assign<&ast::FloatLit::text>(ref<FLOAT>))  //
             | ref<StringExpr>                                                //
             |
             create<ast::BoolLit>(assign<&ast::BoolLit::value>(ref<BOOLK>))  //
             | create<ast::NullLit>(kw<"null">)> {};

  // Optional leading `-`: reachable only from a `const`/`enum` value. In an
  // ordinary expression a leading `-` is always claimed first by the unary
  // operator (`UnaryExpr`), so the two spellings never compete for the
  // same input; folding the sign into a wider terminal here keeps that
  // true instead of introducing a real conflict.
  struct ConstLiteral
      : rule<
            create<ast::IntLit>(assign<&ast::IntLit::text>(ref<SIGNED_INT>))  //
            | create<ast::FloatLit>(
                  assign<&ast::FloatLit::text>(ref<SIGNED_FLOAT>))            //
            | ref<StringExpr>                                                 //
            | create<ast::BoolLit>(assign<&ast::BoolLit::value>(ref<BOOLK>))  //
            | create<ast::NullLit>(kw<"null">)> {};

  struct IdentExpr : rule<option(flag<&ast::Ident::rootScoped>(lit<"::">)) +
                          assign<&ast::Ident::name>(ref<IDENT>)> {};

  // ---- compound expressions ----

  struct ArrayExpr : rule<lit<"["> +
                          many(append<&ast::ArrayExpr::items>(ref<AssignExpr>) +
                               option(lit<",">)) +
                          lit<"]">> {};

  struct BracketKey : rule<lit<"["> + ref<Expression> + lit<"]">> {};

  struct KeyValue
      : rule<assign<&ast::KeyValue::key>(ref<IDENT> | ref<BracketKey>) +
             lit<"="> + assign<&ast::KeyValue::value>(ref<AssignExpr>)> {};

  struct JsonKeyValue
      : rule<create<ast::KeyValue>(
            assign<&ast::KeyValue::key>(ref<StringExpr>) + lit<":"> +
            assign<&ast::KeyValue::value>(ref<AssignExpr>))> {};

  struct TableExpr : rule<lit<"{"> +
                          many(append<&ast::TableExpr::items>(
                                   ref<KeyValue> | ref<JsonKeyValue> |
                                   ref<FunctionDecl<StatementOrEmpty>> |
                                   ref<ConstructorDecl>) +
                               option(lit<",">)) +
                          lit<"}">> {};

  // Preserve default expressions; the validator checks their ordering and
  // their incompatibility with varargs, as the native compiler does.
  struct Param : rule<assign<&ast::Param::name>(ref<IDENT>) +
                      option(lit<"="> + assign<&ast::Param::defaultValue>(
                                            ref<AssignExpr>))> {};

  struct FunctionExpr
      : rule<kw<"function"> +
             option(lit<"["> +
                    assign<&ast::FunctionExpr::environment>(ref<AssignExpr>) +
                    lit<"]">) +
             lit<"("> +
             option(
                 (some(append<&ast::FunctionExpr::params>(ref<Param>),
                       lit<",">) +
                  option(lit<","> + option(flag<&ast::FunctionExpr::variadic>(
                                        lit<"...">))))  //
                 | flag<&ast::FunctionExpr::variadic>(lit<"...">)) +
             lit<")"> +
             assign<&ast::FunctionExpr::body>(ref<StatementOrEmpty>)> {};

  struct LambdaExpr
      : rule<lit<"@"> +
             option(lit<"["> +
                    assign<&ast::LambdaExpr::environment>(ref<AssignExpr>) +
                    lit<"]">) +
             lit<"("> +
             option((some(append<&ast::LambdaExpr::params>(ref<Param>),
                          lit<",">) +
                     option(lit<","> + option(flag<&ast::LambdaExpr::variadic>(
                                           lit<"...">))))  //
                    | flag<&ast::LambdaExpr::variadic>(lit<"...">)) +
             lit<")"> + assign<&ast::LambdaExpr::body>(ref<AssignExpr>)> {};

  template <auto Args, auto Initializers>
  static constexpr auto call_tail =
      lit<"("> +
      option(append<Args>(ref<AssignExpr>) +
             many(option(lit<",">) + append<Args>(ref<AssignExpr>))) +
      lit<")"> +
      option(commit(lit<"{">, many(append<Initializers>(ref<KeyValue>) +
                                   option(lit<",">)) +
                                  lit<"}">));

  struct RawCallExpr
      : rule<kw<"rawcall"> + call_tail<&ast::RawCallExpr::args,
                                       &ast::RawCallExpr::initializers>> {};
  struct SourceConstant : rule<assign<&ast::SourceConstant::name>(
                              kw<"__LINE__"> | kw<"__FILE__">)> {};
  struct ParenExpr
      : rule<lit<"("> + assign<&ast::ParenExpr::inner>(ref<Expression>) +
             lit<")">> {};

  template <auto Base, auto Members>
  static constexpr auto class_body =
      option(kw<"extends"> + assign<Base>(ref<AssignExpr>)) + lit<"{"> +
      many(append<Members>(ref<ClassMember>) + option(lit<";">)) + lit<"}">;
  struct ClassExpr
      : rule<kw<"class"> +
             class_body<&ast::ClassExpr::base, &ast::ClassExpr::members>> {};

  struct PrimaryExpr : rule<ref<LiteralExpr>                     //
                            | ref<ParenExpr>                     //
                            | ref<ClassExpr>                     //
                            | ref<TableExpr>                     //
                            | ref<ArrayExpr>                     //
                            | ref<FunctionExpr>                  //
                            | ref<LambdaExpr>                    //
                            | create<ast::ThisExpr>(kw<"this">)  //
                            | create<ast::BaseExpr>(kw<"base">)  //
                            | ref<SourceConstant>                //
                            | ref<RawCallExpr>                   //
                            | ref<IdentExpr>> {};

  static constexpr auto Access =
      nest<ast::MemberExpr, &ast::MemberExpr::object>(
          lit<"."> +
          assign<&ast::MemberExpr::field>(ref<IDENT> | kw<"constructor">)) |
      nest<ast::CallExpr, &ast::CallExpr::callee>(
          call_tail<&ast::CallExpr::args, &ast::CallExpr::initializers>) |
      nest<ast::IndexExpr, &ast::IndexExpr::object>(
          SameLine + lit<"["> +
          assign<&ast::IndexExpr::index>(ref<AssignExpr>) + lit<"]">);
  static constexpr auto IncDec = lit<"++"> | lit<"--">;
  // The expression ends here: no `(`, `[` or `.` follows, even on the next
  // line, and no `++` or `--` on the same line.
  static constexpr auto NoAccess =
      (!(cr<"([."> | IncDec)) | (&IncDec + !SameLine);
  // Nothing follows `++` or `--`.
  static constexpr auto AccessEnd =
      nest<ast::PostfixOpExpr, &ast::PostfixOpExpr::operand>(
          SameLine + assign<&ast::PostfixOpExpr::op>(IncDec)) |
      NoAccess;
  struct PostfixExpr : rule<ref<PrimaryExpr> + many(Access) + AccessEnd> {};

  struct UnaryExpr;
  // In `-a++.b`, the `.b` applies to `-a++`.
  struct UnaryExpr
      : rule<((create<ast::PrefixExpr>(
                   assign<&ast::PrefixExpr::op>(UnaryOp | UnaryAction) +
                   assign<&ast::PrefixExpr::operand>(ref<UnaryExpr>))  //
               | create<ast::PrefixExpr>(
                     assign<&ast::PrefixExpr::op>(IncDec) +
                     assign<&ast::PrefixExpr::operand>(ref<PostfixExpr>))) +
              ((some(Access) + AccessEnd) | NoAccess)) |
             ref<PostfixExpr>> {};

  struct Ladder : infix<UnaryExpr, ast::BinaryExpr,
                        levels(left(MulOp),       //
                               left(AddOp),       //
                               left(ShiftOp),     //
                               left(RelOp),       //
                               left(EqOp),        //
                               left(lit<"&">),    //
                               left(lit<"^">),    //
                               left(lit<"|">),    //
                               right(lit<"&&">),  //
                               right(lit<"||">))> {};

  // Native Expression chooses one assignment or conditional suffix after
  // the logical ladder; both conditional arms recurse at the same level.
  struct AssignExpr
      : rule<create<ast::AssignExpr>(
                 assign<&ast::AssignExpr::target>(ref<Ladder>) +
                 assign<&ast::AssignExpr::op>(AssignOp) +
                 assign<&ast::AssignExpr::value>(ref<AssignExpr>)) |
             create<ast::CondExpr>(
                 assign<&ast::CondExpr::cond>(ref<Ladder>) + lit<"?"> +
                 assign<&ast::CondExpr::thenValue>(ref<AssignExpr>) + lit<":"> +
                 assign<&ast::CondExpr::elseValue>(ref<AssignExpr>)) |
             ref<Ladder>> {};

  struct Expression : infix<AssignExpr, ast::BinaryExpr, left(lit<",">)> {};

  // ---- statements ----

  // A closed statement needs no separator: a block, a declaration or a control
  // statement that ends with a `}` or a `;`. `Last` is the statement that
  // another one ends with.
  struct ClosedBody
      : rule<ref<ClosedStatement> | create<ast::EmptyStmt>(lit<";">)> {};
  struct StatementOrEmpty : rule<ref<ClosedBody> | ref<OpenStatement>> {};

  template <auto Body>
  static constexpr auto statement_item =
      (append<Body>(ref<ClosedStatement>) + LeadingSeps) |
      (append<Body>(ref<OpenStatement>) + StatementSep);

  struct BlockStmt
      : rule<lit<"{"> + LeadingSeps +
             many(statement_item<&ast::BlockStmt::body>) + lit<"}">> {};

  struct ExprStmt : rule<assign<&ast::ExprStmt::value>(ref<Expression>)> {};

  struct ConstDecl
      : rule<kw<"const"> + assign<&ast::ConstDecl::name>(ref<IDENT>) +
             lit<"="> + assign<&ast::ConstDecl::value>(ref<ConstLiteral>) +
             StatementEnd> {};

  struct EnumItem : rule<assign<&ast::EnumItem::name>(ref<IDENT>) +
                         option(lit<"="> + assign<&ast::EnumItem::value>(
                                               ref<ConstLiteral>))> {};

  struct EnumDecl
      : rule<kw<"enum"> + assign<&ast::EnumDecl::name>(ref<IDENT>) + lit<"{"> +
             many(append<&ast::EnumDecl::items>(ref<EnumItem>) +
                  option(lit<",">)) +
             lit<"}">> {};

  struct VarItem
      : rule<assign<&ast::VarItem::name>(ref<IDENT>) +
             option(lit<"="> + assign<&ast::VarItem::init>(ref<AssignExpr>))> {
  };

  struct VarDeclarationList
      : rule<create<ast::LocalVarDecl> +
             some(append<&ast::LocalVarDecl::vars>(ref<VarItem>), lit<",">)> {};

  template <class Last>
  struct LocalFunction
      : rule<kw<"local"> +
             assign<&ast::LocalFunctionDecl::func>(ref<FunctionDecl<Last>>)> {};
  struct LocalDeclaration : rule<kw<"local"> + ref<VarDeclarationList>> {};

  template <class Last>
  struct FunctionDecl
      : rule<kw<"function"> + append<&ast::FunctionDecl::path>(ref<IDENT>) +
             many(lit<"::"> + append<&ast::FunctionDecl::path>(
                                  ref<IDENT> | kw<"constructor">)) +
             option(lit<"["> +
                    assign<&ast::FunctionDecl::environment>(ref<AssignExpr>) +
                    lit<"]">) +
             lit<"("> +
             option(
                 (some(append<&ast::FunctionDecl::params>(ref<Param>),
                       lit<",">) +
                  option(lit<","> + option(flag<&ast::FunctionDecl::variadic>(
                                        lit<"...">))))  //
                 | flag<&ast::FunctionDecl::variadic>(lit<"...">)) +
             lit<")"> + assign<&ast::FunctionDecl::body>(ref<Last>)> {};

  struct ConstructorDecl
      : rule<kw<"constructor"> +
             option(
                 lit<"["> +
                 assign<&ast::ConstructorDecl::environment>(ref<AssignExpr>) +
                 lit<"]">) +
             lit<"("> +
             option((some(append<&ast::ConstructorDecl::params>(ref<Param>),
                          lit<",">) +
                     option(lit<","> +
                            option(flag<&ast::ConstructorDecl::variadic>(
                                lit<"...">))))  //
                    | flag<&ast::ConstructorDecl::variadic>(lit<"...">)) +
             lit<")"> +
             assign<&ast::ConstructorDecl::body>(ref<StatementOrEmpty>)> {};

  struct ClassMember
      : rule<option(lit<"</"> +
                    many(!kw<"constructor"> +
                         append<&ast::ClassMember::attrs>(ref<KeyValue>) +
                         option(lit<",">)) +
                    lit<"/>">) +
             option(flag<&ast::ClassMember::isStatic>(kw<"static">)) +
             assign<&ast::ClassMember::member>(
                 ref<ConstructorDecl>  //
                 | ref<KeyValue>       //
                 | ref<FunctionDecl<StatementOrEmpty>>)> {};

  struct ClassDecl
      : rule<kw<"class"> + assign<&ast::ClassDecl::target>(ref<PostfixExpr>) +
             class_body<&ast::ClassDecl::base, &ast::ClassDecl::members>> {};

  template <class Last>
  struct ForStmt
      : rule<kw<"for"> + lit<"("> +
             option(assign<&ast::ForStmt::init>(
                 ref<LocalDeclaration> | ref<LocalFunction<StatementOrEmpty>> |
                 ref<ExprStmt>)) +
             lit<";"> + option(assign<&ast::ForStmt::cond>(ref<Expression>)) +
             lit<";"> + option(assign<&ast::ForStmt::step>(ref<Expression>)) +
             lit<")"> + assign<&ast::ForStmt::body>(ref<Last>)> {};

  template <class Last>
  struct ForeachStmt
      : rule<kw<"foreach"> + lit<"("> +
             option(assign<&ast::ForeachStmt::indexName>(ref<IDENT>) +
                    lit<",">) +
             assign<&ast::ForeachStmt::valueName>(ref<IDENT>) + kw<"in"> +
             assign<&ast::ForeachStmt::collection>(ref<Expression>) + lit<")"> +
             assign<&ast::ForeachStmt::body>(ref<Last>)> {};

  template <class Last>
  struct WhileStmt : rule<kw<"while"> + lit<"("> +
                          assign<&ast::WhileStmt::cond>(ref<Expression>) +
                          lit<")"> + assign<&ast::WhileStmt::body>(ref<Last>)> {
  };

  struct DoWhileStmt
      : rule<kw<"do"> + assign<&ast::DoWhileStmt::body>(ref<StatementOrEmpty>) +
             kw<"while"> + lit<"("> +
             assign<&ast::DoWhileStmt::cond>(ref<Expression>) + lit<")">> {};

  static constexpr auto IfHead = kw<"if"> + lit<"("> +
                                 assign<&ast::IfStmt::cond>(ref<Expression>) +
                                 lit<")">;
  // An open statement before `else` ends with a `;` or a line end.
  template <class Last>
  struct IfStmt
      : rule<IfHead +
             (((assign<&ast::IfStmt::thenBranch>(ref<ClosedBody>) |
                (assign<&ast::IfStmt::thenBranch>(ref<OpenStatement>) +
                 (!SameLine | lit<";">))) +
               kw<"else"> + assign<&ast::IfStmt::elseBranch>(ref<Last>)) |
              (assign<&ast::IfStmt::thenBranch>(ref<Last>) +
               !(option(lit<";">) + kw<"else">)))> {};
  // `if (a) b = {} else c`: nothing separates `b = {}` from `else`. Such an
  // `if` is an open statement, whatever it ends with.
  struct OneLineIf
      : rule<create<ast::IfStmt>(
            IfHead + assign<&ast::IfStmt::thenBranch>(ref<OpenStatement>) +
            SameLine + kw<"else"> +
            assign<&ast::IfStmt::elseBranch>(ref<StatementOrEmpty>))> {};

  struct SwitchCase
      : rule<kw<"case"> + assign<&ast::SwitchCase::value>(ref<Expression>) +
             lit<":"> + LeadingSeps +
             many(statement_item<&ast::SwitchCase::body>)> {};

  struct DefaultCase : rule<kw<"default"> + lit<":"> + LeadingSeps +
                            many(statement_item<&ast::DefaultCase::body>)> {};

  struct SwitchStmt
      : rule<kw<"switch"> + lit<"("> +
             assign<&ast::SwitchStmt::value>(ref<Expression>) + lit<")"> +
             lit<"{"> + many(append<&ast::SwitchStmt::cases>(ref<SwitchCase>)) +
             option(assign<&ast::SwitchStmt::defaultCase>(ref<DefaultCase>)) +
             lit<"}">> {};

  template <class Last>
  struct TryStmt
      : rule<kw<"try"> + assign<&ast::TryStmt::body>(ref<StatementOrEmpty>) +
             kw<"catch"> + lit<"("> +
             assign<&ast::TryStmt::catchName>(ref<IDENT>) + lit<")"> +
             assign<&ast::TryStmt::catchBody>(ref<Last>)> {};

  struct ReturnStmt
      : rule<kw<"return"> +
             (StatementEnd |
              (SameLine + assign<&ast::ReturnStmt::value>(ref<Expression>)))> {
  };

  struct BreakStmt : rule<create<ast::BreakStmt>(kw<"break">)> {};
  struct ContinueStmt : rule<create<ast::ContinueStmt>(kw<"continue">)> {};

  struct YieldStmt
      : rule<kw<"yield"> +
             (StatementEnd |
              (SameLine + assign<&ast::YieldStmt::value>(ref<Expression>)))> {};

  struct ThrowStmt
      : rule<kw<"throw"> + assign<&ast::ThrowStmt::value>(ref<Expression>)> {};

  template <class Last>
  struct EndingWith : rule<ref<FunctionDecl<Last>>     //
                           | ref<LocalFunction<Last>>  //
                           | ref<ForStmt<Last>>        //
                           | ref<ForeachStmt<Last>>    //
                           | ref<WhileStmt<Last>>      //
                           | ref<IfStmt<Last>>         //
                           | ref<TryStmt<Last>>> {};
  struct ClosedStatement : rule<ref<BlockStmt>     //
                                | ref<ClassDecl>   //
                                | ref<EnumDecl>    //
                                | ref<SwitchStmt>  //
                                | ref<EndingWith<ClosedBody>>> {};
  struct OpenStatement
      : rule<ref<EndingWith<OpenStatement>>  //
             | ref<OneLineIf>                //
             | ref<ConstDecl>                //
             | ref<LocalDeclaration>         //
             | ref<DoWhileStmt>              //
             | ref<ReturnStmt>               //
             | ref<BreakStmt>                //
             | ref<ContinueStmt>             //
             | ref<YieldStmt>                //
             | ref<ThrowStmt>                //
             | (!(kw<"class"> | kw<"function"> | lit<"{">)+ref<ExprStmt>)> {};

  struct Chunk : rule<create<ast::Chunk> + LeadingSeps +
                      many(statement_item<&ast::Chunk::body>)> {};

  using entry = Chunk;
  using ignored = list<WS, SL_COMMENT, ML_COMMENT>;
};

}  // namespace squirrel
