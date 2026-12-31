// Free-format COBOL 85: no column-position lexing. COPY/REPLACE text
// substitution is a separate preprocessing pass, out of scope here.
#pragma once

#include <cstddef>
#include <span>
#include <string>
#include <string_view>

#include "cobol85/ast.hpp"
#include "cursiv/grammar/GrammarSpec.hpp"

namespace cobol85 {

// Doubled delimiter -> one: `""` inside `"..."`, `''` inside `'...'`. The
// delimiter is whichever byte opened the match.
inline constexpr auto unquoteCobol = [](std::string_view t) {
  const char q = t.front();
  const std::string_view body = t.substr(1, t.size() - 2);
  if (body.find(q) == std::string_view::npos) return std::string(body);
  std::string out;
  out.reserve(body.size());
  for (std::size_t i = 0; i < body.size(); ++i) {
    out += body[i];
    if (body[i] == q) ++i;
  }
  return out;
};

// A multi-word phrase (`GREATER THAN OR EQUAL TO`, `WITH TEST AFTER`) has no
// single terminal to `assign<>` from; wrapping it in a rule with this
// converter reads the whole matched span as one string_view.
inline constexpr auto rawSpan = [](std::string_view t) { return t; };

struct Cobol85 : cursiv::GrammarSpec {
  // Identifiers carry internal hyphens (WORKING-STORAGE-COUNTER is one
  // word): a keyword must not match as a prefix of such a name.
  static constexpr auto word_boundary = cr<"a-zA-Z0-9_-">;

  struct WS : terminal<some(cr<R"( \t\f\v)">)> {};
  struct NEWLINE : terminal<option(lit<"\r">) + lit<"\n">> {};
  struct LINE_COMMENT : terminal<lit<"*>"> + many(cr<R"(^\r\n)">)> {};

  // The reserved words, minus punctuation and literal-machinery tokens.
  // IDENT refuses them all rather than the curated "also a name" subset ISO
  // COBOL permits.
  static constexpr auto Reserved = ikw<
      "ABORT", "ACCEPT", "ACCESS", "ADD", "ADDRESS", "ADVANCING", "AFTER",
      "ALIGNED", "ALL", "ALPHABET", "ALPHABETIC", "ALPHABETIC-LOWER",
      "ALPHABETIC-UPPER", "ALPHANUMERIC", "ALPHANUMERIC-EDITED", "ALSO",
      "ALTER", "ALTERNATE", "AND", "ANY", "ARE", "AREA", "AREAS", "AS",
      "ASCENDING", "ASCII", "ASSIGN", "ASSOCIATED-DATA",
      "ASSOCIATED-DATA-LENGTH", "AT", "ATTRIBUTE", "AUTHOR", "AUTO",
      "AUTO-SKIP", "BACKGROUND-COLOR", "BACKGROUND-COLOUR", "BASIS", "BEEP",
      "BEFORE", "BEGINNING", "BELL", "BINARY", "BIT", "BLANK", "BLINK", "BLOCK",
      "BOTTOM", "BOUNDS", "BY", "BYFUNCTION", "BYTITLE", "CALL", "CANCEL",
      "CAPABLE", "CCSVERSION", "CD", "CF", "CH", "CHAINING", "CHANGED",
      "CHANNEL", "CHARACTER", "CHARACTERS", "CLASS", "CLASS-ID", "CLOCK-UNITS",
      "CLOSE", "CLOSE-DISPOSITION", "COBOL", "CODE", "CODE-SET", "COL",
      "COLLATING", "COLUMN", "COMMA", "COMMITMENT", "COMMON", "COMMUNICATION",
      "COMP", "COMP-1", "COMP-2", "COMP-3", "COMP-4", "COMP-5", "COMPUTATIONAL",
      "COMPUTATIONAL-1", "COMPUTATIONAL-2", "COMPUTATIONAL-3",
      "COMPUTATIONAL-4", "COMPUTATIONAL-5", "COMPUTE", "COM-REG",
      "CONFIGURATION", "CONTAINS", "CONTENT", "CONTINUE", "CONTROL",
      "CONTROL-POINT", "CONTROLS", "CONVENTION", "CONVERTING", "COPY", "CORR",
      "CORRESPONDING", "COUNT", "CRUNCH", "CURRENCY", "CURSOR", "DATA",
      "DATA-BASE", "DATE", "DATE-COMPILED", "DATE-WRITTEN", "DAY",
      "DAY-OF-WEEK", "DBCS", "DE", "DEBUG-CONTENTS", "DEBUGGING", "DEBUG-ITEM",
      "DEBUG-LINE", "DEBUG-NAME", "DEBUG-SUB-1", "DEBUG-SUB-2", "DEBUG-SUB-3",
      "DECIMAL-POINT", "DECLARATIVES", "DEFAULT", "DEFAULT-DISPLAY",
      "DEFINITION", "DELETE", "DELIMITED", "DELIMITER", "DEPENDING",
      "DESCENDING", "DESTINATION", "DETAIL", "DFHRESP", "DFHVALUE", "DISABLE",
      "DISK", "DISPLAY", "DISPLAY-1", "DIVIDE", "DIVISION", "DONTCARE",
      "DOUBLE", "DOWN", "DUPLICATES", "DYNAMIC", "EBCDIC", "EGCS", "EGI",
      "ELSE", "EMI", "EMPTY-CHECK", "ENABLE", "END", "END-ACCEPT", "END-ADD",
      "END-CALL", "END-COMPUTE", "END-DELETE", "END-DIVIDE", "END-EVALUATE",
      "END-IF", "ENDING", "END-MULTIPLY", "END-OF-PAGE", "END-PERFORM",
      "END-READ", "END-RECEIVE", "END-RETURN", "END-REWRITE", "END-SEARCH",
      "END-START", "END-STRING", "END-SUBTRACT", "END-UNSTRING", "END-WRITE",
      "ENTER", "ENTRY", "ENTRY-PROCEDURE", "ENVIRONMENT", "EOL", "EOP", "EOS",
      "EQUAL", "ERASE", "ERROR", "ESCAPE", "ESI", "EVALUATE", "EVENT", "EVERY",
      "EXCEPTION", "EXCLUSIVE", "EXHIBIT", "EXIT", "EXPORT", "EXTEND",
      "EXTENDED", "EXTERNAL", "FALSE", "FD", "FILE", "FILE-CONTROL", "FILLER",
      "FINAL", "FIRST", "FOOTING", "FOR", "FOREGROUND-COLOR",
      "FOREGROUND-COLOUR", "FROM", "FULL", "FUNCTION", "FUNCTIONNAME",
      "FUNCTION-POINTER", "GENERATE", "GIVING", "GLOBAL", "GO", "GOBACK",
      "GREATER", "GRID", "GROUP", "HEADING", "HIGHLIGHT", "HIGH-VALUE",
      "HIGH-VALUES", "ID", "IDENTIFICATION", "IF", "IMPLICIT", "IMPORT", "IN",
      "INDEX", "INDEXED", "INDICATE", "INITIAL", "INITIALIZE", "INITIATE",
      "INPUT", "INPUT-OUTPUT", "INSPECT", "INSTALLATION", "INTEGER", "INTO",
      "INVALID", "INVOKE", "I-O", "I-O-CONTROL", "IS", "JUST", "JUSTIFIED",
      "KANJI", "KEPT", "KEY", "KEYBOARD", "LABEL", "LANGUAGE", "LAST", "LB",
      "LD", "LEADING", "LEFT", "LEFTLINE", "LENGTH", "LENGTH-CHECK", "LESS",
      "LIBACCESS", "LIBPARAMETER", "LIBRARY", "LIMIT", "LIMITS", "LINAGE",
      "LINAGE-COUNTER", "LINE", "LINE-COUNTER", "LINES", "LINKAGE", "LIST",
      "LOCAL", "LOCAL-STORAGE", "LOCK", "LONG-DATE", "LONG-TIME", "LOWER",
      "LOWLIGHT", "LOW-VALUE", "LOW-VALUES", "MEMORY", "MERGE", "MESSAGE",
      "MMDDYYYY", "MODE", "MODULES", "MORE-LABELS", "MOVE", "MULTIPLE",
      "MULTIPLY", "NAMED", "NATIONAL", "NATIONAL-EDITED", "NATIVE", "NEGATIVE",
      "NETWORK", "NEXT", "NO", "NO-ECHO", "NOT", "NULL-", "NULLS", "NUMBER",
      "NUMERIC", "NUMERIC-DATE", "NUMERIC-EDITED", "NUMERIC-TIME",
      "OBJECT-COMPUTER", "OCCURS", "ODT", "OF", "OFF", "OMITTED", "ON", "OPEN",
      "OPTIONAL", "OR", "ORDER", "ORDERLY", "ORGANIZATION", "OTHER", "OUTPUT",
      "OVERFLOW", "OVERLINE", "OWN", "PACKED-DECIMAL", "PADDING", "PAGE",
      "PAGE-COUNTER", "PASSWORD", "PERFORM", "PF", "PH", "PIC", "PICTURE",
      "PLUS", "POINTER", "PORT", "POSITION", "POSITIVE", "PRINTER", "PRINTING",
      "PRIVATE", "PROCEDURE", "PROCEDURE-POINTER", "PROCEDURES", "PROCEED",
      "PROCESS", "PROGRAM", "PROGRAM-ID", "PROGRAM-LIBRARY", "PROMPT", "PURGE",
      "QUEUE", "QUOTE", "QUOTES", "RANDOM", "RD", "READ", "READER", "REAL",
      "RECEIVE", "RECEIVED", "RECORD", "RECORDING", "RECORDS", "RECURSIVE",
      "REDEFINES", "REEL", "REF", "REFERENCE", "REFERENCES", "RELATIVE",
      "RELEASE", "REMAINDER", "REMARKS", "REMOTE", "REMOVAL", "REMOVE",
      "RENAMES", "REPLACE", "REPLACING", "REPORT", "REPORTING", "REPORTS",
      "REQUIRED", "RERUN", "RESERVE", "RESET", "RETURN", "RETURN-CODE",
      "RETURNING", "REVERSED", "REVERSE-VIDEO", "REWIND", "REWRITE", "RF", "RH",
      "RIGHT", "ROUNDED", "RUN", "SAME", "SAVE", "SCREEN", "SD", "SEARCH",
      "SECTION", "SECURE", "SECURITY", "SEGMENT", "SEGMENT-LIMIT", "SELECT",
      "SEND", "SENTENCE", "SEPARATE", "SEQUENCE", "SEQUENTIAL", "SET", "SHARED",
      "SHAREDBYALL", "SHAREDBYRUNUNIT", "SHARING", "SHIFT-IN", "SHIFT-OUT",
      "SHORT-DATE", "SIGN", "SIZE", "SORT", "SORT-CONTROL", "SORT-CORE-SIZE",
      "SORT-FILE-SIZE", "SORT-MERGE", "SORT-MESSAGE", "SORT-MODE-SIZE",
      "SORT-RETURN", "SOURCE", "SOURCE-COMPUTER", "SPACE", "SPACES",
      "SPECIAL-NAMES", "STANDARD", "STANDARD-1", "STANDARD-2", "START",
      "STATUS", "STOP", "STRING", "SUB-QUEUE-1", "SUB-QUEUE-2", "SUB-QUEUE-3",
      "SUBTRACT", "SUM", "SUPPRESS", "SYMBOL", "SYMBOLIC", "SYNC",
      "SYNCHRONIZED", "TABLE", "TALLY", "TALLYING", "TAPE", "TASK", "TERMINAL",
      "TERMINATE", "TEST", "TEXT", "THAN", "THEN", "THREAD", "THREAD-LOCAL",
      "THROUGH", "THRU", "TIME", "TIMER", "TIMES", "TITLE", "TO", "TODAYS-DATE",
      "TODAYS-NAME", "TOP", "TRAILING", "TRUE", "TRUNCATED", "TYPE", "TYPEDEF",
      "UNDERLINE", "UNIT", "UNSTRING", "UNTIL", "UP", "UPON", "USAGE", "USE",
      "USING", "VALUE", "VALUES", "VARYING", "VIRTUAL", "WAIT", "WHEN",
      "WHEN-COMPILED", "WITH", "WORDS", "WORKING-STORAGE", "WRITE", "YEAR",
      "YYYYDDD", "YYYYMMDD", "ZERO", "ZEROES", "ZERO-FILL", "ZEROS">;

  struct IDENT : terminal<!Reserved + some(cr<"0-9a-zA-Z">) +
                          many(some(cr<"-_">) + some(cr<"0-9a-zA-Z">))> {};

  struct RAW_STRINGLIT
      : terminal<(lit<"\""> + many(lit<"\"\""> | cr<R"(^"\r\n)">) + lit<"\"">) |
                 (lit<"'"> + many(lit<"''"> | cr<R"(^'\r\n)">) + lit<"'">)> {};
  struct STRINGLIT : rule<as<unquoteCobol>(ref<RAW_STRINGLIT>)> {};
  struct HEXLIT
      : terminal<cr<"Xx"> + ((lit<"\""> + some(cr<"0-9A-F">) + lit<"\"">) |
                             (lit<"'"> + some(cr<"0-9A-F">) + lit<"'">))> {};
  struct NULLLIT
      : terminal<cr<"Zz"> +
                 ((lit<"\""> + many(lit<"\"\""> | lit<"'"> | cr<R"(^"\r\n)">) +
                   lit<"\"">) |
                  (lit<"'"> + many(lit<"''"> | lit<"\""> | cr<R"(^'\r\n)">) +
                   lit<"'">))> {};
  struct DBCSLIT
      : terminal<cr<"GN"> +
                 ((lit<"\""> + many(lit<"\"\""> | lit<"'"> | cr<R"(^"\r\n)">) +
                   lit<"\"">) |
                  (lit<"'"> + many(lit<"''"> | lit<"\""> | cr<R"(^'\r\n)">) +
                   lit<"'">))> {};

  struct INTLIT : terminal<option(cr<"+-">) + some(d)> {};
  struct NUMLIT
      : terminal<option(cr<"+-">) + many(d) + (lit<"."> | lit<",">)+some(d) +
                 option(cr<"eE"> + option(cr<"+-">) + some(d))> {};

  // A trailing period is the sentence terminator (DOT_FS); a period inside a
  // PICTURE string or a decimal count is not -- the guard refuses DOT_FS
  // exactly where PICTURE's own dot must be read instead.
  struct DOT_FS : terminal<lit<"."> + (some(cr<R"( \t\r\n\f)">) | eof)> {};

  static constexpr auto blank = cr<R"( \t\f\v\r\n)">;
  // A PICTURE clause's body, read as one run: letters, digits and edit
  // characters with no internal space. A dot inside it is followed by one of
  // them, so the entry's closing period is never absorbed, even at the end.
  static constexpr auto PicChar =
      cr<"0-9A-Za-z$/:*()+<>-"> | (lit<","> + !blank);
  struct PICTURE : terminal<some(PicChar | (lit<"."> + PicChar))> {};

  struct EXECCICSLINE : terminal<lit<"*>EXECCICS"> + some(cr<R"( \t)">) +
                                 many(cr<R"(^\n\r})">) + cr<R"(\n\r})">> {};
  struct EXECSQLLINE : terminal<lit<"*>EXECSQL"> + some(cr<R"( \t)">) +
                                many(cr<R"(^\n\r})">) + cr<R"(\n\r})">> {};
  struct EXECSQLIMSLINE : terminal<lit<"*>EXECSQLIMS"> + some(cr<R"( \t)">) +
                                   many(cr<R"(^\n\r})">) + cr<R"(\n\r})">> {};
  // A comma or a semicolon followed by a space separates as a space does.
  struct SEPARATOR : terminal<cr<",;"> + &blank> {};
  // A comma glued to the next entry of a list.
  static constexpr auto listComma = option(lit<",", !blank>);
  // Between parentheses a comma is a token: one, no more, ends an argument.
  template <auto Body>
  static constexpr auto parenthesized =
      skip(ignore<WS, NEWLINE>, hide<LINE_COMMENT>, lit<"("> + Body + lit<")">);
  static constexpr auto argumentSeparator = lit<","> | lit<";">;
  struct COMMENTENTRYLINE
      : terminal<lit<"*>CE"> + some(cr<R"( \t)">) + many(cr<R"(^\n\r)">)> {};

  struct CobolWord : rule<ref<IDENT>> {};

  // ---- forward declarations (mutually recursive parser rules) ----
  struct ArithExpr;
  struct QualifierStep;
  struct SubscriptList;
  struct RefMod;
  struct Literal;
  struct ConditionRule;
  struct AbbrevCond;

  struct AcceptStatement;
  struct AddStatement;
  struct SubtractStatement;
  struct MultiplyStatement;
  struct DivideStatement;
  struct ComputeStatement;
  struct AlterStatement;
  struct CallStatement;
  struct CancelStatement;
  struct CloseStatement;
  struct ContinueStatement;
  struct DeleteStatement;
  struct EnableDisableStatement;
  struct DisplayStatement;
  struct EntryStatement;
  struct EvaluateStatement;
  struct EmbeddedStatement;
  struct ExhibitStatement;
  struct ExitStatement;
  struct GenerateStatement;
  struct GobackStatement;
  struct GoToStatement;
  struct IfStatement;
  struct InitializeStatement;
  struct InitiateStatement;
  struct InspectStatement;
  struct MergeStatement;
  struct MoveStatement;
  struct OpenStatement;
  struct PerformStatement;
  struct PurgeStatement;
  struct ReadStatement;
  struct ReceiveStatement;
  struct ReleaseStatement;
  struct ReturnStatement;
  struct RewriteStatement;
  struct SearchStatement;
  struct SendStatement;
  struct SetStatement;
  struct SortStatement;
  struct StartStatement;
  struct StopStatement;
  struct StringStatement;
  struct TerminateStatement;
  struct UnstringStatement;
  struct WriteStatement;

  struct FileDescriptionEntry;
  struct IdentificationDivision;

  // =========================== operands ===========================

  struct AllWord : rule<assign<&ast::Literal::text>(ikw<"ALL">)> {};
  struct AllOperand : rule<assign<&ast::ArithOperand::value>(ref<AllWord>)> {};

  struct Identifier
      : rule<assign<&ast::Identifier::name>(ref<CobolWord>) +
             many(ikw<"OF", "IN"> +
                  append<&ast::Identifier::qualifiers>(ref<CobolWord>)) +
             option(parenthesized<some(append<&ast::Identifier::subscripts>(
                                           ref<AllOperand> | ref<ArithExpr>),
                                       argumentSeparator)>) +
             option(parenthesized<assign<&ast::Identifier::refModStart>(
                                      ref<ArithExpr>) +
                                  lit<":"> +
                                  option(assign<&ast::Identifier::refModLength>(
                                      ref<ArithExpr>))>)> {};

  struct FunctionCall
      : rule<ikw<"FUNCTION"> +
             assign<&ast::FunctionCall::name>(
                 ikw<"INTEGER", "LENGTH", "RANDOM", "SUM", "WHEN-COMPILED"> |
                 ref<CobolWord>) +
             option(parenthesized<some(
                        append<&ast::FunctionCall::args>(ref<ArithExpr>),
                        argumentSeparator)>) +
             option(parenthesized<
                    assign<&ast::FunctionCall::refModStart>(ref<ArithExpr>) +
                    lit<":"> +
                    option(assign<&ast::FunctionCall::refModLength>(
                        ref<ArithExpr>))>)> {};

  struct SpecialRegister
      : rule<((assign<&ast::SpecialRegister::kind>(ikw<"ADDRESS">) + ikw<"OF"> +
               assign<&ast::SpecialRegister::operand>(ref<Identifier>)) |
              (assign<&ast::SpecialRegister::kind>(ikw<"LENGTH">) +
               option(ikw<"OF">) +
               assign<&ast::SpecialRegister::operand>(ref<Identifier>)) |
              assign<&ast::SpecialRegister::kind>(
                  ikw<"DATE", "DAY-OF-WEEK", "DAY", "DEBUG-CONTENTS",
                      "DEBUG-ITEM", "DEBUG-LINE", "DEBUG-NAME", "DEBUG-SUB-1",
                      "DEBUG-SUB-2", "DEBUG-SUB-3", "LINAGE-COUNTER",
                      "LINE-COUNTER", "PAGE-COUNTER", "RETURN-CODE", "SHIFT-IN",
                      "SHIFT-OUT", "SORT-CONTROL", "SORT-CORE-SIZE",
                      "SORT-FILE-SIZE", "SORT-MESSAGE", "SORT-MODE-SIZE",
                      "SORT-RETURN", "TALLY", "TIME", "WHEN-COMPILED">))> {};

  struct IdentifierOrRegister
      : rule<ref<FunctionCall> | ref<SpecialRegister> | ref<Identifier>> {};

  struct TrueWord : rule<assign<&ast::Literal::text>(ikw<"TRUE">)> {};
  struct FalseWord : rule<assign<&ast::Literal::text>(ikw<"FALSE">)> {};

  static constexpr auto SimpleLitValue =
      ref<STRINGLIT> | ref<HEXLIT> | ref<NULLLIT> | ref<DBCSLIT> |
      ikw<"HIGH-VALUES", "HIGH-VALUE", "LOW-VALUES", "LOW-VALUE", "NULLS",
          "NULL", "QUOTES", "QUOTE", "SPACES", "SPACE", "ZEROES", "ZEROS",
          "ZERO"> |
      ref<NUMLIT> | ref<INTLIT> | ikw<"TRUE", "FALSE">;
  static constexpr auto CicsLitArgument =
      ref<CobolWord> | ref<STRINGLIT> | ref<HEXLIT> | ref<NULLLIT> |
      ref<DBCSLIT> | ref<NUMLIT> | ref<INTLIT>;

  struct SimpleLit : rule<option(flag<&ast::Literal::all>(ikw<"ALL">)) +
                          assign<&ast::Literal::text>(SimpleLitValue)> {};

  struct CicsLit
      : rule<assign<&ast::Literal::text>(ikw<"DFHRESP", "DFHVALUE">) +
             (lit<"("> + CicsLitArgument + lit<")">)> {};

  struct Literal : rule<ref<SimpleLit> | ref<CicsLit>> {};
  static constexpr auto LiteralText =
      (option(ikw<"ALL">) + SimpleLitValue) |
      (ikw<"DFHRESP", "DFHVALUE"> + lit<"("> + CicsLitArgument + lit<")">);

  struct Basis : rule<(lit<"("> + ref<ArithExpr> + lit<")">) |
                      (assign<&ast::ArithOperand::value>(
                          ref<IdentifierOrRegister> | ref<Literal>))> {};

  struct SignedBasis : rule<(assign<&ast::ArithUnary::op>(lit<"+"> | lit<"-">) +
                             assign<&ast::ArithUnary::operand>(ref<Basis>)) |
                            ref<Basis>> {};

  struct ArithExpr : infix<SignedBasis, ast::ArithBinary,
                           levels(left(lit<"**">), left(lit<"*"> | lit<"/">),
                                  left(lit<"+"> | lit<"-">))> {};

  // ---- conditions ----

  // A relational operator is a multi-word phrase (`GREATER THAN OR EQUAL
  // TO`) as often as a symbol: `assign<>` needs one part with a value, so
  // the whole phrase is a rule of its own, read as raw text by rawSpan.
  struct RelSignOrOp
      : rule<as<rawSpan>(ikw<"POSITIVE", "NEGATIVE", "ZERO"> |
                         (ikw<"GREATER"> + option(ikw<"THAN">) + ikw<"OR"> +
                          ikw<"EQUAL"> + option(ikw<"TO">)) |
                         lit<">="> |
                         (ikw<"LESS"> + option(ikw<"THAN">) + ikw<"OR"> +
                          ikw<"EQUAL"> + option(ikw<"TO">)) |
                         lit<"<="> | (ikw<"GREATER"> + option(ikw<"THAN">)) |
                         lit<">"> | (ikw<"LESS"> + option(ikw<"THAN">)) |
                         lit<"<"> | (ikw<"EQUAL"> + option(ikw<"TO">)) |
                         lit<"="> | lit<"<>">)> {};
  struct RelOp
      : rule<as<rawSpan>((ikw<"GREATER"> + option(ikw<"THAN">) + ikw<"OR"> +
                          ikw<"EQUAL"> + option(ikw<"TO">)) |
                         lit<">="> |
                         (ikw<"LESS"> + option(ikw<"THAN">) + ikw<"OR"> +
                          ikw<"EQUAL"> + option(ikw<"TO">)) |
                         lit<"<="> | (ikw<"GREATER"> + option(ikw<"THAN">)) |
                         lit<">"> | (ikw<"LESS"> + option(ikw<"THAN">)) |
                         lit<"<"> | (ikw<"EQUAL"> + option(ikw<"TO">)) |
                         lit<"="> | lit<"<>">)> {};

  // One AND-run inside a parenthesized abbreviated combined relation: the
  // element right after an OR (or the whole list, if it opens on one),
  // itself followed by zero or more `AND <arith>` continuations.
  // Returns Condition: an AND step wraps the AbbrevCond in a CondBinary.
  struct AbbrevAndChain
      : rule<assign<&ast::AbbrevCond::value>(ref<ArithExpr>) +
             many(nest<&ast::CondBinary::left>(
                 assign<&ast::CondBinary::op>(ikw<"AND">) +
                 assign<&ast::CondBinary::right>(create<ast::AbbrevCond>(
                     assign<&ast::AbbrevCond::value>(ref<ArithExpr>)))))> {};

  // The plain form takes one right-hand ArithExpr (or none, for a sign
  // test); the abbreviated combined form -- `a relop (b AND c OR d)`, short
  // for `((a relop b) AND (a relop c)) OR (a relop d)` -- opens on the same
  // token an ordinary parenthesized ArithExpr does, so it stays a dead end
  // for the plain form (no `AND`/`OR` before the matching `)`) rather than
  // a real ambiguity. AND binds tighter than OR inside the list too (IBM's
  // Enterprise COBOL reference ties this construct to the same precedence
  // as an ordinary combined condition), so an OR step pulls in a whole
  // AND-run of its own rather than one bare element. Returns Condition: the
  // abbreviated form wraps the RelationCond in CondBinary nodes.
  struct RelationCond
      : rule<assign<&ast::RelationCond::left>(ref<ArithExpr>) +
             option(ikw<"IS", "ARE">) +
             option(flag<&ast::RelationCond::negated>(ikw<"NOT">)) +
             assign<&ast::RelationCond::op>(ref<RelSignOrOp>) +
             (option(assign<&ast::RelationCond::right>(ref<ArithExpr>)) |
              (lit<"("> + assign<&ast::RelationCond::right>(ref<ArithExpr>) +
               some(nest<&ast::CondBinary::left>(
                   (assign<&ast::CondBinary::op>(ikw<"AND">) +
                    assign<&ast::CondBinary::right>(create<ast::AbbrevCond>(
                        assign<&ast::AbbrevCond::value>(ref<ArithExpr>)))) |
                   (assign<&ast::CondBinary::op>(ikw<"OR">) +
                    assign<&ast::CondBinary::right>(ref<AbbrevAndChain>)))) +
               lit<")">))> {};

  struct ClassCond
      : rule<assign<&ast::ClassCond::subject>(ref<Identifier>) +
             option(ikw<"IS">) +
             option(flag<&ast::ClassCond::negated>(ikw<"NOT">)) +
             assign<&ast::ClassCond::className>(
                 ikw<"NUMERIC", "ALPHABETIC-LOWER", "ALPHABETIC-UPPER",
                     "ALPHABETIC", "DBCS", "KANJI"> |
                 ref<CobolWord>)> {};

  struct CondNameRef : rule<assign<&ast::CondNameRef::name>(ref<Identifier>)> {
  };

  struct StatedCondition : rule<(lit<"("> + ref<ConditionRule> + lit<")">) |
                                ref<RelationCond> | ref<ClassCond>> {};
  struct SimpleCondition : rule<ref<StatedCondition> | ref<CondNameRef>> {};

  template <class Condition>
  static constexpr auto maybeNegated =
      create<ast::CondNot>(ikw<"NOT"> +
                           assign<&ast::CondNot::operand>(ref<Condition>)) |
      ref<Condition>;
  struct CombinableCondition : rule<maybeNegated<SimpleCondition>> {};

  // `IS` is written before a relational operator or ZERO.
  struct AbbrevCond
      : rule<((option(flag<&ast::AbbrevCond::negated>(ikw<"NOT">)) +
               option(option(ikw<"IS">) +
                      assign<&ast::AbbrevCond::op>(ref<RelOp>))) |
              (ikw<"IS"> + flag<&ast::AbbrevCond::negated>(ikw<"NOT">) +
               assign<&ast::AbbrevCond::op>(ref<RelOp>)) |
              (ikw<"IS"> + &ikw<"ZERO", "ZEROS", "ZEROES">)) +
             ((lit<"("> + assign<&ast::AbbrevCond::value>(ref<ArithExpr>) +
               assign<&ast::AbbrevCond::nested>(ref<AbbrevCond>) + lit<")">) |
              assign<&ast::AbbrevCond::value>(ref<ArithExpr>))> {};

  // Left-deepening AND/OR chains: each iteration buries the condition built
  // so far as the new node's `left`, which is what `nest<>` is for -- it
  // must sit inline after the node it buries, not behind a separate ref<>.
  // Two tiers, not one: AND binds tighter than OR, so `a OR b AND c` reads
  // `a OR (b AND c)`.
  static constexpr auto andStep = nest<&ast::CondBinary::left>(
      assign<&ast::CondBinary::op>(ikw<"AND">) +
      (assign<&ast::CondBinary::right>(ref<CombinableCondition>) |
       assign<&ast::CondBinary::right>(ref<AbbrevCond>)));
  struct AndCondition : rule<ref<CombinableCondition> + many(andStep)> {};
  struct AbbrevAndCondition : rule<ref<AbbrevCond> + many(andStep)> {};

  static constexpr auto orStep = nest<&ast::CondBinary::left>(
      assign<&ast::CondBinary::op>(ikw<"OR">) +
      (assign<&ast::CondBinary::right>(ref<AndCondition>) |
       assign<&ast::CondBinary::right>(ref<AbbrevAndCondition>)));
  struct ConditionRule : rule<ref<AndCondition> + many(orStep)> {};

  // In an EVALUATE a name alone is a value: `AND` or `OR` follows the one that
  // starts a condition.
  struct EvaluateCondition
      : rule<(maybeNegated<StatedCondition> + many(andStep) + many(orStep)) |
             (maybeNegated<CondNameRef> +
              ((some(andStep) + many(orStep)) | some(orStep)))> {};

  // =========================== data division ===========================

  struct UsageWord
      : rule<as<rawSpan>(
            (ikw<"BINARY"> + option(ikw<"TRUNCATED", "EXTENDED">)) |
            ikw<"BIT", "COMP-1", "COMP-2", "COMP-3", "COMP-4", "COMP-5", "COMP",
                "COMPUTATIONAL-1", "COMPUTATIONAL-2", "COMPUTATIONAL-3",
                "COMPUTATIONAL-4", "COMPUTATIONAL-5", "COMPUTATIONAL",
                "CONTROL-POINT", "DATE", "DISPLAY-1", "DISPLAY", "DOUBLE",
                "EVENT", "FUNCTION-POINTER", "INDEX", "KANJI", "LOCK",
                "NATIONAL", "PACKED-DECIMAL", "POINTER", "PROCEDURE-POINTER",
                "REAL", "TASK">)> {};

  // Every clause of the three formats, inlined into one alternation: they all
  // write into the entry's one ast::DataItem. The level number's own spelling
  // (66/77/88) is not made a distinct token either, so RENAMES and a bare VALUE
  // clause are just two more alternatives here rather than a separate
  // production the parser must commit to before reading the name. This
  // over-accepts (e.g. a 66-level with a PICTURE too) but never rejects a valid
  // entry. VALUE items retain literal quotes and both range endpoints. A parts
  // converter inserts canonical spaces: ordinary data-rule text joins tokens
  // without trivia and therefore cannot preserve "1 THRU 9" by itself.
  static constexpr auto DataValueAtom =
      ref<RAW_STRINGLIT> | ref<HEXLIT> | ref<NULLLIT> | ref<DBCSLIT> |
      ikw<"HIGH-VALUES", "HIGH-VALUE", "LOW-VALUES", "LOW-VALUE", "NULLS",
          "NULL", "QUOTES", "QUOTE", "SPACES", "SPACE", "ZEROES", "ZEROS",
          "ZERO"> |
      ref<NUMLIT> | ref<INTLIT> | ikw<"TRUE", "FALSE"> | ref<CobolWord>;
  struct DataValueItem
      : rule<as<[](std::span<const std::string_view> parts) {
        std::size_t size = parts.empty() ? 0 : parts.size() - 1;
        for (const auto part : parts) size += part.size();
        std::string out;
        out.reserve(size);
        for (std::size_t i = 0; i < parts.size(); ++i) {
          if (i) out += ' ';
          out += parts[i];
        }
        return out;
      }>(option(ikw<"ALL">) + DataValueAtom +
         option((ikw<"THROUGH"> | ikw<"THRU">)+DataValueAtom))> {};

  struct DataOccursSort
      : rule<(ikw<"ASCENDING", "DESCENDING"> + option(ikw<"KEY">) +
              option(ikw<"IS">) + some(ref<CobolWord>))> {};

  struct DataDescriptionEntry
      : rule<(assign<&ast::DataItem::level>(ref<INTLIT>) +
              (flag<&ast::DataItem::filler>(ikw<"FILLER">) |
               option(assign<&ast::DataItem::name>(ref<CobolWord>))) +
              many((ikw<"REDEFINES"> +
                    append<&ast::DataItem::redefines>(ref<CobolWord>)) |
                   (ikw<"RENAMES"> +
                    append<&ast::DataItem::renamesFrom>(ref<CobolWord>) +
                    option(ikw<"THROUGH", "THRU"> +
                           append<&ast::DataItem::renamesTo>(ref<CobolWord>))) |
                   (option(ikw<"IS">) +
                    append<&ast::DataItem::attributes>(
                        as<ast::DataAttribute::external>(ikw<"EXTERNAL">)) +
                    option(ikw<"BY"> + LiteralText)) |
                   (option(ikw<"IS">) +
                    append<&ast::DataItem::attributes>(
                        as<ast::DataAttribute::global>(ikw<"GLOBAL">))) |
                   (ikw<"PICTURE", "PIC"> + option(ikw<"IS">) +
                    append<&ast::DataItem::pictures>(ref<PICTURE>)) |
                   (option(ikw<"USAGE"> + option(ikw<"IS">)) +
                    append<&ast::DataItem::usages>(ref<UsageWord>)) |
                   (((ikw<"VALUE"> + option(ikw<"IS">)) |
                     (ikw<"VALUES"> + option(ikw<"ARE">))) +
                    some(append<&ast::DataItem::values>(ref<DataValueItem>),
                         listComma)) |
                   (ikw<"OCCURS"> +
                    append<&ast::DataItem::occursMin>(ref<INTLIT>) +
                    option(ikw<"TO"> +
                           append<&ast::DataItem::occursMax>(ref<INTLIT>)) +
                    option(ikw<"TIMES">) +
                    option(ikw<"DEPENDING"> + option(ikw<"ON">) +
                           append<&ast::DataItem::occursDependingOn>(
                               ref<CobolWord>)) +
                    many(ref<DataOccursSort>) +
                    option(ikw<"INDEXED"> + option(ikw<"BY">) +
                           option(ikw<"LOCAL">) +
                           some(append<&ast::DataItem::occursIndexes>(
                               ref<CobolWord>)))) |
                   (option(ikw<"SIGN"> + option(ikw<"IS">)) +
                    append<&ast::DataItem::signs>(ikw<"LEADING", "TRAILING">) +
                    option(append<&ast::DataItem::attributes>(
                               as<ast::DataAttribute::signSeparate>(
                                   ikw<"SEPARATE">)) +
                           option(ikw<"CHARACTER">))) |
                   (append<&ast::DataItem::attributes>(
                        as<ast::DataAttribute::synchronized>(
                            ikw<"SYNCHRONIZED", "SYNC">)) +
                    option(ikw<"LEFT", "RIGHT">)) |
                   (append<&ast::DataItem::attributes>(
                        as<ast::DataAttribute::justified>(
                            ikw<"JUSTIFIED", "JUST">)) +
                    option(ikw<"RIGHT">)) |
                   (ikw<"BLANK"> + option(ikw<"WHEN">) +
                    append<&ast::DataItem::attributes>(
                        as<ast::DataAttribute::blankWhenZero>(
                            ikw<"ZERO", "ZEROS", "ZEROES">))) |
                   append<&ast::DataItem::attributes>(
                       as<ast::DataAttribute::aligned>(ikw<"ALIGNED">)) |
                   (option(ikw<"IS">) + append<&ast::DataItem::attributes>(
                                            as<ast::DataAttribute::threadLocal>(
                                                ikw<"THREAD-LOCAL">))) |
                   ikw<"INTEGER", "STRING"> | ikw<"COMMON", "OWN", "LOCAL"> |
                   (option(ikw<"IS">) + ikw<"TYPEDEF">) |
                   (ikw<"TYPE"> + option(ikw<"IS">) +
                    ikw<"SHORT-DATE", "LONG-DATE", "NUMERIC-DATE",
                        "NUMERIC-TIME", "LONG-TIME">) |
                   (ikw<"USING"> + ikw<"LANGUAGE", "CONVENTION"> +
                    option(ikw<"OF">) + ref<CobolWord>) |
                   (option(ikw<"RECEIVED">) + option(ikw<"BY">) +
                    ikw<"CONTENT", "REFERENCE", "REF">) |
                   (ikw<"RECORD"> + ikw<"AREA">) |
                   (option(ikw<"WITH">) + ikw<"LOWER"> + ikw<"BOUNDS">)) +
              ref<DOT_FS>)> {};

  static constexpr auto EmbeddedSqlLines =
      some(append<&ast::EmbeddedSql::lines>(ref<EXECSQLLINE>));
  struct EmbeddedSqlEntry : rule<EmbeddedSqlLines + ref<DOT_FS>> {};
  struct OpenEmbeddedSqlEntry : rule<EmbeddedSqlLines> {};

  // An EXEC SQL run with no period is followed by a data item or ends the list.
  template <auto Member>
  static constexpr auto DataEntriesOf =
      many((option(append<Member>(ref<OpenEmbeddedSqlEntry>)) +
            append<Member>(ref<DataDescriptionEntry>)) |
           append<Member>(ref<EmbeddedSqlEntry>)) +
      option(append<Member>(ref<OpenEmbeddedSqlEntry>));

  struct FileDescClause
      : rule<(
            (option(ikw<"IS">) + ikw<"EXTERNAL">) |
            (option(ikw<"IS">) + ikw<"GLOBAL">) |
            (ikw<"BLOCK"> + option(ikw<"CONTAINS">) + ref<INTLIT> +
             option(ikw<"TO"> + ref<INTLIT>) +
             option(ikw<"RECORDS", "CHARACTERS">)) |
            (ikw<"RECORD"> + ((option(ikw<"CONTAINS">) + ref<INTLIT> +
                               option(ikw<"CHARACTERS">)) |
                              (option(ikw<"IS">) + ikw<"VARYING"> +
                               option(ikw<"IN">) + option(ikw<"SIZE">) +
                               option(option(ikw<"FROM">) + ref<INTLIT> +
                                      option(ikw<"TO"> + ref<INTLIT>) +
                                      option(ikw<"CHARACTERS">)) +
                               option(ikw<"DEPENDING"> + option(ikw<"ON">) +
                                      ref<CobolWord>)))) |
            ((ikw<"LABEL"> + ((ikw<"RECORD"> + option(ikw<"IS">)) |
                              (ikw<"RECORDS"> + option(ikw<"ARE">)))) +
             (ikw<"OMITTED", "STANDARD"> | some(ref<CobolWord>))) |
            (ikw<"VALUE"> + ikw<"OF"> +
             some(ref<CobolWord> + option(ikw<"IS">) +
                  (ref<CobolWord> | ref<STRINGLIT> | ref<HEXLIT> |
                   ref<NULLLIT> | ref<DBCSLIT> | ref<NUMLIT> | ref<INTLIT>))) |
            ((ikw<"DATA"> + ((ikw<"RECORD"> + option(ikw<"IS">)) |
                             (ikw<"RECORDS"> + option(ikw<"ARE">)))) +
             some(ref<CobolWord>)) |
            (ikw<"LINAGE"> + option(ikw<"IS">) +
             (ref<CobolWord> | ref<INTLIT>)+option(ikw<"LINES">) +
             many((option(ikw<"WITH">) + ikw<"FOOTING"> + option(ikw<"AT">) +
                   (ref<CobolWord> | ref<INTLIT>)) |
                  (option(ikw<"LINES">) + option(ikw<"AT">) + ikw<"TOP"> +
                   (ref<CobolWord> | ref<INTLIT>)) |
                  (option(ikw<"LINES">) + option(ikw<"AT">) + ikw<"BOTTOM"> +
                   (ref<CobolWord> | ref<INTLIT>)))) |
            (ikw<"RECORDING"> + option(ikw<"MODE">) + option(ikw<"IS">) +
             ref<CobolWord>) |
            (ikw<"CODE-SET"> + option(ikw<"IS">) + ref<CobolWord>) |
            (((ikw<"REPORT"> + option(ikw<"IS">)) |
              (ikw<"REPORTS"> + option(ikw<"ARE">))) +
             some(ref<CobolWord>)))> {};

  struct FileDescriptionEntry
      : rule<create<ast::FileDescription> +
             (flag<&ast::FileDescription::sortMerge>(ikw<"SD">) | (ikw<"FD">)) +
             assign<&ast::FileDescription::fileName>(ref<CobolWord>) +
             many(option(ref<DOT_FS>) + ref<FileDescClause>) + ref<DOT_FS> +
             DataEntriesOf<&ast::FileDescription::records>> {};

  // ---- screen / report / communication / library / database sections ----

  struct ScreenDescriptionEntry
      : rule<ref<INTLIT> +
             option(ikw<"FILLER"> |
                    assign<&ast::ScreenItem::name>(ref<CobolWord>)) +
             many(
                 (ikw<"LINE"> + option(ikw<"NUMBER">) + option(ikw<"IS">) +
                  option(lit<"+"> | lit<"-">) +
                  append<&ast::ScreenItem::lines>(ref<CobolWord> |
                                                  ref<INTLIT>)) |
                 (ikw<"COLUMN", "COL"> + option(ikw<"NUMBER">) +
                  option(ikw<"IS">) + option(lit<"+"> | lit<"-">) +
                  append<&ast::ScreenItem::columns>(ref<CobolWord> |
                                                    ref<INTLIT>)) |
                 (ikw<"PICTURE", "PIC"> + option(ikw<"IS">) +
                  append<&ast::ScreenItem::pictures>(ref<PICTURE>)) |
                 (ikw<"VALUE"> + option(ikw<"IS">) +
                  append<&ast::ScreenItem::values>(ref<STRINGLIT> |
                                                   ref<NUMLIT> | ref<INTLIT>)) |
                 (ikw<"FROM", "USING"> +
                  append<&ast::ScreenItem::usingOrFrom>(ref<CobolWord> |
                                                        ref<STRINGLIT>) +
                  option(ikw<"TO"> + ref<CobolWord>)) |
                 (ikw<"BLANK"> + ikw<"SCREEN", "LINE">) | ikw<"BELL", "BEEP"> |
                 (ikw<"BLINK">) | (ikw<"ERASE"> + ikw<"EOL", "EOS">) |
                 ikw<"HIGHLIGHT", "LOWLIGHT"> |
                 ikw<"GRID", "LEFTLINE", "OVERLINE"> | (ikw<"REVERSE-VIDEO">) |
                 (ikw<"UNDERLINE">) |
                 (ikw<"SIZE"> + option(ikw<"IS">) +
                  (ref<CobolWord> | ref<INTLIT>)) |
                 (ikw<"FOREGROUND-COLOR", "FOREGROUND-COLOUR",
                      "BACKGROUND-COLOR", "BACKGROUND-COLOUR"> +
                  option(ikw<"IS">) + (ref<CobolWord> | ref<INTLIT>)) |
                 (ikw<"CONTROL"> + option(ikw<"IS">) + ref<CobolWord>) |
                 (option(ikw<"USAGE"> + option(ikw<"IS">)) +
                  ikw<"DISPLAY-1", "DISPLAY">) |
                 (ikw<"BLANK"> + option(ikw<"WHEN">) + ikw<"ZERO">) |
                 (ikw<"JUSTIFIED", "JUST"> + option(ikw<"RIGHT">)) |
                 (option(ikw<"SIGN"> + option(ikw<"IS">)) +
                  ikw<"LEADING", "TRAILING"> +
                  option(ikw<"SEPARATE"> + option(ikw<"CHARACTER">))) |
                 ikw<"AUTO", "AUTO-SKIP"> | ikw<"SECURE", "NO-ECHO"> |
                 ikw<"REQUIRED", "EMPTY-CHECK"> |
                 (ikw<"PROMPT"> + option(ikw<"CHARACTER">) + option(ikw<"IS">) +
                  (ref<CobolWord> | ref<STRINGLIT>)+option(
                      ikw<"OCCURS"> + ref<INTLIT> + option(ikw<"TIMES">))) |
                 ikw<"FULL", "LENGTH-CHECK"> | (ikw<"ZERO-FILL">)) +
             ref<DOT_FS>> {};

  struct ReportGroupTypeWord
      : rule<as<rawSpan>(ikw<"TYPE"> + option(ikw<"IS">) +
                         ((ikw<"REPORT"> + ikw<"HEADING">) | ikw<"RH"> |
                          (ikw<"PAGE"> + ikw<"HEADING">) | ikw<"PH"> |
                          (((ikw<"CONTROL"> + ikw<"HEADING">) |
                            ikw<"CH">)+(ikw<"FINAL"> | ref<CobolWord>)) |
                          ikw<"DETAIL", "DE"> |
                          (((ikw<"CONTROL"> + ikw<"FOOTING">) |
                            ikw<"CF">)+(ikw<"FINAL"> | ref<CobolWord>)) |
                          (ikw<"PAGE"> + ikw<"FOOTING">) | ikw<"PF"> |
                          (ikw<"REPORT"> + ikw<"FOOTING">) | ikw<"RF">))> {};

  struct ReportGroupDescriptionEntry
      : rule<assign<&ast::ReportGroupItem::level>(ref<INTLIT>) +
             option(assign<&ast::ReportGroupItem::name>(ref<CobolWord>)) +
             many((ikw<"PICTURE", "PIC"> + option(ikw<"IS">) +
                   append<&ast::ReportGroupItem::pictures>(ref<PICTURE>)) |
                  (ikw<"SOURCE"> + option(ikw<"IS">) +
                   append<&ast::ReportGroupItem::sources>(ref<CobolWord>)) |
                  (ikw<"VALUE"> + option(ikw<"IS">) +
                   append<&ast::ReportGroupItem::values>(
                       ref<STRINGLIT> | ref<NUMLIT> | ref<INTLIT>)) |
                  (option(ikw<"LINE">) + option(ikw<"NUMBER">) +
                   option(ikw<"IS">) +
                   ((option(lit<"+">) +
                     append<&ast::ReportGroupItem::lines>(ref<INTLIT>) +
                     option(option(ikw<"ON">) + ikw<"NEXT"> + ikw<"PAGE">)) |
                    (lit<"+"> +
                     append<&ast::ReportGroupItem::lines>(ref<INTLIT>)))) |
                  (ikw<"COLUMN", "COL"> + option(ikw<"NUMBER">) +
                   option(ikw<"IS">) +
                   append<&ast::ReportGroupItem::columns>(ref<INTLIT>)) |
                  append<&ast::ReportGroupItem::types>(
                      ref<ReportGroupTypeWord>) |
                  (option(ikw<"USAGE"> + option(ikw<"IS">)) +
                   ikw<"DISPLAY-1", "DISPLAY">) |
                  (option(ikw<"SIGN"> + option(ikw<"IS">)) +
                   ikw<"LEADING", "TRAILING"> + ikw<"SEPARATE"> +
                   option(ikw<"CHARACTER">)) |
                  (ikw<"JUSTIFIED", "JUST"> + option(ikw<"RIGHT">)) |
                  (ikw<"BLANK"> + option(ikw<"WHEN">) + ikw<"ZERO">) |
                  (ikw<"SUM"> + some(ref<CobolWord>, listComma) +
                   option(ikw<"UPON"> + some(ref<CobolWord>, listComma))) |
                  (ikw<"RESET"> + option(ikw<"ON">) +
                   (ikw<"FINAL"> | ref<CobolWord>)) |
                  (ikw<"GROUP"> + option(ikw<"INDICATE">))) +
             ref<DOT_FS>> {};

  struct ReportDescriptionEntry
      : rule<ikw<"RD"> +
             assign<&ast::ReportDescription::reportName>(ref<CobolWord>) +
             option(option(ikw<"IS">) + ikw<"GLOBAL">) +
             option(ikw<"PAGE"> +
                    ((ikw<"LIMIT"> + option(ikw<"IS">)) |
                     (ikw<"LIMITS"> + option(ikw<"ARE">))) +
                    ref<INTLIT> + option(ikw<"LINE", "LINES">) +
                    option(ikw<"HEADING"> + ref<INTLIT>) +
                    option(ikw<"FIRST"> + ikw<"DETAIL"> + ref<INTLIT>) +
                    option(ikw<"LAST"> + ikw<"DETAIL"> + ref<INTLIT>) +
                    option(ikw<"FOOTING"> + ref<INTLIT>)) +
             ref<DOT_FS> +
             some(append<&ast::ReportDescription::groups>(
                 ref<ReportGroupDescriptionEntry>))> {};

  // Shared CD targets and keyword heads; each direction adds its own clauses.
  static constexpr auto cd_target =
      option(ikw<"IS">) +
      append<&ast::CommunicationClause::fields>(ref<Identifier>);
  static constexpr auto cd_length_status =
      as<ast::CommunicationClauseKind::textLength>(ikw<"TEXT"> +
                                                   ikw<"LENGTH">) |
      as<ast::CommunicationClauseKind::statusKey>(ikw<"STATUS"> + ikw<"KEY">);
  static constexpr auto cd_input_common =
      cd_length_status |
      as<ast::CommunicationClauseKind::messageDate>(ikw<"MESSAGE"> +
                                                    ikw<"DATE">) |
      as<ast::CommunicationClauseKind::messageTime>(ikw<"MESSAGE"> +
                                                    ikw<"TIME">) |
      as<ast::CommunicationClauseKind::endKey>(ikw<"END"> + ikw<"KEY">);

  struct InputCommunicationClause
      : rule<(assign<&ast::CommunicationClause::kind>(
                  cd_input_common |
                  as<ast::CommunicationClauseKind::messageCount>(
                      option(ikw<"MESSAGE">) + ikw<"COUNT">)) |
              (option(ikw<"SYMBOLIC">) +
               assign<&ast::CommunicationClause::kind>(
                   as<ast::CommunicationClauseKind::queue>(ikw<"QUEUE">) |
                   as<ast::CommunicationClauseKind::subQueue1>(
                       ikw<"SUB-QUEUE-1">) |
                   as<ast::CommunicationClauseKind::subQueue2>(
                       ikw<"SUB-QUEUE-2">) |
                   as<ast::CommunicationClauseKind::subQueue3>(
                       ikw<"SUB-QUEUE-3">) |
                   as<ast::CommunicationClauseKind::source>(ikw<"SOURCE">)))) +
             cd_target> {};

  struct InputOutputCommunicationClause
      : rule<(assign<&ast::CommunicationClause::kind>(cd_input_common) |
              (option(ikw<"SYMBOLIC">) +
               assign<&ast::CommunicationClause::kind>(
                   as<ast::CommunicationClauseKind::terminal>(
                       ikw<"TERMINAL">)))) +
             cd_target> {};

  struct OutputCommunicationClause
      : rule<((assign<&ast::CommunicationClause::kind>(
                   cd_length_status |
                   as<ast::CommunicationClauseKind::destinationCount>(
                       ikw<"DESTINATION"> + ikw<"COUNT">) |
                   as<ast::CommunicationClauseKind::errorKey>(ikw<"ERROR"> +
                                                              ikw<"KEY">) |
                   as<ast::CommunicationClauseKind::destination>(
                       option(ikw<"SYMBOLIC">) + ikw<"DESTINATION">)) +
               cd_target) |
              (assign<&ast::CommunicationClause::kind>(
                   as<ast::CommunicationClauseKind::destinationTable>(
                       ikw<"DESTINATION"> + ikw<"TABLE">)) +
               ikw<"OCCURS"> +
               assign<&ast::CommunicationClause::occurs>(ref<INTLIT>) +
               option(ikw<"TIMES">) +
               option(ikw<"INDEXED"> + option(ikw<"BY">) +
                      some(append<&ast::CommunicationClause::indexes>(
                          ref<CobolWord>)))))> {};

  template <std::size_t Count>
  struct PositionalCommunicationClause
      : rule<repeat<Count>(
            append<&ast::CommunicationClause::fields>(ref<Identifier>))> {};

  struct CommunicationDescriptionEntry
      : rule<ikw<"CD"> +
             assign<&ast::CommunicationEntry::cdName>(ref<CobolWord>) +
             option(ikw<"FOR">) +
             ((option(flag<&ast::CommunicationEntry::initial>(ikw<"INITIAL">)) +
               assign<&ast::CommunicationEntry::direction>(ikw<"INPUT">) +
               (many(append<&ast::CommunicationEntry::clauses>(
                    ref<InputCommunicationClause>)) |
                append<&ast::CommunicationEntry::clauses>(
                    ref<PositionalCommunicationClause<11>>))) |
              (assign<&ast::CommunicationEntry::direction>(ikw<"OUTPUT">) +
               many(append<&ast::CommunicationEntry::clauses>(
                   ref<OutputCommunicationClause>))) |
              (option(flag<&ast::CommunicationEntry::initial>(ikw<"INITIAL">)) +
               assign<&ast::CommunicationEntry::direction>(ikw<"I-O">) +
               (many(append<&ast::CommunicationEntry::clauses>(
                    ref<InputOutputCommunicationClause>)) |
                append<&ast::CommunicationEntry::clauses>(
                    ref<PositionalCommunicationClause<6>>)))) +
             ref<DOT_FS> +
             many(append<&ast::CommunicationEntry::records>(
                 ref<DataDescriptionEntry>))> {};

  struct LibraryDescriptionEntry
      : rule<((flag<&ast::LibraryEntry::export_>(ikw<"LD">) +
               assign<&ast::LibraryEntry::libraryName>(ref<CobolWord>) +
               ikw<"EXPORT"> +
               many(ref<CobolWord> | ref<STRINGLIT> | ref<HEXLIT> |
                    ref<NULLLIT> | ref<DBCSLIT> | ref<NUMLIT> | ref<INTLIT>)) |
              (ikw<"LB"> +
               assign<&ast::LibraryEntry::libraryName>(ref<CobolWord>) +
               ikw<"IMPORT"> +
               many(ref<CobolWord> | ref<STRINGLIT> | ref<HEXLIT> |
                    ref<NULLLIT> | ref<DBCSLIT> | ref<NUMLIT> | ref<INTLIT>))) +
             ref<DOT_FS>> {};

  struct DataBaseSectionEntry
      : rule<(ref<INTLIT>)+assign<&ast::DataBaseEntry::db>(ref<STRINGLIT>) +
             ikw<"INVOKE"> +
             assign<&ast::DataBaseEntry::invoke>(ref<STRINGLIT>)> {};

  // =========================== environment division
  // ===========================

  // The configuration/special-names/I-O-control paragraphs parse in
  // full (every construct they accept) but write nothing to the tree: this
  // port's tools care about the files a program declares, not device or
  // collating configuration. Values inside are read as raw terminals rather
  // than through Literal/ConditionRule, which build nodes nothing holds.
  static constexpr auto SpecialNameLit =
      ref<STRINGLIT> | ref<HEXLIT> | ref<NULLLIT> | ref<DBCSLIT> | ref<NUMLIT> |
      ref<INTLIT> | ref<CobolWord>;

  struct ConfigurationSection
      : rule<
            ikw<"CONFIGURATION"> + ikw<"SECTION"> + ref<DOT_FS> +
            many(
                (ikw<"SOURCE-COMPUTER"> + ref<DOT_FS> + ref<CobolWord> +
                 option(option(ikw<"WITH">) + ikw<"DEBUGGING"> + ikw<"MODE">) +
                 ref<DOT_FS>) |
                (ikw<"OBJECT-COMPUTER"> + ref<DOT_FS> + ref<CobolWord> +
                 many((ikw<"MEMORY"> + option(ikw<"SIZE">) +
                       (ref<INTLIT> | ref<CobolWord>)+option(
                           ikw<"WORDS", "CHARACTERS", "MODULES">)) |
                      (ikw<"DISK"> + option(ikw<"SIZE">) + option(ikw<"IS">) +
                       (ref<INTLIT> |
                        ref<CobolWord>)+option(ikw<"WORDS", "MODULES">)) |
                      (option(ikw<"PROGRAM">) + option(ikw<"COLLATING">) +
                       ikw<"SEQUENCE"> + option(ikw<"IS">) +
                       some(ref<CobolWord>) +
                       option(option(ikw<"FOR">) + ikw<"ALPHANUMERIC"> +
                              option(ikw<"IS">) + ref<CobolWord>) +
                       option(option(ikw<"FOR">) + ikw<"NATIONAL"> +
                              option(ikw<"IS">) + ref<CobolWord>)) |
                      (ikw<"SEGMENT-LIMIT"> + option(ikw<"IS">) + ref<INTLIT>) |
                      (ikw<"CHARACTER"> + ikw<"SET">)) +
                 ref<DOT_FS>) |
                (ikw<"SPECIAL-NAMES"> + ref<DOT_FS> +
                 option(
                     some((ikw<"CHANNEL"> + ref<INTLIT> + option(ikw<"IS">) +
                           ref<CobolWord>) |
                          (ikw<"ODT"> + option(ikw<"IS">) + ref<CobolWord>) |
                          (ikw<"ALPHABET"> + ref<CobolWord> +
                           ((option(ikw<"FOR"> + ikw<"ALPHANUMERIC">) +
                             option(ikw<"IS">) +
                             (ikw<"EBCDIC", "ASCII", "STANDARD-1", "STANDARD-2",
                                  "NATIVE"> |
                              ref<CobolWord> |
                              some(SpecialNameLit +
                                   option(ikw<"THROUGH", "THRU"> +
                                          SpecialNameLit) +
                                   many(ikw<"ALSO"> + some(SpecialNameLit))))) |
                            (option(ikw<"FOR">) + ikw<"NATIONAL"> +
                             option(ikw<"IS">) +
                             (ikw<"NATIVE"> |
                              (ikw<"CCSVERSION"> + SpecialNameLit))))) |
                          (ikw<"CLASS"> + ref<CobolWord> +
                           option(option(ikw<"FOR">) +
                                  ikw<"ALPHANUMERIC", "NATIONAL">) +
                           option(ikw<"IS">) +
                           some(SpecialNameLit + option(ikw<"THROUGH", "THRU"> +
                                                        SpecialNameLit))) |
                          (ikw<"CURRENCY"> + option(ikw<"SIGN">) +
                           option(ikw<"IS">) + SpecialNameLit +
                           option(option(ikw<"WITH">) + ikw<"PICTURE"> +
                                  ikw<"SYMBOL"> + SpecialNameLit)) |
                          (ikw<"DECIMAL-POINT"> + option(ikw<"IS">) +
                           ikw<"COMMA">) |
                          (ikw<"DEFAULT"> +
                           option(ikw<"COMPUTATIONAL", "COMP">) +
                           option(ikw<"SIGN"> + option(ikw<"IS">)) +
                           option(ikw<"LEADING", "TRAILING">) +
                           ikw<"SEPARATE"> + option(ikw<"CHARACTER">)) |
                          (ikw<"DEFAULT-DISPLAY"> +
                           option(ikw<"SIGN"> + option(ikw<"IS">)) +
                           ikw<"LEADING", "TRAILING"> +
                           option(ikw<"SEPARATE"> + option(ikw<"CHARACTER">))) |
                          (ikw<"RESERVE"> + option(ikw<"WORDS">) +
                           option(ikw<"LIST">) + option(ikw<"IS">) +
                           ikw<"NETWORK"> + option(ikw<"CAPABLE">)) |
                          (ikw<"SYMBOLIC"> + option(ikw<"CHARACTERS">) +
                           option(option(ikw<"FOR">) +
                                  ikw<"ALPHANUMERIC", "NATIONAL">) +
                           some(some(ref<CobolWord>) +
                                option(ikw<"IS", "ARE">) + some(ref<INTLIT>)) +
                           option(ikw<"IN"> + ref<CobolWord>)) |
                          (ref<CobolWord> + option(ikw<"IS">) + ref<CobolWord> +
                           option((ikw<"ON"> + option(ikw<"STATUS">) +
                                   option(ikw<"IS">) + some(SpecialNameLit) +
                                   option(ikw<"OFF"> + option(ikw<"STATUS">) +
                                          option(ikw<"IS">) +
                                          some(SpecialNameLit))) |
                                  (ikw<"OFF"> + option(ikw<"STATUS">) +
                                   option(ikw<"IS">) + some(SpecialNameLit) +
                                   option(ikw<"ON"> + option(ikw<"STATUS">) +
                                          option(ikw<"IS">) +
                                          some(SpecialNameLit)))))) +
                     ref<DOT_FS>)))> {};

  struct IOControlParagraph
      : rule<ikw<"I-O-CONTROL"> + ref<DOT_FS> +
             option(ref<CobolWord> + ref<DOT_FS>) +
             option(many((ikw<"RERUN"> + option(ikw<"ON"> + ref<CobolWord>) +
                          ikw<"EVERY"> +
                          ((ref<INTLIT> + ikw<"RECORDS">) |
                           (option(ikw<"END">) + option(ikw<"OF">) +
                            ikw<"REEL", "UNIT"> + ikw<"OF"> + ref<CobolWord>) |
                           (ref<INTLIT> + option(ikw<"CLOCK-UNITS">)))) |
                         (ikw<"SAME"> +
                          option(ikw<"RECORD", "SORT", "SORT-MERGE">) +
                          option(ikw<"AREA">) + option(ikw<"FOR">) +
                          some(ref<CobolWord>)) |
                         (ikw<"MULTIPLE"> + ikw<"FILE"> + option(ikw<"TAPE">) +
                          option(ikw<"CONTAINS">) +
                          some(ref<CobolWord> +
                               option(ikw<"POSITION"> + ref<INTLIT>))) |
                         (ikw<"COMMITMENT"> + ikw<"CONTROL"> +
                          option(ikw<"FOR">) + ref<CobolWord>)) +
                    ref<DOT_FS>)> {};

  // Every clause of a fileControlEntry, inlined because they all write
  // into the entry's one ast::FileControlEntry.
  static constexpr auto FileAssignClause =
      ikw<"ASSIGN"> + option(ikw<"TO">) +
      assign<&ast::FileControlEntry::assignTo>(
          ikw<"DISK", "DISPLAY", "KEYBOARD", "PORT", "PRINTER", "READER",
              "REMOTE", "TAPE", "VIRTUAL"> |
          ref<CobolWord> | ref<STRINGLIT>);
  static constexpr auto FileOrganizationClause =
      option(ikw<"ORGANIZATION"> + option(ikw<"IS">)) +
      option(ikw<"LINE"> | (ikw<"RECORD"> + option(ikw<"BINARY">)) |
             ikw<"BINARY">) +
      assign<&ast::FileControlEntry::organization>(
          ikw<"SEQUENTIAL", "RELATIVE", "INDEXED">);
  static constexpr auto FileAccessClause =
      ikw<"ACCESS"> + option(ikw<"MODE">) + option(ikw<"IS">) +
      assign<&ast::FileControlEntry::accessMode>(
          ikw<"SEQUENTIAL", "RANDOM", "DYNAMIC", "EXCLUSIVE">);
  static constexpr auto FileControlClauses = many(
      (option(ikw<"ALTERNATE">) + ikw<"RECORD"> + option(ikw<"KEY">) +
       option(ikw<"IS">) +
       append<&ast::FileControlEntry::recordKeys>(ref<CobolWord>) +
       many((ref<CobolWord> | ref<INTLIT>))) |
      (ikw<"RESERVE"> + (ikw<"NO"> | ref<INTLIT>)+option(ikw<"ALTERNATE">) +
       option(ikw<"AREA", "AREAS">)) |
      (ikw<"PADDING"> + option(ikw<"CHARACTER">) + option(ikw<"IS">) +
       (ref<CobolWord> | ref<STRINGLIT>)) |
      (ikw<"RECORD"> + ikw<"DELIMITER"> + option(ikw<"IS">) +
       (ikw<"STANDARD-1", "IMPLICIT"> | ref<CobolWord>)) |
      (ikw<"PASSWORD"> + option(ikw<"IS">) + ref<CobolWord>) |
      (option(ikw<"FILE">) + ikw<"STATUS"> + option(ikw<"IS">) +
       ref<CobolWord> + option(ref<CobolWord>)) |
      (ikw<"RELATIVE"> + option(ikw<"KEY">) + option(ikw<"IS">) +
       ref<CobolWord>));
  template <auto First, auto Second>
  static constexpr auto FileControlEitherOrder =
      (First + FileControlClauses + option(Second + FileControlClauses)) |
      (Second + FileControlClauses + option(First + FileControlClauses));

  // ASSIGN, ORGANIZATION and ACCESS once each, in any order among the others.
  struct FileControlEntry
      : rule<ikw<"SELECT"> +
             option(flag<&ast::FileControlEntry::optional_>(ikw<"OPTIONAL">)) +
             assign<&ast::FileControlEntry::fileName>(ref<CobolWord>) +
             FileControlClauses +
             option((FileAssignClause + FileControlClauses +
                     option(FileControlEitherOrder<FileOrganizationClause,
                                                   FileAccessClause>)) |
                    (FileOrganizationClause + FileControlClauses +
                     option(FileControlEitherOrder<FileAssignClause,
                                                   FileAccessClause>)) |
                    (FileAccessClause + FileControlClauses +
                     option(FileControlEitherOrder<FileAssignClause,
                                                   FileOrganizationClause>)))> {
  };

  struct EnvironmentDivision
      : rule<ikw<"ENVIRONMENT"> + ikw<"DIVISION"> + ref<DOT_FS> +
             many(ref<ConfigurationSection> |
                  (ikw<"INPUT-OUTPUT"> + ikw<"SECTION"> + ref<DOT_FS> +
                   option(ikw<"FILE-CONTROL"> +
                          many(option(ref<DOT_FS>) +
                               append<&ast::EnvironmentDivision::files>(
                                   ref<FileControlEntry>) +
                               ref<DOT_FS>) +
                          option(ref<DOT_FS>)) +
                   many(ref<IOControlParagraph>)))> {};

  // =========================== procedure division ===========================

  struct Statement
      : rule<ref<AcceptStatement> | ref<AddStatement> | ref<SubtractStatement> |
             ref<MultiplyStatement> | ref<DivideStatement> |
             ref<ComputeStatement> | ref<AlterStatement> | ref<CallStatement> |
             ref<CancelStatement> | ref<CloseStatement> |
             ref<ContinueStatement> | ref<DeleteStatement> |
             ref<EnableDisableStatement> | ref<DisplayStatement> |
             ref<EntryStatement> | ref<EvaluateStatement> |
             ref<EmbeddedStatement> | ref<ExhibitStatement> |
             ref<ExitStatement> | ref<GenerateStatement> |
             ref<GobackStatement> | ref<GoToStatement> | ref<IfStatement> |
             ref<InitializeStatement> | ref<InitiateStatement> |
             ref<InspectStatement> | ref<MergeStatement> | ref<MoveStatement> |
             ref<OpenStatement> | ref<PerformStatement> | ref<PurgeStatement> |
             ref<ReadStatement> | ref<ReceiveStatement> |
             ref<ReleaseStatement> | ref<ReturnStatement> |
             ref<RewriteStatement> | ref<SearchStatement> | ref<SendStatement> |
             ref<SetStatement> | ref<SortStatement> | ref<StartStatement> |
             ref<StopStatement> | ref<StringStatement> |
             ref<TerminateStatement> | ref<UnstringStatement> |
             ref<WriteStatement>> {};

  // accept

  struct AcceptFromWord
      : rule<as<rawSpan>((ikw<"DATE"> + option(ikw<"YYYYMMDD">)) |
                         (ikw<"DAY"> + option(ikw<"YYYYDDD">)) |
                         ikw<"DAY-OF-WEEK", "TIME", "TIMER"> |
                         (ikw<"TODAYS-DATE"> + option(ikw<"MMDDYYYY">)) |
                         ikw<"TODAYS-NAME", "YEAR", "YYYYMMDD", "YYYYDDD"> |
                         (ikw<"ESCAPE"> + ikw<"KEY">) | ref<CobolWord>)> {};
  struct AcceptCountWord
      : rule<as<rawSpan>(option(ikw<"MESSAGE">) + ikw<"COUNT">)> {};

  struct AcceptStatement
      : rule<ikw<"ACCEPT"> +
             assign<&ast::AcceptStatement::target>(ref<Identifier>) +
             option(
                 (ikw<"FROM"> +
                  assign<&ast::AcceptStatement::source>(ref<AcceptFromWord>)) |
                 assign<&ast::AcceptStatement::source>(ref<AcceptCountWord>)) +
             option(option(ikw<"ON">) + ikw<"EXCEPTION"> +
                    many(append<&ast::AcceptStatement::onException>(
                        ref<Statement>))) +
             option(ikw<"NOT"> + option(ikw<"ON">) + ikw<"EXCEPTION"> +
                    many(append<&ast::AcceptStatement::notOnException>(
                        ref<Statement>))) +
             option(ikw<"END-ACCEPT">)> {};

  // arithmetic verbs: ADD, SUBTRACT, MULTIPLY, DIVIDE, COMPUTE

  struct RoundedOperand
      : rule<assign<&ast::RoundedTarget::target>(ref<Identifier>) +
             option(flag<&ast::RoundedTarget::rounded>(ikw<"ROUNDED">))> {};

  struct CorrespondingOperand : rule<ref<Identifier>> {};

  struct AddStatement
      : rule<
            assign<&ast::ArithStatement::verb>(ikw<"ADD">) +
            ((assign<&ast::ArithStatement::form>(ikw<"CORRESPONDING", "CORR">) +
              append<&ast::ArithStatement::operands>(
                  ref<CorrespondingOperand>) +
              ikw<"TO"> +
              some(
                  append<&ast::ArithStatement::targets>(ref<RoundedOperand>))) |
             (some(append<&ast::ArithStatement::operands>(
                  ref<IdentifierOrRegister> | ref<Literal>)) +
              ((assign<&ast::ArithStatement::form>(ikw<"TO">) +
                some(append<&ast::ArithStatement::targets>(
                    ref<RoundedOperand>))) |
               (option(ikw<"TO"> +
                       some(append<&ast::ArithStatement::operands>(
                           ref<IdentifierOrRegister> | ref<Literal>))) +
                assign<&ast::ArithStatement::form>(ikw<"GIVING">) +
                some(append<&ast::ArithStatement::targets>(
                    ref<RoundedOperand>)))))) +
            option(option(ikw<"ON">) + ikw<"SIZE"> + ikw<"ERROR"> +
                   many(append<&ast::ArithStatement::onSizeError>(
                       ref<Statement>))) +
            option(ikw<"NOT"> + option(ikw<"ON">) + ikw<"SIZE"> + ikw<"ERROR"> +
                   many(append<&ast::ArithStatement::notOnSizeError>(
                       ref<Statement>))) +
            option(ikw<"END-ADD">)> {};

  struct SubtractStatement
      : rule<
            assign<&ast::ArithStatement::verb>(ikw<"SUBTRACT">) +
            ((assign<&ast::ArithStatement::form>(ikw<"CORRESPONDING", "CORR">) +
              append<&ast::ArithStatement::operands>(
                  ref<CorrespondingOperand>) +
              ikw<"FROM"> +
              append<&ast::ArithStatement::targets>(ref<RoundedOperand>)) |
             (some(append<&ast::ArithStatement::operands>(
                  ref<IdentifierOrRegister> | ref<Literal>)) +
              ikw<"FROM"> +
              ((append<&ast::ArithStatement::operands>(
                    ref<IdentifierOrRegister> | ref<Literal>) +
                assign<&ast::ArithStatement::form>(ikw<"GIVING">) +
                some(append<&ast::ArithStatement::targets>(
                    ref<RoundedOperand>))) |
               some(append<&ast::ArithStatement::targets>(
                   ref<RoundedOperand>))))) +
            option(option(ikw<"ON">) + ikw<"SIZE"> + ikw<"ERROR"> +
                   many(append<&ast::ArithStatement::onSizeError>(
                       ref<Statement>))) +
            option(ikw<"NOT"> + option(ikw<"ON">) + ikw<"SIZE"> + ikw<"ERROR"> +
                   many(append<&ast::ArithStatement::notOnSizeError>(
                       ref<Statement>))) +
            option(ikw<"END-SUBTRACT">)> {};

  struct MultiplyStatement
      : rule<
            assign<&ast::ArithStatement::verb>(ikw<"MULTIPLY">) +
            append<&ast::ArithStatement::operands>(ref<IdentifierOrRegister> |
                                                   ref<Literal>) +
            ikw<"BY"> +
            ((append<&ast::ArithStatement::operands>(ref<IdentifierOrRegister> |
                                                     ref<Literal>) +
              assign<&ast::ArithStatement::form>(ikw<"GIVING">) +
              some(
                  append<&ast::ArithStatement::targets>(ref<RoundedOperand>))) |
             some(append<&ast::ArithStatement::targets>(ref<RoundedOperand>))) +
            option(option(ikw<"ON">) + ikw<"SIZE"> + ikw<"ERROR"> +
                   many(append<&ast::ArithStatement::onSizeError>(
                       ref<Statement>))) +
            option(ikw<"NOT"> + option(ikw<"ON">) + ikw<"SIZE"> + ikw<"ERROR"> +
                   many(append<&ast::ArithStatement::notOnSizeError>(
                       ref<Statement>))) +
            option(ikw<"END-MULTIPLY">)> {};

  struct DivideStatement
      : rule<
            assign<&ast::ArithStatement::verb>(ikw<"DIVIDE">) +
            append<&ast::ArithStatement::operands>(ref<IdentifierOrRegister> |
                                                   ref<Literal>) +
            ((assign<&ast::ArithStatement::form>(ikw<"INTO">) +
              ((append<&ast::ArithStatement::operands>(
                    ref<IdentifierOrRegister> | ref<Literal>) +
                ikw<"GIVING"> +
                some(append<&ast::ArithStatement::targets>(
                    ref<RoundedOperand>))) |
               some(append<&ast::ArithStatement::targets>(
                   ref<RoundedOperand>)))) |
             (assign<&ast::ArithStatement::form>(ikw<"BY">) +
              append<&ast::ArithStatement::operands>(ref<IdentifierOrRegister> |
                                                     ref<Literal>) +
              option(ikw<"GIVING"> + some(append<&ast::ArithStatement::targets>(
                                         ref<RoundedOperand>))))) +
            option(ikw<"REMAINDER"> +
                   assign<&ast::ArithStatement::remainder>(ref<Identifier>)) +
            option(option(ikw<"ON">) + ikw<"SIZE"> + ikw<"ERROR"> +
                   many(append<&ast::ArithStatement::onSizeError>(
                       ref<Statement>))) +
            option(ikw<"NOT"> + option(ikw<"ON">) + ikw<"SIZE"> + ikw<"ERROR"> +
                   many(append<&ast::ArithStatement::notOnSizeError>(
                       ref<Statement>))) +
            option(ikw<"END-DIVIDE">)> {};

  struct ComputeStatement
      : rule<
            assign<&ast::ArithStatement::verb>(ikw<"COMPUTE">) +
            some(append<&ast::ArithStatement::targets>(ref<RoundedOperand>)) +
            (lit<"="> | ikw<"EQUAL">)+assign<&ast::ArithStatement::computeExpr>(
                ref<ArithExpr>) +
            option(option(ikw<"ON">) + ikw<"SIZE"> + ikw<"ERROR"> +
                   many(append<&ast::ArithStatement::onSizeError>(
                       ref<Statement>))) +
            option(ikw<"NOT"> + option(ikw<"ON">) + ikw<"SIZE"> + ikw<"ERROR"> +
                   many(append<&ast::ArithStatement::notOnSizeError>(
                       ref<Statement>))) +
            option(ikw<"END-COMPUTE">)> {};

  // alter

  struct AlterStatement
      : rule<ikw<"ALTER"> +
             some(append<&ast::AlterStatement::from>(ref<CobolWord>) +
                  ikw<"TO"> + option(ikw<"PROCEED"> + ikw<"TO">) +
                  append<&ast::AlterStatement::to>(ref<CobolWord>))> {};

  // call

  template <ast::CallMode M>
  struct PassingMode : rule<as<M>(cursiv::detail::Epsilon{})> {};
  struct CallAddress : rule<ikw<"ADDRESS"> + ikw<"OF">> {};
  struct CallLength : rule<ikw<"LENGTH"> + option(ikw<"OF">)> {};
  static constexpr auto ArgumentModifier =
      ref<CallAddress> | ref<CallLength> | ikw<"INTEGER", "STRING">;
  // Unprefixed arguments inherit the most recent BY mode. Keep even invalid
  // operand/mode combinations intact for semantic validation.
  static constexpr auto CallArgumentBody =
      flag<&ast::CallArgument::omitted>(ikw<"OMITTED">) |
      (option(assign<&ast::CallArgument::modifier>(ArgumentModifier)) +
       assign<&ast::CallArgument::value>(ref<IdentifierOrRegister> |
                                         ref<Literal>));
  template <ast::CallMode M>
  struct CallArgumentOf
      : rule<assign<&ast::CallArgument::mode>(ref<PassingMode<M>>) +
             CallArgumentBody> {};
  static constexpr auto CallByReferenceRun =
      some(append<&ast::CallStatement::using_>(
          ref<CallArgumentOf<ast::CallMode::reference>>));
  static constexpr auto CallUsingPhrase =
      (option(ikw<"BY">) + ikw<"REFERENCE"> + CallByReferenceRun) |
      (ikw<"BY"> + ikw<"VALUE"> +
       some(append<&ast::CallStatement::using_>(
           ref<CallArgumentOf<ast::CallMode::value>>))) |
      (ikw<"BY"> + ikw<"CONTENT"> +
       some(append<&ast::CallStatement::using_>(
           ref<CallArgumentOf<ast::CallMode::content>>)));
  struct CallStatement
      : rule<ikw<"CALL"> +
             assign<&ast::CallStatement::program>(ref<IdentifierOrRegister> |
                                                  ref<Literal>) +
             option(ikw<"USING"> + (CallByReferenceRun | CallUsingPhrase) +
                    many(CallUsingPhrase)) +
             option(ikw<"GIVING", "RETURNING"> +
                    assign<&ast::CallStatement::giving>(ref<Identifier>)) +
             option(option(ikw<"ON">) + ikw<"OVERFLOW"> +
                    many(append<&ast::CallStatement::onOverflow>(
                        ref<Statement>))) +
             option(option(ikw<"ON">) + ikw<"EXCEPTION"> +
                    many(append<&ast::CallStatement::onException>(
                        ref<Statement>))) +
             option(ikw<"NOT"> + option(ikw<"ON">) + ikw<"EXCEPTION"> +
                    many(append<&ast::CallStatement::notOnException>(
                        ref<Statement>))) +
             option(ikw<"END-CALL">)> {};

  // cancel

  struct CancelStatement
      : rule<ikw<"CANCEL"> +
             some(append<&ast::CancelStatement::targets>(
                      ref<IdentifierOrRegister> | ref<Literal>) +
                  option(ikw<"BYTITLE", "BYFUNCTION">))> {};

  // close

  struct CloseStatement
      : rule<ikw<"CLOSE"> +
             some(append<&ast::CloseStatement::files>(ref<CobolWord>) +
                  option((ikw<"REEL", "UNIT"> +
                          option(option(ikw<"FOR">) + ikw<"REMOVAL">) +
                          option(option(ikw<"WITH">) +
                                 ((ikw<"NO"> + ikw<"REWIND">) | ikw<"LOCK">))) |
                         (option(ikw<"WITH">) +
                          ((ikw<"NO"> + ikw<"REWIND">) | ikw<"LOCK">)) |
                         ((option(ikw<"WITH">) + ikw<"NO"> + ikw<"WAIT">) |
                          (ikw<"WITH"> + ikw<"WAIT">))))> {};

  // continue

  struct ContinueStatement
      : rule<create<ast::ContinueStatement> + ikw<"CONTINUE">> {};

  // delete

  struct DeleteStatement
      : rule<ikw<"DELETE"> +
             assign<&ast::DeleteStatement::fileName>(ref<CobolWord>) +
             option(ikw<"RECORD">) +
             option(ikw<"INVALID"> + option(ikw<"KEY">) +
                    many(append<&ast::DeleteStatement::invalidKey>(
                        ref<Statement>))) +
             option(ikw<"NOT"> + ikw<"INVALID"> + option(ikw<"KEY">) +
                    many(append<&ast::DeleteStatement::notInvalidKey>(
                        ref<Statement>))) +
             option(ikw<"END-DELETE">)> {};

  // enable / disable

  struct EnableDirectionWord
      : rule<as<rawSpan>((ikw<"INPUT"> + option(ikw<"TERMINAL">)) |
                         (ikw<"I-O"> + ikw<"TERMINAL">) | ikw<"OUTPUT">)> {};

  struct DisableStatement
      : rule<ikw<"DISABLE"> +
             assign<&ast::EnableDisableStatement::direction>(
                 ref<EnableDirectionWord>) +
             assign<&ast::EnableDisableStatement::cdName>(ref<CobolWord>) +
             option(ikw<"WITH">) + ikw<"KEY"> +
             assign<&ast::EnableDisableStatement::key>(
                 ref<IdentifierOrRegister> | ref<Literal>)> {};
  struct EnableStatement
      : rule<flag<&ast::EnableDisableStatement::enable>(ikw<"ENABLE">) +
             assign<&ast::EnableDisableStatement::direction>(
                 ref<EnableDirectionWord>) +
             assign<&ast::EnableDisableStatement::cdName>(ref<CobolWord>) +
             option(ikw<"WITH">) + ikw<"KEY"> +
             assign<&ast::EnableDisableStatement::key>(
                 ref<IdentifierOrRegister> | ref<Literal>)> {};
  struct EnableDisableStatement
      : rule<ref<EnableStatement> | ref<DisableStatement>> {};

  // display

  struct DisplayStatement
      : rule<ikw<"DISPLAY"> +
             some(append<&ast::DisplayStatement::operands>(
                 ref<IdentifierOrRegister> | ref<Literal>)) +
             option(ikw<"AT"> + assign<&ast::DisplayStatement::at>(
                                    ref<IdentifierOrRegister> | ref<Literal>)) +
             option(ikw<"UPON"> +
                    assign<&ast::DisplayStatement::upon>(ref<CobolWord>)) +
             option(
                 option(ikw<"WITH">) + ikw<"NO"> +
                 flag<&ast::DisplayStatement::noAdvancing>(ikw<"ADVANCING">))> {
  };

  // entry

  struct EntryStatement
      : rule<ikw<"ENTRY"> +
             assign<&ast::EntryStatement::literalText>(ref<STRINGLIT>) +
             option(ikw<"USING"> + some(append<&ast::EntryStatement::using_>(
                                       ref<Identifier>)))> {};

  // evaluate

  struct EvalSubjectValue
      : rule<(assign<&ast::EvaluateSubject::value>(ref<ArithExpr>) |
              assign<&ast::EvaluateSubject::cond>(
                  ref<EvaluateCondition> |
                  create<ast::CondNot>(
                      ikw<"NOT"> +
                      assign<&ast::CondNot::operand>(ref<CondNameRef>))))> {};
  struct EvalValueOne
      : rule<(flag<&ast::EvaluateValue::any>(ikw<"ANY">) |
              assign<&ast::EvaluateValue::boolLiteral>(ikw<"TRUE", "FALSE">) |
              (option(flag<&ast::EvaluateValue::negated>(ikw<"NOT">)) +
               assign<&ast::EvaluateValue::value>(ref<ArithExpr>) +
               option(ikw<"THROUGH", "THRU"> +
                      assign<&ast::EvaluateValue::through>(ref<ArithExpr>))) |
              assign<&ast::EvaluateValue::cond>(ref<EvaluateCondition>))> {};
  struct EvalWhen
      : rule<ikw<"WHEN"> +
             some(append<&ast::EvaluateWhen::values>(ref<EvalValueOne>),
                  ikw<"ALSO">)> {};
  static constexpr auto EvalWhens =
      some(append<&ast::EvaluateWhenPhrase::whens>(ref<EvalWhen>));
  struct EvalWhenPhrase
      : rule<EvalWhens +
             some(append<&ast::EvaluateWhenPhrase::body>(ref<Statement>))> {};
  struct EvalBareWhenPhrase : rule<EvalWhens> {};
  struct EvaluateStatement
      : rule<ikw<"EVALUATE"> +
             some(append<&ast::EvaluateStatement::subjects>(
                      ref<EvalSubjectValue>),
                  ikw<"ALSO">) +
             ((some(append<&ast::EvaluateStatement::whenPhrases>(
                   ref<EvalWhenPhrase>)) +
               option(append<&ast::EvaluateStatement::whenPhrases>(
                   ref<EvalBareWhenPhrase>))) |
              append<&ast::EvaluateStatement::whenPhrases>(
                  ref<EvalBareWhenPhrase>)) +
             option(flag<&ast::EvaluateStatement::hasWhenOther>(ikw<"WHEN"> +
                                                                ikw<"OTHER">) +
                    many(append<&ast::EvaluateStatement::whenOther>(
                        ref<Statement>))) +
             option(ikw<"END-EVALUATE">)> {};

  // exec cics / sql / sqlims

  struct ExecCicsStatement
      : rule<assign<&ast::EmbeddedStatement::kind>(ikw<"CICS">) +
             some(append<&ast::EmbeddedStatement::lines>(ref<EXECCICSLINE>))> {
  };
  struct ExecSqlStatement
      : rule<assign<&ast::EmbeddedStatement::kind>(ikw<"SQL">) +
             some(append<&ast::EmbeddedStatement::lines>(ref<EXECSQLLINE>))> {};
  struct ExecSqlImsStatement
      : rule<assign<&ast::EmbeddedStatement::kind>(ikw<"SQLIMS">) +
             some(
                 append<&ast::EmbeddedStatement::lines>(ref<EXECSQLIMSLINE>))> {
  };
  struct EmbeddedStatement
      : rule<ref<ExecCicsStatement> | ref<ExecSqlStatement> |
             ref<ExecSqlImsStatement>> {};

  // exhibit

  struct ExhibitStatement
      : rule<ikw<"EXHIBIT"> +
             option(flag<&ast::ExhibitStatement::named>(ikw<"NAMED">)) +
             option(flag<&ast::ExhibitStatement::changed>(ikw<"CHANGED">)) +
             some(append<&ast::ExhibitStatement::operands>(
                 ref<IdentifierOrRegister> | ref<Literal>))> {};

  // exit

  struct ExitStatement
      : rule<ikw<"EXIT"> +
             option(flag<&ast::ExitStatement::program>(ikw<"PROGRAM">))> {};

  // generate

  struct GenerateStatement
      : rule<ikw<"GENERATE"> +
             assign<&ast::GenerateStatement::reportName>(ref<Identifier>)> {};

  // goback

  struct GobackStatement : rule<create<ast::GobackStatement> + ikw<"GOBACK">> {
  };

  // go to

  struct GoToStatement
      : rule<ikw<"GO"> + option(ikw<"TO">) +
             (flag<&ast::GoToStatement::moreLabels>(ikw<"MORE-LABELS">) |
              (some(append<&ast::GoToStatement::targets>(ref<CobolWord>)) +
               option(ikw<"DEPENDING"> + option(ikw<"ON">) +
                      assign<&ast::GoToStatement::dependingOn>(
                          ref<Identifier>))))> {};

  // if

  struct IfStatement
      : rule<ikw<"IF"> + assign<&ast::IfStatement::cond>(ref<ConditionRule>) +
             option(ikw<"THEN">) +
             (flag<&ast::IfStatement::thenNextSentence>(ikw<"NEXT"> +
                                                        ikw<"SENTENCE">) |
              many(append<&ast::IfStatement::thenBranch>(ref<Statement>))) +
             option(flag<&ast::IfStatement::hasElse>(ikw<"ELSE">) +
                    (flag<&ast::IfStatement::elseNextSentence>(
                         ikw<"NEXT"> + ikw<"SENTENCE">) |
                     many(append<&ast::IfStatement::elseBranch>(
                         ref<Statement>)))) +
             option(ikw<"END-IF">)> {};

  // initialize

  struct InitReplaceOne
      : rule<assign<&ast::InitializeReplacing::category>(
                 ikw<"ALPHABETIC-LOWER", "ALPHABETIC-UPPER", "ALPHABETIC",
                     "ALPHANUMERIC-EDITED", "ALPHANUMERIC", "NATIONAL-EDITED",
                     "NATIONAL", "NUMERIC-EDITED", "NUMERIC", "DBCS", "EGCS">) +
             option(ikw<"DATA">) + ikw<"BY"> +
             assign<&ast::InitializeReplacing::value>(
                 ref<IdentifierOrRegister> | ref<Literal>)> {};
  struct InitializeStatement
      : rule<ikw<"INITIALIZE"> +
             some(append<&ast::InitializeStatement::targets>(ref<Identifier>)) +
             option(ikw<"REPLACING"> +
                    some(append<&ast::InitializeStatement::replacing>(
                        ref<InitReplaceOne>)))> {};

  // initiate

  struct InitiateStatement
      : rule<ikw<"INITIATE"> +
             some(append<&ast::InitiateStatement::reports>(ref<Identifier>))> {
  };

  // inspect

  struct InspectCharPattern;
  struct InspectCharReplacement;
  struct InspectOperand : rule<ref<IdentifierOrRegister> | ref<Literal>> {};
  struct InspectBeforeAfterOne
      : rule<assign<&ast::InspectBoundary::kind>(ikw<"BEFORE", "AFTER">) +
             option(flag<&ast::InspectBoundary::initial>(ikw<"INITIAL">)) +
             assign<&ast::InspectBoundary::operand>(ref<InspectOperand>)> {};
  struct InspectCharsTallying
      : rule<assign<&ast::InspectGroup::kind>(ikw<"CHARACTERS">) +
             append<&ast::InspectGroup::patterns>(ref<InspectCharPattern>)> {};
  struct InspectCharPattern
      : rule<many(append<&ast::InspectPattern::boundaries>(
            ref<InspectBeforeAfterOne>))> {};
  struct InspectAllLeadOne
      : rule<assign<&ast::InspectPattern::from>(ref<InspectOperand>) +
             many(append<&ast::InspectPattern::boundaries>(
                 ref<InspectBeforeAfterOne>))> {};
  struct InspectAllLeadings
      : rule<assign<&ast::InspectGroup::kind>(ikw<"ALL", "LEADING">) +
             some(append<&ast::InspectGroup::patterns>(
                 ref<InspectAllLeadOne>))> {};
  struct InspectForOne
      : rule<assign<&ast::InspectTally::counter>(ref<InspectOperand>) +
             ikw<"FOR"> +
             some(append<&ast::InspectTally::groups>(
                 ref<InspectCharsTallying> | ref<InspectAllLeadings>))> {};
  static constexpr auto InspectTallying =
      flag<&ast::InspectStatement::tallying>(ikw<"TALLYING">) +
      some(append<&ast::InspectStatement::tallies>(ref<InspectForOne>));
  struct InspectReplCharsOne
      : rule<assign<&ast::InspectGroup::kind>(ikw<"CHARACTERS">) +
             append<&ast::InspectGroup::patterns>(
                 ref<InspectCharReplacement>)> {};
  struct InspectCharReplacement
      : rule<ikw<"BY"> + assign<&ast::InspectPattern::to>(ref<InspectOperand>) +
             many(append<&ast::InspectPattern::boundaries>(
                 ref<InspectBeforeAfterOne>))> {};
  struct InspectReplAllLeadOne
      : rule<assign<&ast::InspectPattern::from>(ref<InspectOperand>) +
             ikw<"BY"> + assign<&ast::InspectPattern::to>(ref<InspectOperand>) +
             many(append<&ast::InspectPattern::boundaries>(
                 ref<InspectBeforeAfterOne>))> {};
  struct InspectReplAllLeadings
      : rule<assign<&ast::InspectGroup::kind>(ikw<"ALL", "LEADING", "FIRST">) +
             some(append<&ast::InspectGroup::patterns>(
                 ref<InspectReplAllLeadOne>))> {};
  static constexpr auto InspectReplacing =
      flag<&ast::InspectStatement::replacing>(ikw<"REPLACING">) +
      some(append<&ast::InspectStatement::replacements>(
          ref<InspectReplCharsOne> | ref<InspectReplAllLeadings>));
  struct InspectConverting
      : rule<ikw<"CONVERTING"> +
             assign<&ast::InspectPattern::from>(ref<InspectOperand>) +
             ikw<"TO"> + assign<&ast::InspectPattern::to>(ref<InspectOperand>) +
             many(append<&ast::InspectPattern::boundaries>(
                 ref<InspectBeforeAfterOne>))> {};
  struct InspectStatement
      : rule<ikw<"INSPECT"> +
             assign<&ast::InspectStatement::target>(ref<Identifier>) +
             ((InspectTallying + option(InspectReplacing)) | InspectReplacing |
              flag<&ast::InspectStatement::converting>(
                  assign<&ast::InspectStatement::conversion>(
                      ref<InspectConverting>)))> {};

  // merge

  struct MergeStatement
      : rule<ikw<"MERGE"> +
             assign<&ast::MergeStatement::fileName>(ref<CobolWord>) +
             some(option(ikw<"ON">) + ikw<"ASCENDING", "DESCENDING"> +
                  option(ikw<"KEY">) + option(ikw<"IS">) +
                  some(append<&ast::MergeStatement::keys>(ref<CobolWord>))) +
             option((option(ikw<"COLLATING">) + ikw<"SEQUENCE"> +
                     option(ikw<"IS">)) +
                    some(ref<CobolWord>) +
                    option((option(ikw<"FOR">) + ikw<"ALPHANUMERIC"> +
                            ikw<"IS">)+ref<CobolWord>) +
                    option((option(ikw<"FOR">) + ikw<"NATIONAL"> +
                            option(ikw<"IS">)) +
                           ref<CobolWord>)) +
             many(ikw<"USING"> +
                  some(append<&ast::MergeStatement::using_>(ref<CobolWord>))) +
             option(
                 ikw<"OUTPUT"> + ikw<"PROCEDURE"> + option(ikw<"IS">) +
                 assign<&ast::MergeStatement::outputProcedure>(ref<CobolWord>) +
                 option(ikw<"THROUGH", "THRU"> + ref<CobolWord>)) +
             many(
                 ikw<"GIVING"> +
                 some(append<&ast::MergeStatement::giving>(ref<CobolWord>) +
                      option(ikw<"LOCK", "SAVE"> | (ikw<"NO"> + ikw<"REWIND">) |
                             ikw<"CRUNCH", "RELEASE"> |
                             (ikw<"WITH"> + ikw<"REMOVE"> + ikw<"CRUNCH">))))> {
  };

  // move

  struct MoveStatement
      : rule<ikw<"MOVE"> + option(flag<&ast::MoveStatement::all>(ikw<"ALL">)) +
             ((flag<&ast::MoveStatement::corresponding>(
                   ikw<"CORRESPONDING", "CORR">) +
               assign<&ast::MoveStatement::from>(ref<Identifier>)) |
              assign<&ast::MoveStatement::from>(ref<IdentifierOrRegister> |
                                                ref<Literal>)) +
             ikw<"TO"> +
             some(append<&ast::MoveStatement::to>(ref<Identifier>))> {};

  // open

  struct OpenInputGroup
      : rule<assign<&ast::OpenGroup::mode>(ikw<"INPUT">) +
             some(append<&ast::OpenGroup::files>(ref<CobolWord>) +
                  option(ikw<"REVERSED"> |
                         (option(ikw<"WITH">) + ikw<"NO"> + ikw<"REWIND">)))> {
  };
  struct OpenOutputGroup
      : rule<assign<&ast::OpenGroup::mode>(ikw<"OUTPUT">) +
             some(append<&ast::OpenGroup::files>(ref<CobolWord>) +
                  option(option(ikw<"WITH">) + ikw<"NO"> + ikw<"REWIND">))> {};
  struct OpenIOGroup
      : rule<assign<&ast::OpenGroup::mode>(ikw<"I-O">) +
             some(append<&ast::OpenGroup::files>(ref<CobolWord>))> {};
  struct OpenExtendGroup
      : rule<assign<&ast::OpenGroup::mode>(ikw<"EXTEND">) +
             some(append<&ast::OpenGroup::files>(ref<CobolWord>))> {};
  struct OpenStatement
      : rule<ikw<"OPEN"> + some(append<&ast::OpenStatement::groups>(
                               ref<OpenInputGroup> | ref<OpenOutputGroup> |
                               ref<OpenIOGroup> | ref<OpenExtendGroup>))> {};

  // perform

  struct PerformVaryingOne
      : rule<assign<&ast::PerformVarying::index>(ref<IdentifierOrRegister> |
                                                 ref<Literal>) +
             ikw<"FROM"> + assign<&ast::PerformVarying::from>(ref<ArithExpr>) +
             ikw<"BY"> + assign<&ast::PerformVarying::by>(ref<ArithExpr>) +
             ikw<"UNTIL"> +
             assign<&ast::PerformVarying::until>(ref<ConditionRule>)> {};
  // performType is inlined into PerformStatement directly (twice, once per
  // format), since its own TEST/VARYING clauses write into
  // ast::PerformStatement too; the two shared pieces are named constants,
  // not rules, so splicing them in does not itself deduce a class.
  static constexpr auto PerformTestBody =
      option(ikw<"WITH">) + ikw<"TEST"> +
      (flag<&ast::PerformStatement::testAfter>(ikw<"AFTER">) | ikw<"BEFORE">);
  static constexpr auto PerformVarying_ =
      ikw<"VARYING"> +
      some(append<&ast::PerformStatement::varying>(ref<PerformVaryingOne>),
           ikw<"AFTER">);
  static constexpr auto PerformType_ =
      (assign<&ast::PerformStatement::times>(ref<ArithExpr>) + ikw<"TIMES">) |
      (option(PerformTestBody) + ikw<"UNTIL"> +
       assign<&ast::PerformStatement::until>(ref<ConditionRule>)) |
      (PerformTestBody + PerformVarying_) |
      (PerformVarying_ + option(PerformTestBody));

  struct PerformStatement
      : rule<ikw<"PERFORM"> +
             ((option(PerformType_) +
               many(append<&ast::PerformStatement::body>(ref<Statement>)) +
               flag<&ast::PerformStatement::inline_>(ikw<"END-PERFORM">)) |
              (assign<&ast::PerformStatement::procedureFrom>(ref<CobolWord>) +
               option(ikw<"THROUGH", "THRU"> +
                      assign<&ast::PerformStatement::procedureThrough>(
                          ref<CobolWord>)) +
               option(PerformType_)))> {};

  // purge

  struct PurgeStatement
      : rule<ikw<"PURGE"> +
             some(append<&ast::PurgeStatement::queues>(ref<CobolWord>))> {};

  // read

  struct ReadStatement
      : rule<ikw<"READ"> +
             assign<&ast::ReadStatement::fileName>(ref<CobolWord>) +
             option(flag<&ast::ReadStatement::next>(ikw<"NEXT">)) +
             option(ikw<"RECORD">) +
             option(ikw<"INTO"> +
                    assign<&ast::ReadStatement::into>(ref<Identifier>)) +
             option((option(ikw<"WITH">) +
                     ((ikw<"KEPT", "NO"> + ikw<"LOCK">) | ikw<"WAIT">))) +
             option(ikw<"KEY"> + option(ikw<"IS">) +
                    assign<&ast::ReadStatement::key>(ref<CobolWord>)) +
             option(ikw<"INVALID"> + option(ikw<"KEY">) +
                    many(append<&ast::ReadStatement::invalidKey>(
                        ref<Statement>))) +
             option(ikw<"NOT"> + ikw<"INVALID"> + option(ikw<"KEY">) +
                    many(append<&ast::ReadStatement::notInvalidKey>(
                        ref<Statement>))) +
             option(option(ikw<"AT">) + ikw<"END"> +
                    many(append<&ast::ReadStatement::atEnd>(ref<Statement>))) +
             option(
                 ikw<"NOT"> + option(ikw<"AT">) + ikw<"END"> +
                 many(append<&ast::ReadStatement::notAtEnd>(ref<Statement>))) +
             option(ikw<"END-READ">)> {};

  // receive

  struct ReceiveTrailing
      : rule<(((ikw<"BEFORE"> + option(ikw<"TIME">) +
                (ref<NUMLIT> | ref<INTLIT> | ref<CobolWord>)) |
               (option(ikw<"WITH">) + ikw<"NO"> + ikw<"WAIT">) |
               (ikw<"THREAD"> + option(ikw<"IN">) + ref<CobolWord>) |
               (ikw<"SIZE"> + option(ikw<"IN">) +
                (ref<NUMLIT> | ref<INTLIT> | ref<CobolWord>)) |
               (ikw<"STATUS"> + option(ikw<"IN">) + ref<CobolWord>)))> {};
  struct ReceiveStatement
      : rule<ikw<"RECEIVE"> +
             ((assign<&ast::ReceiveStatement::text>(ref<CobolWord>) +
               ikw<"FROM"> +
               ((ikw<"THREAD"> + ref<CobolWord>) |
                (ikw<"LAST"> + ikw<"THREAD">) | (ikw<"ANY"> + ikw<"THREAD">)) +
               many(ref<ReceiveTrailing>)) |
              (assign<&ast::ReceiveStatement::text>(ikw<"MESSAGE", "SEGMENT">) +
               option(ikw<"INTO">) +
               (ref<CobolWord>)+option(
                   ikw<"NO"> + ikw<"DATA"> +
                   many(append<&ast::ReceiveStatement::onException>(
                       ref<Statement>))) +
               option(ikw<"WITH"> + ikw<"DATA"> +
                      many(append<&ast::ReceiveStatement::notOnException>(
                          ref<Statement>))))) +
             option(option(ikw<"ON">) + ikw<"EXCEPTION"> +
                    many(append<&ast::ReceiveStatement::onException>(
                        ref<Statement>))) +
             option(ikw<"NOT"> + option(ikw<"ON">) + ikw<"EXCEPTION"> +
                    many(append<&ast::ReceiveStatement::notOnException>(
                        ref<Statement>))) +
             option(ikw<"END-RECEIVE">)> {};

  // release

  struct ReleaseStatement
      : rule<ikw<"RELEASE"> +
             assign<&ast::ReleaseStatement::recordName>(ref<CobolWord>) +
             option(ikw<"FROM"> +
                    assign<&ast::ReleaseStatement::from>(ref<Identifier>))> {};

  // return

  struct ReturnStatement
      : rule<ikw<"RETURN"> +
             assign<&ast::ReturnStatement::fileName>(ref<CobolWord>) +
             option(ikw<"RECORD">) +
             option(ikw<"INTO"> +
                    assign<&ast::ReturnStatement::into>(ref<Identifier>)) +
             option(ikw<"AT">) + ikw<"END"> +
             many(append<&ast::ReturnStatement::atEnd>(ref<Statement>)) +
             option(ikw<"NOT"> + option(ikw<"AT">) + ikw<"END"> +
                    many(append<&ast::ReturnStatement::notAtEnd>(
                        ref<Statement>))) +
             option(ikw<"END-RETURN">)> {};

  // rewrite

  struct RewriteStatement
      : rule<ikw<"REWRITE"> +
             assign<&ast::RewriteStatement::recordName>(ref<CobolWord>) +
             option(ikw<"FROM"> +
                    assign<&ast::RewriteStatement::from>(ref<Identifier>)) +
             option(ikw<"INVALID"> + option(ikw<"KEY">) +
                    many(append<&ast::RewriteStatement::invalidKey>(
                        ref<Statement>))) +
             option(ikw<"NOT"> + ikw<"INVALID"> + option(ikw<"KEY">) +
                    many(append<&ast::RewriteStatement::notInvalidKey>(
                        ref<Statement>))) +
             option(ikw<"END-REWRITE">)> {};

  // search

  struct SearchWhenOne
      : rule<ikw<"WHEN"> + assign<&ast::SearchWhen::cond>(ref<ConditionRule>) +
             (flag<&ast::SearchWhen::nextSentence>(ikw<"NEXT"> +
                                                   ikw<"SENTENCE">) |
              many(append<&ast::SearchWhen::body>(ref<Statement>)))> {};
  struct SearchStatement
      : rule<ikw<"SEARCH"> +
             option(flag<&ast::SearchStatement::all>(ikw<"ALL">)) +
             assign<&ast::SearchStatement::tableName>(ref<CobolWord>) +
             option(ikw<"VARYING"> +
                    assign<&ast::SearchStatement::varying>(ref<Identifier>)) +
             option(
                 option(ikw<"AT">) + ikw<"END"> +
                 many(append<&ast::SearchStatement::atEnd>(ref<Statement>))) +
             some(append<&ast::SearchStatement::whens>(ref<SearchWhenOne>)) +
             option(ikw<"END-SEARCH">)> {};

  // send

  struct SendStatement
      : rule<ikw<"SEND"> +
             ((ikw<"TO"> + ikw<"TOP", "BOTTOM"> +
               assign<&ast::SendStatement::text>(ref<CobolWord>)) |
              (assign<&ast::SendStatement::text>(ref<CobolWord> |
                                                 ref<STRINGLIT>) +
               option(ikw<"FROM"> + ref<CobolWord>) +
               option(ikw<"WITH"> +
                      (ikw<"EGI", "EMI", "ESI"> | ref<CobolWord>)) +
               option(ikw<"REPLACING"> + option(ikw<"LINE">)) +
               option(ikw<"BEFORE", "AFTER"> + option(ikw<"ADVANCING">) +
                      (ikw<"PAGE"> |
                       (ref<CobolWord> + option(ikw<"LINE", "LINES">)) |
                       ((ref<NUMLIT> |
                         ref<INTLIT>)+option(ikw<"LINE", "LINES">)))))) +
             option((option(ikw<"ON">) + ikw<"EXCEPTION">)) +
             option((ikw<"NOT"> + option(ikw<"ON">) + ikw<"EXCEPTION">))> {};

  // set

  struct SetUpDownOp
      : rule<as<rawSpan>((ikw<"UP"> + ikw<"BY">) | (ikw<"DOWN"> + ikw<"BY">))> {
  };

  struct SetStatement
      : rule<ikw<"SET"> +
             some(append<&ast::SetStatement::targets>(ref<Identifier>)) +
             ((assign<&ast::SetStatement::op>(ikw<"TO">) +
               some(append<&ast::SetStatement::values>(
                   (create<ast::Literal> +
                    assign<&ast::Literal::text>(ikw<"ON", "OFF">)) |
                   (ikw<"ENTRY"> + (ref<IdentifierOrRegister> | ref<Literal>)) |
                   ref<IdentifierOrRegister> | ref<Literal>))) |
              (assign<&ast::SetStatement::op>(ref<SetUpDownOp>) +
               append<&ast::SetStatement::values>(ref<IdentifierOrRegister> |
                                                  ref<Literal>)))> {};

  // sort

  struct SortStatement
      : rule<
            ikw<"SORT"> +
            assign<&ast::SortStatement::fileName>(ref<CobolWord>) +
            some(option(ikw<"ON">) + ikw<"ASCENDING", "DESCENDING"> +
                 option(ikw<"KEY">) + option(ikw<"IS">) +
                 some(append<&ast::SortStatement::keys>(ref<CobolWord>))) +
            option((option(ikw<"WITH">) + ikw<"DUPLICATES"> +
                    option(ikw<"IN">) + option(ikw<"ORDER">))) +
            option((option(ikw<"COLLATING">) + ikw<"SEQUENCE"> +
                    option(ikw<"IS">)) +
                   some(ref<CobolWord>) +
                   option((option(ikw<"FOR">) + ikw<"ALPHANUMERIC"> +
                           ikw<"IS">)+ref<CobolWord>) +
                   option((option(ikw<"FOR">) + ikw<"NATIONAL"> +
                           option(ikw<"IS">)) +
                          ref<CobolWord>)) +
            option(ikw<"INPUT"> + ikw<"PROCEDURE"> + option(ikw<"IS">) +
                   assign<&ast::SortStatement::inputProcedure>(ref<CobolWord>) +
                   option(ikw<"THROUGH", "THRU"> + ref<CobolWord>)) +
            many(ikw<"USING"> +
                 some(append<&ast::SortStatement::using_>(ref<CobolWord>))) +
            option(
                ikw<"OUTPUT"> + ikw<"PROCEDURE"> + option(ikw<"IS">) +
                assign<&ast::SortStatement::outputProcedure>(ref<CobolWord>) +
                option(ikw<"THROUGH", "THRU"> + ref<CobolWord>)) +
            many(ikw<"GIVING"> +
                 some(append<&ast::SortStatement::giving>(ref<CobolWord>) +
                      option(ikw<"LOCK", "SAVE"> | (ikw<"NO"> + ikw<"REWIND">) |
                             ikw<"CRUNCH", "RELEASE"> |
                             (ikw<"WITH"> + ikw<"REMOVE"> + ikw<"CRUNCH">))))> {
  };

  // start

  struct StartKeyOp
      : rule<as<rawSpan>(
            (ikw<"GREATER"> + option(ikw<"THAN">) + ikw<"OR"> + ikw<"EQUAL"> +
             option(ikw<"TO">)) |
            lit<">="> |
            (ikw<"NOT"> + ((ikw<"LESS"> + option(ikw<"THAN">)) | lit<"<">)) |
            (ikw<"GREATER"> + option(ikw<"THAN">)) | lit<">"> |
            (ikw<"EQUAL"> + option(ikw<"TO">)) | lit<"=">)> {};

  struct StartStatement
      : rule<ikw<"START"> +
             assign<&ast::StartStatement::fileName>(ref<CobolWord>) +
             option(ikw<"KEY"> + option(ikw<"IS">) +
                    assign<&ast::StartStatement::op>(ref<StartKeyOp>) +
                    assign<&ast::StartStatement::key>(ref<CobolWord>)) +
             option(ikw<"INVALID"> + option(ikw<"KEY">) +
                    many(append<&ast::StartStatement::invalidKey>(
                        ref<Statement>))) +
             option(ikw<"NOT"> + ikw<"INVALID"> + option(ikw<"KEY">) +
                    many(append<&ast::StartStatement::notInvalidKey>(
                        ref<Statement>))) +
             option(ikw<"END-START">)> {};

  // stop

  struct StopStatement
      : rule<ikw<"STOP"> + (flag<&ast::StopStatement::run>(ikw<"RUN">) |
                            assign<&ast::StopStatement::value>(ref<Literal>))> {
  };

  // string

  struct StringSendItem
      : rule<some(append<&ast::StringSendItem::operands>(
                 ref<IdentifierOrRegister> | ref<Literal>)) +
             ((ikw<"DELIMITED"> + option(ikw<"BY">) +
               assign<&ast::StringSendItem::delimitedBy>(
                   ikw<"SIZE"> | ref<CobolWord> | ref<STRINGLIT>)) |
              (ikw<"FOR"> + assign<&ast::StringSendItem::forPhrase>(
                                ref<IdentifierOrRegister> | ref<Literal>)))> {};
  struct StringStatement
      : rule<ikw<"STRING"> +
             some(append<&ast::StringStatement::sending>(ref<StringSendItem>)) +
             ikw<"INTO"> +
             assign<&ast::StringStatement::into>(ref<Identifier>) +
             option(option(ikw<"WITH">) + ikw<"POINTER"> +
                    assign<&ast::StringStatement::pointer>(ref<Identifier>)) +
             option(option(ikw<"ON">) + ikw<"OVERFLOW"> +
                    many(append<&ast::StringStatement::onOverflow>(
                        ref<Statement>))) +
             option(ikw<"NOT"> + option(ikw<"ON">) + ikw<"OVERFLOW"> +
                    many(append<&ast::StringStatement::notOnOverflow>(
                        ref<Statement>))) +
             option(ikw<"END-STRING">)> {};

  // subtract already defined above with add; terminate

  struct TerminateStatement
      : rule<ikw<"TERMINATE"> +
             assign<&ast::TerminateStatement::reportName>(ref<Identifier>)> {};

  // unstring

  struct UnstringIntoOne
      : rule<assign<&ast::UnstringInto::target>(ref<Identifier>) +
             option(ikw<"DELIMITER"> + option(ikw<"IN">) +
                    assign<&ast::UnstringInto::delimiterIn>(ref<Identifier>)) +
             option(ikw<"COUNT"> + option(ikw<"IN">) +
                    assign<&ast::UnstringInto::countIn>(ref<Identifier>))> {};
  struct UnstringStatement
      : rule<ikw<"UNSTRING"> +
             assign<&ast::UnstringStatement::sending>(ref<Identifier>) +
             option(ikw<"DELIMITED"> + option(ikw<"BY">) + option(ikw<"ALL">) +
                    append<&ast::UnstringStatement::delimiters>(
                        ref<IdentifierOrRegister> | ref<Literal>) +
                    many(ikw<"OR"> + option(ikw<"ALL">) +
                         append<&ast::UnstringStatement::delimiters>(
                             ref<IdentifierOrRegister> | ref<Literal>))) +
             ikw<"INTO"> +
             some(append<&ast::UnstringStatement::into>(ref<UnstringIntoOne>)) +
             option(option(ikw<"WITH">) + ikw<"POINTER"> +
                    assign<&ast::UnstringStatement::pointer>(ref<Identifier>)) +
             option(
                 ikw<"TALLYING"> + option(ikw<"IN">) +
                 assign<&ast::UnstringStatement::tallying>(ref<Identifier>)) +
             option(option(ikw<"ON">) + ikw<"OVERFLOW"> +
                    many(append<&ast::UnstringStatement::onOverflow>(
                        ref<Statement>))) +
             option(ikw<"NOT"> + option(ikw<"ON">) + ikw<"OVERFLOW"> +
                    many(append<&ast::UnstringStatement::notOnOverflow>(
                        ref<Statement>))) +
             option(ikw<"END-UNSTRING">)> {};

  // use (declaratives only, not a general statement)

  struct UseWord
      : rule<as<rawSpan>(
            (option(ikw<"GLOBAL">) + ikw<"AFTER"> + option(ikw<"STANDARD">) +
             ikw<"EXCEPTION", "ERROR"> + ikw<"PROCEDURE"> + option(ikw<"ON">) +
             (ikw<"INPUT", "OUTPUT", "I-O", "EXTEND"> | some(ref<CobolWord>))) |
            (option(ikw<"FOR">) + ikw<"DEBUGGING"> + option(ikw<"ON">) +
             some((ikw<"ALL"> + ikw<"PROCEDURES">) |
                  (ikw<"ALL"> + option(ikw<"REFERENCES">) + option(ikw<"OF">) +
                   ref<CobolWord>) |
                  ref<CobolWord>)))> {};

  struct UseStatement
      : rule<ikw<"USE"> + assign<&ast::UseStatement::text>(ref<UseWord>)> {};

  // write

  struct AdvancingWord
      : rule<as<rawSpan>(
            ikw<"PAGE"> | (ref<CobolWord> + option(ikw<"LINE", "LINES">)) |
            ((ref<NUMLIT> | ref<INTLIT>)+option(ikw<"LINE", "LINES">)))> {};

  struct WriteStatement
      : rule<ikw<"WRITE"> +
             assign<&ast::WriteStatement::recordName>(ref<CobolWord>) +
             option(ikw<"FROM"> +
                    assign<&ast::WriteStatement::from>(
                        ref<IdentifierOrRegister> | ref<Literal>)) +
             option(
                 ikw<"BEFORE", "AFTER"> + option(ikw<"ADVANCING">) +
                 assign<&ast::WriteStatement::advancing>(ref<AdvancingWord>)) +
             option(ikw<"AT">) +
             option(ikw<"END-OF-PAGE", "EOP"> +
                    many(append<&ast::WriteStatement::atEndOfPage>(
                        ref<Statement>))) +
             option(ikw<"NOT"> + option(ikw<"AT">) + ikw<"END-OF-PAGE", "EOP"> +
                    many(append<&ast::WriteStatement::notAtEndOfPage>(
                        ref<Statement>))) +
             option(ikw<"INVALID"> + option(ikw<"KEY">) +
                    many(append<&ast::WriteStatement::invalidKey>(
                        ref<Statement>))) +
             option(ikw<"NOT"> + ikw<"INVALID"> + option(ikw<"KEY">) +
                    many(append<&ast::WriteStatement::notInvalidKey>(
                        ref<Statement>))) +
             option(ikw<"END-WRITE">)> {};

  // paragraphs, sections, declaratives

  struct Paragraph
      : rule<assign<&ast::Paragraph::name>(ref<CobolWord> | ref<INTLIT>) +
             ref<DOT_FS> +
             many(append<&ast::Paragraph::statements>(ref<Statement>) |
                  (ref<DOT_FS>))> {};

  struct ProcedureSection
      : rule<assign<&ast::ProcedureSection::name>(ref<CobolWord> |
                                                  ref<INTLIT>) +
             ikw<"SECTION"> + option(ref<INTLIT>) + ref<DOT_FS> +
             many(append<&ast::ProcedureSection::paragraphs>(ref<Paragraph>))> {
  };

  struct Declarative
      : rule<assign<&ast::Declarative::sectionName>(ref<CobolWord> |
                                                    ref<INTLIT>) +
             ikw<"SECTION"> + option(ref<INTLIT>) + ref<DOT_FS> +
             assign<&ast::Declarative::use>(ref<UseStatement>) + ref<DOT_FS> +
             many(append<&ast::Declarative::paragraphs>(ref<Paragraph>))> {};

  struct ProcedureDivision
      : rule<ikw<"PROCEDURE"> + ikw<"DIVISION"> +
             option(
                 ikw<"USING", "CHAINING"> +
                 some((option(option(ikw<"BY">) + ikw<"REFERENCE">) +
                       (ikw<"ANY"> | (option(ikw<"OPTIONAL">) +
                                      append<&ast::ProcedureDivision::using_>(
                                          ref<Identifier>)))) |
                      (ikw<"BY"> + ikw<"VALUE"> +
                       (ikw<"ANY"> |
                        append<&ast::ProcedureDivision::using_>(
                            ref<Identifier>) |
                        LiteralText)))) +
             option(ikw<"GIVING", "RETURNING"> +
                    assign<&ast::ProcedureDivision::giving>(ref<CobolWord>)) +
             ref<DOT_FS> +
             option(ikw<"DECLARATIVES"> + ref<DOT_FS> +
                    some(append<&ast::ProcedureDivision::declaratives>(
                        ref<Declarative>)) +
                    ikw<"END"> + ikw<"DECLARATIVES"> + ref<DOT_FS>) +
             // paragraphs: sentence* paragraph* -- a leading run of sentences
             // with no paragraph name is a program's normal, common shape
             // ("PROCEDURE DIVISION. DISPLAY ... STOP RUN." with nothing
             // named at all).
             many(append<&ast::ProcedureDivision::statements>(ref<Statement>) |
                  (ref<DOT_FS>)) +
             many(append<&ast::ProcedureDivision::paragraphs>(ref<Paragraph>)) +
             many(append<&ast::ProcedureDivision::sections>(
                 ref<ProcedureSection>))> {};

  // ---- identification division, data division assembly, program ----

  struct IdBodySkip : rule<((ikw<"AUTHOR", "INSTALLATION", "DATE-WRITTEN",
                                 "DATE-COMPILED", "SECURITY", "REMARKS"> +
                             ref<DOT_FS> + many(ref<COMMENTENTRYLINE>)))> {};

  // Each section is inlined: they all write into the one ast::DataDivision.
  struct DataDivision
      : rule<ikw<"DATA"> + ikw<"DIVISION"> + ref<DOT_FS> +
             many((ikw<"FILE"> + ikw<"SECTION"> + ref<DOT_FS> +
                   many(append<&ast::DataDivision::files>(
                       ref<FileDescriptionEntry>))) |
                  (ikw<"DATA-BASE"> + ikw<"SECTION"> + ref<DOT_FS> +
                   many(append<&ast::DataDivision::databases>(
                            ref<DataBaseSectionEntry>) +
                        ref<DOT_FS>)) |
                  (ikw<"WORKING-STORAGE"> + ikw<"SECTION"> + ref<DOT_FS> +
                   DataEntriesOf<&ast::DataDivision::workingStorage>) |
                  (ikw<"LINKAGE"> + ikw<"SECTION"> + ref<DOT_FS> +
                   DataEntriesOf<&ast::DataDivision::linkage>) |
                  (ikw<"COMMUNICATION"> + ikw<"SECTION"> + ref<DOT_FS> +
                   many(append<&ast::DataDivision::communications>(
                       ref<CommunicationDescriptionEntry>))) |
                  (ikw<"LOCAL-STORAGE"> + ikw<"SECTION"> + ref<DOT_FS> +
                   option(ikw<"LD"> + ref<CobolWord> + ref<DOT_FS>) +
                   DataEntriesOf<&ast::DataDivision::localStorage>) |
                  (ikw<"SCREEN"> + ikw<"SECTION"> + ref<DOT_FS> +
                   many(append<&ast::DataDivision::screens>(
                       ref<ScreenDescriptionEntry>))) |
                  (ikw<"REPORT"> + ikw<"SECTION"> + ref<DOT_FS> +
                   many(append<&ast::DataDivision::reports>(
                       ref<ReportDescriptionEntry>))) |
                  (ikw<"PROGRAM-LIBRARY"> + ikw<"SECTION"> + ref<DOT_FS> +
                   many(append<&ast::DataDivision::libraries>(
                       ref<LibraryDescriptionEntry>))))> {};

  struct ProgramUnit
      : rule<ikw<"IDENTIFICATION", "ID"> + ikw<"DIVISION"> + ref<DOT_FS> +
             ikw<"PROGRAM-ID"> + ref<DOT_FS> +
             assign<&ast::ProgramUnit::name>(ref<STRINGLIT> | ref<CobolWord>) +
             option(option(ikw<"IS">) +
                    ikw<"COMMON", "INITIAL", "LIBRARY", "DEFINITION",
                        "RECURSIVE"> +
                    option(ikw<"PROGRAM">)) +
             option(ref<DOT_FS>) + many(ref<COMMENTENTRYLINE>) +
             many(ref<IdBodySkip>) +
             option(assign<&ast::ProgramUnit::environment>(
                 ref<EnvironmentDivision>)) +
             option(assign<&ast::ProgramUnit::data>(ref<DataDivision>)) +
             option(
                 assign<&ast::ProgramUnit::procedure>(ref<ProcedureDivision>)) +
             many(append<&ast::ProgramUnit::nested>(ref<ProgramUnit>)) +
             option(ikw<"END"> +
                    flag<&ast::ProgramUnit::hasEndProgram>(ikw<"PROGRAM">) +
                    assign<&ast::ProgramUnit::endName>(ref<STRINGLIT> |
                                                       ref<CobolWord>) +
                    ref<DOT_FS>)> {};

  struct CompilationUnit
      : rule<some(append<&ast::CompilationUnit::programs>(ref<ProgramUnit>))> {
  };

  using entry = CompilationUnit;
  using ignored = list<WS, NEWLINE, SEPARATOR>;
  using hidden = list<LINE_COMMENT>;
};

}  // namespace cobol85
