// The provn language: its AST. PROV-N is a flat log of typed statements
// (entity, activity, wasGeneratedBy, ...) plus namespace prefixes and
// bundles; Expression and Literal are empty bases so each kind's vector
// stays homogeneous through a base pointer.
#pragma once

#include "cursiv/syntax-tree/AstNode.hpp"

namespace provn::ast {

struct PrefixDecl : cursiv::Extends<cursiv::AstNode> {
  string name;  // `ex:`, colon included
  string iri;
};

// `ex:e1`, `e1` or `ex:`.
struct Name : cursiv::Extends<cursiv::AstNode> {
  reference<PrefixDecl> prefix;  // unset without a colon
  string_view local;             // empty for `ex:`
};

struct Literal : cursiv::Extends<cursiv::AstNode> {};

// A quoted value tagged with its own type name after '%%'.
struct TypedLiteral : cursiv::Extends<Literal> {
  string text;
  Name* datatype = nullptr;
};

struct StringLiteral : cursiv::Extends<Literal> {
  string text;
  optional<string_view> lang;
};

struct IntLiteral : cursiv::Extends<Literal> {
  string_view value;  // exact unbounded integer spelling
};

// 'prefix:local' -- the convenience form of a qualified name as a value.
struct QualifiedNameLiteral : cursiv::Extends<Literal> {
  Name* value = nullptr;
};

struct AttributeValuePair : cursiv::Extends<cursiv::AstNode> {
  Name* attribute = nullptr;
  Literal* value = nullptr;
};

struct Expression : cursiv::Extends<cursiv::AstNode> {};

struct EntityExpr : cursiv::Extends<Expression> {
  Name* entity = nullptr;
  vector<AttributeValuePair*> attributes;
};

struct ActivityExpr : cursiv::Extends<Expression> {
  Name* activity = nullptr;
  optional<string_view> startTime;
  optional<string_view> endTime;
  vector<AttributeValuePair*> attributes;
};

struct GenerationExpr : cursiv::Extends<Expression> {
  Name* id = nullptr;
  Name* entity = nullptr;
  Name* activity = nullptr;
  optional<string_view> time;
  vector<AttributeValuePair*> attributes;
};

struct UsageExpr : cursiv::Extends<Expression> {
  Name* id = nullptr;
  Name* activity = nullptr;
  Name* entity = nullptr;
  optional<string_view> time;
  vector<AttributeValuePair*> attributes;
};

struct StartExpr : cursiv::Extends<Expression> {
  Name* id = nullptr;
  Name* activity = nullptr;
  Name* trigger = nullptr;
  Name* starter = nullptr;
  optional<string_view> time;
  vector<AttributeValuePair*> attributes;
};

struct EndExpr : cursiv::Extends<Expression> {
  Name* id = nullptr;
  Name* activity = nullptr;
  Name* trigger = nullptr;
  Name* ender = nullptr;
  optional<string_view> time;
  vector<AttributeValuePair*> attributes;
};

struct InvalidationExpr : cursiv::Extends<Expression> {
  Name* id = nullptr;
  Name* entity = nullptr;
  Name* activity = nullptr;
  optional<string_view> time;
  vector<AttributeValuePair*> attributes;
};

struct CommunicationExpr : cursiv::Extends<Expression> {
  Name* id = nullptr;
  Name* informed = nullptr;
  Name* informant = nullptr;
  vector<AttributeValuePair*> attributes;
};

struct AgentExpr : cursiv::Extends<Expression> {
  Name* agent = nullptr;
  vector<AttributeValuePair*> attributes;
};

struct AssociationExpr : cursiv::Extends<Expression> {
  Name* id = nullptr;
  Name* activity = nullptr;
  Name* agent = nullptr;
  Name* plan = nullptr;
  vector<AttributeValuePair*> attributes;
};

struct AttributionExpr : cursiv::Extends<Expression> {
  Name* id = nullptr;
  Name* entity = nullptr;
  Name* agent = nullptr;
  vector<AttributeValuePair*> attributes;
};

struct DelegationExpr : cursiv::Extends<Expression> {
  Name* id = nullptr;
  Name* delegate = nullptr;
  Name* responsible = nullptr;
  Name* activity = nullptr;
  vector<AttributeValuePair*> attributes;
};

struct DerivationExpr : cursiv::Extends<Expression> {
  Name* id = nullptr;
  Name* generatedEntity = nullptr;
  Name* usedEntity = nullptr;
  Name* activity = nullptr;
  Name* generation = nullptr;
  Name* usage = nullptr;
  vector<AttributeValuePair*> attributes;
};

struct InfluenceExpr : cursiv::Extends<Expression> {
  Name* id = nullptr;
  Name* influencee = nullptr;
  Name* influencer = nullptr;
  vector<AttributeValuePair*> attributes;
};

struct AlternateExpr : cursiv::Extends<Expression> {
  Name* entity1 = nullptr;
  Name* entity2 = nullptr;
};

struct SpecializationExpr : cursiv::Extends<Expression> {
  Name* specificEntity = nullptr;
  Name* generalEntity = nullptr;
};

struct MembershipExpr : cursiv::Extends<Expression> {
  Name* collection = nullptr;
  Name* member = nullptr;
};

struct ExtArg : cursiv::Extends<cursiv::AstNode> {};

struct ExtArgIdentifier : cursiv::Extends<ExtArg> {
  Name* value = nullptr;  // null when written as the '-' marker
};

struct ExtArgLiteral : cursiv::Extends<ExtArg> {
  Literal* value = nullptr;
};

struct ExtArgTime : cursiv::Extends<ExtArg> {
  string_view value;
};

struct ExtArgExpression : cursiv::Extends<ExtArg> {
  Expression* value = nullptr;
};

// '{' args '}' or '(' args ')' -- the two spellings the grammar allows,
// told apart by `braces`.
struct ExtArgTuple : cursiv::Extends<ExtArg> {
  vector<ExtArg*> items;
  boolean braces;
};

// A relation named by a qualified name instead of a fixed keyword -- PROV-N's
// escape hatch for a domain's own relation kinds.
struct ExtensibilityExpr : cursiv::Extends<Expression> {
  Name* relation = nullptr;
  Name* id = nullptr;
  vector<ExtArg*> args;
  vector<AttributeValuePair*> attributes;
};

struct Bundle : cursiv::Extends<cursiv::AstNode> {
  Name* identifier = nullptr;
  optional<string> defaultNamespace;
  vector<PrefixDecl*> prefixes;
  vector<Expression*> expressions;
};

struct Document : cursiv::Extends<cursiv::AstNode> {
  optional<string> defaultNamespace;
  vector<PrefixDecl*> prefixes;
  vector<Expression*> expressions;
  vector<Bundle*> bundles;
};

}  // namespace provn::ast
