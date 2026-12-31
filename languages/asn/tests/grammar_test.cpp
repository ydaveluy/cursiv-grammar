// The grammar's smoke test: every document under example/ parses clean, and
// a few real field values read back correctly -- a converter that silently
// gave the wrong value would still pass a structural-only check.

#include <string>

#include "asn/CoreServices.hpp"
#include "asn/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "real_numbers.hpp"
#include "tags_real.hpp"

namespace {

namespace ast = asn::ast;

template <class T>
const T* as(const cursiv::AstNode* node) {
  if (node == nullptr || node->type != &cursiv::kAstTypeTag<T>) return nullptr;
  return static_cast<const T*>(node);
}

const ast::Decl* find(const ast::Module& module, std::string_view name) {
  for (const ast::Decl* d : module.assignments)
    if (d != nullptr && d->name == name) return d;
  return nullptr;
}

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<asn::AsnCoreServices, asn::AsnSharedCoreServices,
                             asn::install_core_module>();

  asn_tests::tagsAndReal(language.language);
  asn_tests::realNumbers(language.language);

  // X.680 (02/2021), clauses 12 and 19: signed values remain integers,
  // quote doubling is literal text, and comments/bit-string whitespace
  // must not swallow the assignment that follows them.
  {
    const auto result =
        cursiv::test::expectCleanParse(*language.language.parser, R"asn(
M DEFINITIONS ::= BEGIN
-- inline comment -- n INTEGER ::= -1
/* outer /* inner */ done */ T ::= INTEGER { zero(0), negative(-1) }
s UTF8String ::= "a""b\c"
bits BIT STRING ::= '10
01'B
hex OCTET STRING ::= 'AF 09'H
END
)asn");

    const auto* modules = as<ast::Modules>(result.value);
    REQUIRE(modules != nullptr);
    REQUIRE(modules->modules.size() == 1);
    const auto& module = *modules->modules[0];
    const auto* n = as<ast::ValueAssignment>(find(module, "n"));
    const auto* integer = n ? as<ast::IntegerValue>(n->value) : nullptr;
    const auto* text = as<ast::ValueAssignment>(find(module, "s"));
    const auto* string = text ? as<ast::StringValue>(text->value) : nullptr;
    const auto* t = as<ast::TypeAssignment>(find(module, "T"));
    const auto* type = t ? as<ast::IntegerType>(t->type) : nullptr;
    REQUIRE(module.assignments.size() == 5);
    REQUIRE(integer != nullptr);
    CHECK(integer->text == "-1");
    REQUIRE(string != nullptr);
    CHECK(string->text == R"asn("a""b\c")asn");
    REQUIRE(type != nullptr);
    REQUIRE(type->namedNumbers.size() == 2);
    CHECK(type->namedNumbers[1]->value == "-1");
  }

  // Regression: inspect the semantic payload, not only clean acceptance.
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser,
        "M DEFINITIONS ::= BEGIN EXPORTS; T ::= SEQUENCE { a INTEGER, ..., [[ "
        "2: b BOOLEAN, c INTEGER ]], d INTEGER } END N DEFINITIONS ::= BEGIN "
        "END");

    const auto* modules = result.valueAs<asn::ast::Modules>();
    REQUIRE(modules);
    REQUIRE(modules->modules.size() == 2);
    REQUIRE(modules->modules[0]->hasExports);
    REQUIRE(!modules->modules[1]->hasExports);
    const asn::ast::SequenceType* sequence = nullptr;
    for (const auto* node : result.nodes())
      if (const auto* type = cursiv::ast_cast<asn::ast::SequenceType>(node))
        sequence = type;
    REQUIRE(sequence);
    REQUIRE(sequence->extensions.size() == 2);
    REQUIRE(sequence->extensions[0]->grouped);
    REQUIRE(sequence->extensions[0]->version);
    CHECK(*sequence->extensions[0]->version == "2");
    REQUIRE(sequence->extensions[0]->items.size() == 2);
    REQUIRE(!sequence->extensions[1]->grouped);
    REQUIRE(!sequence->extensions[1]->version);
    CHECK(sequence->extensions[1]->items.size() == 1);
  }

  const cursiv::Parser& parser = *language.language.parser;

  // example1.asn / example2.asn: the corpus's shipped samples.
  {
    const std::string text = cursiv::test::readFile(CURSIV_EXAMPLE1_SAMPLE);
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(parser, text);

    const auto* modules = as<ast::Modules>(result.value);
    REQUIRE(modules != nullptr);
    REQUIRE(modules->modules.size() == 1);
    const auto* module = modules->modules[0];
    REQUIRE(module != nullptr);
    CHECK(module->name == "MyModule");
    const auto* myTypes = as<ast::TypeAssignment>(find(*module, "MyTypes"));
    REQUIRE(myTypes != nullptr);
    const auto* seq = as<ast::SequenceType>(myTypes->type);
    REQUIRE(seq != nullptr);
    CHECK(seq->kind == ast::SeqSetKind::sequence_);
    REQUIRE(seq->components.size() == 3);
    const auto* bitStr = as<ast::BitStringType>(seq->components[2]->item->type);
    REQUIRE(bitStr != nullptr);
    REQUIRE(bitStr->namedBits.size() == 2);
    CHECK(bitStr->namedBits[0]->name == "muxToken");
    CHECK(bitStr->namedBits[0]->value == "0");
    const auto* myInt = as<ast::TypeAssignment>(find(*module, "MyInt"));
    REQUIRE(myInt != nullptr);
    const auto* intType = as<ast::IntegerType>(myInt->type);
    REQUIRE(intType != nullptr);
    CHECK(intType->constraints.size() == 1);
  }

  {
    const std::string text = cursiv::test::readFile(CURSIV_EXAMPLE2_SAMPLE);
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(parser, text);

    const auto* modules = as<ast::Modules>(result.value);
    REQUIRE(modules != nullptr);
    REQUIRE(modules->modules.size() == 2);
    const auto* module2 = modules->modules[1];
    REQUIRE(module2 != nullptr);
    CHECK(module2->name == "MyModule2");
    const auto* myTypes2 = as<ast::TypeAssignment>(find(*module2, "MyTypes2"));
    REQUIRE(myTypes2 != nullptr);
    const auto* seq2 = as<ast::SequenceType>(myTypes2->type);
    REQUIRE(seq2 != nullptr);
    REQUIRE(seq2->components.size() == 4);
    const auto* bitStr2 =
        as<ast::BitStringType>(seq2->components[3]->item->type);
    REQUIRE(bitStr2 != nullptr);
    REQUIRE(bitStr2->constraints.size() == 0);
    REQUIRE(seq2->components[3]->default_ != nullptr);
    REQUIRE(as<ast::StringValue>(seq2->components[3]->default_) != nullptr);
    const auto* absentPresent = seq2->components[2]->item->type;
    const auto* refType = as<ast::ReferencedType>(absentPresent);
    REQUIRE(refType != nullptr);
    CHECK(refType->name.refText == "MyTypes");
    CHECK(refType->constraints.size() == 1);
  }

  for (const char* path :
       {CURSIV_EXAMPLE_DIR "/hdb.asn", CURSIV_EXAMPLE_DIR "/rfc2459.asn"}) {
    const std::string text = cursiv::test::readFile(path);
    REQUIRE(!text.empty());
    cursiv::test::expectCleanParse(parser, text, path);
  }

  // constructs.asn: this port's own document, covering what the two
  // shipped examples do not reach.
  {
    const std::string text = cursiv::test::readFile(CURSIV_CONSTRUCTS_SAMPLE);
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(parser, text);

    const auto* modules = as<ast::Modules>(result.value);
    REQUIRE(modules != nullptr);
    REQUIRE(modules->modules.size() == 1);
    const auto& module = *modules->modules[0];
    CHECK(module.tagDefault == ast::TagMode::automatic_);
    REQUIRE(module.extensibilityImplied);
    REQUIRE(module.exports_.size() == 2);
    REQUIRE(module.imports.size() == 1);
    REQUIRE(module.imports[0]->symbols.size() == 2);
    CHECK(module.imports[0]->moduleName == "OtherModule");

    const auto* rec = as<ast::TypeAssignment>(find(module, "Rec"));
    const auto* recSeq =
        rec != nullptr ? as<ast::SequenceType>(rec->type) : nullptr;
    REQUIRE(recSeq != nullptr);
    REQUIRE(recSeq->extensible);
    REQUIRE(recSeq->components.size() == 2);
    REQUIRE(recSeq->extensions.size() == 2);
    REQUIRE(std::get<ast::Component*>(recSeq->extensions[1]->items[0])
                ->componentsOf != nullptr);
    REQUIRE(recSeq->components[0]->optional_);
    REQUIRE(recSeq->components[1]->default_ != nullptr);

    const auto* choice1 = as<ast::TypeAssignment>(find(module, "Choice1"));
    const auto* choiceType =
        choice1 != nullptr ? as<ast::ChoiceType>(choice1->type) : nullptr;
    REQUIRE(choiceType != nullptr);
    REQUIRE(choiceType->extensible);
    REQUIRE(choiceType->alternatives.size() == 2);
    REQUIRE(choiceType->extensions.size() == 1);

    const auto* status = as<ast::TypeAssignment>(find(module, "Status"));
    const auto* enumType =
        status != nullptr ? as<ast::EnumeratedType>(status->type) : nullptr;
    REQUIRE(enumType != nullptr);
    REQUIRE(enumType->items.size() == 2);
    REQUIRE(enumType->extensible);
    REQUIRE(enumType->additionalItems.size() == 1);

    const auto* rangedInt = as<ast::TypeAssignment>(find(module, "RangedInt"));
    const auto* rangedIntType =
        rangedInt != nullptr ? as<ast::IntegerType>(rangedInt->type) : nullptr;
    const auto* rangeEl =
        rangedIntType != nullptr && rangedIntType->constraints.size() == 1
            ? as<ast::RangeElement>(
                  as<ast::ConstraintSpec>(rangedIntType->constraints[0])
                      ->spec->unions[0]
                      ->elements[0])
            : nullptr;
    REQUIRE(rangeEl != nullptr);
    REQUIRE(rangeEl->lowerExclusive);
    REQUIRE(rangeEl->upperExclusive);

    const auto* named = as<ast::TypeAssignment>(find(module, "Named"));
    const auto* namedIntType =
        named != nullptr ? as<ast::IntegerType>(named->type) : nullptr;
    REQUIRE(namedIntType != nullptr);
    REQUIRE(namedIntType->namedNumbers.size() == 2);
    CHECK(namedIntType->namedNumbers[1]->value == "-1");

    const auto* hex = as<ast::TypeAssignment>(find(module, "Hex"));
    REQUIRE(hex != nullptr);

    const auto* idExample =
        as<ast::ValueAssignment>(find(module, "id-example"));
    const auto* oid = idExample != nullptr
                          ? as<ast::ObjectIdentifierValue>(idExample->value)
                          : nullptr;
    REQUIRE(oid != nullptr);
    REQUIRE(oid->components.size() == 3);

    const auto* choiceVal = as<ast::ValueAssignment>(find(module, "choiceVal"));
    const auto* choiceValNode =
        choiceVal != nullptr ? as<ast::ChoiceValue>(choiceVal->value) : nullptr;
    REQUIRE(choiceValNode != nullptr);
    CHECK(choiceValNode->alternative == "i");

    const auto* vector =
        as<ast::ParameterizedAssignment>(find(module, "Vector"));
    REQUIRE(vector != nullptr);
    REQUIRE(vector->params.size() == 1);
    CHECK(vector->params[0]->name == "min");
    REQUIRE(vector->asType != nullptr);

    const auto* mySet = as<ast::ParameterizedAssignment>(find(module, "MySet"));
    REQUIRE(mySet != nullptr);
    REQUIRE(mySet->asValueSet != nullptr);
    REQUIRE(mySet->asValueSet->spec->unions.size() == 3);

    const auto* myClass =
        as<ast::ObjectClassAssignment>(find(module, "MY-CLASS"));
    const auto* classDefn =
        myClass != nullptr ? as<ast::ObjectClassDefn>(myClass->value) : nullptr;
    REQUIRE(classDefn != nullptr);
    REQUIRE(classDefn->fields.size() == 3);
    REQUIRE(classDefn->syntax.size() == 5);

    const auto* field = as<ast::TypeAssignment>(find(module, "Field"));
    const auto* fieldType =
        field != nullptr ? as<ast::ObjectClassFieldType>(field->type) : nullptr;
    REQUIRE(fieldType != nullptr);
    CHECK(fieldType->class_->name.refText == "MY-CLASS");
    REQUIRE(fieldType->field->path.size() == 1);
    CHECK(fieldType->field->path[0] == "Type");

    const auto* presence = as<ast::TypeAssignment>(find(module, "Presence"));
    const auto* presenceType =
        presence != nullptr ? as<ast::ReferencedType>(presence->type) : nullptr;
    const auto* presenceConstraint =
        presenceType != nullptr && presenceType->constraints.size() == 1
            ? as<ast::ConstraintSpec>(presenceType->constraints[0])
            : nullptr;
    REQUIRE(presenceConstraint != nullptr);
    REQUIRE(presenceConstraint->presences.size() == 2);
    REQUIRE(presenceConstraint->presencesExtensible);

    const auto* userConstrained =
        as<ast::TypeAssignment>(find(module, "UserConstrained"));
    const auto* ucType = userConstrained != nullptr
                             ? as<ast::IntegerType>(userConstrained->type)
                             : nullptr;
    const auto* ucConstraint =
        ucType != nullptr && ucType->constraints.size() == 1
            ? as<ast::ConstraintSpec>(ucType->constraints[0])
            : nullptr;
    REQUIRE(ucConstraint != nullptr);
    REQUIRE(ucConstraint->userDefined.size() == 1);

    const auto* content = as<ast::TypeAssignment>(find(module, "Content"));
    const auto* contentType =
        content != nullptr ? as<ast::OctetStringType>(content->type) : nullptr;
    const auto* contentConstraint =
        contentType != nullptr && contentType->constraints.size() == 1
            ? as<ast::ConstraintSpec>(contentType->constraints[0])
            : nullptr;
    REQUIRE(contentConstraint != nullptr);
    REQUIRE(contentConstraint->containingType != nullptr);

    const auto* qualified = as<ast::TypeAssignment>(find(module, "Qualified"));
    const auto* qualifiedType = qualified != nullptr
                                    ? as<ast::ReferencedType>(qualified->type)
                                    : nullptr;
    REQUIRE(qualifiedType != nullptr);
    CHECK(qualifiedType->moduleRef == "OtherModule");
    CHECK(qualifiedType->name.refText == "Foo");
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("asn_grammar_test");
}
