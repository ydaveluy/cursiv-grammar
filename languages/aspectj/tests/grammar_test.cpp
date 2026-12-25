// The grammar itself: every coverage document parses clean, and the tree
// holds what it declares. There is no upstream corpus for this language,
// so every document here is this port's own.

#include <string>

#include "aspectj/CoreServices.hpp"
#include "aspectj/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"

namespace {

namespace ast = aspectj::ast;

const char* const kDocuments[] = {
    CURSIV_TEST_DIR "/aspects.aj",
    CURSIV_TEST_DIR "/advice.aj",
    CURSIV_TEST_DIR "/pointcuts.aj",
    CURSIV_TEST_DIR "/itds.aj",
    CURSIV_TEST_DIR "/annotation_style.aj",
    CURSIV_EXAMPLE_DIR "/AbstractTransactionAspect.aj",
};

template <class T>
const T* as(const cursiv::AstNode* node) {
  if (node == nullptr || node->type != &cursiv::kAstTypeTag<T>) return nullptr;
  return static_cast<const T*>(node);
}

void the_examples_parse() {
  const auto language =
      cursiv::createLanguage<aspectj::AspectjCoreServices,
                             aspectj::AspectjSharedCoreServices,
                             aspectj::install_core_module>();

  // Java conditional expressions also admit an unparenthesized lambda
  // after the colon (JLS 21, 15.25).
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser,
        "class A { UnaryOperator<Integer> choose(boolean flag) { "
        "return flag ? x -> x + 1 : x -> x - 1; } }");

    const ast::TernaryExpr* conditional = nullptr;
    for (const auto* node : result.nodes())
      if (const auto* c = as<ast::TernaryExpr>(node)) conditional = c;
    REQUIRE(conditional != nullptr);
    REQUIRE(as<ast::LambdaExpr>(conditional->thenValue) != nullptr);
    CHECK(as<ast::LambdaExpr>(conditional->elseValue) != nullptr);
  }

  // The native ModifiersPattern accepts Java modifiers, including these
  // four absent from the former copied keyword subset.
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser,
        "aspect A { "
        "pointcut a(): execution(abstract * *(..)); "
        "pointcut b(): execution(native * *(..)); "
        "pointcut c(): execution(strictfp * *(..)); "
        "pointcut d(): get(!volatile * *); }");

    bool abstract = false, native = false, strictfp = false, volatile_ = false;
    for (const auto* node : result.nodes())
      if (const auto* modifier = as<ast::ModifierPatternClause>(node)) {
        abstract |= modifier->modifier == "abstract" && !modifier->negated;
        native |= modifier->modifier == "native" && !modifier->negated;
        strictfp |= modifier->modifier == "strictfp" && !modifier->negated;
        volatile_ |= modifier->modifier == "volatile" && modifier->negated;
      }
    REQUIRE(abstract);
    REQUIRE(native);
    REQUIRE(strictfp);
    CHECK(volatile_);
  }

  // Regression: inspect the semantic payload, not only clean acceptance.
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser,
        "class A { int[][] x = new int[1][]; int[][][] y = new int[1][][]; }");

    bool two = false, three = false;
    for (const auto* node : result.nodes())
      if (const auto* value =
              cursiv::ast_cast<aspectj::ast::NewArrayExpr>(node)) {
        if (value->dimensions.size() >= 2 && value->dimensions[0]->value &&
            !value->dimensions[1]->value) {
          two |= value->dimensions.size() == 2;
          three |=
              value->dimensions.size() == 3 && !value->dimensions[2]->value;
        }
      }
    REQUIRE(two);
    CHECK(three);
  }

  for (const char* const path : kDocuments) {
    const std::string text = cursiv::test::readFile(path);
    REQUIRE(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto* const root = result.valueAs<ast::CompilationUnit>();
    CHECK(root != nullptr);
  }

  // -- aspects.aj: aspect declarations, per-clauses, nested pointcuts ----
  {
    const std::string text =
        cursiv::test::readFile(CURSIV_TEST_DIR "/aspects.aj");
    const cursiv::ParseResult result =
        language.language.parser->parse(text, cursiv::kNoCancel);
    const auto& unit = *result.valueAs<ast::CompilationUnit>();
    REQUIRE(unit.types.size() == 9);

    const auto* const logging = as<ast::AspectDecl>(unit.types[0]);
    REQUIRE(logging != nullptr);
    CHECK(logging->name == "LoggingAspect");
    REQUIRE(!logging->privileged);
    const ast::PointcutDecl* concrete = nullptr;
    const ast::PointcutDecl* abstract = nullptr;
    for (const ast::Item* const member : logging->members) {
      const auto* const pc = as<ast::PointcutDecl>(member);
      if (pc == nullptr) continue;
      if (pc->name == "abstractPointcut") abstract = pc;
      if (pc->name == "namedCall") concrete = pc;
    }
    REQUIRE(abstract != nullptr);
    REQUIRE(abstract->body == nullptr);
    REQUIRE(concrete != nullptr);
    REQUIRE(concrete->body != nullptr);
    REQUIRE(concrete->body->type == &cursiv::kAstTypeTag<ast::BinaryPointcut>);
    const auto& composed =
        *static_cast<const ast::BinaryPointcut*>(concrete->body);
    CHECK(composed.op == "&&");

    const auto* const internal = as<ast::AspectDecl>(unit.types[1]);
    REQUIRE(internal != nullptr);
    REQUIRE(internal->privileged);
    REQUIRE(internal->superclass != nullptr);
    REQUIRE(internal->interfaces.size() == 1);

    const auto* const singleton = as<ast::AspectDecl>(unit.types[2]);
    REQUIRE(singleton != nullptr);
    REQUIRE(singleton->perClause != nullptr);
    REQUIRE(singleton->perClause->type ==
            &cursiv::kAstTypeTag<ast::IssingletonClause>);

    const auto* const target = as<ast::AspectDecl>(unit.types[3]);
    REQUIRE(target != nullptr);
    REQUIRE(as<ast::PerTargetClause>(target->perClause) != nullptr);

    const auto* const thisAspect = as<ast::AspectDecl>(unit.types[4]);
    REQUIRE(thisAspect != nullptr);
    REQUIRE(as<ast::PerThisClause>(thisAspect->perClause) != nullptr);

    const auto* const flow = as<ast::AspectDecl>(unit.types[5]);
    REQUIRE(flow != nullptr);
    REQUIRE(as<ast::PerCflowClause>(flow->perClause) != nullptr);

    const auto* const flowBelow = as<ast::AspectDecl>(unit.types[6]);
    REQUIRE(flowBelow != nullptr);
    REQUIRE(as<ast::PerCflowBelowClause>(flowBelow->perClause) != nullptr);

    const auto* const withinType = as<ast::AspectDecl>(unit.types[7]);
    // `com.example..*` has no `Holder`: WithinTypeAspect is the 8th type,
    // `Holder` (the nested-aspect host) was folded into the count above --
    // recount defensively instead of assuming position.
    bool sawWithinType = false;
    bool sawHolder = false;
    for (const ast::TypeDecl* const type : unit.types) {
      if (const auto* const a = as<ast::AspectDecl>(type);
          a != nullptr && a->name == "WithinTypeAspect") {
        sawWithinType = true;
        REQUIRE(as<ast::PerTypeWithinClause>(a->perClause) != nullptr);
      }
      if (const auto* const c = as<ast::ClassDecl>(type);
          c != nullptr && c->name == "Holder") {
        sawHolder = true;
        const ast::AspectDecl* nested = nullptr;
        for (const ast::Item* const member : c->members) {
          if (const auto* const a = as<ast::AspectDecl>(member); a != nullptr)
            nested = a;
        }
        REQUIRE(nested != nullptr);
        CHECK(nested->name == "NestedAspect");
        bool sawStatic = false;
        for (const std::string_view m : nested->modifiers)
          if (m == "static") sawStatic = true;
        REQUIRE(sawStatic);
      }
    }
    REQUIRE(sawWithinType);
    REQUIRE(sawHolder);
    (void)withinType;
  }

  // Annotations stand before advice, on either side of `strictfp`.
  {
    const auto parsed = cursiv::test::expectCleanParse(
        *language.language.parser,
        "aspect A { @Deprecated before() : p() { } "
        "@X(\"a\") strictfp @Y after() returning : p() { } }");
    const auto* const unit = parsed.valueAs<ast::CompilationUnit>();
    const auto* const aspect = as<ast::AspectDecl>(unit->types[0]);
    REQUIRE(aspect != nullptr && aspect->members.size() == 2);
    const auto* const first = as<ast::Advice>(aspect->members[0]);
    const auto* const second = as<ast::Advice>(aspect->members[1]);
    REQUIRE(first != nullptr && second != nullptr);
    CHECK(first->annotations.size() == 1 && !first->strictfp_);
    CHECK(second->annotations.size() == 2 && second->strictfp_);
  }

  // -- advice.aj: before/after/around, returning/throwing, strictfp ----
  {
    const std::string text =
        cursiv::test::readFile(CURSIV_TEST_DIR "/advice.aj");
    const cursiv::ParseResult result =
        language.language.parser->parse(text, cursiv::kNoCancel);
    const auto& unit = *result.valueAs<ast::CompilationUnit>();
    const auto* const aspect = as<ast::AspectDecl>(unit.types[0]);
    REQUIRE(aspect != nullptr);

    int beforeCount = 0, afterCount = 0, aroundCount = 0;
    int returningCount = 0, throwingCount = 0, strictfpCount = 0,
        throwsCount = 0;
    bool sawBoundReturning = false, sawBoundThrowing = false,
         sawVoidAround = false, sawTypedAround = false;
    for (const ast::Item* const member : aspect->members) {
      const auto* const advice = as<ast::Advice>(member);
      REQUIRE(advice != nullptr);
      if (advice->kind == "before") ++beforeCount;
      if (advice->kind == "after") ++afterCount;
      if (advice->kind == "around") ++aroundCount;
      if (advice->returning) {
        ++returningCount;
        if (advice->boundParam != nullptr) sawBoundReturning = true;
      }
      if (advice->throwing) {
        ++throwingCount;
        if (advice->boundParam != nullptr) sawBoundThrowing = true;
      }
      if (advice->strictfp_) ++strictfpCount;
      if (!advice->throwsList.empty()) ++throwsCount;
      if (advice->kind == "around" && advice->returnType == nullptr)
        sawVoidAround = true;
      if (advice->kind == "around" && advice->returnType != nullptr)
        sawTypedAround = true;
      REQUIRE(advice->pointcut != nullptr);
      CHECK(advice->body != nullptr);
    }
    CHECK(beforeCount == 4);
    CHECK(afterCount == 5);
    CHECK(aroundCount == 2);
    CHECK(returningCount == 2);
    REQUIRE(sawBoundReturning);
    CHECK(throwingCount == 2);
    REQUIRE(sawBoundThrowing);
    CHECK(strictfpCount == 1);
    CHECK(throwsCount == 1);
    REQUIRE(sawVoidAround);
    CHECK(sawTypedAround);
  }

  // -- pointcuts.aj: every primitive designator reaches its own node ----
  {
    const std::string text =
        cursiv::test::readFile(CURSIV_TEST_DIR "/pointcuts.aj");
    const cursiv::ParseResult result =
        language.language.parser->parse(text, cursiv::kNoCancel);
    const auto& unit = *result.valueAs<ast::CompilationUnit>();
    const auto* const aspect = as<ast::AspectDecl>(unit.types[0]);
    REQUIRE(aspect != nullptr);

    std::size_t count = 0;
    for (const ast::Item* const member : aspect->members) {
      const auto* const pc = as<ast::PointcutDecl>(member);
      REQUIRE(pc != nullptr);
      REQUIRE(pc->body != nullptr);
      ++count;
    }
    REQUIRE(count == 48);

    // Spot-check a handful of the primitive kinds and their shapes.
    const ast::PointcutDecl* callMethod = nullptr;
    const ast::PointcutDecl* callCtor = nullptr;
    const ast::PointcutDecl* fieldSet = nullptr;
    const ast::PointcutDecl* handled = nullptr;
    const ast::PointcutDecl* ifBare = nullptr;
    const ast::PointcutDecl* annArgs = nullptr;
    const ast::PointcutDecl* refQualified = nullptr;
    for (const ast::Item* const member : aspect->members) {
      const auto& pc = *as<ast::PointcutDecl>(member);
      if (pc.name == "callMethod") callMethod = &pc;
      if (pc.name == "callCtor") callCtor = &pc;
      if (pc.name == "fieldSet") fieldSet = &pc;
      if (pc.name == "handled") handled = &pc;
      if (pc.name == "ifBare") ifBare = &pc;
      if (pc.name == "annArgs") annArgs = &pc;
      if (pc.name == "refQualified") refQualified = &pc;
    }

    const auto* const call = as<ast::SignaturePointcut>(callMethod->body);
    REQUIRE(call != nullptr);
    CHECK(call->kind == "call");
    REQUIRE(call->method != nullptr);
    CHECK(call->method->name == "bar");
    REQUIRE(call->method->params.size() == 2);

    const auto* const ctor = as<ast::SignaturePointcut>(callCtor->body);
    REQUIRE(ctor != nullptr);
    REQUIRE(ctor->ctor != nullptr);
    REQUIRE(ctor->method == nullptr);

    const auto* const set = as<ast::FieldPointcut>(fieldSet->body);
    REQUIRE(set != nullptr);
    CHECK(set->kind == "set");
    REQUIRE(set->pattern != nullptr);
    REQUIRE(set->pattern->modifiers.size() == 1);
    REQUIRE(set->pattern->modifiers[0]->negated);
    CHECK(set->pattern->modifiers[0]->modifier == "public");

    const auto* const handlerPc = as<ast::TypePatternPointcut>(handled->body);
    REQUIRE(handlerPc != nullptr);
    CHECK(handlerPc->kind == "handler");
    const auto* const handlerType =
        as<ast::SimpleTypePattern>(handlerPc->pattern);
    REQUIRE(handlerType != nullptr);
    REQUIRE(handlerType->plus);

    const auto* const ifPc = as<ast::IfPointcut>(ifBare->body);
    REQUIRE(ifPc != nullptr);
    REQUIRE(ifPc->condition == nullptr);

    const auto* const annArgsPc =
        as<ast::AnnotationArgsPointcut>(annArgs->body);
    REQUIRE(annArgsPc != nullptr);
    REQUIRE(annArgsPc->args.size() == 3);
    CHECK(annArgsPc->args[1]->wildcard == "*");
    CHECK(annArgsPc->args[2]->wildcard == "..");

    const auto* const ref = as<ast::ReferencePointcut>(refQualified->body);
    REQUIRE(ref != nullptr);
    REQUIRE(ref->qualifier != nullptr);
    CHECK(ref->name == "callMethod");
  }

  // -- itds.aj: inter-type declarations and declare forms ----
  {
    const std::string text = cursiv::test::readFile(CURSIV_TEST_DIR "/itds.aj");
    const cursiv::ParseResult result =
        language.language.parser->parse(text, cursiv::kNoCancel);
    const auto& unit = *result.valueAs<ast::CompilationUnit>();
    const auto* const aspect = as<ast::AspectDecl>(unit.types[0]);
    REQUIRE(aspect != nullptr);

    int methodCount = 0, ctorCount = 0, fieldCount = 0;
    int parentsCount = 0, msgCount = 0, softCount = 0, precCount = 0,
        annCount = 0;
    bool sawAbstractMethod = false, sawFieldInit = false,
         sawFieldNoInit = false;
    bool sawExtends = false, sawImplements = false, sawWarning = false,
         sawError = false;
    for (const ast::Item* const member : aspect->members) {
      if (const auto* const m = as<ast::InterTypeMethodDecl>(member);
          m != nullptr) {
        ++methodCount;
        if (m->body == nullptr) sawAbstractMethod = true;
      }
      if (as<ast::InterTypeConstructorDecl>(member) != nullptr) ++ctorCount;
      if (const auto* const f = as<ast::InterTypeFieldDecl>(member);
          f != nullptr) {
        ++fieldCount;
        if (f->init != nullptr) sawFieldInit = true;
        if (f->init == nullptr) sawFieldNoInit = true;
      }
      if (const auto* const p = as<ast::DeclareParents>(member); p != nullptr) {
        ++parentsCount;
        if (p->isImplements) {
          sawImplements = true;
          REQUIRE(p->implementsTypes.size() == 2);
        } else {
          sawExtends = true;
          REQUIRE(p->extendsType != nullptr);
        }
      }
      if (const auto* const msg = as<ast::DeclareMessage>(member);
          msg != nullptr) {
        ++msgCount;
        if (msg->isError)
          sawError = true;
        else
          sawWarning = true;
        REQUIRE(!msg->message.empty());
      }
      if (as<ast::DeclareSoft>(member) != nullptr) ++softCount;
      if (const auto* const prec = as<ast::DeclarePrecedence>(member);
          prec != nullptr) {
        ++precCount;
        REQUIRE(prec->order.size() == 3);
      }
      if (const auto* const decAnn = as<ast::DeclareAnnotation>(member);
          decAnn != nullptr) {
        ++annCount;
        REQUIRE(decAnn->annotation != nullptr);
        REQUIRE(decAnn->kind != "type" || decAnn->typePattern != nullptr);
        REQUIRE(decAnn->kind != "method" || decAnn->methodPattern != nullptr);
        REQUIRE(decAnn->kind != "constructor" ||
                decAnn->constructorPattern != nullptr);
        REQUIRE(decAnn->kind != "field" || decAnn->fieldPattern != nullptr);
      }
    }
    CHECK(methodCount == 3);
    REQUIRE(sawAbstractMethod);
    CHECK(ctorCount == 1);
    CHECK(fieldCount == 2);
    REQUIRE(sawFieldInit);
    REQUIRE(sawFieldNoInit);
    CHECK(parentsCount == 2);
    REQUIRE(sawExtends);
    REQUIRE(sawImplements);
    CHECK(msgCount == 2);
    REQUIRE(sawWarning);
    REQUIRE(sawError);
    CHECK(softCount == 1);
    CHECK(precCount == 1);
    CHECK(annCount == 4);
  }

  // -- annotation_style.aj: @Aspect and the annotation-embedded forms ----
  {
    const std::string text =
        cursiv::test::readFile(CURSIV_TEST_DIR "/annotation_style.aj");
    const cursiv::ParseResult result =
        language.language.parser->parse(text, cursiv::kNoCancel);
    const auto& unit = *result.valueAs<ast::CompilationUnit>();

    const auto* const logging = as<ast::ClassDecl>(unit.types[0]);
    REQUIRE(logging != nullptr);
    CHECK(logging->name == "LoggingAspect");
    bool sawAspectAnn = false;
    for (const ast::Annotation* const a : logging->annotations)
      if (as<ast::AspectAnnotation>(a) != nullptr) sawAspectAnn = true;
    REQUIRE(sawAspectAnn);

    int advicePointcutKinds = 0, pointcutAnnCount = 0;
    bool sawBoundAfterReturning = false, sawEmptyPointcut = false;
    bool sawError = false;
    auto scan = [&](const auto& annotations) {
      for (const ast::Annotation* const a : annotations) {
        if (const auto* const adv = as<ast::AdvicePointcutAnnotation>(a);
            adv != nullptr) {
          ++advicePointcutKinds;
          if (adv->pointcut == nullptr) sawError = true;
        }
        if (const auto* const ret = as<ast::AfterReturningAnnotation>(a);
            ret != nullptr) {
          if (!ret->returning.empty()) sawBoundAfterReturning = true;
        }
        if (const auto* const pc = as<ast::PointcutAnnotation>(a);
            pc != nullptr) {
          ++pointcutAnnCount;
          if (pc->pointcut == nullptr) sawEmptyPointcut = true;
        }
        if (const auto* const dp = as<ast::DeclareParentsAnnotation>(a);
            dp != nullptr) {
          if (dp->pattern == nullptr) sawError = true;
        }
        if (const auto* const dm = as<ast::DeclareMixinAnnotation>(a);
            dm != nullptr) {
          if (dm->interfaces.size() != 1) sawError = true;
        }
        if (const auto* const dpr = as<ast::DeclarePrecedenceAnnotation>(a);
            dpr != nullptr) {
          if (dpr->order.size() != 3) sawError = true;
        }
      }
    };
    for (const ast::Item* const member : logging->members) {
      if (const auto* const field = as<ast::FieldDecl>(member);
          field != nullptr)
        scan(field->annotations);
      if (const auto* const method = as<ast::MethodDecl>(member);
          method != nullptr)
        scan(method->annotations);
    }
    REQUIRE(!sawError);
    // Before/After/AfterThrowing/Around/DeclareError/DeclareWarning = 6;
    // AfterReturning is its own AfterReturningAnnotation, not counted here.
    CHECK(advicePointcutKinds == 6);
    REQUIRE(sawBoundAfterReturning);
    CHECK(pointcutAnnCount == 2);
    REQUIRE(sawEmptyPointcut);

    const auto* const perThis = as<ast::ClassDecl>(unit.types[1]);
    REQUIRE(perThis != nullptr);
    bool sawAspectWithClause = false;
    for (const ast::Annotation* const a : perThis->annotations) {
      if (const auto* const aa = as<ast::AspectAnnotation>(a);
          aa != nullptr && aa->perClause != nullptr)
        sawAspectWithClause = true;
    }
    CHECK(sawAspectWithClause);
  }

  // A space ends a name in a signature: what touches is one pattern. The
  // word of a primitive pointcut names another one only after a dot.
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser,
        "aspect A { pointcut p(): call(* a..*b.c*d(..)) && !q.call() &&"
        " within(a...) && get(* *+) && call(a+. new()); }");

    const ast::MethodPattern* method = nullptr;
    const ast::ReferencePointcut* reference = nullptr;
    const ast::TypePatternPointcut* within = nullptr;
    const ast::FieldPattern* field = nullptr;
    for (const auto* node : result.nodes()) {
      if (const auto* m = as<ast::MethodPattern>(node)) method = m;
      if (const auto* r = as<ast::ReferencePointcut>(node)) reference = r;
      if (const auto* t = as<ast::TypePatternPointcut>(node)) within = t;
      if (const auto* f = as<ast::FieldPattern>(node)) field = f;
    }
    REQUIRE(method != nullptr);
    const auto* const returned = as<ast::SimpleTypePattern>(method->returnType);
    const auto* const declaring =
        as<ast::SimpleTypePattern>(method->declaringType);
    REQUIRE(returned != nullptr);
    CHECK(returned->name == "*");
    REQUIRE(declaring != nullptr);
    CHECK(declaring->name == "a..*b");
    CHECK(method->name == "c*d");
    REQUIRE(reference != nullptr);
    CHECK(reference->name == "call");
    REQUIRE(within != nullptr);
    const auto* const array = as<ast::SimpleTypePattern>(within->pattern);
    REQUIRE(array != nullptr);
    CHECK(array->name == "a");
    CHECK(array->varargs);
    REQUIRE(field != nullptr);
    CHECK(field->name == "*");
  }
  for (const std::string_view source :
       {"aspect A { pointcut p(): call(* a. b()); }",
        "aspect A { pointcut p(): call(* a b.c()); }",
        "aspect A { pointcut p(): call(*int()); }",
        "aspect A { pointcut p(): call(*b.a()); }",
        "aspect A { pointcut p(): get(* a.*+); }",
        "aspect A { pointcut p(): get(* * a.b); }",
        "aspect A { pointcut p(): call(); }",
        "@interface A { pointcut p(): call(* b()); }"}) {
    const auto result =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }

  // Modifiers and annotations, in any order, then the member they belong to.
  {
    const auto result = cursiv::test::expectCleanParse(
        *language.language.parser,
        "class C { public @B static int a = f(1); C() { this(2); } }"
        "record R(int a) { @B public R {} }"
        "aspect A { private void C.g() {} @B protected pointcut p(); }");

    int fields = 0, methods = 0, pointcuts = 0, compact = 0;
    int named = 0, self = 0;
    for (const auto* node : result.nodes()) {
      if (const auto* field = as<ast::FieldDecl>(node)) {
        ++fields;
        REQUIRE(field->modifiers.size() == 2);
        CHECK(field->modifiers[0] == "public");
        CHECK(field->modifiers[1] == "static");
        CHECK(field->annotations.size() == 1);
      }
      if (const auto* method = as<ast::InterTypeMethodDecl>(node)) {
        ++methods;
        REQUIRE(method->modifiers.size() == 1);
        CHECK(method->modifiers[0] == "private");
      }
      if (const auto* pointcut = as<ast::PointcutDecl>(node)) {
        ++pointcuts;
        REQUIRE(pointcut->modifiers.size() == 1);
        CHECK(pointcut->modifiers[0] == "protected");
        CHECK(pointcut->annotations.size() == 1);
      }
      if (const auto* made = as<ast::CompactConstructorDecl>(node)) {
        ++compact;
        CHECK(made->annotations.size() == 1);
        CHECK(made->modifiers.size() == 1);
      }
      if (const auto* call = as<ast::CallExpr>(node)) {
        CHECK(call->args.size() == 1);
        named += as<ast::Ident>(call->callee) != nullptr;
        self += as<ast::ThisExpr>(call->callee) != nullptr;
      }
    }
    CHECK(fields == 1);
    CHECK(methods == 1);
    CHECK(pointcuts == 1);
    CHECK(compact == 1);
    CHECK(named == 1);
    CHECK(self == 1);
  }

  for (const std::string_view modifiers :
       {"static transitive", "transitive static"}) {
    const std::string source =
        "module m { requires " + std::string(modifiers) + " dependency; }";
    const auto parsed =
        cursiv::test::expectCleanParse(*language.language.parser, source);
    const aspectj::ast::RequiresDirective* requirement = nullptr;
    for (const auto* node : parsed.nodes()) {
      if (const auto* directive =
              cursiv::ast_cast<aspectj::ast::RequiresDirective>(node))
        requirement = directive;
    }

    REQUIRE(requirement);
    REQUIRE(requirement->modifiers.size() == 2);
    CHECK(requirement->module_ == "dependency");
    CHECK(requirement->modifiers[0] ==
          modifiers.substr(0, modifiers.find(' ')));
    CHECK(requirement->modifiers[1] ==
          modifiers.substr(modifiers.find(' ') + 1));
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("aspectj_grammar_test");
}
