#pragma once

#include "cursiv/grammar/GrammarSpec.hpp"
#include "zig/Literal.hpp"
#include "zig/ast.hpp"

namespace zig {

inline constexpr auto rawText = [](cursiv::Parts parts) -> std::string_view {
  if (parts.empty() || parts.front().empty() || parts.back().empty()) return {};
  const auto first = parts.front();
  const auto last = parts.back();
  return {first.data(),
          static_cast<std::size_t>(last.data() + last.size() - first.data())};
};

struct Zig : cursiv::GrammarSpec {
  struct WS : terminal<some(cr<R"( \t\r\n)">)> {};

  // Empty line comments stop before the newline; /// and //! stay
  // documentation.
  struct LineComment : terminal<lit<"//"> + !(lit<"/", !lit<"/">> |
                                              lit<"!">)+many(cr<R"(^\r\n)">)> {
  };

  struct DocComment
      : terminal<lit<"///"> + option(cr<R"(^/\r\n)"> + many(cr<R"(^\r\n)">))> {
  };
  struct ContainerDocComment : terminal<lit<"//!"> + many(cr<R"(^\r\n)">)> {};

  struct DocComments : rule<as<rawText>(some(ref<DocComment>))> {};
  struct ContainerDocComments
      : rule<as<rawText>(some(ref<ContainerDocComment>))> {};

  static constexpr auto Letter = cr<"a-zA-Z_">;
  static constexpr auto LetterOrDigit = w;
  static constexpr auto Escape =
      lit<"\\"> + (cr<"nrt"> | lit<"\\"> | lit<"\""> | lit<"'"> |
                   (lit<"x"> + repeat<2>(cr<"0-9a-fA-F">)) |
                   (lit<"u{"> + some(cr<"0-9a-fA-F">) + lit<"}">));
  static constexpr auto QuotedBody =
      lit<"\""> + many(cr<R"(^\\"\x00-\x1f\x7f)"> | Escape) + lit<"\"">;
  static constexpr auto Reserved =
      kw<"addrspace", "align", "allowzero", "and", "anyframe", "anytype", "asm",
         "break", "callconv", "catch", "comptime", "const", "continue", "defer",
         "else", "enum", "errdefer", "error", "export", "extern", "fn", "for",
         "if", "inline", "noalias", "noinline", "nosuspend", "opaque", "or",
         "orelse", "packed", "pub", "resume", "return", "linksection", "struct",
         "suspend", "switch", "test", "threadlocal", "try", "union",
         "unreachable", "var", "volatile", "while">;
  struct IdentifierToken
      : terminal<as<checkedLiteral<false, true>>(
            (Letter + many(LetterOrDigit)) | (lit<"@"> + QuotedBody))> {};
  struct ID : rule<as<rawText>(!Reserved + ref<IdentifierToken>)> {};
  static constexpr auto word_boundary = LetterOrDigit;

  static constexpr auto LineString =
      lit<"\\\\"> + many(cr<R"(^\x00-\x1f\x7f)">) +
      option(lit<"\r", &lit<"\n">>) + &(lit<"\n"> | eof);
  struct QuotedString : terminal<as<checkedLiteral<>>(QuotedBody)> {};
  struct LineStringLiteral : terminal<LineString> {};
  struct STRINGLITERAL
      : rule<as<rawText>(ref<QuotedString> | some(ref<LineStringLiteral>))> {};
  struct CHARLITERAL
      : terminal<as<checkedLiteral<true>>(
            lit<"'"> + (cr<R"(^\\'\x00-\x1f\x7f)"> | Escape) + lit<"'">)> {};
  static constexpr auto NumberChars = w;
  static constexpr auto SignedExponent = cr<"eEpP"> + cr<"+-">;
  static constexpr auto FloatTail = many(NumberChars | SignedExponent);
  struct NUMBER : terminal<d + many(NumberChars) +
                           option((SignedExponent + FloatTail) |
                                  (lit<"."> + (NumberChars | SignedExponent) +
                                   FloatTail))> {};
  struct BUILTINIDENT : terminal<lit<"@"> + Letter + many(LetterOrDigit)> {};

  // --- forward declarations -------------------------------------------

  struct ContainerMembers;
  struct ContainerField;
  struct ParamDecl;
  struct VarDeclProto;
  struct Block;
  struct Statement;
  struct VarDeclExprStmt;
  struct Expr;
  struct AssignExpr;
  struct SimpleAssignExpr;
  struct TypeExpr;
  struct PrefixTypeExpr;
  struct PrimaryExpr;
  struct IfExpr;
  struct LoopExpr;
  struct SwitchExpr;
  struct ContainerDecl;

  // --- operator groups ---------------------------------------------------

  // Every `=` is this one terminal: a second spelling lexes as a second token.
  static constexpr auto Assign = lit<"=", !cr<"=>">>;

  static constexpr auto AssignOp =
      lit<"<<|="> | lit<"<<="> | lit<">>="> | lit<"*|="> | lit<"+|="> |
      lit<"-|="> | lit<"*%="> | lit<"+%="> | lit<"-%="> | lit<"*="> |
      lit<"/="> | lit<"%="> | lit<"+="> | lit<"-="> | lit<"&="> | lit<"^="> |
      lit<"|="> | Assign;

  static constexpr auto CompareOp = lit<"=="> | lit<"!="> | lit<"<="> |
                                    lit<">="> | lit<"<", !cr<"<">> |
                                    lit<">", !cr<">">>;

  // An infix operator hands over text; catch's optional `|payload|` gives it
  // structure, so it needs a data rule (a converter, not a node) rather than
  // a plain literal union.
  struct CatchOp
      : rule<as<rawText>(kw<"catch"> + option(lit<"|"> + ref<ID> + lit<"|">))> {
  };
  static constexpr auto BitwiseOp = lit<"&", !cr<"=">> | lit<"^", !cr<"=">> |
                                    lit<"|", !cr<"|=">> | kw<"orelse"> |
                                    ref<CatchOp>;

  static constexpr auto BitShiftOp =
      lit<"<<|"> | lit<"<<", !cr<"|=">> | lit<">>", !cr<"=">>;

  static constexpr auto AdditionOp = lit<"++"> | lit<"+%"> | lit<"+|"> |
                                     lit<"+", !cr<"%|=">> | lit<"-%"> |
                                     lit<"-|"> | lit<"-", !cr<"%|=>">>;

  static constexpr auto MultiplyOp = lit<"||"> | lit<"*%"> | lit<"*|"> |
                                     lit<"*", !cr<"%|=">> | lit<"/", !cr<"=">> |
                                     lit<"%", !cr<"=">>;

  static constexpr auto PrefixOp = lit<"!"> | lit<"-%"> |
                                   lit<"-", !cr<"%|=>">> | lit<"~"> |
                                   lit<"&", !cr<"=">> | kw<"try">;

  // --- payloads, prefixes shared across statement/expr/type positions ---

  struct IfPrefix
      : rule<kw<"if"> + lit<"("> + assign<&ast::IfPrefix::cond>(ref<Expr>) +
             lit<")"> +
             option(lit<"|"> +
                    option(flag<&ast::IfPrefix::payloadPtr>(lit<"*">)) +
                    assign<&ast::IfPrefix::payload>(ref<ID>) + lit<"|">)> {};

  struct WhilePrefix
      : rule<kw<"while"> + lit<"("> +
             assign<&ast::WhilePrefix::cond>(ref<Expr>) + lit<")"> +
             option(lit<"|"> +
                    option(flag<&ast::WhilePrefix::payloadPtr>(lit<"*">)) +
                    assign<&ast::WhilePrefix::payload>(ref<ID>) + lit<"|">) +
             option(lit<":"> + lit<"("> +
                    assign<&ast::WhilePrefix::continueExpr>(ref<AssignExpr>) +
                    lit<")">)> {};

  struct ForItem
      : rule<assign<&ast::ForItem::value>(ref<Expr>) +
             option(flag<&ast::ForItem::isRange>(lit<"..">) +
                    option(assign<&ast::ForItem::rangeEnd>(ref<Expr>)))> {};

  struct PtrListItem : rule<option(flag<&ast::PtrListItem::ptr>(lit<"*">)) +
                            assign<&ast::PtrListItem::name>(ref<ID>)> {};

  struct ForPrefix
      : rule<kw<"for"> + lit<"("> +
             some(append<&ast::ForPrefix::items>(ref<ForItem>), lit<",">,
                  trailing) +
             lit<")"> + lit<"|"> +
             some(append<&ast::ForPrefix::payload>(ref<PtrListItem>), lit<",">,
                  trailing) +
             lit<"|">> {};

  // --- switch ---------------------------------------------------------

  struct SwitchItem
      : rule<assign<&ast::SwitchItem::value>(ref<Expr>) +
             option(flag<&ast::SwitchItem::isRange>(lit<"...">) +
                    assign<&ast::SwitchItem::rangeEnd>(ref<Expr>))> {};

  struct SwitchProng
      : rule<option(flag<&ast::SwitchProng::inlineProng>(kw<"inline">)) +
             ((some(append<&ast::SwitchProng::items>(ref<SwitchItem>), lit<",">,
                    trailing)) |
              flag<&ast::SwitchProng::isElse>(kw<"else">)) +
             lit<"=>"> +
             option(lit<"|"> +
                    append<&ast::SwitchProng::payload>(ref<PtrListItem>) +
                    option(lit<","> + append<&ast::SwitchProng::payload>(
                                          ref<PtrListItem>)) +
                    lit<"|">) +
             assign<&ast::SwitchProng::value>(ref<SimpleAssignExpr>)> {};

  static constexpr auto SwitchExprBody =
      kw<"switch"> + lit<"("> + assign<&ast::SwitchExpr::value>(ref<Expr>) +
      lit<")"> + lit<"{"> +
      many(append<&ast::SwitchExpr::prongs>(ref<SwitchProng>), lit<",">,
           trailing) + lit<"}">;
  struct SwitchExpr : rule<SwitchExprBody> {};

  // --- blocks and statements -------------------------------------------

  static constexpr auto BlockBody =
      lit<"{"> + many(append<&ast::Block::statements>(ref<Statement>)) +
      lit<"}">;
  struct Block : rule<BlockBody> {};

  struct LabeledBlock
      : rule<option(assign<&ast::Block::label>(ref<ID>) + lit<":">) +
             BlockBody> {};

  // A branch that opens a block is the block form, as in Zig's ordered choice.
  static constexpr auto BlockStart = lit<"{"> | (ref<ID> + lit<":"> + lit<"{">);

  static constexpr auto ForBlockTail =
      option(kw<"else"> + assign<&ast::Loop::elseBranch>(ref<Statement>));
  static constexpr auto ForAssignTail =
      lit<";"> | (kw<"else"> + assign<&ast::Loop::elseBranch>(ref<Statement>));
  static constexpr auto WhileElsePayload =
      option(lit<"|"> + assign<&ast::Loop::elsePayload>(ref<ID>) + lit<"|">);
  static constexpr auto WhileBlockTail =
      option(kw<"else"> + WhileElsePayload +
             assign<&ast::Loop::elseBranch>(ref<Statement>));
  static constexpr auto WhileAssignTail =
      lit<";"> | (kw<"else"> + WhileElsePayload +
                  assign<&ast::Loop::elseBranch>(ref<Statement>));

  static constexpr auto LoopStmtBody =
      option(flag<&ast::Loop::inlineLoop>(kw<"inline">)) +
      ((assign<&ast::Loop::forPrefix>(ref<ForPrefix>) +
        ((assign<&ast::Loop::thenBranch>(ref<LabeledBlock>) + ForBlockTail)  //
         | (!BlockStart + assign<&ast::Loop::thenBranch>(ref<AssignExpr>) +
            ForAssignTail)))  //
       | (assign<&ast::Loop::whilePrefix>(ref<WhilePrefix>) +
          ((assign<&ast::Loop::thenBranch>(ref<LabeledBlock>) +
            WhileBlockTail)  //
           | (!BlockStart + assign<&ast::Loop::thenBranch>(ref<AssignExpr>) +
              WhileAssignTail))));

  struct LabeledLoopStmt
      : rule<option(assign<&ast::Loop::label>(ref<ID>) + lit<":">) +
             LoopStmtBody> {};

  struct LabeledSwitch
      : rule<option(assign<&ast::SwitchExpr::label>(ref<ID>) + lit<":">) +
             SwitchExprBody> {};

  struct LabeledStatement
      : rule<ref<LabeledBlock> | ref<LabeledLoopStmt> | ref<LabeledSwitch>> {};

  struct IfStmt
      : rule<assign<&ast::IfExpr::prefix>(ref<IfPrefix>) +
             ((assign<&ast::IfExpr::thenBranch>(ref<LabeledBlock>) +
               option(kw<"else"> +
                      option(lit<"|"> +
                             assign<&ast::IfExpr::elsePayload>(ref<ID>) +
                             lit<"|">) +
                      assign<&ast::IfExpr::elseBranch>(ref<Statement>))) |
              (!BlockStart + assign<&ast::IfExpr::thenBranch>(ref<AssignExpr>) +
               (lit<";"> |
                (kw<"else"> +
                 option(lit<"|"> + assign<&ast::IfExpr::elsePayload>(ref<ID>) +
                        lit<"|">) +
                 assign<&ast::IfExpr::elseBranch>(ref<Statement>)))))> {};

  struct ComptimeStmt
      : rule<kw<"comptime"> +
             (assign<&ast::ComptimeStmt::body>(ref<LabeledBlock>) |
              assign<&ast::ComptimeStmt::body>(ref<VarDeclExprStmt>))> {};

  struct BlockExprStatement
      : rule<ref<LabeledBlock> | (ref<AssignExpr> + lit<";">)> {};

  struct VarDeclExprStmt
      : rule<((append<&ast::VarDeclExprStmt::lhs>(ref<VarDeclProto>) +
               many(lit<","> + append<&ast::VarDeclExprStmt::lhs>(
                                   ref<VarDeclProto> | ref<Expr>)) +
               assign<&ast::VarDeclExprStmt::op>(Assign) +
               assign<&ast::VarDeclExprStmt::value>(ref<Expr>)) |
              (append<&ast::VarDeclExprStmt::lhs>(ref<Expr>) +
               option((assign<&ast::VarDeclExprStmt::op>(AssignOp) +
                       assign<&ast::VarDeclExprStmt::value>(ref<Expr>)) |
                      (some(lit<","> + append<&ast::VarDeclExprStmt::lhs>(
                                           ref<VarDeclProto> | ref<Expr>)) +
                       assign<&ast::VarDeclExprStmt::op>(Assign) +
                       assign<&ast::VarDeclExprStmt::value>(ref<Expr>)))))  //
             + lit<";">> {};

  struct Statement
      : rule<(kw<"nosuspend"> +
              assign<&ast::NosuspendStmt::body>(ref<BlockExprStatement>)) |
             (kw<"suspend"> +
              assign<&ast::SuspendStmt::body>(ref<BlockExprStatement>))  //
             | (kw<"defer"> +
                assign<&ast::DeferStmt::body>(ref<BlockExprStatement>))  //
             | (kw<"errdefer"> +
                option(lit<"|"> + assign<&ast::ErrdeferStmt::payload>(ref<ID>) +
                       lit<"|">) +
                assign<&ast::ErrdeferStmt::body>(ref<BlockExprStatement>))  //
             | ref<ComptimeStmt>                                            //
             | ref<IfStmt>                                                  //
             | ref<LabeledStatement>                                        //
             // The spec's choice is ordered: a statement opening on one of
             // these words is that statement form, never an expression.
             | (!(kw<"comptime", "nosuspend", "if", "while", "for", "inline",
                     "switch"> |
                  lit<"{">)+ref<VarDeclExprStmt>)> {};

  // --- expression ladder -------------------------------------------------

  // Prefix operators bind tightest; a comparison reads at most one operator.
  struct Expr
      : infix<PrimaryExpr, ast::BinaryExpr,
              levels(prefix<ast::UnaryExpr>(PrefixOp), left(MultiplyOp),
                     left(AdditionOp), left(BitShiftOp), left(BitwiseOp),
                     nonassoc(CompareOp), left(kw<"and">), left(kw<"or">))> {};

  struct AssignExpr
      : rule<(append<&ast::AssignExpr::lhs>(ref<Expr>) +
              ((assign<&ast::AssignExpr::op>(AssignOp) +
                assign<&ast::AssignExpr::value>(ref<Expr>))  //
               | (some(lit<","> + append<&ast::AssignExpr::lhs>(ref<Expr>)) +
                  assign<&ast::AssignExpr::op>(Assign) +
                  assign<&ast::AssignExpr::value>(ref<Expr>))))  //
             | ref<Expr>> {};

  struct SimpleAssignExpr
      : rule<(append<&ast::AssignExpr::lhs>(ref<Expr>) +
              assign<&ast::AssignExpr::op>(AssignOp) +
              assign<&ast::AssignExpr::value>(ref<Expr>))  //
             | ref<Expr>> {};

  // --- primary_expr: control flow and blocks ------------------------

  struct AsmOutputItem
      : rule<lit<"["> + assign<&ast::AsmOutputItem::symbol>(ref<ID>) +
             lit<"]"> +
             assign<&ast::AsmOutputItem::constraint>(ref<STRINGLITERAL>) +
             lit<"("> +
             ((lit<"->"> + assign<&ast::AsmOutputItem::type>(ref<TypeExpr>))  //
              | assign<&ast::AsmOutputItem::name>(ref<ID>)) +
             lit<")">> {};

  struct AsmInputItem
      : rule<lit<"["> + assign<&ast::AsmInputItem::symbol>(ref<ID>) + lit<"]"> +
             assign<&ast::AsmInputItem::constraint>(ref<STRINGLITERAL>) +
             lit<"("> + assign<&ast::AsmInputItem::value>(ref<Expr>) +
             lit<")">> {};

  struct AsmExpr
      : rule<kw<"asm"> +
             option(flag<&ast::AsmExpr::isVolatile>(kw<"volatile">)) +
             lit<"("> + assign<&ast::AsmExpr::code>(ref<Expr>) +
             option(
                 lit<":"> +
                 many(append<&ast::AsmExpr::outputs>(ref<AsmOutputItem>) +
                      lit<",">) +
                 option(append<&ast::AsmExpr::outputs>(ref<AsmOutputItem>)) +
                 option(
                     lit<":"> +
                     many(append<&ast::AsmExpr::inputs>(ref<AsmInputItem>) +
                          lit<",">) +
                     option(append<&ast::AsmExpr::inputs>(ref<AsmInputItem>)) +
                     option(lit<":"> +
                            assign<&ast::AsmExpr::clobbers>(ref<Expr>)))) +
             lit<")">> {};

  struct IfExprRule
      : rule<assign<&ast::IfExpr::prefix>(ref<IfPrefix>) +
             assign<&ast::IfExpr::thenBranch>(ref<Expr>) +
             option(kw<"else"> +
                    option(lit<"|"> +
                           assign<&ast::IfExpr::elsePayload>(ref<ID>) +
                           lit<"|">) +
                    assign<&ast::IfExpr::elseBranch>(ref<Expr>))> {};

  static constexpr auto ForExprBody = create<ast::Loop>(
      assign<&ast::Loop::forPrefix>(ref<ForPrefix>) +
      assign<&ast::Loop::thenBranch>(ref<Expr>) +
      option(kw<"else"> + assign<&ast::Loop::elseBranch>(ref<Expr>)));

  static constexpr auto WhileExprBody = create<ast::Loop>(
      assign<&ast::Loop::whilePrefix>(ref<WhilePrefix>) +
      assign<&ast::Loop::thenBranch>(ref<Expr>) +
      option(kw<"else"> +
             option(lit<"|"> + assign<&ast::Loop::elsePayload>(ref<ID>) +
                    lit<"|">) +
             assign<&ast::Loop::elseBranch>(ref<Expr>)));

  static constexpr auto LoopExprBody =
      option(flag<&ast::Loop::inlineLoop>(kw<"inline">)) +
      (ForExprBody | WhileExprBody);

  struct LabeledLoopExpr
      : rule<option(assign<&ast::Loop::label>(ref<ID>) + lit<":">) +
             LoopExprBody> {};

  struct FieldInit : rule<lit<"."> + assign<&ast::FieldInit::name>(ref<ID>) +
                          Assign + assign<&ast::FieldInit::value>(ref<Expr>)> {
  };

  struct InitList
      : rule<lit<"{"> +
             option((some(append<&ast::InitList::fields>(ref<FieldInit>),
                          lit<",">, trailing))  //
                    | (some(append<&ast::InitList::values>(ref<Expr>), lit<",">,
                            trailing))) +
             lit<"}">> {};

  struct CurlySuffixExpr
      : rule<(assign<&ast::TypedInit::type>(ref<PrefixTypeExpr>) +
              assign<&ast::TypedInit::list>(ref<InitList>))  //
             | ref<PrefixTypeExpr>> {};

  struct PrimaryExpr
      : rule<ref<AsmExpr>       //
             | ref<IfExprRule>  //
             | (kw<"break"> +
                option(lit<":"> + assign<&ast::BreakExpr::label>(ref<ID>)) +
                option(assign<&ast::BreakExpr::value>(ref<Expr>)))  //
             |
             (kw<"comptime"> + assign<&ast::ComptimeExpr::value>(ref<Expr>))  //
             | (kw<"nosuspend"> +
                assign<&ast::NosuspendExpr::value>(ref<Expr>))  //
             | (kw<"continue"> +
                option(lit<":"> + assign<&ast::ContinueExpr::label>(ref<ID>)) +
                option(assign<&ast::ContinueExpr::value>(ref<Expr>)))       //
             | (kw<"resume"> + assign<&ast::ResumeExpr::value>(ref<Expr>))  //
             | (kw<"return"> +
                option(assign<&ast::ReturnExpr::value>(ref<Expr>)))  //
             | ref<LabeledLoopExpr>                                  //
             | ref<Block>                                            //
             | ref<CurlySuffixExpr>> {};

  // --- type_expr chain (also every value's ultimate primary) -----------

  struct IdentifierListItem
      : rule<option(assign<&ast::IdentifierListItem::docComment>(
                 ref<DocComments>)) +
             assign<&ast::IdentifierListItem::name>(ref<ID>)> {};

  struct ErrorSetDecl
      : rule<kw<"error"> + lit<"{"> +
             many(append<&ast::ErrorSetDecl::errors>(ref<IdentifierListItem>) +
                  lit<",">) +
             option(
                 append<&ast::ErrorSetDecl::errors>(ref<IdentifierListItem>)) +
             lit<"}">> {};

  struct NamedContainerMembers;
  static constexpr auto StructKind =
      (assign<&ast::ContainerDecl::kind>(kw<"struct">) +
       option(lit<"("> + assign<&ast::ContainerDecl::arg>(ref<Expr>) +
              lit<")">)) |
      assign<&ast::ContainerDecl::kind>(kw<"opaque">);
  static constexpr auto NamedKind =
      (assign<&ast::ContainerDecl::kind>(kw<"enum">) +
       option(lit<"("> + assign<&ast::ContainerDecl::arg>(ref<Expr>) +
              lit<")">)) |
      (assign<&ast::ContainerDecl::kind>(kw<"union">) +
       option(lit<"("> +
              ((flag<&ast::ContainerDecl::unionEnumTag>(kw<"enum">) +
                option(lit<"("> +
                       assign<&ast::ContainerDecl::unionEnumArg>(ref<Expr>) +
                       lit<")">)) |
               assign<&ast::ContainerDecl::arg>(ref<Expr>)) +
              lit<")">));
  struct ContainerDecl
      : rule<option(assign<&ast::ContainerDecl::extPacked>(
                 kw<"extern", "packed">)) +
             ((StructKind + lit<"{"> +
               assign<&ast::ContainerDecl::body>(ref<ContainerMembers>) +
               lit<"}">) |
              (NamedKind + lit<"{"> +
               assign<&ast::ContainerDecl::body>(ref<NamedContainerMembers>) +
               lit<"}">))> {};

  struct GroupedExpr
      : rule<lit<"("> + assign<&ast::GroupedExpr::value>(ref<Expr>) +
             lit<")">> {};

  struct LabeledTypeExpr
      : rule<(assign<&ast::Block::label>(ref<ID>) + lit<":"> + BlockBody)  //
             | (option(assign<&ast::SwitchExpr::label>(ref<ID>) + lit<":">) +
                SwitchExprBody)> {};

  static constexpr auto ForTypeExprBody = create<ast::Loop>(
      assign<&ast::Loop::forPrefix>(ref<ForPrefix>) +
      assign<&ast::Loop::thenBranch>(ref<TypeExpr>) +
      option(kw<"else"> + assign<&ast::Loop::elseBranch>(ref<TypeExpr>)));

  static constexpr auto WhileTypeExprBody = create<ast::Loop>(
      assign<&ast::Loop::whilePrefix>(ref<WhilePrefix>) +
      assign<&ast::Loop::thenBranch>(ref<TypeExpr>) +
      option(kw<"else"> +
             option(lit<"|"> + assign<&ast::Loop::elsePayload>(ref<ID>) +
                    lit<"|">) +
             assign<&ast::Loop::elseBranch>(ref<TypeExpr>)));

  static constexpr auto LoopTypeExprBody =
      option(flag<&ast::Loop::inlineLoop>(kw<"inline">)) +
      (ForTypeExprBody | WhileTypeExprBody);

  struct LabeledLoopTypeExpr
      : rule<option(assign<&ast::Loop::label>(ref<ID>) + lit<":">) +
             LoopTypeExprBody> {};

  struct IfTypeExpr
      : rule<assign<&ast::IfExpr::prefix>(ref<IfPrefix>) +
             assign<&ast::IfExpr::thenBranch>(ref<TypeExpr>) +
             option(kw<"else"> +
                    option(lit<"|"> +
                           assign<&ast::IfExpr::elsePayload>(ref<ID>) +
                           lit<"|">) +
                    assign<&ast::IfExpr::elseBranch>(ref<TypeExpr>))> {};

  struct FnProto
      : rule<
            kw<"fn"> + option(assign<&ast::FnProto::name>(ref<ID>)) + lit<"("> +
            many(append<&ast::FnProto::params>(ref<ParamDecl>), lit<",">,
                 trailing) + lit<")"> +
            option(kw<"align"> + lit<"("> +
                   assign<&ast::FnProto::alignExpr>(ref<Expr>) + lit<")">) +
            option(kw<"addrspace"> + lit<"("> +
                   assign<&ast::FnProto::addrSpaceExpr>(ref<Expr>) + lit<")">) +
            option(kw<"linksection"> + lit<"("> +
                   assign<&ast::FnProto::linkSectionExpr>(ref<Expr>) +
                   lit<")">) +
            option(kw<"callconv"> + lit<"("> +
                   assign<&ast::FnProto::callConvExpr>(ref<Expr>) + lit<")">) +
            option(flag<&ast::FnProto::errorUnion>(lit<"!">)) +
            assign<&ast::FnProto::returnType>(ref<TypeExpr>)> {};

  // The modifier is possessive, as the spec's `?` is: `comptime u8` is a
  // comptime parameter, never a comptime type.
  struct ParamDecl
      : rule<option(assign<&ast::ParamDecl::docComment>(ref<DocComments>)) +
             (flag<&ast::ParamDecl::variadic>(lit<"...">) |
              (option(flag<&ast::ParamDecl::noalias>(kw<"noalias">) |
                      flag<&ast::ParamDecl::comptime>(kw<"comptime">)) +
               option(assign<&ast::ParamDecl::name>(ref<ID>) + lit<":">) +
               (flag<&ast::ParamDecl::anytype>(kw<"anytype">) |
                assign<&ast::ParamDecl::type>(ref<TypeExpr>))))> {};

  struct PrimaryTypeExpr
      : rule<(assign<&ast::BuiltinCall::name>(ref<BUILTINIDENT>) + lit<"("> +
              many(append<&ast::BuiltinCall::args>(ref<Expr>), lit<",">,
                   trailing) + lit<")">)  //
             | assign<&ast::CharLiteral::text>(ref<CHARLITERAL>)              //
             | ref<ContainerDecl>                                             //
             | (lit<"."> + assign<&ast::EnumLiteral::name>(ref<ID>))          //
             | (lit<"."> + ref<InitList>)                                     //
             | ref<ErrorSetDecl>                                              //
             | ref<FnProto>                                                   //
             | ref<GroupedExpr>                                               //
             | ref<LabeledTypeExpr>                                           //
             | assign<&ast::Identifier::name>(ref<ID>)                        //
             | assign<&ast::NumberLiteral::text>(ref<NUMBER>)                 //
             | (kw<"error"> + lit<"."> +
                assign<&ast::ErrorValue::name>(ref<ID>))       //
             | create<ast::AnyframeLit>(kw<"anyframe">)        //
             | create<ast::UnreachableLit>(kw<"unreachable">)  //
             | assign<&ast::StringLiteral::text>(ref<STRINGLITERAL>)> {};

  // A suffix binds to the operand before it: the expression never ends
  // before one (`..` and `...` still end it), which would hand the suffix to
  // a function type the operand ends.
  struct SuffixExpr
      : rule<ref<PrimaryTypeExpr> +
             many(nest<&ast::SliceExpr::object>(
                      lit<"["> + assign<&ast::SliceExpr::start>(ref<Expr>) +
                      lit<".."> +
                      option(assign<&ast::SliceExpr::end>(ref<Expr>)) +
                      option(lit<":"> +
                             assign<&ast::SliceExpr::sentinel>(ref<Expr>)) +
                      lit<"]">)  //
                  | nest<&ast::IndexExpr::object>(
                        lit<"["> + assign<&ast::IndexExpr::index>(ref<Expr>) +
                        lit<"]">)  //
                  | nest<&ast::MemberExpr::object>(
                        lit<"."> + assign<&ast::MemberExpr::field>(ref<ID>))  //
                  | nest<&ast::DerefExpr::object>(lit<".*">)                  //
                  | nest<&ast::OptionalUnwrapExpr::object>(lit<".?">)         //
                  |
                  nest<&ast::CallExpr::callee>(
                      lit<"("> +
                      many(append<&ast::CallExpr::args>(ref<Expr>), lit<",">,
                           trailing) +
                      lit<")">)) +
             !(cr<"(["> | lit<".", !cr<".">>)> {};

  struct ErrorUnionExpr
      : rule<(assign<&ast::ErrorUnionExpr::errorSet>(ref<SuffixExpr>) +
              lit<"!"> +
              assign<&ast::ErrorUnionExpr::payload>(ref<TypeExpr>))  //
             | ref<SuffixExpr>> {};

  // Shared by slice and many-ptr type modifiers: plain align, no bit range
  // (only a pointer type's align takes a bit range).
  struct TypeModifier
      : rule<assign<&ast::TypeModifier::kind>(
                 kw<"const", "volatile", "allowzero">)  //
             | (assign<&ast::TypeModifier::kind>(kw<"addrspace">) + lit<"("> +
                assign<&ast::TypeModifier::arg>(ref<Expr>) + lit<")">)  //
             | (assign<&ast::TypeModifier::kind>(kw<"align">) + lit<"("> +
                assign<&ast::TypeModifier::arg>(ref<Expr>) + lit<")">)> {};

  struct PtrTypeModifier
      : rule<ref<TypeModifier>  //
             | (assign<&ast::TypeModifier::kind>(kw<"align">) + lit<"("> +
                assign<&ast::TypeModifier::arg>(ref<Expr>) + lit<":"> +
                assign<&ast::TypeModifier::bitStart>(ref<Expr>) + lit<":"> +
                assign<&ast::TypeModifier::bitEnd>(ref<Expr>) + lit<")">)> {};

  struct PrefixTypeExpr
      : rule<
            (lit<"?"> + assign<&ast::OptionalType::base>(ref<TypeExpr>))  //
            | (kw<"anyframe"> + lit<"->"> +
               assign<&ast::AnyframeType::base>(ref<TypeExpr>))  //
            | (lit<"["> + lit<"*"> +
               option(flag<&ast::ManyPtrType::sentinelC>(lit<"c">)  //
                      | (lit<":"> +
                         assign<&ast::ManyPtrType::sentinel>(ref<Expr>))) +
               lit<"]"> +
               many(append<&ast::ManyPtrType::modifiers>(ref<TypeModifier>)) +
               assign<&ast::ManyPtrType::base>(ref<TypeExpr>))  //
            | (lit<"["> +
               option(lit<":"> + assign<&ast::SliceType::sentinel>(ref<Expr>)) +
               lit<"]"> +
               many(append<&ast::SliceType::modifiers>(ref<TypeModifier>)) +
               assign<&ast::SliceType::base>(ref<TypeExpr>))  //
            | (lit<"["> + assign<&ast::ArrayType::size>(ref<Expr>) +
               option(lit<":"> + assign<&ast::ArrayType::sentinel>(ref<Expr>)) +
               lit<"]"> + assign<&ast::ArrayType::base>(ref<TypeExpr>))  //
            | (lit<"*"> +
               many(append<&ast::PtrType::modifiers>(ref<PtrTypeModifier>)) +
               assign<&ast::PtrType::base>(ref<TypeExpr>))  //
            | ref<ErrorUnionExpr>> {};

  // The forms whose last operand is a type an expression form would read
  // further: an expression reaches them only as that expression form.
  struct TypeExpr
      : rule<ref<PrefixTypeExpr> | ref<IfTypeExpr> | ref<LabeledLoopTypeExpr> |
             (kw<"comptime"> +
              assign<&ast::ComptimeExpr::value>(ref<TypeExpr>))> {};

  // --- container level ---------------------------------------------------

  struct TestDecl : rule<kw<"test"> +
                         option(assign<&ast::TestDecl::name>(
                             ref<STRINGLITERAL> | ref<ID>)) +
                         assign<&ast::TestDecl::body>(ref<Block>)> {};

  struct ComptimeDecl
      : rule<kw<"comptime"> + assign<&ast::ComptimeDecl::body>(ref<Block>)> {};

  struct VarDeclProto
      : rule<(flag<&ast::VarDeclProto::isConst>(kw<"const">) |
              kw<"var">)+assign<&ast::VarDeclProto::name>(ref<ID>) +
             option(lit<":"> +
                    assign<&ast::VarDeclProto::type>(ref<TypeExpr>)) +
             option(kw<"align"> + lit<"("> +
                    assign<&ast::VarDeclProto::alignExpr>(ref<Expr>) +
                    lit<")">) +
             option(kw<"addrspace"> + lit<"("> +
                    assign<&ast::VarDeclProto::addrSpaceExpr>(ref<Expr>) +
                    lit<")">) +
             option(kw<"linksection"> + lit<"("> +
                    assign<&ast::VarDeclProto::linkSectionExpr>(ref<Expr>) +
                    lit<")">)> {};

  struct GlobalVarDecl
      : rule<assign<&ast::GlobalVarDecl::proto>(ref<VarDeclProto>) +
             option(Assign + assign<&ast::GlobalVarDecl::value>(ref<Expr>)) +
             lit<";">> {};

  static constexpr auto DeclBody =
      create<ast::Decl>(
          option(assign<&ast::Decl::modifier>(kw<"export">)  //
                 |
                 (assign<&ast::Decl::modifier>(kw<"extern">) +
                  option(assign<&ast::Decl::externLib>(ref<STRINGLITERAL>)))  //
                 | assign<&ast::Decl::modifier>(kw<"inline">)                 //
                 | assign<&ast::Decl::modifier>(kw<"noinline">)) +
          assign<&ast::Decl::proto>(ref<FnProto>) +
          (lit<";">                                  //
           | assign<&ast::Decl::body>(ref<Block>)))  //
      |
      create<ast::Decl>(
          option(assign<&ast::Decl::modifier>(kw<"export">)  //
                 |
                 (assign<&ast::Decl::modifier>(kw<"extern">) +
                  option(assign<&ast::Decl::externLib>(ref<STRINGLITERAL>)))) +
          option(flag<&ast::Decl::threadlocal>(kw<"threadlocal">)) +
          assign<&ast::Decl::varDecl>(ref<GlobalVarDecl>));

  struct ContainerDeclaration
      : rule<ref<TestDecl>        //
             | ref<ComptimeDecl>  //
             | (option(assign<&ast::Decl::docComment>(ref<DocComments>)) +
                option(flag<&ast::Decl::pub>(kw<"pub">)) + DeclBody)> {};

  struct ContainerFieldRule
      : rule<option(
                 assign<&ast::ContainerField::docComment>(ref<DocComments>)) +
             option(flag<&ast::ContainerField::comptime>(kw<"comptime">)) +
             option(assign<&ast::ContainerField::name>(ref<ID>) + lit<":">) +
             assign<&ast::ContainerField::type>(ref<TypeExpr>) +
             option(kw<"align"> + lit<"("> +
                    assign<&ast::ContainerField::alignExpr>(ref<Expr>) +
                    lit<")">) +
             option(Assign + assign<&ast::ContainerField::value>(ref<Expr>))> {
  };

  struct NamedContainerField
      : rule<option(
                 assign<&ast::ContainerField::docComment>(ref<DocComments>)) +
             option(flag<&ast::ContainerField::comptime>(kw<"comptime">)) +
             assign<&ast::ContainerField::name>(ref<ID>) +
             option(lit<":"> +
                    assign<&ast::ContainerField::type>(ref<TypeExpr>)) +
             option(kw<"align"> + lit<"("> +
                    assign<&ast::ContainerField::alignExpr>(ref<Expr>) +
                    lit<")">) +
             option(Assign + assign<&ast::ContainerField::value>(ref<Expr>))> {
  };

  template <class Field>
  struct Members
      : rule<option(assign<&ast::ContainerMembers::docComment>(
                 ref<ContainerDocComments>)) +
             many(append<&ast::ContainerMembers::members>(
                      ref<ContainerDeclaration>) |
                  (append<&ast::ContainerMembers::members>(ref<Field>) +
                   lit<",">)) +
             option(append<&ast::ContainerMembers::members>(ref<Field>))> {};

  struct ContainerMembers : Members<ContainerFieldRule> {};
  struct NamedContainerMembers : Members<NamedContainerField> {};

  using entry = ContainerMembers;
  using ignored = WS;
  using hidden = list<LineComment>;
};

}  // namespace zig
