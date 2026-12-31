// The vba language: its grammar. Whitespace, line continuation and comments
// are trivia; NEWLINE and `:` stay real tokens because VBA statements are
// separated by them, not by indentation or semicolons.
#pragma once

#include <cstddef>
#include <string>
#include <string_view>

#include "cursiv/grammar/GrammarSpec.hpp"
#include "vba/ast.hpp"

namespace vba {

inline constexpr auto undouble_dq = [](std::string_view t) -> std::string {
  const std::string_view body = t.substr(1, t.size() - 2);
  if (body.find('"') == std::string_view::npos) return std::string(body);
  std::string out;
  out.reserve(body.size());
  for (std::size_t i = 0; i < body.size(); ++i) {
    out += body[i];
    if (body[i] == '"') ++i;
  }
  return out;
};

inline constexpr auto label_name = [](std::string_view t) {
  return t.substr(0,
                  t.front() == '[' ? t.find(']') + 1 : t.find_first_of(" \t:"));
};

struct Vba : cursiv::GrammarSpec {
  // -- Trivia ---------------------------------------------------------------

  struct WS : terminal<some(cr<R"( \t\x19　)">)> {};

  struct LINE_CONTINUATION : terminal<some(cr<R"( \t\x19　)">) + lit<"_"> +
                                      option(some(cr<R"( \t\x19　)">)) +
                                      (lit<"\r\n"> | lit<"\n"> | lit<"\r">)> {};

  struct COMMENT : terminal<lit<"'"> + many(cr<R"(^\r\n  )">)> {};

  struct REMCOMMENT
      : terminal<ikw<"REM"> +
                 option(some(cr<R"( \t)">) + many(cr<R"(^\r\n  )">))> {};

  struct NEWLINE : terminal<some(cr<R"(\r\n)"> | lit<" "> | lit<" ">)> {};

  static constexpr auto Eos = some(ref<NEWLINE> | lit<":">);
  static constexpr auto BlankLines = many(ref<NEWLINE>);

  // -- Identifiers and keywords ----------------------------------------------

  // MS-VBAL 3.3.5 `codepage-identifier`: a letter of the source's codepage
  // spells a name as an ASCII one does (`Déjà`).
  static constexpr auto IdChar = uc::L | cr<"0-9_">;
  static constexpr auto word_boundary = IdChar;
  static constexpr auto IdBody = uc::L + many(IdChar);
  static constexpr auto ForeignBody =
      lit<"["> + some(cr<R"(^\r\n  )">) + lit<"]">;

  // A bracketed name, spelling anything a plain identifier cannot (a space, a
  // reserved word, a quote): `variable.[foreign name can be weird]`.
  struct FOREIGN_NAME : terminal<ForeignBody> {};

  // Keywords that stay legal as a plain name (MS-VBAL `ambiguousKeyword`):
  // spelled once, so a state reading a name accepts them as text and a state
  // reading the keyword accepts the same spelling -- `grammar.md`'s
  // soft-keyword rule.
  static constexpr auto AmbiguousKeyword =
      ikw<"ACCESS", "ALIAS", "APPACTIVATE", "APPEND", "ASSERT", "BASE",
          "BEGINPROPERTY", "BEGIN", "BINARY", "CLASS_INITIALIZE",
          "CLASS_TERMINATE", "CLASS", "CHDIR", "CHDRIVE", "COLLECTION",
          "COMPARE", "DATABASE", "DELETESETTING", "ENDPROPERTY", "ERROR",
          "FILECOPY", "GO", "KILL", "LOAD", "LIB", "LINE", "MIDB$", "MIDB",
          "MID$", "MID", "MKDIR", "MODULE", "NAME", "OBJECT", "OUTPUT",
          "PROPERTY", "RANDOMIZE", "RANDOM", "READ", "RESET", "RMDIR",
          "SAVEPICTURE", "SAVESETTING", "SENDKEYS", "SETATTR", "STEP", "TEXT",
          "TIME", "UNLOAD", "VERSION", "WIDTH">;

  static constexpr auto StatementKeyword =
      ikw<"CALL", "CASE", "CLOSE", "CONST", "DECLARE", "DEFBOOL", "DEFBYTE",
          "DEFCUR", "DEFDATE", "DEFDBL", "DEFINT", "DEFLNGLNG", "DEFLNGPTR",
          "DEFLNG", "DEFOBJ", "DEFSNG", "DEFSTR", "DEFVAR", "DIM", "DO",
          "ELSEIF", "ELSE", "ENDIF", "END", "ENUM", "ERASE", "EVENT", "EXIT",
          "FOR", "FRIEND", "FUNCTION", "GET", "GLOBAL", "GOSUB", "GOTO", "IF",
          "IMPLEMENTS", "INPUT", "LET", "LOCK", "LOOP", "LSET", "NEXT", "ON",
          "OPEN", "OPTION", "PRINT", "PRIVATE", "PUBLIC", "PUT", "RAISEEVENT",
          "REDIM", "RESUME", "RETURN", "RSET", "SEEK", "SELECT", "SET",
          "STATIC", "STOP", "SUB", "TYPE", "UNLOCK", "WEND", "WHILE", "WITH",
          "WRITE">;

  static constexpr auto MarkerKeyword =
      ikw<"ANY", "AS", "BYREF", "BYVAL", "CASE", "EACH", "ELSE", "IN", "NEW",
          "SHARED", "UNTIL", "WITHEVENTS", "WRITE", "OPTIONAL", "PARAMARRAY",
          "PRESERVE", "SPC", "TAB", "THEN", "TO">;

  static constexpr auto OperatorIdentifier =
      ikw<"ADDRESSOF", "AND", "EQV", "IMP", "IS", "LIKE", "NEW", "MOD", "NOT",
          "OR", "TYPEOF", "XOR">;

  // `ME` is excluded here and added back in `ReservedName`: `Primary` gives
  // it its own node (`MeExpr`), so a plain name reading must not also offer
  // it -- two alternatives spelling one token into different classes is
  // refused (`twinProductions`).
  static constexpr auto ReservedNameNoMe =
      ikw<"ABS", "CBOOL", "CBYTE", "CCUR", "CDATE", "CDBL", "CDEC", "CINT",
          "CLNGLNG", "CLNGPTR", "CLNG", "CSNG", "CSTR", "CVAR", "CVERR", "DATE",
          "DOEVENTS", "FIX", "INT", "LENB", "LEN", "PSET", "SCALE", "SGN",
          "STRING">;

  static constexpr auto ReservedName = ReservedNameNoMe | ikw<"DEBUG", "ME">;

  static constexpr auto SpecialFormNoInput =
      ikw<"ARRAY", "CIRCLE", "INPUTB", "LBOUND", "SCALE", "UBOUND">;
  static constexpr auto SpecialForm = SpecialFormNoInput | ikw<"INPUT">;

  static constexpr auto ReservedTypeIdentifier =
      ikw<"BOOLEAN", "BYTE", "CURRENCY", "DATE", "DOUBLE", "INTEGER",
          "LONGLONG", "LONGPTR", "LONG", "SINGLE", "STRING", "VARIANT">;

  static constexpr auto LiteralIdentifier =
      ikw<"TRUE", "FALSE", "NOTHING", "EMPTY", "NULL">;

  static constexpr auto ReservedForImplementationUse =
      ikw<"ATTRIBUTE", "LINEINPUT", "VB_BASE", "VB_CONTROL", "VB_CREATABLE",
          "VB_CUSTOMIZABLE", "VB_DESCRIPTION", "VB_EXPOSED", "VB_EXT_KEY",
          "VB_GLOBALNAMESPACE", "VB_HELPID", "VB_INVOKE_FUNC",
          "VB_INVOKE_PROPERTYPUTREF", "VB_INVOKE_PROPERTYPUT",
          "VB_INVOKE_PROPERTY", "VB_MEMBERFLAGS", "VB_NAME", "VB_PREDECLAREDID",
          "VB_PROCDATA", "VB_TEMPLATEDERIVED", "VB_USERMEMID",
          "VB_VARDESCRIPTION", "VB_VARHELPID", "VB_VARMEMBERFLAGS",
          "VB_VARPROCDATA", "VB_VARUSERMEMID">;

  static constexpr auto FutureReserved = ikw<"CDECL", "DECIMAL", "DEFDEC">;

  // The words an `ID` refuses: those that open, close or part a statement or
  // an expression, which a name would otherwise stand in for.
  static constexpr auto ReservedWord = StatementKeyword | MarkerKeyword |
                                       OperatorIdentifier | SpecialForm |
                                       ikw<"ME", "REM">;

  struct ID : terminal<!ReservedWord + IdBody> {};

  // A name and its `:` in one token, so a label never forks with a call: an
  // `IDENTIFIER`, never `Randomize` (MS-VBAL 5.4.1.1).
  struct LABEL
      : terminal<as<label_name>(!ReservedWord + !ikw<"RANDOMIZE"> +
                                (IdBody | ForeignBody) + many(cr<R"( \t)">) +
                                lit<":", !cr<"=">>)> {};

  // A name: an ID, or one of the words that stay legal as one.
  struct NameTextRule : rule<ref<ID> | AmbiguousKeyword | ref<FOREIGN_NAME>> {};
  static constexpr auto NameText = ref<NameTextRule>;

  // A name usable after `.`/`!`: every reserved word besides `NameText`'s own
  // set is legal there too (`unrestrictedName`). `REM` is excluded: it is
  // always read as a comment.
  struct UnrestrictedNameTextRule
      : rule<NameText | StatementKeyword | MarkerKeyword | OperatorIdentifier |
             SpecialForm | ReservedName | ReservedTypeIdentifier |
             LiteralIdentifier | ReservedForImplementationUse |
             FutureReserved> {};
  static constexpr auto UnrestrictedNameText = ref<UnrestrictedNameTextRule>;

  static constexpr auto TypeSuffixClass = cr<"&%#!@$^">;

  // MS-VBAL 3.3.5.3 `TYPED-NAME`: the suffix glued to its name, and a `!`
  // glued to a name on both sides a dictionary access, never a suffix.
  static constexpr auto TypeSuffix =
      cr<"&%#@$^"> | lit<"!", !(uc::L | cr<"[">)>;

  static constexpr auto GluedSuffix = option(gap::none + TypeSuffix);

  template <auto Member>
  static constexpr auto TypeSuffixInto =
      option(gap::none + assign<Member>(TypeSuffix));

  // -- Literal terminals ------------------------------------------------------

  static constexpr auto HEXDIGIT = cr<"0-9a-fA-F">;

  struct GUID : terminal<lit<"{"> + repeat<8>(HEXDIGIT) + lit<"-"> +
                         repeat<4>(HEXDIGIT) + lit<"-"> + repeat<4>(HEXDIGIT) +
                         lit<"-"> + repeat<4>(HEXDIGIT) + lit<"-"> +
                         repeat<12>(HEXDIGIT) + lit<"}">> {};

  static constexpr auto StringBody =
      lit<"\""> + many(lit<"\"\""> | cr<R"(^"\r\n)">) + lit<"\"">;

  struct STRINGLITERAL : terminal<as<undouble_dq>(StringBody)> {};

  struct FILEOFFSET
      : terminal<option(lit<"$">) + StringBody + lit<":"> + some(HEXDIGIT)> {};

  struct INTEGERLITERAL
      : terminal<(some(d) | (lit<"&"> + cr<"Hh"> + some(HEXDIGIT)) |
                  (lit<"&"> + option(cr<"Oo">) + some(cr<"0-7">))) +
                 option(TypeSuffixClass)> {};

  static constexpr auto DecimalLit = some(d);
  static constexpr auto Exponent = cr<"DEde"> + option(cr<"+-">) + DecimalLit;
  static constexpr auto FloatBody =
      (DecimalLit + Exponent) |
      (DecimalLit + lit<"."> + option(DecimalLit) + option(Exponent)) |
      (lit<"."> + DecimalLit + option(Exponent));

  struct FLOATLITERAL
      : terminal<(FloatBody + option(cr<"!#@">)) | (DecimalLit + cr<"!#@">)> {};

  static constexpr auto Sp = many(cr<R"( \t)">);
  static constexpr auto MonthName =
      ikw<"JANUARY", "FEBRUARY", "MARCH", "APRIL", "MAY", "JUNE", "JULY",
          "AUGUST", "SEPTEMBER", "OCTOBER", "NOVEMBER", "DECEMBER", "JAN",
          "FEB", "MAR", "APR", "JUN", "JUL", "AUG", "SEP", "OCT", "NOV", "DEC">;
  static constexpr auto DateValuePart = some(d) | MonthName;
  static constexpr auto DateSep = some(cr<R"( \t)">) | (Sp + cr<"/,-"> + Sp);
  static constexpr auto DateValue =
      DateValuePart + DateSep + DateValuePart + option(DateSep + DateValuePart);
  static constexpr auto TimeSep = Sp + cr<":."> + Sp;
  static constexpr auto AmPm = Sp + (ikw<"AM", "PM"> | cr<"APap">);
  static constexpr auto TimeValue =
      (some(d) + AmPm) |
      (some(d) + TimeSep + some(d) + option(TimeSep + some(d)) + option(AmPm));

  struct DATELITERAL : terminal<lit<"#"> +
                                ((DateValue + some(cr<R"( \t)">) + TimeValue) |
                                 DateValue | TimeValue) +
                                lit<"#">> {};

  // -- Expressions ------------------------------------------------------------

  struct Expression;
  struct TypeExpression;
  struct SameLineStmt;

  struct Literal
      : rule<assign<&ast::DateLit::text>(ref<DATELITERAL>) |
             assign<&ast::FloatLit::text>(ref<FLOATLITERAL>) |
             assign<&ast::IntLit::text>(ref<INTEGERLITERAL>) |
             assign<&ast::StringLit::value>(ref<STRINGLITERAL>) |
             ((flag<&ast::BoolLit::value>(ikw<"TRUE">) |
               ikw<"FALSE">)+GluedSuffix) |
             (create<ast::NothingLit> + ikw<"NOTHING"> + GluedSuffix) |
             (create<ast::EmptyLit> + ikw<"EMPTY"> + GluedSuffix) |
             (create<ast::NullLit> + ikw<"NULL"> + GluedSuffix)> {};

  static constexpr auto SimpleName = assign<&ast::NameExpr::name>(
      NameText | ReservedNameNoMe | SpecialFormNoInput);

  // `Debug.Print`, `Debug.Assert` and `Input #` are statements of their own
  // (MS-VBAL 5.4.5.8, 5.4.2.23, 5.4.5.10): `Debug` heads no expression, and
  // `Input` only a special form's arguments.
  struct Primary
      : rule<(lit<"("> + ref<Expression> + lit<")">) |
             create<ast::MeExpr>(ikw<"ME">) |
             (SimpleName + TypeSuffixInto<&ast::NameExpr::typeChar>) |
             (assign<&ast::NameExpr::name>(ikw<"INPUT">) +
              TypeSuffixInto<&ast::NameExpr::typeChar> + &lit<"(">)> {};

  // The argument of a call or index. `Arg::value` is null for an omitted
  // positional slot (`Foo(1, , 3)`).
  // A parenthesized argument may be a marked file number (`Input(5, #1)`),
  // a bare call's never: `Width #1, 80` is the file statement.
  struct MarkedArgExpr : rule<option(lit<"#">) + ref<Expression>> {};
  struct ArgExpr : rule<ref<Expression>> {};

  template <auto Value>
  static constexpr auto ArgBodyOf =
      create<ast::Arg>(option(flag<&ast::Arg::byVal>(ikw<"BYVAL">)) +
                       option(assign<&ast::Arg::value>(Value))) |
      create<ast::Arg>(flag<&ast::Arg::addressOf>(ikw<"ADDRESSOF">) +
                       assign<&ast::Arg::value>(ref<Expression>));

  static constexpr auto NamedArgBody =
      create<ast::Arg>(assign<&ast::Arg::name>(UnrestrictedNameText) +
                       lit<":="> + assign<&ast::Arg::value>(ref<Expression>));

  template <auto Value>
  static constexpr auto FilledArgOf =
      create<ast::Arg>(flag<&ast::Arg::byVal>(ikw<"BYVAL">) +
                       option(assign<&ast::Arg::value>(Value))) |
      create<ast::Arg>(assign<&ast::Arg::value>(Value)) |
      create<ast::Arg>(flag<&ast::Arg::addressOf>(ikw<"ADDRESSOF">) +
                       assign<&ast::Arg::value>(ref<Expression>));

  template <auto Member, auto Value>
  static constexpr auto NextArgInto =
      lit<","> +
      (append<Member>(ArgBodyOf<Value>) | append<Member>(NamedArgBody));

  // A lone slot is never empty: `f()` holds no `Arg`.
  template <auto Member, auto Value = ref<MarkedArgExpr>>
  static constexpr auto ArgListInto =
      option((append<Member>(ArgBodyOf<Value>) | append<Member>(NamedArgBody)) +
                 some(NextArgInto<Member, Value>)  //
             | append<Member>(FilledArgOf<Value>) |
             append<Member>(NamedArgBody));

  // `lExpression`: names and the chains of `.`/`!`/`(...)` that follow them,
  // folded by hand into a loop since each may repeat and interleave. The
  // source's separate "after an explicit line continuation" spellings of `.`
  // and `!` need no mirror here: `LINE_CONTINUATION` is trivia, so a plain
  // `lit<".">`/`lit<"!">` already matches on either side of one.
  struct LExpression
      : rule<ref<Primary> +
             many(nest<&ast::MemberAccessExpr::object>(
                      lit<"."> + assign<&ast::MemberAccessExpr::name>(
                                     UnrestrictedNameText)) |
                  nest<&ast::DictionaryAccessExpr::object>(
                      lit<"!"> + assign<&ast::DictionaryAccessExpr::name>(
                                     UnrestrictedNameText)) |
                  nest<&ast::IndexExpr::target>(
                      lit<"("> + ArgListInto<&ast::IndexExpr::args> +
                      lit<")">))> {};

  // `.field` / `!field` with no object: the implicit target inside a `With`
  // block.
  struct WithExpr : rule<(lit<"."> + assign<&ast::MemberAccessExpr::name>(
                                         UnrestrictedNameText)) |
                         (lit<"!"> + assign<&ast::DictionaryAccessExpr::name>(
                                         UnrestrictedNameText))> {};

  // A literal is no l-expression (MS-VBAL): no call, assignment, member or
  // index opens on it.
  struct Postfix : rule<ref<WithExpr> | ref<LExpression> | ref<Literal>> {};

  // `New` and `TypeOf...Is` are not in the documented operator table
  // and are kept tight, like a primary.
  struct AtomExpr
      : rule<(ikw<"NEW"> + assign<&ast::NewExpr::operand>(ref<AtomExpr>)) |
             (ikw<"TYPEOF"> +
              assign<&ast::TypeOfIsExpr::operand>(ref<AtomExpr>) + ikw<"IS"> +
              assign<&ast::TypeOfIsExpr::typeName>(ref<TypeExpression>)) |
             ref<Postfix>> {};

  // Negation is looser than exponentiation on the left (`-2^2` is `-(2^2)`,
  // not `(-2)^2`) but `^`'s own right operand may start with one
  // directly (`2^-2`). Repeated powers associate left: `(2^3)^2`.
  struct SignedPowerAtom
      : rule<(assign<&ast::UnaryExpr::op>(lit<"+"> | lit<"-">) +
              assign<&ast::UnaryExpr::operand>(ref<SignedPowerAtom>)) |
             ref<AtomExpr>> {};
  struct PowExpr
      : rule<ref<AtomExpr> +
             many(nest<&ast::BinaryExpr::left>(
                 assign<&ast::BinaryExpr::op>(lit<"^">) +
                 assign<&ast::BinaryExpr::right>(ref<SignedPowerAtom>)))> {};

  static constexpr auto OpMul = lit<"/"> | lit<"*">;
  static constexpr auto OpIntDiv = lit<"\\">;
  static constexpr auto OpModText = ikw<"MOD">;
  static constexpr auto OpAdd = lit<"+"> | lit<"-">;
  static constexpr auto OpConcat = lit<"&">;
  static constexpr auto OpRel = ikw<"IS", "LIKE"> | lit<">="> | lit<"=>"> |
                                lit<"<="> | lit<"=<"> | lit<"<>"> | lit<"><"> |
                                lit<">"> | lit<"<"> | lit<"=">;

  // The sign and each of */, \, Mod, +-, &, comparisons is its own level,
  // tightest to loosest. The sign reads a `^` chain: `-2^2` is `-(2^2)`.
  struct ArithChain : infix<PowExpr, ast::BinaryExpr,
                            levels(prefix<ast::UnaryExpr>(lit<"+"> | lit<"-">),
                                   left(OpMul), left(OpIntDiv), left(OpModText),
                                   left(OpAdd), left(OpConcat), left(OpRel))> {
  };

  // Not: tighter than And, looser than a comparison.
  struct NotExpr : rule<(assign<&ast::UnaryExpr::op>(ikw<"NOT">) +
                         assign<&ast::UnaryExpr::operand>(ref<NotExpr>))  //
                        | ref<ArithChain>> {};

  static constexpr auto OpAnd = ikw<"AND">;
  static constexpr auto OpOr = ikw<"OR">;
  static constexpr auto OpXor = ikw<"XOR">;
  static constexpr auto OpEqv = ikw<"EQV">;
  static constexpr auto OpImp = ikw<"IMP">;

  // And, Or, Xor, Eqv, Imp are each their own level, tightest to loosest
  // -- unlike Comparison, whose members are equal.
  struct Expression : infix<NotExpr, ast::BinaryExpr,
                            levels(left(OpAnd), left(OpOr), left(OpXor),
                                   left(OpEqv), left(OpImp))> {};

  // -- Types --------------------------------------------------------------

  static constexpr auto BuiltinTypeWord =
      ReservedTypeIdentifier | ikw<"OBJECT">;

  struct QualifiedTypeName : rule<some(ref<ID>, lit<".">)> {};

  // Its own rule (not spliced into `assign<>` directly), like `QualifiedName`
  // in the `sql` example: a plain `rule<>` with no directives deduces to the
  // text it matched, brackets included in its span.
  struct BuiltinTypeName
      : rule<(lit<"["> + BuiltinTypeWord + lit<"]">) | BuiltinTypeWord> {};

  static constexpr auto TypeNameText =
      ref<BuiltinTypeName> | ref<QualifiedTypeName>;

  static constexpr auto StringLenExpr =
      create<ast::IntLit>(assign<&ast::IntLit::text>(ref<INTEGERLITERAL>)) |
      create<ast::NameExpr>(assign<&ast::NameExpr::name>(NameText));

  struct TypeExpression
      : rule<(assign<&ast::TypeRef::name>(ikw<"STRING">) + lit<"*"> +
              assign<&ast::TypeRef::stringLength>(StringLenExpr)) |
             assign<&ast::TypeRef::name>(TypeNameText)> {};

  struct ParamTypeExpression
      : rule<ref<TypeExpression> | assign<&ast::TypeRef::name>(ikw<"ANY">)> {};

  // -- Shared list helpers --------------------------------------------------

  struct ArrayBound
      : rule<option(assign<&ast::ArrayBound::lower>(ref<Expression>) +
                    ikw<"TO">) +
             assign<&ast::ArrayBound::upper>(ref<Expression>)> {};

  template <auto Member>
  static constexpr auto ArrayDimInto =
      lit<"("> + many(append<Member>(ref<ArrayBound>), lit<",">) + lit<")">;

  static constexpr auto OptionalPrefix =
      (flag<&ast::Param::optionalP>(ikw<"OPTIONAL">) +
       option(flag<&ast::Param::byRef>(ikw<"BYREF">) |
              flag<&ast::Param::byVal>(ikw<"BYVAL">))) |
      ((flag<&ast::Param::byRef>(ikw<"BYREF">) |
        flag<&ast::Param::byVal>(ikw<"BYVAL">)) +
       flag<&ast::Param::optionalP>(ikw<"OPTIONAL">));

  struct Param
      : rule<(flag<&ast::Param::paramArray>(ikw<"PARAMARRAY">) +
              assign<&ast::Param::name>(NameText) +
              flag<&ast::Param::isArray>(lit<"("> + lit<")">) +
              option(ikw<"AS"> +
                     ((lit<"["> +
                       assign<&ast::Param::asType>(ref<TypeExpression>) +
                       lit<"]">) |
                      assign<&ast::Param::asType>(ref<TypeExpression>)))) |
             (OptionalPrefix + assign<&ast::Param::name>(NameText) +
              TypeSuffixInto<&ast::Param::typeChar> +
              option(flag<&ast::Param::isArray>(lit<"("> + lit<")">)) +
              option(ikw<"AS"> +
                     assign<&ast::Param::asType>(ref<ParamTypeExpression>)) +
              option(lit<"="> +
                     assign<&ast::Param::defaultValue>(ref<Expression>))) |
             ((flag<&ast::Param::byRef>(ikw<"BYREF">) |
               flag<&ast::Param::byVal>(ikw<"BYVAL">)) +
              assign<&ast::Param::name>(NameText) +
              TypeSuffixInto<&ast::Param::typeChar> +
              option(flag<&ast::Param::isArray>(lit<"("> + lit<")">)) +
              option(ikw<"AS"> +
                     assign<&ast::Param::asType>(ref<ParamTypeExpression>))) |
             (assign<&ast::Param::name>(NameText) +
              TypeSuffixInto<&ast::Param::typeChar> +
              option(flag<&ast::Param::isArray>(lit<"("> + lit<")">)) +
              option(ikw<"AS"> +
                     assign<&ast::Param::asType>(ref<ParamTypeExpression>)))> {
  };

  template <auto Member>
  static constexpr auto ParamListInto =
      lit<"("> + many(append<Member>(ref<Param>), lit<",">) + lit<")">;

  struct BodyItem;
  struct LabelStmt;
  struct LineNumberLabel;

  // A line number may share its line with the statement or the closer after
  // it.
  template <auto Member>
  static constexpr auto ItemInto = (append<Member>(ref<LineNumberLabel>) +
                                    option(append<Member>(ref<BodyItem>))) |
                                   append<Member>(ref<BodyItem>);

  // A name and its `:` opening a line are a label, never a call (MS-VBAL
  // 5.4.1): only a line break stands before one.
  template <auto Member>
  static constexpr auto SepInto =
      some((ref<NEWLINE> + option(append<Member>(ref<LabelStmt>))) | lit<":">);

  // MS-VBAL `statement-block`, each statement ended by its separator: a
  // block's closer is read where its next statement could open, never as a
  // name of one.
  template <auto Member>
  static constexpr auto BodyInto = some(SepInto<Member>, ItemInto<Member>) +
                                   option(append<Member>(ref<LineNumberLabel>));

  // -- Variable, constant, type and enum declarations -----------------------

  struct VarDeclItem
      : rule<(flag<&ast::VarDeclItem::withEvents>(ikw<"WITHEVENTS">) +
              assign<&ast::VarDeclItem::name>(NameText) + ikw<"AS"> +
              assign<&ast::VarDeclItem::asType>(ref<TypeExpression>)) |
             (assign<&ast::VarDeclItem::name>(NameText) +
              TypeSuffixInto<&ast::VarDeclItem::typeChar> +
              option(flag<&ast::VarDeclItem::isArray>(
                  ArrayDimInto<&ast::VarDeclItem::bounds>)) +
              option((ikw<"AS"> + flag<&ast::VarDeclItem::asNew>(ikw<"NEW">) +
                      assign<&ast::VarDeclItem::asType>(ref<TypeExpression>)) |
                     (ikw<"AS"> + assign<&ast::VarDeclItem::asType>(
                                      ref<TypeExpression>))))> {};

  struct VarDecl
      : rule<assign<&ast::VarDecl::scope>(
                 ikw<"GLOBAL", "PUBLIC", "PRIVATE", "DIM", "STATIC">) +
             option(flag<&ast::VarDecl::shared>(ikw<"SHARED">)) +
             some(append<&ast::VarDecl::items>(ref<VarDeclItem>), lit<",">)> {};

  struct ConstDeclItem
      : rule<assign<&ast::ConstDeclItem::name>(NameText) +
             TypeSuffixInto<&ast::ConstDeclItem::typeChar> +
             option(ikw<"AS"> +
                    assign<&ast::ConstDeclItem::asType>(ref<TypeExpression>)) +
             lit<"="> + assign<&ast::ConstDeclItem::value>(ref<Expression>)> {};

  struct ConstDecl
      : rule<option(assign<&ast::ConstDecl::scope>(
                 ikw<"GLOBAL", "PUBLIC", "PRIVATE">)) +
             ikw<"CONST"> +
             some(append<&ast::ConstDecl::items>(ref<ConstDeclItem>),
                  lit<",">)> {};

  struct CompilationConst
      : rule<lit<"#"> + ikw<"CONST"> +
             assign<&ast::CompilationConst::name>(NameText) +
             TypeSuffixInto<&ast::CompilationConst::typeChar> + lit<"="> +
             assign<&ast::CompilationConst::value>(ref<Expression>) +
             &(ref<NEWLINE> | eof)> {};

  struct UdtMember
      : rule<assign<&ast::UdtMember::name>(UnrestrictedNameText) +
             option(flag<&ast::UdtMember::isArray>(
                 ArrayDimInto<&ast::UdtMember::bounds>)) +
             ikw<"AS"> + assign<&ast::UdtMember::asType>(ref<TypeExpression>)> {
  };

  struct TypeDecl
      : rule<option(assign<&ast::TypeDecl::scope>(
                 ikw<"GLOBAL", "PUBLIC", "PRIVATE">)) +
             ikw<"TYPE"> + assign<&ast::TypeDecl::name>(NameText) + Eos +
             some(append<&ast::TypeDecl::members>(ref<UdtMember>), Eos) + Eos +
             ikw<"END"> + ikw<"TYPE">> {};

  struct EnumMember : rule<assign<&ast::EnumMember::name>(NameText) +
                           option(lit<"="> + assign<&ast::EnumMember::value>(
                                                 ref<Expression>))> {};

  struct EnumDecl
      : rule<option(assign<&ast::EnumDecl::scope>(
                 ikw<"GLOBAL", "PUBLIC", "PRIVATE">)) +
             ikw<"ENUM"> + assign<&ast::EnumDecl::name>(NameText) + Eos +
             some(append<&ast::EnumDecl::members>(ref<EnumMember>), Eos) + Eos +
             ikw<"END"> + ikw<"ENUM">> {};

  struct DeclareDecl
      : rule<option(
                 assign<&ast::DeclareDecl::scope>(ikw<"PUBLIC", "PRIVATE">)) +
             ikw<"DECLARE"> +
             option(flag<&ast::DeclareDecl::ptrSafe>(ikw<"PTRSAFE">)) +
             ((flag<&ast::DeclareDecl::isFunction>(ikw<"FUNCTION">) +
               assign<&ast::DeclareDecl::name>(NameText) + ikw<"LIB"> +
               assign<&ast::DeclareDecl::lib>(ref<STRINGLITERAL>) +
               option(ikw<"ALIAS"> +
                      assign<&ast::DeclareDecl::alias>(ref<STRINGLITERAL>)) +
               option(ParamListInto<&ast::DeclareDecl::params>) +
               option(ikw<"AS"> + assign<&ast::DeclareDecl::returnType>(
                                      ref<TypeExpression>))) |
              (ikw<"SUB"> + assign<&ast::DeclareDecl::name>(NameText) +
               ikw<"LIB"> + assign<&ast::DeclareDecl::lib>(ref<STRINGLITERAL>) +
               option(ikw<"ALIAS"> +
                      assign<&ast::DeclareDecl::alias>(ref<STRINGLITERAL>)) +
               option(ParamListInto<&ast::DeclareDecl::params>)))> {};

  struct EventDecl
      : rule<option(flag<&ast::EventDecl::isPublic>(ikw<"PUBLIC">)) +
             ikw<"EVENT"> + assign<&ast::EventDecl::name>(NameText) +
             option(ParamListInto<&ast::EventDecl::params>)> {};

  struct ImplementsDecl
      : rule<ikw<"IMPLEMENTS"> +
             assign<&ast::ImplementsDecl::typeName>(TypeNameText)> {};

  struct OptionStmt
      : rule<(ikw<"OPTION"> + assign<&ast::OptionStmt::kind>(ikw<"COMPARE">) +
              assign<&ast::OptionStmt::value>(ikw<"BINARY", "TEXT">)) |
             (ikw<"OPTION"> + assign<&ast::OptionStmt::kind>(ikw<"BASE">) +
              assign<&ast::OptionStmt::value>(ref<INTEGERLITERAL>)) |
             (ikw<"OPTION"> + assign<&ast::OptionStmt::kind>(ikw<"EXPLICIT">)) |
             (ikw<"OPTION"> + assign<&ast::OptionStmt::kind>(ikw<"PRIVATE">) +
              ikw<"MODULE">)> {};

  struct LetterSpec : rule<(assign<&ast::LetterSpec::from>(NameText) +
                            lit<"-"> + assign<&ast::LetterSpec::to>(NameText)) |
                           assign<&ast::LetterSpec::from>(NameText)> {};

  struct DefDirective
      : rule<assign<&ast::DefDirective::type>(
                 ikw<"DEFBOOL", "DEFBYTE", "DEFCUR", "DEFDATE", "DEFDBL",
                     "DEFINT", "DEFLNGLNG", "DEFLNGPTR", "DEFLNG", "DEFOBJ",
                     "DEFSNG", "DEFSTR", "DEFVAR">) +
             some(append<&ast::DefDirective::letters>(ref<LetterSpec>),
                  lit<",">)> {};

  struct AttributeMember
      : rule<UnrestrictedNameText + option(lit<"."> + UnrestrictedNameText)> {};

  struct AttributeValue
      : rule<as<std::string>((option(lit<"-">) + ref<INTEGERLITERAL>) |
                             ref<STRINGLITERAL> | LiteralIdentifier)> {};

  struct Attribute
      : rule<(ikw<"ATTRIBUTE"> + assign<&ast::Attribute::owner>(NameText) +
              lit<"."> + assign<&ast::Attribute::member>(ref<AttributeMember>) +
              lit<"="> + assign<&ast::Attribute::value>(ref<AttributeValue>)) |
             (ikw<"ATTRIBUTE"> +
              assign<&ast::Attribute::member>(ikw<"VB_NAME">) + lit<"="> +
              assign<&ast::Attribute::value>(ref<STRINGLITERAL>)) |
             // The class-header attributes: no owner, a boolean value.
             (ikw<"ATTRIBUTE"> +
              assign<&ast::Attribute::member>(
                  ikw<"VB_GLOBALNAMESPACE", "VB_CREATABLE", "VB_PREDECLAREDID",
                      "VB_EXPOSED", "VB_CUSTOMIZABLE">) +
              lit<"="> + assign<&ast::Attribute::value>(LiteralIdentifier))> {};

  // -- Statements ---------------------------------------------------------

  static constexpr auto CallTarget = ref<WithExpr> | ref<LExpression>;

  struct CallStmt
      : rule<(ikw<"CALL"> + assign<&ast::CallStmt::target>(CallTarget)) |
             (assign<&ast::CallStmt::target>(CallTarget) +
              option(ArgListInto<&ast::CallStmt::args, ref<ArgExpr>>))> {};

  struct AssignStmt
      : rule<(flag<&ast::AssignStmt::isSet>(ikw<"SET">) +
              assign<&ast::AssignStmt::target>(CallTarget) + lit<"="> +
              assign<&ast::AssignStmt::value>(ref<Expression>)) |
             (option(ikw<"LET">) +
              assign<&ast::AssignStmt::target>(CallTarget) + lit<"="> +
              assign<&ast::AssignStmt::value>(ref<Expression>))> {};

  struct LSetStmt
      : rule<ikw<"LSET"> + assign<&ast::LSetStmt::target>(CallTarget) +
             lit<"="> + assign<&ast::LSetStmt::value>(ref<Expression>)> {};

  struct RSetStmt
      : rule<ikw<"RSET"> + assign<&ast::RSetStmt::target>(CallTarget) +
             lit<"="> + assign<&ast::RSetStmt::value>(ref<Expression>)> {};

  struct MidStmt
      : rule<assign<&ast::MidStmt::mode>(ikw<"MIDB$", "MIDB", "MID$", "MID">) +
             lit<"("> + assign<&ast::MidStmt::target>(CallTarget) + lit<","> +
             assign<&ast::MidStmt::start>(ref<Expression>) +
             option(lit<","> + assign<&ast::MidStmt::length>(ref<Expression>)) +
             lit<")"> + lit<"="> +
             assign<&ast::MidStmt::value>(ref<Expression>)> {};

  struct ReDimItem : rule<assign<&ast::ReDimItem::target>(CallTarget) +
                          TypeSuffixInto<&ast::ReDimItem::typeChar> +
                          ArrayDimInto<&ast::ReDimItem::bounds> +
                          option(ikw<"AS"> + assign<&ast::ReDimItem::asType>(
                                                 ref<TypeExpression>))> {};

  struct ReDimStmt
      : rule<ikw<"REDIM"> +
             option(flag<&ast::ReDimStmt::preserve>(ikw<"PRESERVE">)) +
             some(append<&ast::ReDimStmt::items>(ref<ReDimItem>), lit<",">)> {};

  struct EraseStmt
      : rule<ikw<"ERASE"> +
             some(append<&ast::EraseStmt::targets>(CallTarget), lit<",">)> {};

  struct WhileStmt
      : rule<ikw<"WHILE"> + assign<&ast::WhileStmt::cond>(ref<Expression>) +
             BodyInto<&ast::WhileStmt::body> + ikw<"WEND">> {};

  struct DoStmt;
  static constexpr auto DoCondGroup =
      (assign<&ast::DoStmt::condKind>(ikw<"WHILE">) +
       assign<&ast::DoStmt::cond>(ref<Expression>)) |
      (assign<&ast::DoStmt::condKind>(ikw<"UNTIL">) +
       assign<&ast::DoStmt::cond>(ref<Expression>));

  struct DoStmt
      : rule<ikw<"DO"> + ((flag<&ast::DoStmt::pre>(DoCondGroup) +
                           BodyInto<&ast::DoStmt::body> + ikw<"LOOP">) |
                          (BodyInto<&ast::DoStmt::body> + ikw<"LOOP"> +
                           option(DoCondGroup)))> {};

  struct ForStmt;
  struct ForEachStmt;

  // A loop owes its `Next`, or ends on an inner loop whose `Next` it shares:
  // in `Next j, i` the inner loop writes `Next j` and this one takes `i`
  // after the comma (MS-VBAL `nested-for-statement`).
  template <auto Body, auto Closed, auto CloseVars>
  static constexpr auto LoopCloseInto =
      (flag<Closed>(ikw<"NEXT">) + option(append<CloseVars>(CallTarget))) |
      (append<Body>(ref<ForStmt> | ref<ForEachStmt>) + lit<","> +
       append<CloseVars>(CallTarget));

  struct ForStmt
      : rule<ikw<"FOR"> + assign<&ast::ForStmt::var>(CallTarget) + lit<"="> +
             assign<&ast::ForStmt::from>(ref<Expression>) + ikw<"TO"> +
             assign<&ast::ForStmt::to>(ref<Expression>) +
             option(ikw<"STEP"> +
                    assign<&ast::ForStmt::step>(ref<Expression>)) +
             BodyInto<&ast::ForStmt::body> +
             LoopCloseInto<&ast::ForStmt::body, &ast::ForStmt::closed,
                           &ast::ForStmt::closeVars>> {};

  struct ForEachStmt
      : rule<ikw<"FOR"> + ikw<"EACH"> +
             assign<&ast::ForEachStmt::var>(CallTarget) + ikw<"IN"> +
             assign<&ast::ForEachStmt::collection>(ref<Expression>) +
             BodyInto<&ast::ForEachStmt::body> +
             LoopCloseInto<&ast::ForEachStmt::body, &ast::ForEachStmt::closed,
                           &ast::ForEachStmt::closeVars>> {};

  struct ExitStmt : rule<ikw<"EXIT"> +
                         assign<&ast::ExitStmt::kind>(
                             ikw<"FOR", "DO", "SUB", "FUNCTION", "PROPERTY">)> {
  };

  // -- If ------------------------------------------------------------------

  struct ElseIfClause
      : rule<ikw<"ELSEIF"> + assign<&ast::ElseIfClause::cond>(ref<Expression>) +
             ikw<"THEN"> + BodyInto<&ast::ElseIfClause::body>> {};

  // Block form: nothing follows `Then` before the line ends.
  struct IfStmt : rule<ikw<"IF"> + assign<&ast::IfStmt::cond>(ref<Expression>) +
                       ikw<"THEN"> + BodyInto<&ast::IfStmt::thenBody> +
                       many(append<&ast::IfStmt::elseIfs>(ref<ElseIfClause>)) +
                       option(flag<&ast::IfStmt::hasElse>(ikw<"ELSE">) +
                              BodyInto<&ast::IfStmt::elseBody>) +
                       (ikw<"ENDIF"> | (ikw<"END"> + ikw<"IF">))> {};

  template <auto Member>
  static constexpr auto SameLineListInto =
      (append<Member>(ref<LineNumberLabel>) |
       (option(lit<":">) + append<Member>(ref<SameLineStmt>))) +
      many(lit<":"> + option(append<Member>(ref<SameLineStmt>)));

  static constexpr auto SingleLineElse =
      flag<&ast::IfStmt::hasElse>(ikw<"ELSE">) +
      option(SameLineListInto<&ast::IfStmt::elseBody>);

  // Single-line form: statements follow `Then`/`Else` on the same logical
  // line; no `ElseIf`. An empty `Then` needs its `Else`: `If c Then` alone
  // on its line opens a block.
  struct SingleLineIfStmt
      : rule<ikw<"IF"> + assign<&ast::IfStmt::cond>(ref<Expression>) +
             ikw<"THEN"> +
             ((SameLineListInto<&ast::IfStmt::thenBody> +
               option(SingleLineElse)) |
              (option(lit<":">) + SingleLineElse))> {};

  // -- Select Case ----------------------------------------------------------

  static constexpr auto ComparisonOpText = lit<">="> | lit<"=>"> | lit<"<="> |
                                           lit<"=<"> | lit<"<>"> | lit<"><"> |
                                           lit<">"> | lit<"<"> | lit<"=">;

  struct RangeClause
      : rule<(option(ikw<"IS">) +
              assign<&ast::RangeClause::compareOp>(ComparisonOpText) +
              assign<&ast::RangeClause::value>(ref<Expression>)) |
             (assign<&ast::RangeClause::value>(ref<Expression>) + ikw<"TO"> +
              assign<&ast::RangeClause::rangeTo>(ref<Expression>)) |
             assign<&ast::RangeClause::value>(ref<Expression>)> {};

  struct CaseClause
      : rule<ikw<"CASE"> +
             some(append<&ast::CaseClause::ranges>(ref<RangeClause>),
                  lit<",">) +
             BodyInto<&ast::CaseClause::body>> {};

  struct SelectCaseStmt
      : rule<ikw<"SELECT"> + ikw<"CASE"> +
             assign<&ast::SelectCaseStmt::selector>(ref<Expression>) + Eos +
             many(append<&ast::SelectCaseStmt::cases>(ref<CaseClause>)) +
             option(ikw<"CASE"> +
                    flag<&ast::SelectCaseStmt::hasElse>(ikw<"ELSE">) +
                    BodyInto<&ast::SelectCaseStmt::elseBody>) +
             ikw<"END"> + ikw<"SELECT">> {};

  struct StopStmt : rule<create<ast::StopStmt> + ikw<"STOP">> {};

  static constexpr auto LabelText = NameText | ref<INTEGERLITERAL>;

  struct GotoStmt
      : rule<((ikw<"GO"> + ikw<"TO">) |
              ikw<"GOTO">)+assign<&ast::GotoStmt::label>(LabelText)> {};

  struct OnGotoStmt
      : rule<ikw<"ON"> + assign<&ast::OnGotoStmt::selector>(ref<Expression>) +
             ikw<"GOTO"> +
             some(append<&ast::OnGotoStmt::labels>(LabelText), lit<",">)> {};

  struct GosubStmt
      : rule<((ikw<"GO"> + ikw<"SUB">) |
              ikw<"GOSUB">)+assign<&ast::GosubStmt::label>(LabelText)> {};

  struct ReturnStmt : rule<create<ast::ReturnStmt> + ikw<"RETURN">> {};

  struct OnGosubStmt
      : rule<ikw<"ON"> + assign<&ast::OnGosubStmt::selector>(ref<Expression>) +
             ikw<"GOSUB"> +
             some(append<&ast::OnGosubStmt::labels>(LabelText), lit<",">)> {};

  struct RaiseEventStmt
      : rule<ikw<"RAISEEVENT"> + assign<&ast::RaiseEventStmt::name>(NameText) +
             option(lit<"("> +
                    many(append<&ast::RaiseEventStmt::args>(ref<Expression>),
                         lit<",">) +
                    lit<")">)> {};

  struct WithStmt
      : rule<ikw<"WITH"> + assign<&ast::WithStmt::target>(ref<Expression>) +
             BodyInto<&ast::WithStmt::body> + ikw<"END"> + ikw<"WITH">> {};

  struct EndStmt : rule<create<ast::EndStmt> + ikw<"END">> {};

  struct AssertStmt : rule<ikw<"DEBUG"> + lit<"."> + ikw<"ASSERT"> +
                           assign<&ast::AssertStmt::cond>(ref<Expression>)> {};

  struct OnErrorStmt
      : rule<ikw<"ON"> + ikw<"ERROR"> +
             (flag<&ast::OnErrorStmt::resumeNext>(ikw<"RESUME"> + ikw<"NEXT">) |
              (ikw<"GOTO"> + assign<&ast::OnErrorStmt::label>(LabelText)))> {};

  struct ResumeStmt : rule<ikw<"RESUME"> +
                           option(flag<&ast::ResumeStmt::next>(ikw<"NEXT">) |
                                  assign<&ast::ResumeStmt::label>(LabelText))> {
  };

  struct ErrorStmt
      : rule<ikw<"ERROR"> + assign<&ast::ErrorStmt::number>(ref<Expression>)> {
  };

  struct LabelStmt : rule<assign<&ast::LabelStmt::name>(ref<LABEL>)> {};

  struct LineNumberLabel
      : rule<assign<&ast::LabelStmt::name>(ref<INTEGERLITERAL>)> {};

  // -- File statements --------------------------------------------------

  struct FileNumber : rule<option(lit<"#">) + ref<Expression>> {};

  struct AccessKind
      : rule<(ikw<"READ"> + ikw<"WRITE">) | ikw<"READ", "WRITE">> {};

  struct LockKind
      : rule<ikw<"SHARED"> | (ikw<"LOCK"> + ikw<"READ"> + ikw<"WRITE">) |
             (ikw<"LOCK"> + ikw<"READ">) | (ikw<"LOCK"> + ikw<"WRITE">)> {};

  struct OpenStmt
      : rule<ikw<"OPEN"> + assign<&ast::OpenStmt::path>(ref<Expression>) +
             option(ikw<"FOR"> +
                    assign<&ast::OpenStmt::mode>(
                        ikw<"APPEND", "BINARY", "INPUT", "OUTPUT", "RANDOM">)) +
             option(ikw<"ACCESS"> +
                    assign<&ast::OpenStmt::access>(ref<AccessKind>)) +
             option(assign<&ast::OpenStmt::lockKind>(ref<LockKind>)) +
             ikw<"AS"> + assign<&ast::OpenStmt::fileNumber>(ref<FileNumber>) +
             option(ikw<"LEN"> + lit<"="> +
                    assign<&ast::OpenStmt::recLength>(ref<Expression>))> {};

  struct CloseStmt
      : rule<flag<&ast::CloseStmt::reset>(ikw<"RESET">) |
             (ikw<"CLOSE"> +
              many(append<&ast::CloseStmt::fileNumbers>(ref<FileNumber>),
                   lit<",">))> {};

  struct SeekStmt
      : rule<ikw<"SEEK"> + assign<&ast::SeekStmt::fileNumber>(ref<FileNumber>) +
             lit<","> + assign<&ast::SeekStmt::position>(ref<Expression>)> {};

  struct LockStmt
      : rule<ikw<"LOCK"> + assign<&ast::LockStmt::fileNumber>(ref<FileNumber>) +
             option(
                 lit<","> +
                 option(assign<&ast::LockStmt::startRecord>(ref<Expression>)) +
                 option(ikw<"TO"> +
                        assign<&ast::LockStmt::endRecord>(ref<Expression>)))> {
  };

  struct UnlockStmt
      : rule<ikw<"UNLOCK"> +
             assign<&ast::UnlockStmt::fileNumber>(ref<FileNumber>) +
             option(lit<","> +
                    option(assign<&ast::UnlockStmt::startRecord>(
                        ref<Expression>)) +
                    option(ikw<"TO"> + assign<&ast::UnlockStmt::endRecord>(
                                           ref<Expression>)))> {};

  struct LineInputStmt
      : rule<ikw<"LINE"> + ikw<"INPUT"> +
             assign<&ast::LineInputStmt::fileNumber>(ref<FileNumber>) +
             lit<","> + assign<&ast::LineInputStmt::target>(ref<Expression>)> {
  };

  struct WidthStmt
      : rule<ikw<"WIDTH"> +
             assign<&ast::WidthStmt::fileNumber>(ref<FileNumber>) + lit<","> +
             assign<&ast::WidthStmt::width>(ref<Expression>)> {};

  static constexpr auto PrintSep =
      assign<&ast::PrintItem::sep>(lit<";"> | lit<",">);

  static constexpr auto PrintItemBody =
      create<ast::PrintItem>(flag<&ast::PrintItem::isSpc>(ikw<"SPC">) +
                             lit<"("> +
                             assign<&ast::PrintItem::value>(ref<Expression>) +
                             lit<")"> + option(PrintSep)) |
      create<ast::PrintItem>(flag<&ast::PrintItem::isTab>(ikw<"TAB">) +
                             lit<"("> +
                             assign<&ast::PrintItem::value>(ref<Expression>) +
                             lit<")"> + option(PrintSep)) |
      create<ast::PrintItem>(assign<&ast::PrintItem::value>(ref<Expression>) +
                             option(PrintSep)) |
      create<ast::PrintItem>(PrintSep);

  struct PrintStmt
      : rule<option(flag<&ast::PrintStmt::toDebugOrMe>(ikw<"DEBUG", "ME"> +
                                                       lit<".">)) +
             ikw<"PRINT"> +
             option(lit<"#"> +
                    assign<&ast::PrintStmt::fileNumber>(ref<Expression>) +
                    lit<",">) +
             many(append<&ast::PrintStmt::items>(PrintItemBody))> {};

  struct WriteStmt
      : rule<ikw<"WRITE"> +
             assign<&ast::WriteStmt::fileNumber>(ref<FileNumber>) + lit<","> +
             many(append<&ast::WriteStmt::items>(PrintItemBody), lit<",">)> {};

  struct InputStmt
      : rule<ikw<"INPUT"> +
             assign<&ast::InputStmt::fileNumber>(ref<FileNumber>) + lit<","> +
             some(append<&ast::InputStmt::targets>(ref<Expression>),
                  lit<",">)> {};

  struct PutStmt
      : rule<ikw<"PUT"> + assign<&ast::PutStmt::fileNumber>(ref<FileNumber>) +
             lit<","> +
             option(assign<&ast::PutStmt::recordNumber>(ref<Expression>)) +
             lit<","> + assign<&ast::PutStmt::value>(ref<Expression>)> {};

  struct GetStmt
      : rule<ikw<"GET"> + assign<&ast::GetStmt::fileNumber>(ref<FileNumber>) +
             lit<","> +
             option(assign<&ast::GetStmt::recordNumber>(ref<Expression>)) +
             lit<","> + assign<&ast::GetStmt::value>(ref<Expression>)> {};

  // A statement usable both on its own line and after `Then`/`Else`/`:` on a
  // single-line `If`.
  struct SameLineStmt
      : rule<ref<OpenStmt> | ref<CloseStmt> | ref<SeekStmt> | ref<LockStmt> |
             ref<UnlockStmt> | ref<LineInputStmt> | ref<WidthStmt> |
             ref<PrintStmt> | ref<WriteStmt> | ref<InputStmt> | ref<PutStmt> |
             ref<GetStmt> | ref<OnErrorStmt> | ref<ResumeStmt> |
             ref<ErrorStmt> | ref<AssertStmt> | ref<WhileStmt> |
             ref<ForEachStmt> | ref<ForStmt> | ref<ExitStmt> | ref<DoStmt> |
             ref<SingleLineIfStmt> | ref<SelectCaseStmt> | ref<StopStmt> |
             ref<GotoStmt> | ref<OnGotoStmt> | ref<GosubStmt> |
             ref<ReturnStmt> | ref<OnGosubStmt> | ref<RaiseEventStmt> |
             ref<WithStmt> | ref<EndStmt> | ref<LSetStmt> | ref<RSetStmt> |
             ref<MidStmt> | ref<AssignStmt> | ref<CallStmt>> {};

  struct BodyItem : rule<ref<CompilationConst> | ref<Attribute> | ref<VarDecl> |
                         ref<ConstDecl> | ref<ReDimStmt> | ref<EraseStmt> |
                         ref<IfStmt> | ref<SameLineStmt>> {};

  // -- Procedures -----------------------------------------------------------

  static constexpr auto ProcScope =
      ikw<"PRIVATE", "PUBLIC", "FRIEND", "GLOBAL">;

  struct Procedure
      : rule<(option(assign<&ast::Procedure::scope>(ProcScope)) +
              option(flag<&ast::Procedure::isStatic>(ikw<"STATIC">)) +
              assign<&ast::Procedure::kind>(ikw<"SUB">) +
              assign<&ast::Procedure::name>(NameText) +
              option(ParamListInto<&ast::Procedure::params>) +
              BodyInto<&ast::Procedure::body> + ikw<"END"> + ikw<"SUB">) |
             (option(assign<&ast::Procedure::scope>(ProcScope)) +
              option(flag<&ast::Procedure::isStatic>(ikw<"STATIC">)) +
              assign<&ast::Procedure::kind>(ikw<"FUNCTION">) +
              assign<&ast::Procedure::name>(NameText) +
              TypeSuffixInto<&ast::Procedure::typeChar> +
              option(ParamListInto<&ast::Procedure::params>) +
              option(ikw<"AS"> +
                     assign<&ast::Procedure::returnType>(ref<TypeExpression>)) +
              BodyInto<&ast::Procedure::body> + ikw<"END"> + ikw<"FUNCTION">) |
             (option(assign<&ast::Procedure::scope>(ProcScope)) +
              option(flag<&ast::Procedure::isStatic>(ikw<"STATIC">)) +
              assign<&ast::Procedure::kind>(ikw<"PROPERTY">) +
              assign<&ast::Procedure::accessor>(ikw<"GET">) +
              assign<&ast::Procedure::name>(NameText) +
              TypeSuffixInto<&ast::Procedure::typeChar> +
              option(ParamListInto<&ast::Procedure::params>) +
              option(ikw<"AS"> +
                     assign<&ast::Procedure::returnType>(ref<TypeExpression>)) +
              BodyInto<&ast::Procedure::body> + ikw<"END"> + ikw<"PROPERTY">) |
             (option(assign<&ast::Procedure::scope>(ProcScope)) +
              option(flag<&ast::Procedure::isStatic>(ikw<"STATIC">)) +
              assign<&ast::Procedure::kind>(ikw<"PROPERTY">) +
              assign<&ast::Procedure::accessor>(ikw<"LET", "SET">) +
              assign<&ast::Procedure::name>(NameText) +
              ParamListInto<&ast::Procedure::params> +
              BodyInto<&ast::Procedure::body> + ikw<"END"> + ikw<"PROPERTY">)> {
  };

  // -- Module-level items -------------------------------------------------

  struct ModuleItem
      : rule<ref<CompilationConst> | ref<Attribute> | ref<OptionStmt> |
             ref<DefDirective> | ref<VarDecl> | ref<ConstDecl> | ref<TypeDecl> |
             ref<EnumDecl> | ref<DeclareDecl> | ref<EventDecl> |
             ref<ImplementsDecl> | ref<Procedure>> {};

  // A trailing separator with nothing after it is legal at the very end of a
  // module (a last line closed only by a comment or a bare `:`).
  static constexpr auto ModuleBodyExpr =
      some(append<&ast::Module::body>(ref<ModuleItem>), Eos, trailing);

  // -- Class/form header configuration -------------------------------------

  struct ConfigValue
      : rule<(option(lit<"-">) + (ref<DATELITERAL> | ref<FLOATLITERAL> |
                                  ref<INTEGERLITERAL> | ref<STRINGLITERAL> |
                                  LiteralIdentifier)) |
             ref<FILEOFFSET>> {};

  struct ConfigEntry
      : rule<option(ikw<"OBJECT"> + lit<".">) + option(lit<"_">) +
             assign<&ast::ConfigEntry::name>(NameText) + lit<"="> +
             assign<&ast::ConfigEntry::value>(ref<ConfigValue>)> {};

  struct FormBeginBlock;
  struct BeginPropertyBlock;

  static constexpr auto BeginBlockElement =
      append<&ast::BeginBlock::entries>(ref<ConfigEntry>) |
      append<&ast::BeginBlock::children>(ref<FormBeginBlock>) |
      append<&ast::BeginBlock::children>(ref<BeginPropertyBlock>);

  struct FormBeginBlock
      : rule<ikw<"BEGIN"> +
             assign<&ast::BeginBlock::classId>(ref<GUID> |
                                               ref<QualifiedTypeName>) +
             assign<&ast::BeginBlock::name>(NameText) +
             some(Eos + BeginBlockElement) + Eos + ikw<"END">> {};

  struct BeginPropertyBlock
      : rule<flag<&ast::BeginBlock::isProperty>(ikw<"BEGINPROPERTY">) +
             assign<&ast::BeginBlock::name>(NameText) +
             option(assign<&ast::BeginBlock::classId>(ref<GUID>)) +
             some(Eos + BeginBlockElement) + Eos + ikw<"ENDPROPERTY">> {};

  struct ClassBeginBlock
      : rule<ikw<"BEGIN"> + some(Eos + BeginBlockElement) + Eos + ikw<"END">> {
  };

  struct FormObjectAssign
      : rule<assign<&ast::ObjectAssign::value>(ref<STRINGLITERAL>) +
             option(lit<";"> +
                    assign<&ast::ObjectAssign::value2>(ref<STRINGLITERAL>))> {};

  // -- Module ---------------------------------------------------------------

  struct ModuleRule
      : rule<BlankLines +
             ((ikw<"VERSION"> +
               assign<&ast::Module::version>(ref<FLOATLITERAL>) + ikw<"CLASS"> +
               Eos + assign<&ast::Module::header>(ref<ClassBeginBlock>) + Eos +
               option(ModuleBodyExpr)) |
              flag<&ast::Module::isForm>(
                  ikw<"VERSION"> +
                  assign<&ast::Module::version>(ref<FLOATLITERAL>) +
                  many(Eos + ikw<"OBJECT"> + lit<"="> +
                       append<&ast::Module::objects>(ref<FormObjectAssign>)) +
                  Eos + assign<&ast::Module::header>(ref<FormBeginBlock>) +
                  Eos + option(ModuleBodyExpr)) |
              // A module of separators only resumes at its first `:`:
              // `BlankLines` took the leading newlines.
              option(ModuleBodyExpr | (lit<":"> + option(Eos))))> {};

  using entry = ModuleRule;
  using ignored = list<WS, LINE_CONTINUATION>;
  using hidden = list<COMMENT, REMCOMMENT>;
};

}  // namespace vba
