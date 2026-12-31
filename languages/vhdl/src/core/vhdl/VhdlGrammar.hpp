#pragma once

#include "cursiv/grammar/GrammarSpec.hpp"
#include "vhdl/ast.hpp"

namespace vhdl {

struct Vhdl : cursiv::GrammarSpec {
  struct WS : terminal<some(cr<R"( \t\r\n)">)> {};
  struct LINE_COMMENT : terminal<lit<"--"> + many(cr<R"(^\r\n)">)> {};
  struct BLOCK_COMMENT : terminal<through(lit<"/*">, lit<"*/">)> {};

  static constexpr auto ReservedWord =
      ikw<"mod", "rem", "abs", "not", "access", "after", "alias", "all",
          "architecture", "array", "assert", "attribute", "begin", "block",
          "body", "buffer", "bus", "case", "component", "configuration",
          "constant", "disconnect", "downto", "else", "elsif", "end", "entity",
          "exit", "file", "for", "function", "generate", "generic", "guarded",
          "if", "in", "inout", "is", "label", "library", "linkage", "loop",
          "map", "new", "next", "null", "of", "on", "open", "others", "out",
          "package", "port", "procedure", "process", "range", "record",
          "register", "report", "return", "select", "severity", "signal",
          "subtype", "then", "to", "transport", "type", "units", "until", "use",
          "variable", "wait", "when", "while", "with", "and", "or", "xor",
          "nand", "nor", "xnor", "group", "impure", "inertial", "literal",
          "postponed", "pure", "reject", "shared", "unaffected", "sll", "sla",
          "sra", "srl", "rol", "ror", "protected", "assume", "context", "cover",
          "default", "force", "parameter", "property", "release", "restrict",
          "restrict_guarantee", "sequence", "inherit", "vmode", "vprop",
          "vunit">;
  struct BASIC_ID : terminal<!ReservedWord + cr<"a-zA-Z"> + many(w)> {};
  // A doubled backslash escapes a literal backslash inside the delimiters.
  struct EXT_ID
      : terminal<lit<"\\"> + some(lit<"\\\\"> | cr<R"(^\\)">) + lit<"\\">> {};

  struct STRING_LIT
      : terminal<lit<"\""> + many(lit<"\"\""> | cr<R"(^"\r\n)">) + lit<"\"">> {
  };
  struct CHAR_LIT : terminal<lit<"'"> + any + lit<"'">> {};

  static constexpr auto IntRun = d + many(cr<"0-9_">);
  static constexpr auto ExtDigitRun = cr<"0-9a-zA-Z"> + many(w);
  static constexpr auto ExponentLit =
      cr<"eE"> + option(cr<"+-">) + IntRun + option(lit<"."> + IntRun);

  struct NUMBER
      : terminal<IntRun + option(lit<"."> + IntRun) + option(ExponentLit)> {};
  struct BASED_NUMBER : terminal<IntRun + lit<"#"> + ExtDigitRun +
                                 option(lit<"."> + ExtDigitRun) + lit<"#"> +
                                 option(ExponentLit)> {};

  struct BIT_STRING_LIT
      : terminal<option(IntRun) +
                 ((option(cr<"sSuU">) + cr<"bBoOxX">) | cr<"dD">)+lit<"\""> +
                 many(cr<R"(^"\r\n)">) + lit<"\"">> {};

  static constexpr auto Identifier = ref<BASIC_ID> | ref<EXT_ID>;
  static constexpr auto NameAtomText =
      ref<BASIC_ID> | ref<EXT_ID> | ref<STRING_LIT> | ref<CHAR_LIT>;

  // ---------------- expressions & names ----------------
  struct ExternalName;
  struct Signature;
  struct NameAtom
      : rule<assign<&ast::Ident::name>(Identifier) |
             assign<&ast::Literal::text>(ref<STRING_LIT> | ref<CHAR_LIT>) |
             ref<ExternalName>> {};

  struct OthersMarker : rule<assign<&ast::Ident::name>(ikw<"OTHERS">)> {};

  struct ExplicitRange;
  struct Expression;
  struct DiscreteRange;

  static constexpr auto Choice =
      ref<ExplicitRange> | ref<Expression> | ref<OthersMarker>;

  static constexpr auto AttrDesignatorSpelling =
      ref<BASIC_ID> | ref<EXT_ID> |
      ikw<"RANGE", "REVERSE_RANGE", "ACROSS", "THROUGH", "REFERENCE",
          "TOLERANCE", "SUBTYPE">;

  struct Assoc;

  static constexpr auto SelectionTail = nest<&ast::SelectedName::prefix>(
      lit<"."> + (flag<&ast::SelectedName::all>(ikw<"ALL">) |
                  assign<&ast::SelectedName::suffix>(NameAtomText)));
  struct EntityName : rule<ref<NameAtom> + many(SelectionTail)> {};

  struct NameExpr
      : rule<ref<NameAtom> +
             many(SelectionTail  //
                  | nest<&ast::CallName::prefix>(
                        lit<"("> +
                        some(append<&ast::CallName::args>(ref<Assoc>),
                             lit<",">) +
                        lit<")">)  //
                  |
                  nest<&ast::AttributeName::prefix>(
                      option(assign<&ast::AttributeName::signature>(
                          ref<Signature>)) +
                      lit<"'"> +
                      assign<&ast::AttributeName::designator>(
                          AttrDesignatorSpelling) +
                      option(lit<"("> +
                             assign<&ast::AttributeName::arg>(ref<Expression>) +
                             lit<")">))  //
                  | nest<&ast::RangeConstraintName::prefix>(
                        ikw<"RANGE"> + assign<&ast::RangeConstraintName::range>(
                                           ref<DiscreteRange>)))> {};

  struct ResolutionIndication
      : rule<ref<NameExpr> |
             (lit<"("> + ref<ResolutionIndication> + lit<")">)> {};

  struct SubtypeIndication
      : rule<option(assign<&ast::SubtypeIndication::resolution>(
                 ref<ResolutionIndication>)) +
             assign<&ast::SubtypeIndication::typeMark>(ref<NameExpr>)> {};

  struct ExternalRoot : rule<as<[](std::string_view text) { return text; }>(
                            lit<"."> | (lit<"@"> + Identifier + lit<".">) |
                            some(lit<"^"> + lit<".">))> {};
  struct ExternalName
      : rule<lit<"<<"> +
             assign<&ast::ExternalName::kind>(
                 ikw<"CONSTANT", "SIGNAL", "VARIABLE">) +
             option(assign<&ast::ExternalName::root>(ref<ExternalRoot>)) +
             assign<&ast::ExternalName::path>(ref<NameExpr>) + lit<":"> +
             assign<&ast::ExternalName::subtype>(ref<SubtypeIndication>) +
             lit<">>">> {};

  struct ExplicitRange
      : rule<assign<&ast::RangeExpr::low>(ref<Expression>) +
             assign<&ast::RangeExpr::direction>(ikw<"TO", "DOWNTO">) +
             assign<&ast::RangeExpr::high>(ref<Expression>)> {};

  struct DiscreteRange : rule<ref<ExplicitRange> | ref<SubtypeIndication>> {};

  struct OpenMarker : rule<create<ast::OpenMark> + ikw<"OPEN">> {};

  struct Assoc
      : rule<option(assign<&ast::Assoc::formal>(ref<NameExpr>) + lit<"=>">) +
             (assign<&ast::Assoc::actual>(ref<OpenMarker>)       //
              | assign<&ast::Assoc::actual>(ref<ExplicitRange>)  //
              | (option(flag<&ast::Assoc::inertial>(ikw<"INERTIAL">)) +
                 assign<&ast::Assoc::actual>(ref<Expression>)))> {};

  struct ElementAssoc
      : rule<option(
                 some(append<&ast::ElementAssoc::choices>(Choice), lit<"|">) +
                 lit<"=>">) +
             assign<&ast::ElementAssoc::value>(ref<Expression>)> {};

  struct Aggregate
      : rule<lit<"("> +
             some(append<&ast::Aggregate::elements>(ref<ElementAssoc>),
                  lit<",">) +
             lit<")">> {};

  struct QualifiedExpr
      : rule<assign<&ast::QualifiedExpr::typeMark>(ref<NameExpr>) + lit<"'"> +
             assign<&ast::QualifiedExpr::value>(ref<Aggregate>)> {};

  struct AllocatorExpr
      : rule<ikw<"NEW"> + assign<&ast::AllocatorExpr::target>(
                              ref<QualifiedExpr> | ref<SubtypeIndication>)> {};

  struct NumericLiteral
      : rule<assign<&ast::Literal::text>(ref<BASED_NUMBER> | ref<NUMBER>) +
             option(!gap::none + &Identifier +
                    assign<&ast::Literal::unit>(ref<NameExpr>))> {};

  struct BitStrLiteral
      : rule<assign<&ast::Literal::text>(ref<BIT_STRING_LIT>)> {};

  struct NullLiteral : rule<assign<&ast::Literal::text>(ikw<"NULL">)> {};

  struct Primary : rule<ref<NumericLiteral>   //
                        | ref<BitStrLiteral>  //
                        | ref<NullLiteral>    //
                        | ref<Aggregate>      //
                        | ref<QualifiedExpr>  //
                        | ref<AllocatorExpr>  //
                        | ref<NameExpr>> {};

  static constexpr auto OpLogical =
      ikw<"AND", "OR", "NAND", "NOR", "XOR", "XNOR">;

  struct UnaryFactor
      : rule<(assign<&ast::UnaryExpr::op>(ikw<"ABS", "NOT"> | OpLogical) +
              assign<&ast::UnaryExpr::operand>(ref<Primary>))  //
             | ref<Primary>> {};

  struct PowerExpr : rule<ref<UnaryFactor> +
                          many(nest<&ast::BinaryExpr::left>(
                              assign<&ast::BinaryExpr::op>(lit<"**">) +
                              assign<&ast::BinaryExpr::right>(ref<Primary>)))> {
  };

  static constexpr auto OpMul = lit<"*"> | lit<"/"> | ikw<"MOD", "REM">;
  static constexpr auto OpAdd = lit<"+"> | lit<"-"> | lit<"&">;
  static constexpr auto OpShift = ikw<"SLL", "SRL", "SLA", "SRA", "ROL", "ROR">;
  static constexpr auto OpRel =
      lit<"?<="> | lit<"?>="> | lit<"?/="> | lit<"?="> | lit<"?<"> | lit<"?>"> |
      lit<"/="> | lit<"<="> | lit<">="> | lit<"="> | lit<"<"> | lit<">">;

  struct Term : infix<PowerExpr, ast::BinaryExpr, left(OpMul)> {};
  struct SignedTerm : rule<(assign<&ast::UnaryExpr::op>(lit<"+"> | lit<"-">) +
                            assign<&ast::UnaryExpr::operand>(ref<Term>)) |
                           ref<Term>> {};
  struct SimpleExpr : rule<ref<SignedTerm> +
                           many(nest<&ast::BinaryExpr::left>(
                               assign<&ast::BinaryExpr::op>(OpAdd) +
                               assign<&ast::BinaryExpr::right>(ref<Term>)))> {};
  // Shift, relational and logical operators over simple expressions.
  struct LogicalExpr
      : infix<SimpleExpr, ast::BinaryExpr,
              levels(left(OpShift), left(OpRel), left(OpLogical))> {};

  struct Expression
      : rule<(lit<"??"> + assign<&ast::CondOpExpr::operand>(ref<Primary>))  //
             | ref<LogicalExpr>> {};

  struct CondExprEntry
      : rule<assign<&ast::CondExprEntry::value>(ref<Expression>) + ikw<"WHEN"> +
             assign<&ast::CondExprEntry::condition>(ref<Expression>)> {};

  struct ConditionalExpr
      : rule<some(append<&ast::ConditionalExpr::entries>(ref<CondExprEntry>),
                  ikw<"ELSE">) +
             option(ikw<"ELSE"> + assign<&ast::ConditionalExpr::elseValue>(
                                      ref<Expression>))> {};

  struct SelExprEntry
      : rule<assign<&ast::SelExprEntry::value>(ref<Expression>) + ikw<"WHEN"> +
             some(append<&ast::SelExprEntry::choices>(Choice), lit<"|">)> {};

  struct SelectedExpr
      : rule<some(append<&ast::SelectedExpr::entries>(ref<SelExprEntry>),
                  lit<",">)> {};

  // ---------------- waveforms & delay ----------------
  struct WaveformElement
      : rule<(flag<&ast::WaveformElement::isNull>(ikw<"NULL">) |
              assign<&ast::WaveformElement::value>(ref<Expression>)) +
             option(ikw<"AFTER"> + assign<&ast::WaveformElement::afterTime>(
                                       ref<Expression>))> {};

  struct Waveform
      : rule<flag<&ast::Waveform::unaffected>(ikw<"UNAFFECTED">) |
             some(append<&ast::Waveform::elements>(ref<WaveformElement>),
                  lit<",">)> {};

  struct DelayMechanism
      : rule<flag<&ast::DelayMechanism::transport>(ikw<"TRANSPORT">) |
             (option(ikw<"REJECT"> + assign<&ast::DelayMechanism::rejectExpr>(
                                         ref<Expression>)) +
              flag<&ast::DelayMechanism::inertial>(ikw<"INERTIAL">))> {};

  // The WHEN is optional on the first entry alone: a plain (non-conditional)
  // waveform is this same shape with one unconditioned entry.
  struct CondWaveEntry
      : rule<assign<&ast::CondWaveEntry::wave>(ref<Waveform>) +
             option(ikw<"WHEN"> +
                    assign<&ast::CondWaveEntry::condition>(ref<Expression>))> {
  };

  struct CondWaveAssign
      : rule<some(append<&ast::CondWaveAssign::entries>(ref<CondWaveEntry>),
                  ikw<"ELSE">)> {};

  struct SelWaveEntry
      : rule<assign<&ast::SelWaveEntry::wave>(ref<Waveform>) + ikw<"WHEN"> +
             some(append<&ast::SelWaveEntry::choices>(Choice), lit<"|">)> {};

  struct SelectedWaveforms
      : rule<some(append<&ast::SelectedWaveforms::entries>(ref<SelWaveEntry>),
                  lit<",">)> {};

  // ---------------- declarative items ----------------
  struct DeclarativeItem;
  struct SequentialStatement;
  struct ConcurrentStatement;

  struct LibraryClause
      : rule<ikw<"LIBRARY"> +
             some(append<&ast::LibraryClause::names>(Identifier), lit<",">) +
             lit<";">> {};

  struct SelectedNameText : rule<ref<NameExpr>> {};

  struct UseClause
      : rule<ikw<"USE"> +
             some(append<&ast::UseClause::names>(ref<SelectedNameText>),
                  lit<",">) +
             lit<";">> {};

  struct ContextRef
      : rule<ikw<"CONTEXT"> +
             some(append<&ast::ContextRef::names>(ref<SelectedNameText>),
                  lit<",">) +
             lit<";">> {};

  static constexpr auto ModeKw = ikw<"IN", "OUT", "INOUT", "BUFFER", "LINKAGE">;

  struct InterfaceObjectDecl
      : rule<option(assign<&ast::InterfaceObject::kind>(
                 ikw<"CONSTANT", "SIGNAL", "VARIABLE", "FILE">)) +
             some(append<&ast::InterfaceObject::names>(Identifier), lit<",">) +
             lit<":"> + option(assign<&ast::InterfaceObject::mode>(ModeKw)) +
             assign<&ast::InterfaceObject::subtype>(ref<SubtypeIndication>) +
             option(flag<&ast::InterfaceObject::bus>(ikw<"BUS">)) +
             option(lit<":="> + assign<&ast::InterfaceObject::defaultValue>(
                                    ref<Expression>))> {};

  struct InterfaceType
      : rule<ikw<"TYPE"> + assign<&ast::InterfaceType::name>(Identifier)> {};

  struct InterfaceDeclaration;

  struct InterfaceSubprogram
      : rule<((assign<&ast::InterfaceSubprogram::kind>(ikw<"PROCEDURE">))  //
              |
              (option(flag<&ast::InterfaceSubprogram::pure>(ikw<"PURE">) |
                      flag<&ast::InterfaceSubprogram::impure>(ikw<"IMPURE">)) +
               assign<&ast::InterfaceSubprogram::kind>(ikw<"FUNCTION">))) +
             assign<&ast::InterfaceSubprogram::name>(NameAtomText) +
             option(option(ikw<"PARAMETER">) + lit<"("> +
                    some(append<&ast::InterfaceSubprogram::params>(
                             ref<InterfaceDeclaration>),
                         lit<";">) +
                    lit<")">) +
             option(
                 ikw<"RETURN"> +
                 assign<&ast::InterfaceSubprogram::returnType>(ref<NameExpr>)) +
             option(ikw<"IS"> +
                    (flag<&ast::InterfaceSubprogram::defaultBox>(lit<"<>">) |
                     assign<&ast::InterfaceSubprogram::defaultName>(
                         ref<NameExpr>)))> {};

  struct GenericMapAspect;

  struct InterfacePackage
      : rule<ikw<"PACKAGE"> + assign<&ast::InterfacePackage::name>(Identifier) +
             ikw<"IS"> + ikw<"NEW"> +
             assign<&ast::InterfacePackage::uninstantiated>(ref<NameExpr>) +
             ikw<"GENERIC"> + ikw<"MAP"> + lit<"("> +
             (flag<&ast::InterfacePackage::genericBox>(lit<"<>">) |
              flag<&ast::InterfacePackage::genericDefault>(ikw<"DEFAULT">) |
              some(append<&ast::InterfacePackage::generics>(ref<Assoc>),
                   lit<",">)) +
             lit<")">> {};

  struct InterfaceDeclaration : rule<ref<InterfaceSubprogram>  //
                                     | ref<InterfacePackage>   //
                                     | ref<InterfaceType>      //
                                     | ref<InterfaceObjectDecl>> {};

  struct EnumTypeDef
      : rule<lit<"("> +
             some(append<&ast::EnumTypeDef::literals>(ref<NameAtom>),
                  lit<",">) +
             lit<")">> {};

  struct RangeTypeDef : rule<ikw<"RANGE"> + assign<&ast::RangeTypeDef::range>(
                                                ref<DiscreteRange>)> {};

  struct UnitDecl : rule<assign<&ast::UnitDecl::name>(Identifier) + lit<";">> {
  };

  struct SecondaryUnitDecl
      : rule<assign<&ast::UnitDecl::name>(Identifier) + lit<"="> +
             assign<&ast::UnitDecl::value>(ref<NumericLiteral>) + lit<";">> {};

  struct PhysicalTypeDef
      : rule<
            ikw<"RANGE"> +
            assign<&ast::PhysicalTypeDef::range>(ref<DiscreteRange>) +
            ikw<"UNITS"> + append<&ast::PhysicalTypeDef::units>(ref<UnitDecl>) +
            many(append<&ast::PhysicalTypeDef::units>(ref<SecondaryUnitDecl>)) +
            ikw<"END"> + ikw<"UNITS"> +
            option(assign<&ast::Item::endName>(Identifier))> {};

  struct ScalarTypeDef
      : rule<ref<EnumTypeDef> | ref<PhysicalTypeDef> | ref<RangeTypeDef>> {};

  struct UnboundedArrayDef
      : rule<flag<&ast::ArrayTypeDef::unbounded>(ikw<"ARRAY">) + lit<"("> +
             some(append<&ast::ArrayTypeDef::indexTypes>(ref<NameExpr>) +
                      ikw<"RANGE"> + lit<"<>">,
                  lit<",">) +
             lit<")"> + ikw<"OF"> +
             assign<&ast::ArrayTypeDef::element>(ref<SubtypeIndication>)> {};

  struct ConstrainedArrayDef
      : rule<ikw<"ARRAY"> + lit<"("> +
             some(append<&ast::ArrayTypeDef::indexRanges>(ref<DiscreteRange>),
                  lit<",">) +
             lit<")"> + ikw<"OF"> +
             assign<&ast::ArrayTypeDef::element>(ref<SubtypeIndication>)> {};

  struct ArrayTypeDef
      : rule<ref<UnboundedArrayDef> | ref<ConstrainedArrayDef>> {};

  struct RecordElementDecl
      : rule<some(append<&ast::RecordElementDecl::names>(Identifier),
                  lit<",">) +
             lit<":"> +
             assign<&ast::RecordElementDecl::subtype>(ref<SubtypeIndication>) +
             lit<";">> {};

  struct RecordTypeDef : rule<ikw<"RECORD"> +
                              some(append<&ast::RecordTypeDef::elements>(
                                  ref<RecordElementDecl>)) +
                              ikw<"END"> + ikw<"RECORD"> +
                              option(assign<&ast::Item::endName>(Identifier))> {
  };

  struct CompositeTypeDef : rule<ref<ArrayTypeDef> | ref<RecordTypeDef>> {};

  struct AccessTypeDef
      : rule<ikw<"ACCESS"> +
             assign<&ast::AccessTypeDef::subtype>(ref<SubtypeIndication>)> {};

  struct FileTypeDef
      : rule<ikw<"FILE"> + ikw<"OF"> +
             assign<&ast::FileTypeDef::subtype>(ref<SubtypeIndication>)> {};

  struct ProtectedTypeBody
      : rule<flag<&ast::ProtectedTypeDef::isBody>(ikw<"BODY">) +
             many(append<&ast::ProtectedTypeDef::decls>(ref<DeclarativeItem>)) +
             ikw<"END"> + ikw<"PROTECTED"> + ikw<"BODY"> +
             option(assign<&ast::Item::endName>(Identifier))> {};

  struct ProtectedTypeDecl
      : rule<many(append<&ast::ProtectedTypeDef::decls>(ref<DeclarativeItem>)) +
             ikw<"END"> + ikw<"PROTECTED"> +
             option(assign<&ast::Item::endName>(Identifier))> {};

  struct ProtectedTypeDef : rule<ikw<"PROTECTED"> + (ref<ProtectedTypeBody> |
                                                     ref<ProtectedTypeDecl>)> {
  };

  struct TypeDefinition : rule<ref<ScalarTypeDef>       //
                               | ref<CompositeTypeDef>  //
                               | ref<AccessTypeDef>     //
                               | ref<FileTypeDef>       //
                               | ref<ProtectedTypeDef>> {};

  struct TypeDecl
      : rule<ikw<"TYPE"> + assign<&ast::TypeDecl::name>(Identifier) +
             option(ikw<"IS"> +
                    assign<&ast::TypeDecl::definition>(ref<TypeDefinition>)) +
             lit<";">> {};

  struct SubtypeDecl
      : rule<ikw<"SUBTYPE"> + assign<&ast::SubtypeDecl::name>(Identifier) +
             ikw<"IS"> +
             assign<&ast::SubtypeDecl::subtype>(ref<SubtypeIndication>) +
             lit<";">> {};

  struct FileOpenInfo
      : rule<option(ikw<"OPEN"> +
                    assign<&ast::FileOpenInfo::openKind>(ref<Expression>)) +
             ikw<"IS"> +
             assign<&ast::FileOpenInfo::logicalName>(ref<Expression>)> {};

  struct ObjectDecl
      : rule<(assign<&ast::ObjectDecl::kind>(ikw<"CONSTANT">) |
              assign<&ast::ObjectDecl::kind>(ikw<"SIGNAL">) |
              (option(flag<&ast::ObjectDecl::shared>(ikw<"SHARED">)) +
               assign<&ast::ObjectDecl::kind>(ikw<"VARIABLE">)) |
              assign<&ast::ObjectDecl::kind>(ikw<"FILE">)) +
             some(append<&ast::ObjectDecl::names>(Identifier), lit<",">) +
             lit<":"> +
             assign<&ast::ObjectDecl::subtype>(ref<SubtypeIndication>) +
             option(
                 assign<&ast::ObjectDecl::signalKind>(ikw<"REGISTER", "BUS">)) +
             option(assign<&ast::ObjectDecl::fileOpen>(ref<FileOpenInfo>)) +
             option(lit<":="> +
                    assign<&ast::ObjectDecl::defaultValue>(ref<Expression>)) +
             lit<";">> {};

  struct Signature
      : rule<lit<"["> +
             many(append<&ast::Signature::params>(ref<NameExpr>), lit<",">) +
             option(ikw<"RETURN"> +
                    assign<&ast::Signature::returnType>(ref<NameExpr>)) +
             lit<"]">> {};

  struct AliasDecl
      : rule<ikw<"ALIAS"> + assign<&ast::AliasDecl::name>(NameAtomText) +
             option(lit<":"> +
                    assign<&ast::AliasDecl::subtype>(ref<SubtypeIndication>)) +
             ikw<"IS"> + assign<&ast::AliasDecl::target>(ref<NameExpr>) +
             option(assign<&ast::AliasDecl::signature>(ref<Signature>)) +
             lit<";">> {};

  struct ComponentDecl
      : rule<ikw<"COMPONENT"> + assign<&ast::ComponentDecl::name>(Identifier) +
             option(ikw<"IS">) +
             option(ikw<"GENERIC"> + lit<"("> +
                    some(append<&ast::ComponentDecl::generics>(
                             ref<InterfaceDeclaration>),
                         lit<";">) +
                    lit<")"> + lit<";">) +
             option(ikw<"PORT"> + lit<"("> +
                    some(append<&ast::ComponentDecl::ports>(
                             ref<InterfaceDeclaration>),
                         lit<";">) +
                    lit<")"> + lit<";">) +
             ikw<"END"> + ikw<"COMPONENT"> +
             option(assign<&ast::Item::endName>(Identifier)) + lit<";">> {};

  struct AttributeDecl
      : rule<ikw<"ATTRIBUTE"> + assign<&ast::AttributeDecl::name>(Identifier) +
             lit<":"> + assign<&ast::AttributeDecl::typeMark>(ref<NameExpr>) +
             lit<";">> {};

  static constexpr auto EntityClass =
      ikw<"ENTITY", "ARCHITECTURE", "CONFIGURATION", "PROCEDURE", "FUNCTION",
          "PACKAGE", "TYPE", "SUBTYPE", "CONSTANT", "SIGNAL", "VARIABLE",
          "COMPONENT", "LABEL", "LITERAL", "UNITS", "GROUP", "FILE">;

  struct EntityDesignator
      : rule<assign<&ast::EntityDesignator::name>(NameAtomText) +
             option(
                 assign<&ast::EntityDesignator::signature>(ref<Signature>))> {};

  struct AttributeSpec
      : rule<ikw<"ATTRIBUTE"> +
             assign<&ast::AttributeSpec::designator>(AttrDesignatorSpelling) +
             ikw<"OF"> +
             (flag<&ast::AttributeSpec::othersEntities>(ikw<"OTHERS">) |
              flag<&ast::AttributeSpec::allEntities>(ikw<"ALL">) |
              some(append<&ast::AttributeSpec::entities>(ref<EntityDesignator>),
                   lit<",">)) +
             lit<":"> + assign<&ast::AttributeSpec::entityClass>(EntityClass) +
             ikw<"IS"> + assign<&ast::AttributeSpec::value>(ref<Expression>) +
             lit<";">> {};

  static constexpr auto EntityAspect =
      (assign<&ast::BindingIndication::aspectKind>(ikw<"ENTITY">) +
       assign<&ast::BindingIndication::aspectName>(ref<EntityName>) +
       option(lit<"("> + assign<&ast::BindingIndication::archId>(Identifier) +
              lit<")">))  //
      | (assign<&ast::BindingIndication::aspectKind>(ikw<"CONFIGURATION">) +
         assign<&ast::BindingIndication::aspectName>(ref<EntityName>))  //
      | assign<&ast::BindingIndication::aspectKind>(ikw<"OPEN">);

  struct BindingIndication
      : rule<option(ikw<"USE"> + EntityAspect) +
             option(ikw<"GENERIC"> + ikw<"MAP"> + lit<"("> +
                    some(append<&ast::BindingIndication::generics>(ref<Assoc>),
                         lit<",">) +
                    lit<")">) +
             option(ikw<"PORT"> + ikw<"MAP"> + lit<"("> +
                    some(append<&ast::BindingIndication::ports>(ref<Assoc>),
                         lit<",">) +
                    lit<")">)> {};

  struct ConfigSpec
      : rule<ikw<"FOR"> +
             (flag<&ast::ConfigSpec::allInstances>(ikw<"ALL">) |
              flag<&ast::ConfigSpec::othersInstances>(ikw<"OTHERS">) |
              some(append<&ast::ConfigSpec::instances>(Identifier), lit<",">)) +
             lit<":"> + assign<&ast::ConfigSpec::componentName>(ref<NameExpr>) +
             assign<&ast::ConfigSpec::binding>(ref<BindingIndication>) +
             lit<";">> {};

  struct DisconnectSpec
      : rule<ikw<"DISCONNECT"> +
             (flag<&ast::DisconnectSpec::allSignals>(ikw<"ALL">) |
              flag<&ast::DisconnectSpec::othersSignals>(ikw<"OTHERS">) |
              some(append<&ast::DisconnectSpec::signals>(ref<NameExpr>),
                   lit<",">)) +
             lit<":"> + assign<&ast::DisconnectSpec::typeMark>(ref<NameExpr>) +
             ikw<"AFTER"> +
             assign<&ast::DisconnectSpec::afterTime>(ref<Expression>) +
             lit<";">> {};

  struct GroupTemplateEntry
      : rule<assign<&ast::GroupTemplateEntry::entityClass>(EntityClass) +
             option(flag<&ast::GroupTemplateEntry::repeated>(lit<"<>">))> {};

  struct GroupTemplateDecl
      : rule<ikw<"GROUP"> + assign<&ast::GroupTemplateDecl::name>(Identifier) +
             ikw<"IS"> + lit<"("> +
             some(append<&ast::GroupTemplateDecl::entries>(
                      ref<GroupTemplateEntry>),
                  lit<",">) +
             lit<")"> + lit<";">> {};

  struct GroupDecl
      : rule<ikw<"GROUP"> + assign<&ast::GroupDecl::name>(Identifier) +
             lit<":"> + assign<&ast::GroupDecl::templateName>(ref<NameExpr>) +
             lit<"("> +
             some(append<&ast::GroupDecl::constituents>(ref<NameExpr>),
                  lit<",">) +
             lit<")"> + lit<";">> {};

  static constexpr auto SubprogramHeader = option(
      ikw<"GENERIC"> + lit<"("> +
      some(append<&ast::SubprogramSpec::headerGenerics>(
               ref<InterfaceDeclaration>),
           lit<";">) +
      lit<")"> +
      option(ikw<"GENERIC"> + ikw<"MAP"> + lit<"("> +
             some(append<&ast::SubprogramSpec::headerGenericMap>(ref<Assoc>),
                  lit<",">) +
             lit<")">));

  struct SubprogramSpec
      : rule<option(flag<&ast::SubprogramSpec::pure>(ikw<"PURE">) |
                    flag<&ast::SubprogramSpec::impure>(ikw<"IMPURE">)) +
             assign<&ast::SubprogramSpec::kind>(ikw<"PROCEDURE", "FUNCTION">) +
             assign<&ast::SubprogramSpec::name>(NameAtomText) +
             SubprogramHeader +
             option(option(ikw<"PARAMETER">) + lit<"("> +
                    many(append<&ast::SubprogramSpec::params>(
                             ref<InterfaceDeclaration>),
                         lit<";">) +
                    lit<")">) +
             option(ikw<"RETURN"> +
                    assign<&ast::SubprogramSpec::returnType>(ref<NameExpr>))> {
  };

  struct SubprogramDecl
      : rule<assign<&ast::SubprogramDecl::spec>(ref<SubprogramSpec>) +
             lit<";">> {};

  struct SubprogramBody
      : rule<assign<&ast::SubprogramBody::spec>(ref<SubprogramSpec>) +
             ikw<"IS"> +
             many(append<&ast::SubprogramBody::decls>(ref<DeclarativeItem>)) +
             ikw<"BEGIN"> +
             many(append<&ast::SubprogramBody::statements>(
                 ref<SequentialStatement>)) +
             ikw<"END"> +
             option(assign<&ast::SubprogramBody::endKind>(
                 ikw<"PROCEDURE", "FUNCTION">)) +
             option(assign<&ast::Item::endName>(NameAtomText)) + lit<";">> {};

  struct SubprogramInstDecl
      : rule<assign<&ast::SubprogramInstDecl::kind>(
                 ikw<"PROCEDURE", "FUNCTION">) +
             assign<&ast::SubprogramInstDecl::name>(Identifier) + ikw<"IS"> +
             ikw<"NEW"> +
             assign<&ast::SubprogramInstDecl::uninstantiated>(ref<NameExpr>) +
             option(ikw<"GENERIC"> + ikw<"MAP"> + lit<"("> +
                    some(append<&ast::SubprogramInstDecl::generics>(ref<Assoc>),
                         lit<",">) +
                    lit<")">) +
             lit<";">> {};

  struct PackageDecl
      : rule<ikw<"PACKAGE"> + assign<&ast::PackageDecl::name>(Identifier) +
             ikw<"IS"> +
             option(ikw<"GENERIC"> + lit<"("> +
                    some(append<&ast::PackageDecl::headerGenerics>(
                             ref<InterfaceDeclaration>),
                         lit<";">) +
                    lit<")"> + lit<";"> +
                    option(ikw<"GENERIC"> + ikw<"MAP"> + lit<"("> +
                           some(append<&ast::PackageDecl::headerGenericMap>(
                                    ref<Assoc>),
                                lit<",">) +
                           lit<")"> + lit<";">)) +
             many(append<&ast::PackageDecl::decls>(ref<DeclarativeItem>)) +
             ikw<"END"> + option(ikw<"PACKAGE">) +
             option(assign<&ast::Item::endName>(Identifier)) + lit<";">> {};

  struct PackageBody
      : rule<ikw<"PACKAGE"> + ikw<"BODY"> +
             assign<&ast::PackageBody::name>(Identifier) + ikw<"IS"> +
             many(append<&ast::PackageBody::decls>(ref<DeclarativeItem>)) +
             ikw<"END"> + option(ikw<"PACKAGE"> + ikw<"BODY">) +
             option(assign<&ast::Item::endName>(Identifier)) + lit<";">> {};

  // A package instantiation's generic map is optional, one pair of
  // parentheses around the association list -- matching
  // `interface_package_generic_map_aspect` elsewhere in this grammar.
  struct PackageInstDecl
      : rule<ikw<"PACKAGE"> + assign<&ast::PackageInstDecl::name>(Identifier) +
             ikw<"IS"> + ikw<"NEW"> +
             assign<&ast::PackageInstDecl::uninstantiated>(ref<NameExpr>) +
             option(ikw<"GENERIC"> + ikw<"MAP"> + lit<"("> +
                    some(append<&ast::PackageInstDecl::generics>(ref<Assoc>),
                         lit<",">) +
                    lit<")">) +
             lit<";">> {};

  struct DeclarativeItem : rule<ref<SubprogramBody>        //
                                | ref<SubprogramDecl>      //
                                | ref<SubprogramInstDecl>  //
                                | ref<PackageInstDecl>     //
                                | ref<PackageBody>         //
                                | ref<PackageDecl>         //
                                | ref<TypeDecl>            //
                                | ref<SubtypeDecl>         //
                                | ref<ObjectDecl>          //
                                | ref<AliasDecl>           //
                                | ref<ComponentDecl>       //
                                | ref<AttributeSpec>       //
                                | ref<AttributeDecl>       //
                                | ref<ConfigSpec>          //
                                | ref<DisconnectSpec>      //
                                | ref<UseClause>           //
                                | ref<GroupTemplateDecl>   //
                                | ref<GroupDecl>> {};

  // ---------------- concurrent & sequential statements ----------------
  struct SeqIfBranch
      : rule<assign<&ast::IfBranch::condition>(ref<Expression>) + ikw<"THEN"> +
             many(append<&ast::IfBranch::body>(ref<SequentialStatement>))> {};

  struct IfStatement
      : rule<option(assign<&ast::IfStmt::label>(Identifier) + lit<":">) +
             ikw<"IF"> +
             some(append<&ast::IfStmt::branches>(ref<SeqIfBranch>),
                  ikw<"ELSIF">) +
             option(ikw<"ELSE"> + many(append<&ast::IfStmt::elseBody>(
                                      ref<SequentialStatement>))) +
             ikw<"END"> + ikw<"IF"> +
             option(assign<&ast::SeqStmt::endLabel>(Identifier)) + lit<";">> {};

  struct CaseAlt
      : rule<ikw<"WHEN"> +
             some(append<&ast::CaseAlt::choices>(Choice), lit<"|">) +
             lit<"=>"> +
             many(append<&ast::CaseAlt::body>(ref<SequentialStatement>))> {};

  struct CaseStatement
      : rule<option(assign<&ast::CaseStmt::label>(Identifier) + lit<":">) +
             ikw<"CASE"> + option(flag<&ast::CaseStmt::questioned>(lit<"?">)) +
             assign<&ast::CaseStmt::selector>(ref<Expression>) + ikw<"IS"> +
             some(append<&ast::CaseStmt::alternatives>(ref<CaseAlt>)) +
             ikw<"END"> + ikw<"CASE"> +
             option(flag<&ast::CaseStmt::endQuestioned>(lit<"?">)) +
             option(assign<&ast::SeqStmt::endLabel>(Identifier)) + lit<";">> {};

  static constexpr auto IterationScheme =
      (assign<&ast::LoopStmt::kind>(ikw<"WHILE">) +
       assign<&ast::LoopStmt::whileCond>(ref<Expression>))  //
      | (assign<&ast::LoopStmt::kind>(ikw<"FOR">) +
         assign<&ast::LoopStmt::forParamName>(Identifier) + ikw<"IN"> +
         assign<&ast::LoopStmt::forRange>(ref<DiscreteRange>));

  struct LoopStatement
      : rule<option(assign<&ast::LoopStmt::label>(Identifier) + lit<":">) +
             option(IterationScheme) + ikw<"LOOP"> +
             many(append<&ast::LoopStmt::body>(ref<SequentialStatement>)) +
             ikw<"END"> + ikw<"LOOP"> +
             option(assign<&ast::SeqStmt::endLabel>(Identifier)) + lit<";">> {};

  struct WaitStatement
      : rule<option(assign<&ast::WaitStmt::label>(Identifier) + lit<":">) +
             ikw<"WAIT"> +
             option(ikw<"ON"> +
                    some(append<&ast::WaitStmt::sensitivity>(ref<NameExpr>),
                         lit<",">)) +
             option(ikw<"UNTIL"> +
                    assign<&ast::WaitStmt::untilCondition>(ref<Expression>)) +
             option(ikw<"FOR"> +
                    assign<&ast::WaitStmt::forExpr>(ref<Expression>)) +
             lit<";">> {};

  struct AssertStatement
      : rule<option(assign<&ast::AssertStmt::label>(Identifier) + lit<":">) +
             ikw<"ASSERT"> +
             assign<&ast::AssertStmt::condition>(ref<Expression>) +
             option(ikw<"REPORT"> +
                    assign<&ast::AssertStmt::report>(ref<Expression>)) +
             option(ikw<"SEVERITY"> +
                    assign<&ast::AssertStmt::severity>(ref<Expression>)) +
             lit<";">> {};

  struct ReportStatement
      : rule<option(assign<&ast::ReportStmt::label>(Identifier) + lit<":">) +
             ikw<"REPORT"> + assign<&ast::ReportStmt::report>(ref<Expression>) +
             option(ikw<"SEVERITY"> +
                    assign<&ast::ReportStmt::severity>(ref<Expression>)) +
             lit<";">> {};

  struct SeqSignalAssignStatement
      : rule<option(assign<&ast::SeqSignalAssign::label>(Identifier) +
                    lit<":">) +
             option(ikw<"WITH"> +
                    assign<&ast::SeqSignalAssign::selector>(ref<Expression>) +
                    ikw<"SELECT"> +
                    option(flag<&ast::SeqSignalAssign::questioned>(lit<"?">))) +
             assign<&ast::SeqSignalAssign::target>(ref<NameExpr> |
                                                   ref<Aggregate>) +
             lit<"<="> +
             ((flag<&ast::SeqSignalAssign::force>(ikw<"FORCE">) +
               option(
                   assign<&ast::SeqSignalAssign::forceMode>(ikw<"IN", "OUT">)) +
               assign<&ast::SeqSignalAssign::forceValue>(ref<ConditionalExpr> |
                                                         ref<SelectedExpr> |
                                                         ref<Expression>))  //
              | (flag<&ast::SeqSignalAssign::release>(ikw<"RELEASE">) +
                 option(assign<&ast::SeqSignalAssign::forceMode>(
                     ikw<"IN", "OUT">)))  //
              |
              (option(
                   assign<&ast::SeqSignalAssign::delay>(ref<DelayMechanism>)) +
               (assign<&ast::SeqSignalAssign::selWave>(ref<SelectedWaveforms>) |
                assign<&ast::SeqSignalAssign::condWave>(
                    ref<CondWaveAssign>)))) +
             lit<";">> {};

  struct SeqVarAssignStatement
      : rule<option(assign<&ast::SeqVarAssign::label>(Identifier) + lit<":">) +
             option(ikw<"WITH"> +
                    assign<&ast::SeqVarAssign::selector>(ref<Expression>) +
                    ikw<"SELECT"> +
                    option(flag<&ast::SeqVarAssign::questioned>(lit<"?">))) +
             assign<&ast::SeqVarAssign::target>(ref<NameExpr> |
                                                ref<Aggregate>) +
             lit<":="> +
             (assign<&ast::SeqVarAssign::selExpr>(ref<SelectedExpr>) |
              assign<&ast::SeqVarAssign::condExpr>(ref<ConditionalExpr>) |
              assign<&ast::SeqVarAssign::simpleValue>(ref<Expression>)) +
             lit<";">> {};

  struct ProcCallStatement
      : rule<option(assign<&ast::ProcCallStmt::label>(Identifier) + lit<":">) +
             assign<&ast::ProcCallStmt::call>(ref<NameExpr>) + lit<";">> {};

  struct NextStatement
      : rule<option(assign<&ast::NextStmt::label>(Identifier) + lit<":">) +
             ikw<"NEXT"> + option(assign<&ast::NextStmt::target>(Identifier)) +
             option(ikw<"WHEN"> +
                    assign<&ast::NextStmt::condition>(ref<Expression>)) +
             lit<";">> {};

  struct ExitStatement
      : rule<option(assign<&ast::ExitStmt::label>(Identifier) + lit<":">) +
             ikw<"EXIT"> + option(assign<&ast::ExitStmt::target>(Identifier)) +
             option(ikw<"WHEN"> +
                    assign<&ast::ExitStmt::condition>(ref<Expression>)) +
             lit<";">> {};

  struct ReturnStatement
      : rule<option(assign<&ast::ReturnStmt::label>(Identifier) + lit<":">) +
             ikw<"RETURN"> +
             option(assign<&ast::ReturnStmt::value>(ref<Expression>)) +
             lit<";">> {};

  struct NullStatement
      : rule<option(assign<&ast::NullStmt::label>(Identifier) + lit<":">) +
             ikw<"NULL"> + lit<";">> {};

  struct SequentialStatement : rule<ref<WaitStatement>               //
                                    | ref<AssertStatement>           //
                                    | ref<ReportStatement>           //
                                    | ref<IfStatement>               //
                                    | ref<CaseStatement>             //
                                    | ref<LoopStatement>             //
                                    | ref<NextStatement>             //
                                    | ref<ExitStatement>             //
                                    | ref<ReturnStatement>           //
                                    | ref<NullStatement>             //
                                    | ref<SeqSignalAssignStatement>  //
                                    | ref<SeqVarAssignStatement>     //
                                    | ref<ProcCallStatement>> {};

  static constexpr auto SensitivityListOrAll =
      flag<&ast::ProcessStmt::allSensitivity>(ikw<"ALL">)  //
      | some(append<&ast::ProcessStmt::sensitivity>(ref<NameExpr>), lit<",">);

  struct ProcessStatement
      : rule<option(assign<&ast::ProcessStmt::label>(Identifier) + lit<":">) +
             option(flag<&ast::ProcessStmt::postponed>(ikw<"POSTPONED">)) +
             ikw<"PROCESS"> +
             option(lit<"("> + SensitivityListOrAll + lit<")">) +
             option(ikw<"IS">) +
             many(append<&ast::ProcessStmt::decls>(ref<DeclarativeItem>)) +
             ikw<"BEGIN"> +
             many(append<&ast::ProcessStmt::statements>(
                 ref<SequentialStatement>)) +
             ikw<"END"> +
             option(flag<&ast::ProcessStmt::endPostponed>(ikw<"POSTPONED">)) +
             ikw<"PROCESS"> +
             option(assign<&ast::ConcStmt::endLabel>(Identifier)) + lit<";">> {
  };

  struct ConcProcCallStatement
      : rule<option(assign<&ast::ConcProcCall::label>(Identifier) + lit<":">) +
             option(flag<&ast::ConcProcCall::postponed>(ikw<"POSTPONED">)) +
             assign<&ast::ConcProcCall::call>(ref<NameExpr>) + lit<";">> {};

  struct ConcAssertStatement
      : rule<option(assign<&ast::ConcAssert::label>(Identifier) + lit<":">) +
             option(flag<&ast::ConcAssert::postponed>(ikw<"POSTPONED">)) +
             ikw<"ASSERT"> +
             assign<&ast::ConcAssert::condition>(ref<Expression>) +
             option(ikw<"REPORT"> +
                    assign<&ast::ConcAssert::report>(ref<Expression>)) +
             option(ikw<"SEVERITY"> +
                    assign<&ast::ConcAssert::severity>(ref<Expression>)) +
             lit<";">> {};

  struct ConcSignalAssignStatement
      : rule<
            option(assign<&ast::SignalAssign::label>(Identifier) + lit<":">) +
            option(flag<&ast::SignalAssign::postponed>(ikw<"POSTPONED">)) +
            option(ikw<"WITH"> +
                   assign<&ast::SignalAssign::selector>(ref<Expression>) +
                   ikw<"SELECT"> +
                   option(flag<&ast::SignalAssign::questioned>(lit<"?">))) +
            assign<&ast::SignalAssign::target>(ref<NameExpr> | ref<Aggregate>) +
            lit<"<="> +
            option(flag<&ast::SignalAssign::guarded>(ikw<"GUARDED">)) +
            ((flag<&ast::SignalAssign::force>(ikw<"FORCE">) +
              option(assign<&ast::SignalAssign::forceMode>(ikw<"IN", "OUT">)) +
              assign<&ast::SignalAssign::forceValue>(ref<ConditionalExpr> |
                                                     ref<SelectedExpr> |
                                                     ref<Expression>))  //
             | (option(assign<&ast::SignalAssign::delay>(ref<DelayMechanism>)) +
                (assign<&ast::SignalAssign::selWave>(ref<SelectedWaveforms>) |
                 assign<&ast::SignalAssign::condWave>(ref<CondWaveAssign>)))) +
            lit<";">> {};

  static constexpr auto InstantiatedUnit =
      (option(assign<&ast::ComponentInst::kind>(ikw<"COMPONENT">)) +
       assign<&ast::ComponentInst::name>(ref<EntityName>))  //
      | (assign<&ast::ComponentInst::kind>(ikw<"ENTITY">) +
         assign<&ast::ComponentInst::name>(ref<EntityName>) +
         option(lit<"("> + assign<&ast::ComponentInst::archId>(Identifier) +
                lit<")">))  //
      | (assign<&ast::ComponentInst::kind>(ikw<"CONFIGURATION">) +
         assign<&ast::ComponentInst::name>(ref<EntityName>));

  struct ComponentInstStatement
      : rule<assign<&ast::ComponentInst::label>(Identifier) + lit<":"> +
             InstantiatedUnit +
             option(ikw<"GENERIC"> + ikw<"MAP"> + lit<"("> +
                    some(append<&ast::ComponentInst::generics>(ref<Assoc>),
                         lit<",">) +
                    lit<")">) +
             option(ikw<"PORT"> + ikw<"MAP"> + lit<"("> +
                    some(append<&ast::ComponentInst::ports>(ref<Assoc>),
                         lit<",">) +
                    lit<")">) +
             lit<";">> {};

  struct GenBody
      : rule<option(many(append<&ast::GenBody::decls>(ref<DeclarativeItem>)) +
                    ikw<"BEGIN">) +
             many(append<&ast::GenBody::statements>(ref<ConcurrentStatement>)) +
             option(ikw<"END"> + !ikw<"GENERATE"> +
                    option(assign<&ast::Item::endName>(Identifier)) +
                    lit<";">)> {};

  struct GenerateIfBranch
      : rule<option(assign<&ast::GenerateBranch::label>(Identifier) +
                    lit<":">) +
             assign<&ast::GenerateBranch::condition>(ref<Expression>) +
             ikw<"GENERATE"> +
             assign<&ast::GenerateBranch::body>(ref<GenBody>)> {};
  struct GenerateElseBranch
      : rule<option(assign<&ast::GenerateBranch::label>(Identifier) +
                    lit<":">) +
             ikw<"GENERATE"> +
             assign<&ast::GenerateBranch::body>(ref<GenBody>)> {};

  static constexpr auto ForGenerateStatement =
      ikw<"FOR"> + assign<&ast::GenerateStmt::paramName>(Identifier) +
      ikw<"IN"> + assign<&ast::GenerateStmt::paramRange>(ref<DiscreteRange>) +
      ikw<"GENERATE"> + assign<&ast::GenerateStmt::body>(ref<GenBody>);

  static constexpr auto IfGenerateStatement =
      ikw<"IF"> +
      some(append<&ast::GenerateStmt::branches>(ref<GenerateIfBranch>),
           ikw<"ELSIF">) +
      option(ikw<"ELSE"> +
             append<&ast::GenerateStmt::branches>(ref<GenerateElseBranch>));

  struct CaseGenAlt
      : rule<ikw<"WHEN"> +
             option(assign<&ast::CaseGenAlt::label>(Identifier) + lit<":">) +
             some(append<&ast::CaseGenAlt::choices>(Choice), lit<"|">) +
             lit<"=>"> + assign<&ast::CaseGenAlt::body>(ref<GenBody>)> {};

  static constexpr auto CaseGenerateStatement =
      ikw<"CASE"> + assign<&ast::GenerateStmt::selector>(ref<Expression>) +
      ikw<"GENERATE"> +
      some(append<&ast::GenerateStmt::caseAlts>(ref<CaseGenAlt>));

  struct GenerateStatement
      : rule<option(assign<&ast::GenerateStmt::label>(Identifier) + lit<":">) +
             (ForGenerateStatement   //
              | IfGenerateStatement  //
              | CaseGenerateStatement) +
             ikw<"END"> + ikw<"GENERATE"> +
             option(assign<&ast::ConcStmt::endLabel>(Identifier)) + lit<";">> {
  };

  struct BlockStatement
      : rule<assign<&ast::BlockStmt::label>(Identifier) + lit<":"> +
             ikw<"BLOCK"> +
             option(lit<"("> +
                    assign<&ast::BlockStmt::guardExpr>(ref<Expression>) +
                    lit<")">) +
             option(ikw<"IS">) +
             option(ikw<"GENERIC"> + lit<"("> +
                    some(append<&ast::BlockStmt::generics>(
                             ref<InterfaceDeclaration>),
                         lit<";">) +
                    lit<")"> + lit<";"> +
                    option(ikw<"GENERIC"> + ikw<"MAP"> + lit<"("> +
                           some(append<&ast::BlockStmt::genericMap>(ref<Assoc>),
                                lit<",">) +
                           lit<")"> + lit<";">)) +
             option(
                 ikw<"PORT"> + lit<"("> +
                 some(append<&ast::BlockStmt::ports>(ref<InterfaceDeclaration>),
                      lit<";">) +
                 lit<")"> + lit<";"> +
                 option(ikw<"PORT"> + ikw<"MAP"> + lit<"("> +
                        some(append<&ast::BlockStmt::portMap>(ref<Assoc>),
                             lit<",">) +
                        lit<")"> + lit<";">)) +
             many(append<&ast::BlockStmt::decls>(ref<DeclarativeItem>)) +
             ikw<"BEGIN"> +
             many(append<&ast::BlockStmt::statements>(
                 ref<ConcurrentStatement>)) +
             ikw<"END"> + ikw<"BLOCK"> +
             option(assign<&ast::ConcStmt::endLabel>(Identifier)) + lit<";">> {
  };

  struct ConcurrentStatement : rule<ref<BlockStatement>            //
                                    | ref<ProcessStatement>        //
                                    | ref<ComponentInstStatement>  //
                                    | ref<GenerateStatement>       //
                                    | ref<ConcAssertStatement>     //
                                    | ref<ConcProcCallStatement>   //
                                    | ref<ConcSignalAssignStatement>> {};

  // ---------------- design units ----------------
  struct ContextItem
      : rule<ref<LibraryClause> | ref<UseClause> | ref<ContextRef>> {};

  struct ContextDecl
      : rule<ikw<"CONTEXT"> + assign<&ast::ContextDecl::name>(Identifier) +
             ikw<"IS"> +
             many(append<&ast::ContextDecl::context>(ref<ContextItem>)) +
             ikw<"END"> + option(ikw<"CONTEXT">) +
             option(assign<&ast::Item::endName>(Identifier)) + lit<";">> {};

  struct EntityDecl
      : rule<ikw<"ENTITY"> + assign<&ast::EntityDecl::name>(Identifier) +
             ikw<"IS"> +
             option(ikw<"GENERIC"> + lit<"("> +
                    some(append<&ast::EntityDecl::generics>(
                             ref<InterfaceDeclaration>),
                         lit<";">) +
                    lit<")"> + lit<";">) +
             option(ikw<"PORT"> + lit<"("> +
                    some(append<&ast::EntityDecl::ports>(
                             ref<InterfaceDeclaration>),
                         lit<";">) +
                    lit<")"> + lit<";">) +
             many(append<&ast::EntityDecl::decls>(ref<DeclarativeItem>)) +
             option(ikw<"BEGIN"> + many(append<&ast::EntityDecl::statements>(
                                       ref<ConcurrentStatement>))) +
             ikw<"END"> + option(ikw<"ENTITY">) +
             option(assign<&ast::Item::endName>(Identifier)) + lit<";">> {};

  struct ArchitectureBody
      : rule<ikw<"ARCHITECTURE"> +
             assign<&ast::ArchitectureBody::name>(Identifier) + ikw<"OF"> +
             assign<&ast::ArchitectureBody::entityName>(ref<NameExpr>) +
             ikw<"IS"> +
             many(append<&ast::ArchitectureBody::decls>(ref<DeclarativeItem>)) +
             ikw<"BEGIN"> +
             many(append<&ast::ArchitectureBody::statements>(
                 ref<ConcurrentStatement>)) +
             ikw<"END"> + option(ikw<"ARCHITECTURE">) +
             option(assign<&ast::Item::endName>(Identifier)) + lit<";">> {};

  struct BlockConfig;

  struct ComponentConfig
      : rule<ikw<"FOR"> +
             (flag<&ast::ComponentConfig::allInstances>(ikw<"ALL">) |
              flag<&ast::ComponentConfig::othersInstances>(ikw<"OTHERS">) |
              some(append<&ast::ComponentConfig::instances>(Identifier),
                   lit<",">)) +
             lit<":"> +
             assign<&ast::ComponentConfig::componentName>(ref<NameExpr>) +
             option(assign<&ast::ComponentConfig::binding>(
                        ref<BindingIndication>) +
                    lit<";">) +
             option(assign<&ast::ComponentConfig::block>(ref<BlockConfig>)) +
             ikw<"END"> + ikw<"FOR"> + lit<";">> {};

  struct ConfigItem : rule<ref<BlockConfig> | ref<ComponentConfig>> {};

  struct BlockConfig
      : rule<ikw<"FOR"> + assign<&ast::BlockConfig::target>(ref<NameExpr>) +
             many(append<&ast::BlockConfig::uses>(ref<UseClause>)) +
             many(append<&ast::BlockConfig::items>(ref<ConfigItem>)) +
             ikw<"END"> + ikw<"FOR"> + lit<";">> {};

  struct ConfigurationDecl
      : rule<ikw<"CONFIGURATION"> +
             assign<&ast::ConfigurationDecl::name>(Identifier) + ikw<"OF"> +
             assign<&ast::ConfigurationDecl::entityName>(ref<NameExpr>) +
             ikw<"IS"> +
             many(
                 append<&ast::ConfigurationDecl::decls>(ref<DeclarativeItem>)) +
             assign<&ast::ConfigurationDecl::body>(ref<BlockConfig>) +
             ikw<"END"> + option(ikw<"CONFIGURATION">) +
             option(assign<&ast::Item::endName>(Identifier)) + lit<";">> {};

  struct PrimaryUnit : rule<ref<EntityDecl>           //
                            | ref<ConfigurationDecl>  //
                            | ref<PackageInstDecl>    //
                            | ref<PackageDecl>        //
                            | ref<ContextDecl>> {};

  struct SecondaryUnit : rule<ref<ArchitectureBody> | ref<PackageBody>> {};

  struct LibraryUnit : rule<ref<PrimaryUnit> | ref<SecondaryUnit>> {};

  struct DesignUnit
      : rule<many(append<&ast::DesignUnit::context>(ref<ContextItem>)) +
             assign<&ast::DesignUnit::unit>(ref<LibraryUnit>)> {};

  struct DesignFile
      : rule<many(append<&ast::DesignFile::units>(ref<DesignUnit>))> {};

  using entry = DesignFile;
  using ignored = WS;
  using hidden = list<LINE_COMMENT, BLOCK_COMMENT>;
};

}  // namespace vhdl
