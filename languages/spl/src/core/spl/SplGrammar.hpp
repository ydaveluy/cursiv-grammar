// The SPL language: its grammar.
#pragma once

#include "cursiv/grammar/GrammarSpec.hpp"
#include "spl/ast.hpp"

namespace spl {

inline constexpr auto unquote = [](std::string_view t) {
  return t.substr(1, t.size() - 2);
};

struct Spl : cursiv::GrammarSpec {
  static constexpr auto word_boundary = cr<"A-Za-z0-9_.:">;

  struct WS : terminal<some(cr<R"( \t\r\n)">)> {};
  struct LINE_COMMENT : terminal<lit<"//"> + many(cr<R"(^\r\n)">)> {};
  struct BLOCK_COMMENT : terminal<through(lit<"/*">, lit<"*/">)> {};
  struct SEARCH_COMMENT : terminal<through(lit<"```">, lit<"```">)> {};

  struct LIKE_KW : terminal<ikw<"LIKE">> {};

  // Commands with their own argument syntax have a dedicated terminal.
  struct INIT_COMMAND
      : terminal<
            ikw<"datamodel", "datamodelsimple", "dbinspect", "eventcount",
                "from", "history", "inputcsv", "inputlookup", "makeresults",
                "metadata", "metasearch", "msearch", "savedsearch">> {};

  struct GENTIMES : terminal<ikw<"gentimes">> {};
  struct TSTATS : terminal<ikw<"tstats">> {};
  struct REST : terminal<ikw<"rest">> {};
  struct INPUTINTELLIGENCE : terminal<ikw<"inputintelligence">> {};
  static constexpr auto GeneratingCommand =
      ref<GENTIMES> | ref<REST> | ref<INPUTINTELLIGENCE> | ref<TSTATS>;

  struct SEARCH_COMMAND : terminal<ikw<"search">> {};

  struct FIELDS_KW : terminal<ikw<"fields">> {};
  struct LOOKUP_KW : terminal<ikw<"lookup">> {};
  struct STD_COMMAND_AND_FUNCTION : terminal<ikw<"replace", "spath">> {};

  struct STD_COMMAND
      : terminal<ikw<
            "abstract", "accum", "addcoltotals", "addinfo", "addtotals",
            "analyzefields", "anomalies", "anomalousvalue", "anomalydetection",
            "append", "appendcols", "appendpipe", "arules", "associate",
            "autoregress", "awssnsalert", "bin", "bucket", "bucketdir", "chart",
            "cluster", "cofilter", "collect", "concurrency", "contingency",
            "convert", "correlate", "ctable", "dbxquery", "dedup", "delete",
            "delta", "diff", "entitymerge", "erex", "eventstats", "extract",
            "fieldsummary", "filldown", "fillnull", "findtypes", "folderize",
            "foreach", "format", "fromjson", "gauge", "geom", "geomfilter",
            "geostats", "head", "highlight", "iconify", "iplocation", "join",
            "kmeans", "kvform", "loadjob", "localize", "localop",
            "makecontinuous", "makemv", "map", "mcollect", "meventcollect",
            "mpreview", "mstats", "multikv", "multisearch", "mvcombine",
            "mvexpand", "nomv", "outlier", "outputcsv", "outputlookup",
            "outputtext", "overlap", "pivot", "predict", "rangemap", "rare",
            "regex", "reltime", "rename", "require", "return", "reverse", "rex",
            "rtorder", "run", "script", "scrub", "searchtxn", "selfjoin",
            "sendalert", "sendemail", "set", "setfields", "sichart", "sirare",
            "sistats", "sitimechart", "sitop", "snowincident",
            "snowincidentstream", "snowevent", "snoweventstream", "sort",
            "stats", "strcat", "streamstats", "table", "tags", "tail",
            "timechart", "timewrap", "tojson", "top", "transaction",
            "transpose", "trendline", "tscollect", "typeahead", "typelearner",
            "typer", "union", "uniq", "untable", "walklex", "x11", "xmlkv",
            "xmlunescape", "xpath", "xyseries">> {};

  // The commands that take expressions, which a comma or a `.` separates.
  struct EVAL_COMMAND : terminal<ikw<"eval", "fieldformat", "where">> {};

  struct MODIFIER_AND_FUNCTION : terminal<ikw<"earliest", "latest">> {};
  struct TIME_AND_FUNCTION : terminal<ikw<"now">> {};

  static constexpr auto CountWord = ikw<"count", "c">;
  static constexpr auto perc = cr<"Pp"> + cr<"Ee"> + cr<"Rr"> + cr<"Cc">;
  static constexpr auto percentilePrefix =
      (cr<"Ee"> + cr<"Xx"> + cr<"Aa"> + cr<"Cc"> + cr<"Tt">) |
      (cr<"Uu"> + cr<"Pp"> + cr<"Pp"> + cr<"Ee"> + cr<"Rr">);
  static constexpr auto percentile =
      ((percentilePrefix + perc) |
       (perc + option(cr<"Ee"> + cr<"Nn"> + cr<"Tt"> + cr<"Ii"> + cr<"Ll"> +
                      cr<"Ee">)) |
       cr<"Pp">)+some(d);
  static constexpr auto StatWords =
      CountWord | ikw<"avg", "mean", "dc", "distinct_count", "estdc", "max",
                      "median", "min", "mode", "range", "stdev", "stdevp",
                      "sum", "sumsq", "var", "varp", "first", "last", "values",
                      "earliest_time", "latest_time", "rate">;
  // `p95`, `perc95`, `exactperc95`, `upperperc95`.
  struct PERCENTILE : terminal<percentile> {};
  struct StatFunction : terminal<StatWords | ikw<"earliest", "latest">> {};

  struct FUNCTION
      : terminal<
            StatWords |
            ikw<"abs", "acos", "acosh", "asin", "asinh", "atan", "atan2",
                "atanh", "bit_and", "bit_or", "bit_not", "bit_xor",
                "bit_shift_left", "bit_shift_right", "case", "cidrmatch",
                "ceiling", "coalesce", "commands", "cos", "cosh", "exact",
                "exp", "false", "floor", "hypot", "if", "ipmask", "isbool",
                "isint", "isnotnull", "isnull", "isnum", "isstr", "json_append",
                "json_array", "json_array_to_mv", "json_extend", "json_extract",
                "json_extract_exact", "json_keys", "json_object", "json_set",
                "json_set_exact", "json_valid", "len", "ln", "log", "lower",
                "ltrim", "match", "md5", "mvappend", "mvcount", "mvdedup",
                "mvfilter", "mvfind", "mvindex", "mvjoin", "mvmap", "mvrange",
                "mvsort", "mvzip", "mv_to_json_array", "null", "nullif", "pi",
                "pow", "printf", "random", "relative_time", "round", "rtrim",
                "searchmatch", "sha1", "sha256", "sha512", "sigfig", "sin",
                "sinh", "split", "sqrt", "strftime", "strptime", "substr",
                "tan", "tanh", "time", "tonumber", "tostring", "trim", "true",
                "typeof", "upper", "urldecode", "validate", "estdc_error",
                "list", "per_day", "per_hour", "per_minute", "per_second",
                "rate_avg", "rate_sum">> {};

  struct AS_KW : terminal<ikw<"AS">> {};
  struct BY_KW : terminal<ikw<"BY">> {};
  struct OUTPUT_KW : terminal<ikw<"OUTPUT">> {};
  struct OUTPUTNEW_KW : terminal<ikw<"OUTPUTNEW">> {};
  struct IN_KW : terminal<ikw<"IN">> {};
  struct NOT_KW : terminal<kw<"NOT">> {};

  // SPL1 time aliases share the same structural unit, without letter-by-letter
  // spelling.
  static constexpr auto SpanUnit =
      ikw<"seconds", "second", "secs", "sec", "s", "minutes", "minute", "mins",
          "min", "m", "hours", "hour", "hrs", "hr", "h", "days", "day", "d",
          "months", "month", "mon">;
  static constexpr auto TimeUnit =
      SpanUnit | ikw<"weeks", "week", "w", "quarters", "quarter", "qtrs", "qtr",
                     "q", "years", "year", "yrs", "yr", "y", "w0", "w1", "w2",
                     "w3", "w4", "w5", "w6", "w7">;
  static constexpr auto TimeBody =
      (cr<"+-"> + many(d) + TimeUnit + option(lit<"@"> + TimeUnit)) |
      (lit<"@"> + TimeUnit) |
      (repeat<2>(d) + lit<"/"> + repeat<2>(d) + lit<"/"> + repeat<4>(d) +
       lit<":"> + repeat<2>(d) + lit<":"> + repeat<2>(d) + lit<":"> +
       repeat<2>(d));
  struct TIME : terminal<TimeBody | (lit<"\""> + TimeBody + lit<"\"">)> {};

  struct NUMBER : terminal<as<double>(some(d) + option(lit<"."> + some(d)))> {};
  struct STRING : terminal<as<unquote>(
                      lit<"\""> + many((lit<"\\"> + any) | cr<R"(^"\\\r\n)">) +
                      lit<"\"">)> {};
  // A dot belongs to a name where the name goes on, else it joins two values.
  static constexpr auto Name =
      cr<"A-Za-z_.:"> + many(cr<"A-Za-z_:0-9"> | lit<".", cr<"A-Za-z_.:0-9*">>);
  struct IDENTIFIER : terminal<Name> {};
  // A word of a search may end in a dot, as `host=example.com.` does.
  struct DottedWord : terminal<Name + lit<".", cr<R"( \t\r\n|)\],)"> | eof>> {};

  static constexpr auto macroWord = some(cr<R"(^,()` \t\r\n")">);
  struct MacroName : terminal<some(w)> {};
  struct MacroText
      : terminal<macroWord + many(some(cr<R"( \t\r\n)">) + macroWord)> {};

  // Command and function keywords are ordinary names in value positions.
  static constexpr auto GenericCommand =
      ref<INIT_COMMAND> | ref<STD_COMMAND> | ref<STD_COMMAND_AND_FUNCTION>;
  static constexpr auto PipelineWord = ref<LOOKUP_KW> | ref<FIELDS_KW>;
  static constexpr auto FunctionHead =
      ref<FUNCTION> | ref<PERCENTILE> | ref<LOOKUP_KW> |
      ref<STD_COMMAND_AND_FUNCTION> | ref<MODIFIER_AND_FUNCTION> |
      ref<TIME_AND_FUNCTION> | ref<LIKE_KW>;
  // A function's name goes first: `p95(t)` is a call.
  struct IdWord
      : rule<FunctionHead | ref<IN_KW> | ref<IDENTIFIER> | ref<INIT_COMMAND> |
             ref<STD_COMMAND> | ref<EVAL_COMMAND> | GeneratingCommand |
             ref<FIELDS_KW> | ref<SEARCH_COMMAND>> {};

  struct Expr;
  struct EvalExpr;

  struct FuncCall
      : rule<((assign<&ast::FuncCall::name>(FunctionHead) + lit<"(">) |
              (assign<&ast::FuncCall::name>(ref<IN_KW>) + lit<"("> +
               !lit<")">)) +
             many(append<&ast::FuncCall::args>(ref<EvalExpr>), lit<",">) +
             lit<")">> {};

  struct PathExpr;
  struct DateLit;
  struct StringLit;
  struct NameExpr;
  struct NumberLit;

  // A search macro between backticks, with the text of each argument.
  struct MacroCall
      : rule<lit<"`"> + assign<&ast::MacroCall::name>(ref<MacroName>) +
             option(lit<"("> +
                    many(append<&ast::MacroCall::args>(ref<STRING> |
                                                       ref<MacroText>),
                         lit<",">) +
                    lit<")">) +
             lit<"`">> {};
  struct MacroOperation : rule<assign<&ast::BareExpr::value>(ref<MacroCall>)> {
  };

  static constexpr auto glob_operand =
      ref<FuncCall> | (lit<"("> + ref<Expr> + lit<")">) | ref<PathExpr> |
      ref<DateLit> | ref<StringLit> | ref<NameExpr> | ref<NumberLit>;

  // A glob: an opening star, a closing star, or both, wrapping an optional
  // expression -- either star alone stands for the whole thing. A closing star
  // is glued to an operand and to nothing else, not even a signed one:
  // `a*b` and `a* -1` are products.
  struct Glob : rule<(flag<&ast::Glob::leadingStar>(lit<"*">) +
                      option(assign<&ast::Glob::inner>(ref<Expr>)) +
                      option(flag<&ast::Glob::trailingStar>(lit<"*">))) |
                     (assign<&ast::Glob::inner>(glob_operand) + gap::none +
                      flag<&ast::Glob::trailingStar>(
                          lit<"*", !(some(cr<R"( \t\r\n)">) + cr<"+-">)+(
                                       cr<R"( \t\r\n,|)])"> | eof)>))> {};

  // One segment: a further `/` is a division.
  struct PathExpr
      : rule<lit<"/"> + append<&ast::PathExpr::segments>(ref<IdWord>)> {};

  struct DateLit
      : rule<assign<&ast::DateLit::text>(ref<TIME_AND_FUNCTION>) |
             (lit<"\""> + assign<&ast::DateLit::text>(ref<TIME_AND_FUNCTION>) +
              lit<"\"">) |
             assign<&ast::DateLit::text>(ref<TIME>)> {};

  struct StringLit : rule<assign<&ast::StringLit::value>(ref<STRING>)> {};
  struct NameExpr : rule<assign<&ast::NameExpr::name>(ref<IdWord>)> {};
  struct NumberLit : rule<option(flag<&ast::NumberLit::negative>(
                                     as<ast::ArithOp::subtract>(lit<"-">)) |
                                 as<ast::ArithOp::add>(lit<"+">)) +
                          assign<&ast::NumberLit::value>(ref<NUMBER>)> {};

  // The glob first: `a* b` is a glob and a name where both may stand.
  struct Primary : rule<ref<Glob> | glob_operand | ref<MacroCall>> {};

  struct Expr : infix<Primary, ast::ArithExpr,
                      levels(right(as<ast::ArithOp::power>(lit<"^">)),  //
                             left(as<ast::ArithOp::multiply>(lit<"*">) |
                                  as<ast::ArithOp::divide>(lit<"/">) |
                                  as<ast::ArithOp::modulo>(lit<"%">)),  //
                             left(as<ast::ArithOp::add>(lit<"+">) |
                                  as<ast::ArithOp::subtract>(lit<"-">)))> {};

  static constexpr auto CompareOperator =
      as<ast::CompareOp::eq>(lit<"=="> | lit<"=">) |
      as<ast::CompareOp::ne>(lit<"!=">) | as<ast::CompareOp::ge>(lit<">=">) |
      as<ast::CompareOp::le>(lit<"<=">) | as<ast::CompareOp::gt>(lit<">">) |
      as<ast::CompareOp::lt>(lit<"<">);
  struct EvalComparison
      : rule<(assign<&ast::ValueComparison::left>(ref<Expr>) +
              assign<&ast::ValueComparison::op>(CompareOperator) +
              assign<&ast::ValueComparison::right>(ref<Expr>)) |
             (lit<"("> + ref<EvalExpr> + lit<")">) | ref<Expr>> {};
  struct EvalNot
      : rule<(kw<"NOT"> + assign<&ast::ValueNegation::operand>(ref<EvalNot>)) |
             ref<EvalComparison>> {};
  struct EvalExpr : infix<EvalNot, ast::ValueBoolean,
                          levels(left(as<ast::BoolOp::and_>(kw<"AND">)),
                                 left(as<ast::BoolOp::or_>(kw<"OR">)),
                                 left(as<ast::BoolOp::xor_>(kw<"XOR">)))> {};

  struct Operation;
  struct SearchOperation;

  struct LikeTest
      : rule<assign<&ast::LikeTest::subject>(ref<Expr>) + ref<LIKE_KW> +
             assign<&ast::LikeTest::pattern>(ref<Expr>)> {};

  struct DottedName;
  struct InTest
      : rule<assign<&ast::InTest::subject>(ref<Expr>) + ref<IN_KW> + lit<"("> +
             some(append<&ast::InTest::options>(ref<Expr> | ref<DottedName>),
                  lit<",">) +
             lit<")">> {};

  static constexpr auto LookupChar =
      uc::L | uc::M | uc::N | cr<"_.:-"> | lit<"/", !cr<"/*">>;
  struct LookupWord : terminal<some(LookupChar)> {};
  struct FieldWord
      : terminal<!(ikw<"AS", "OUTPUT", "OUTPUTNEW"> + !LookupChar) +
                 some(LookupChar)> {};
  static constexpr auto LookupName = ref<STRING> | ref<FieldWord>;
  struct LookupField
      : rule<assign<&ast::LookupField::tableField>(LookupName) +
             option(!gap::none + ref<AS_KW> + !gap::none +
                    assign<&ast::LookupField::eventField>(LookupName))> {};

  template <auto Fields>
  static constexpr auto lookup_fields =
      some(append<Fields>(ref<LookupField>), lit<","> | !gap::none);
  template <auto Value>
  static constexpr auto scalar =
      Value | (lit<"\""> + gap::none + Value + gap::none + lit<"\"">);
  static constexpr auto TrueWord = ikw<"true", "t", "yes"> | kw<"1">;
  static constexpr auto FalseWord = ikw<"false", "f", "no"> | kw<"0">;
  template <auto Word>
  static constexpr auto quotedWord = Word | (lit<"\""> + Word + lit<"\"">);
  struct TrueOption : terminal<quotedWord<TrueWord>> {};
  struct FalseOption : terminal<quotedWord<FalseWord>> {};
  static constexpr auto LookupBool =
      as<true>(ref<TrueOption>) | as<false>(ref<FalseOption>);

  struct Lookup
      : rule<unordered(
                 option(ikw<"local"> + lit<"="> +
                        assign<&ast::Lookup::local>(LookupBool) + !gap::none),
                 option(ikw<"update"> + lit<"="> +
                        assign<&ast::Lookup::update>(LookupBool) +
                        !gap::none)) +
             assign<&ast::Lookup::table>(ref<LookupWord> | ref<STRING>) +
             !gap::none + lookup_fields<&ast::Lookup::inputs> +
             option(!gap::none +
                    (ref<OUTPUT_KW> |
                     flag<&ast::Lookup::outputNew>(ref<OUTPUTNEW_KW>)) +
                    !gap::none + lookup_fields<&ast::Lookup::outputs>)> {};

  template <class Command>
  static constexpr auto lookup_command =
      assign<&Command::commandName>(ref<LOOKUP_KW>) + !gap::none +
      append<&Command::operations>(ref<Lookup>);

  template <auto Key, auto Value>
  struct Parameter
      : rule<assign<&ast::Comparison::field>(Key) +
             assign<&ast::Comparison::op>(as<ast::CompareOp::eq>(lit<"=">)) +
             assign<&ast::Comparison::value>(Value)> {};

  static constexpr auto dayMonth = d + option(d);
  struct Calendar : terminal<dayMonth + lit<"/"> + dayMonth + lit<"/"> +
                             repeat<2>(d) + option(repeat<2>(d)) +
                             option(lit<":"> + dayMonth + lit<":"> +
                                    repeat<2>(d) + lit<":"> + repeat<2>(d))> {};
  struct Interval : terminal<option(cr<"+-">) + some(d) + cr<"smhd">> {};
  struct Integer : terminal<as<double>(some(d))> {};
  struct IntegerArg : rule<option((flag<&ast::NumberLit::negative>(lit<"-">) |
                                   lit<"+">)+gap::none) +
                           assign<&ast::NumberLit::value>(ref<Integer>)> {};
  static constexpr auto timestampArg =
      ref<IntegerArg> |
      create<ast::DateLit>(assign<&ast::DateLit::text>(ref<Calendar>));
  static constexpr auto intervalArg =
      create<ast::DateLit>(assign<&ast::DateLit::text>(ref<Interval>));
  template <class Command, auto Key, auto Value>
  static constexpr auto parameter =
      !gap::none + append<&Command::operations>(ref<Parameter<Key, Value>>);
  template <class Command>
  static constexpr auto gentimes =
      assign<&Command::commandName>(ref<GENTIMES>) +
      unordered(
          parameter<Command, ikw<"start">, scalar<timestampArg>>,
          option(parameter<Command, ikw<"end">, scalar<timestampArg>>),
          option(parameter<Command, ikw<"increment">, scalar<intervalArg>>));

  static constexpr auto argEscape = lit<"\\"> + any;
  struct ArgWord
      : terminal<some(
            cr<R"(^ \t\r\n\[\]|"\\)"> | argEscape |
            (lit<"["> + many(cr<R"(^\]\\\r\n)"> | argEscape) + lit<"]">))> {};
  static constexpr auto textArg =
      ref<StringLit> |
      create<ast::NameExpr>(assign<&ast::NameExpr::name>(ref<ArgWord>));
  struct ArgBool : rule<assign<&ast::NameExpr::name>(TrueWord | FalseWord)> {};
  struct ResourcePart : terminal<some(cr<R"(^/ \t\r\n\[\]|=")">)> {};
  struct ResourcePath
      : rule<lit<"/"> +
             option(gap::none +
                    some(append<&ast::PathExpr::segments>(ref<ResourcePart>),
                         gap::none + lit<"/"> + gap::none) +
                    option(gap::none + lit<"/">))> {};
  struct Resource
      : rule<assign<&ast::BareExpr::value>(scalar<ref<ResourcePath>>)> {};
  struct RestOption
      : rule<ref<Parameter<ikw<"count", "timeout">, scalar<ref<IntegerArg>>>> |
             ref<Parameter<ikw<"strict">, scalar<ref<ArgBool>>>> |
             ref<Parameter<!ikw<"count", "timeout", "strict"> + ref<IDENTIFIER>,
                           textArg>>> {};
  template <class Command>
  static constexpr auto rest =
      assign<&Command::commandName>(ref<REST>) + !gap::none +
      many(append<&Command::operations>(ref<RestOption>) + !gap::none) +
      append<&Command::operations>(ref<Resource>) +
      many(!gap::none + append<&Command::operations>(ref<RestOption>));
  struct IntelligenceOption
      : rule<ref<Parameter<
                 ikw<"fields", "delim_regex", "extract_regex", "ignore_regex">,
                 textArg>> |
             ref<Parameter<ikw<"skip_header_lines">, scalar<ref<IntegerArg>>>> |
             ref<Parameter<ikw<"include_raw", "append", "no_parse">,
                           scalar<ref<ArgBool>>>>> {};
  template <class Command>
  static constexpr auto intelligence =
      assign<&Command::commandName>(ref<INPUTINTELLIGENCE>) + !gap::none +
      append<&Command::operations>(
          create<ast::BareExpr>(assign<&ast::BareExpr::value>(
              ref<StringLit> |
              create<ast::NameExpr>(
                  assign<&ast::NameExpr::name>(ref<LookupWord>))))) +
      many(!gap::none + append<&Command::operations>(ref<IntelligenceOption>));
  struct ByClause
      : rule<ref<BY_KW> + some(append<&ast::ByClause::fields>(ref<IdWord>),
                               option(lit<",">))> {};

  // A field name with `*` wildcards, as `rename a.* AS *` writes it.
  struct WildName
      : terminal<many(LookupChar) + some(lit<"*"> + many(LookupChar))> {};
  struct Alias : rule<assign<&ast::Alias::value>(ref<Expr>) + ref<AS_KW> +
                      assign<&ast::Alias::name>(ref<IdWord> | ref<STRING> |
                                                ref<WildName>)> {};

  struct Comparison : rule<assign<&ast::Comparison::field>(ref<IdWord>) +
                           assign<&ast::Comparison::op>(CompareOperator) +
                           assign<&ast::Comparison::value>(ref<Expr>)> {};

  struct BareExpr : rule<assign<&ast::BareExpr::value>(ref<Expr>)> {};

  // A comparison of two values, as `where a*b>c` writes it.
  struct ExprComparison
      : rule<assign<&ast::BareExpr::value>(create<ast::ValueComparison>(
            assign<&ast::ValueComparison::left>(ref<Expr>) +
            assign<&ast::ValueComparison::op>(CompareOperator) +
            assign<&ast::ValueComparison::right>(ref<Expr>)))> {};

  static constexpr auto SimpleOperation =
      ref<LikeTest> | ref<InTest> | ref<ByClause> | ref<Alias> |
      ref<Comparison> | ref<ExprComparison> | ref<BareExpr>;
  struct AtomOp
      : rule<SimpleOperation | (lit<"("> + ref<Operation> + lit<")">)> {};
  struct DottedName : rule<assign<&ast::NameExpr::name>(ref<DottedWord>)> {};
  struct DottedOperation
      : rule<(assign<&ast::Comparison::field>(ref<IdWord>) +
              assign<&ast::Comparison::op>(CompareOperator) +
              assign<&ast::Comparison::value>(ref<DottedName>)) |
             assign<&ast::BareExpr::value>(ref<DottedName>)> {};
  struct SearchAtom
      : rule<SimpleOperation | ref<DottedOperation> |
             (lit<"("> + ref<SearchOperation> +
              many(nest<&ast::BoolCombine::left>(
                  assign<&ast::BoolCombine::op>(
                      as<ast::BoolOp::and_>(!gap::none)) +
                  assign<&ast::BoolCombine::right>(ref<SearchOperation>))) +
              lit<")">)> {};
  struct Not : rule<(ref<NOT_KW> + assign<&ast::Negation::operand>(ref<Not>)) |
                    ref<AtomOp>> {};
  struct SearchNot
      : rule<(ref<NOT_KW> + assign<&ast::Negation::operand>(ref<SearchNot>)) |
             ref<SearchAtom>> {};
  struct Operation : infix<Not, ast::BoolCombine,
                           levels(left(as<ast::BoolOp::and_>(kw<"AND">)),
                                  left(as<ast::BoolOp::or_>(kw<"OR">)),
                                  left(as<ast::BoolOp::xor_>(kw<"XOR">)))> {};
  // Search evaluates OR before AND. Juxtaposed vector entries remain implicit
  // AND.
  struct SearchOperation
      : infix<SearchNot, ast::BoolCombine,
              levels(left(as<ast::BoolOp::or_>(kw<"OR">)),
                     left(as<ast::BoolOp::and_>(kw<"AND">)))> {};

  struct PrefixText : terminal<some(cr<R"(^() \t\r\n|")">)> {};
  static constexpr auto statField =
      ref<StringLit> |
      create<ast::NameExpr>(assign<&ast::NameExpr::name>(ref<LookupWord>));
  struct Prefix : rule<assign<&ast::FuncCall::name>(ikw<"prefix">) + lit<"("> +
                       append<&ast::FuncCall::args>(
                           ref<StringLit> |
                           create<ast::NameExpr>(
                               assign<&ast::NameExpr::name>(ref<PrefixText>))) +
                       lit<")">> {};
  struct AggregateValue
      : rule<(assign<&ast::FuncCall::name>(CountWord) +
              ((lit<"("> + lit<")">) |
               (!gap::none +
                !(ikw<"from", "where"> | ref<BY_KW> |
                  ref<AS_KW>)+append<&ast::FuncCall::args>(statField)))) |
             (assign<&ast::FuncCall::name>(ref<StatFunction> |
                                           ref<PERCENTILE>) +
              lit<"("> + append<&ast::FuncCall::args>(ref<Prefix> | statField) +
              lit<")">) |
             assign<&ast::NameExpr::name>(CountWord)> {};
  struct Aggregate
      : rule<(assign<&ast::Alias::value>(ref<AggregateValue>) + ref<AS_KW> +
              assign<&ast::Alias::name>(ref<LookupWord> | ref<STRING>)) |
             assign<&ast::BareExpr::value>(ref<AggregateValue>)> {};
  template <auto K>
  struct ClauseWord : rule<assign<&ast::BareExpr::value>(create<ast::NameExpr>(
                          assign<&ast::NameExpr::name>(K)))> {};
  struct GroupPrefix : terminal<ikw<"prefix"> + lit<"("> +
                                (ref<PrefixText> | ref<STRING>)+lit<")">> {};
  struct StatBy
      : rule<ref<BY_KW> +
             some(append<&ast::ByClause::fields>(ref<GroupPrefix> |
                                                 ref<LookupWord> | ref<STRING>),
                  lit<","> | !gap::none)> {};
  struct Span : terminal<ikw<"auto"> | (some(d) + SpanUnit)> {};
  struct StatOption
      : rule<
            ref<Parameter<ikw<"prestats", "local", "append", "summariesonly",
                              "include_reduced_buckets", "allow_old_summaries">,
                          scalar<ref<ArgBool>>>> |
            ref<Parameter<ikw<"chunk_size">, scalar<ref<IntegerArg>>>> |
            ref<Parameter<ikw<"fillnull_value">, textArg>>> {};
  template <class Command>
  static constexpr auto tstats =
      assign<&Command::commandName>(ref<TSTATS>) +
      many(!gap::none + append<&Command::operations>(ref<StatOption> |
                                                     ref<MacroOperation>)) +
      !gap::none +
      some(append<&Command::operations>(ref<Aggregate>),
           lit<","> | !gap::none) +
      option(!gap::none +
             append<&Command::operations>(ref<ClauseWord<ikw<"from">>>) +
             parameter<Command, ikw<"datamodel">, statField>) +
      option(!gap::none +
             append<&Command::operations>(ref<ClauseWord<ikw<"where">>>) +
             !gap::none +
             some(!ref<BY_KW> +
                  append<&Command::operations>(ref<SearchOperation>))) +
      option(!gap::none + append<&Command::operations>(ref<StatBy>) +
             option(parameter<Command, ikw<"span">,
                              create<ast::DateLit>(
                                  assign<&ast::DateLit::text>(ref<Span>))>)) +
      many(!gap::none + append<&Command::operations>(ref<StatOption>));
  struct InteriorStars
      : terminal<some(LookupChar) + some(some(lit<"*">) + some(LookupChar))> {};
  static constexpr auto fieldName = create<ast::NameExpr>(
      assign<&ast::NameExpr::name>(ref<LookupWord> | ref<InteriorStars>));
  struct PlainField : terminal<!lit<"-", !LookupChar> + some(LookupChar)> {};
  static constexpr auto fieldPattern =
      ref<StringLit> |
      create<ast::Glob>(
          flag<&ast::Glob::leadingStar>(some(lit<"*">)) +
          option(gap::none + assign<&ast::Glob::inner>(fieldName)) +
          option(gap::none + flag<&ast::Glob::trailingStar>(some(lit<"*">)))) |
      create<ast::Glob>(assign<&ast::Glob::inner>(fieldName) + gap::none +
                        flag<&ast::Glob::trailingStar>(some(lit<"*">))) |
      create<ast::Glob>(assign<&ast::Glob::inner>(create<ast::NameExpr>(
          assign<&ast::NameExpr::name>(ref<InteriorStars>)))) |
      create<ast::NameExpr>(assign<&ast::NameExpr::name>(ref<PlainField>));
  template <class Command>
  static constexpr auto fields =
      assign<&Command::commandName>(ref<FIELDS_KW>) + !gap::none +
      option(
          append<&Command::operations>(ref<ClauseWord<lit<"+"> | lit<"-">>>) +
          !gap::none) +
      some(append<&Command::operations>(create<ast::BareExpr>(
               assign<&ast::BareExpr::value>(fieldPattern))),
           lit<","> | !gap::none);
  template <class Command>
  static constexpr auto generating = gentimes<Command> | rest<Command> |
                                     intelligence<Command> | tstats<Command>;

  struct InitCommand;
  struct NextCommand;

  // `search` opens a bare search as its command. It is a name before `AS`,
  // `AND` or `OR`, and may be one before an operator or the end of the search.
  static constexpr auto AfterSearchName = ref<AS_KW> | kw<"AND", "OR">;
  static constexpr auto MayFollowSearchName =
      AfterSearchName | ref<IN_KW> | ref<LIKE_KW> | CompareOperator |
      cr<"*/%^+-"> | lit<"|"> | lit<"["> | lit<"]"> | eof;

  struct Subquery
      : rule<lit<"["> + assign<&ast::Subquery::init>(ref<InitCommand>) +
             many(lit<"|"> +
                  append<&ast::Subquery::pipeline>(ref<NextCommand>)) +
             lit<"]">> {};

  struct InitCommand
      : rule<(lit<"|"> +
              (lookup_command<ast::InitCommand> | fields<ast::InitCommand>)) |
             (option(lit<"|">) + generating<ast::InitCommand>) |
             (option(lit<"|"> + !PipelineWord) +
              ((!(ref<INIT_COMMAND> | GeneratingCommand) +
                ((assign<&ast::InitCommand::commandName>(ref<SEARCH_COMMAND>) +
                  !(AfterSearchName)) |
                 !ref<SEARCH_COMMAND> |
                 &(ref<SEARCH_COMMAND> + (MayFollowSearchName))) +
                some(append<&ast::InitCommand::operations>(
                    ref<SearchOperation>))) |
               (assign<&ast::InitCommand::commandName>(ref<INIT_COMMAND>) +
                many(append<&ast::InitCommand::operations>(ref<Operation>)))) +
              option(assign<&ast::InitCommand::subquery>(ref<Subquery>)))> {};
  static constexpr auto NextOperations = many(
      option(lit<",">) + append<&ast::NextCommand::operations>(ref<Operation>));
  struct Concatenation
      : rule<assign<&ast::BareExpr::value>(
            create<ast::NameExpr>(assign<&ast::NameExpr::name>(lit<".">)))> {};
  struct NextCommand
      : rule<lookup_command<ast::NextCommand> | fields<ast::NextCommand> |
             generating<ast::NextCommand> |
             (((assign<&ast::NextCommand::commandName>(ref<SEARCH_COMMAND>) +
                some(append<&ast::NextCommand::operations>(
                    ref<SearchOperation>))) |
               (assign<&ast::NextCommand::commandName>(ref<EVAL_COMMAND>) +
                some(append<&ast::NextCommand::operations>(ref<Operation>),
                     lit<","> | append<&ast::NextCommand::operations>(
                                    ref<Concatenation>))) |
               (assign<&ast::NextCommand::commandName>(GenericCommand) +
                !lit<","> + NextOperations) |
               (append<&ast::NextCommand::operations>(ref<MacroOperation>) +
                NextOperations)) +
              option(assign<&ast::NextCommand::subquery>(ref<Subquery>)))> {};

  struct Query
      : rule<assign<&ast::Query::init>(ref<InitCommand>) +
             many(lit<"|"> + append<&ast::Query::pipeline>(ref<NextCommand>))> {
  };

  using entry = Query;
  using ignored = WS;
  using hidden = list<LINE_COMMENT, BLOCK_COMMENT, SEARCH_COMMENT>;
};

}  // namespace spl
