#pragma once
struct Case {
  const char* name;
  const char* source;
  const char* expected;
  const char* errors;
};
inline constexpr Case cases[] = {
    {"original-example",
     "// comment\ncc_binary {\n    name: \"example1\",\n    srcs: [\n        "
     "\"example1.c\",\n        \"example2.c\",\n    ],\n    cflags: "
     "[\"-Wall\"],\n}\n\nfoo = \"bar\"\n\n/*\n * comments\n * comments\n "
     "*/\ncc_library {\n    name: \"example2\",\n    enable: select((arch(), "
     "os()), {\n\t\t(any @ bar, default): true,\n\t}),\n\tfoobar: {\n\t    "
     "value: foo + \"bar\",\n\t},\n}\n",
     "[{\"module\":\"cc_binary\",\"properties\":[{\"name\":\"name\",\"value\":{"
     "\"terms\":[{\"string\":\"6578616d706c6531\"}]}},{\"name\":\"srcs\","
     "\"value\":{\"terms\":[{\"list\":[{\"terms\":[{\"string\":"
     "\"6578616d706c65312e63\"}]},{\"terms\":[{\"string\":"
     "\"6578616d706c65322e63\"}]}]}]}},{\"name\":\"cflags\",\"value\":{"
     "\"terms\":[{\"list\":[{\"terms\":[{\"string\":\"2d57616c6c\"}]}]}]}}]},{"
     "\"append\":false,\"assignment\":\"foo\",\"value\":{\"terms\":[{"
     "\"string\":\"626172\"}]}},{\"module\":\"cc_library\",\"properties\":[{"
     "\"name\":\"name\",\"value\":{\"terms\":[{\"string\":\"6578616d706c6532\"}"
     "]}},{\"name\":\"enable\",\"value\":{\"terms\":[{\"select\":{\"cases\":[{"
     "\"patterns\":[{\"any\":\"bar\"},{\"default\":true}],\"value\":{\"terms\":"
     "[true]}}],\"conditions\":[{\"args\":[],\"function\":\"arch\"},{\"args\":["
     "],\"function\":\"os\"}]}}]}},{\"name\":\"foobar\",\"value\":{\"terms\":[{"
     "\"map\":[{\"name\":\"value\",\"value\":{\"terms\":[{\"variable\":\"foo\"}"
     ",{\"string\":\"626172\"}]}}]}]}}]}]",
     ""},
    {"original-features-invalid",
     "// Constructs example1.bp does not exercise: `+=`, a module in `(...)` "
     "form,\n// a negative integer, an escaped quote, a bare (unparenthesized) "
     "select\n// condition, and a select case whose value is "
     "`unset`.\nextra_flags = [\"-Wall\"]\nextra_flags += "
     "[\"-Wextra\"]\n\ncount = -5\n\nquoted = \"she said "
     "\\\"hi\\\"\"\n\ncc_defaults(\n    name: \"base_defaults\",\n    cflags: "
     "extra_flags,\n)\n\ncc_binary {\n    name: \"tool\",\n    srcs: "
     "[\"main.c\"],\n    count: count,\n    enable: "
     "select(product_variable(\"debug\"), {\n        true: true,\n        "
     "default: unset,\n    }),\n}\n",
     nullptr, "blueprint.property-separator,blueprint.property-separator"},
    {"features-corrected",
     "// Constructs example1.bp does not exercise: `+=`, a module in `(...)` "
     "form,\n// a negative integer, an escaped quote, a bare (unparenthesized) "
     "select\n// condition, and a select case whose value is "
     "`unset`.\nextra_flags = [\"-Wall\"]\nextra_flags += "
     "[\"-Wextra\"]\n\ncount = -5\n\nquoted = \"she said "
     "\\\"hi\\\"\"\n\ncc_defaults(\n    name = \"base_defaults\",\n    cflags "
     "= extra_flags,\n)\n\ncc_binary {\n    name: \"tool\",\n    srcs: "
     "[\"main.c\"],\n    count: count,\n    enable: "
     "select(product_variable(\"debug\"), {\n        true: true,\n        "
     "default: unset,\n    }),\n}\n",
     "[{\"append\":false,\"assignment\":\"extra_flags\",\"value\":{\"terms\":[{"
     "\"list\":[{\"terms\":[{\"string\":\"2d57616c6c\"}]}]}]}},{\"append\":"
     "true,\"assignment\":\"extra_flags\",\"value\":{\"terms\":[{\"list\":[{"
     "\"terms\":[{\"string\":\"2d576578747261\"}]}]}]}},{\"append\":false,"
     "\"assignment\":\"count\",\"value\":{\"terms\":[{\"integer\":\"-5\"}]}},{"
     "\"append\":false,\"assignment\":\"quoted\",\"value\":{\"terms\":[{"
     "\"string\":\"73686520736169642022686922\"}]}},{\"module\":\"cc_"
     "defaults\",\"properties\":[{\"name\":\"name\",\"value\":{\"terms\":[{"
     "\"string\":\"626173655f64656661756c7473\"}]}},{\"name\":\"cflags\","
     "\"value\":{\"terms\":[{\"variable\":\"extra_flags\"}]}}]},{\"module\":"
     "\"cc_binary\",\"properties\":[{\"name\":\"name\",\"value\":{\"terms\":[{"
     "\"string\":\"746f6f6c\"}]}},{\"name\":\"srcs\",\"value\":{\"terms\":[{"
     "\"list\":[{\"terms\":[{\"string\":\"6d61696e2e63\"}]}]}]}},{\"name\":"
     "\"count\",\"value\":{\"terms\":[{\"variable\":\"count\"}]}},{\"name\":"
     "\"enable\",\"value\":{\"terms\":[{\"select\":{\"cases\":[{\"patterns\":["
     "true],\"value\":{\"terms\":[true]}},{\"patterns\":[{\"default\":true}],"
     "\"value\":null}],\"conditions\":[{\"args\":[\"6465627567\"],\"function\":"
     "\"product_variable\"}]}}]}}]}]",
     ""},
    {"empty", "", "[]", ""},
    {"module-empty", "m {}", "[{\"module\":\"m\",\"properties\":[]}]", ""},
    {"module-legacy", "m(name=\"a\", count=1,)",
     "[{\"module\":\"m\",\"properties\":[{\"name\":\"name\",\"value\":{"
     "\"terms\":[{\"string\":\"61\"}]}},{\"name\":\"count\",\"value\":{"
     "\"terms\":[{\"integer\":\"1\"}]}}]}]",
     ""},
    {"module-legacy-bad-separator", "m(name:\"a\")", nullptr,
     "blueprint.property-separator"},
    {"module-brace-bad-separator", "m{name=\"a\"}", nullptr,
     "blueprint.property-separator"},
    {"map-bad-separator", "x={a=1}", nullptr, "blueprint.property-separator"},
    {"module-properties", "m {name:\"a\", bool:true, count:123, map:{k:[]}}",
     "[{\"module\":\"m\",\"properties\":[{\"name\":\"name\",\"value\":{"
     "\"terms\":[{\"string\":\"61\"}]}},{\"name\":\"bool\",\"value\":{"
     "\"terms\":[true]}},{\"name\":\"count\",\"value\":{\"terms\":[{"
     "\"integer\":\"123\"}]}},{\"name\":\"map\",\"value\":{\"terms\":[{\"map\":"
     "[{\"name\":\"k\",\"value\":{\"terms\":[{\"list\":[]}]}}]}]}}]}]",
     ""},
    {"properties-duplicate", "m {a:1,a:2}",
     "[{\"module\":\"m\",\"properties\":[{\"name\":\"a\",\"value\":{\"terms\":["
     "{\"integer\":\"1\"}]}},{\"name\":\"a\",\"value\":{\"terms\":[{"
     "\"integer\":\"2\"}]}}]}]",
     ""},
    {"string-nul", "x=\"\\x00\\u0000\\000\"",
     "[{\"append\":false,\"assignment\":\"x\",\"value\":{\"terms\":[{"
     "\"string\":\"000000\"}]}}]",
     ""},
    {"string-escapes", "x=\"a\\n\\t\\r\\a\\b\\f\\v\\\\\\\"b\"",
     "[{\"append\":false,\"assignment\":\"x\",\"value\":{\"terms\":[{"
     "\"string\":\"610a090d07080c0b5c2262\"}]}}]",
     ""},
    {"string-hex-octal", "x=\"\\101\\x42\\377\"",
     "[{\"append\":false,\"assignment\":\"x\",\"value\":{\"terms\":[{"
     "\"string\":\"4142ff\"}]}}]",
     ""},
    {"string-unicode", "x=\"\\u00e9\\U00010000\"",
     "[{\"append\":false,\"assignment\":\"x\",\"value\":{\"terms\":[{"
     "\"string\":\"c3a9f0908080\"}]}}]",
     ""},
    {"string-multibyte", "x=\"é𐀀\"",
     "[{\"append\":false,\"assignment\":\"x\",\"value\":{\"terms\":[{"
     "\"string\":\"c3a9f0908080\"}]}}]",
     ""},
    {"string-unknown-escape", "x=\"\\q\"", nullptr, "blueprint.string"},
    {"string-octal-large", "x=\"\\777\"", nullptr, "blueprint.string"},
    {"string-unicode-surrogate", "x=\"\\uD800\"", nullptr, "blueprint.string"},
    {"string-unicode-large", "x=\"\\U00110000\"", nullptr, "blueprint.string"},
    {"string-newline", "x=\"a\nb\"", nullptr, "blueprint.string"},
    {"string-cr", "x=\"a\rb\"",
     "[{\"append\":false,\"assignment\":\"x\",\"value\":{\"terms\":[{"
     "\"string\":\"610d62\"}]}}]",
     ""},
    {"raw-string", "x=`a\\nb`",
     "[{\"append\":false,\"assignment\":\"x\",\"value\":{\"terms\":[{"
     "\"string\":\"615c6e62\"}]}}]",
     ""},
    {"raw-string-lines", "x=`a\r\nb\rc`",
     "[{\"append\":false,\"assignment\":\"x\",\"value\":{\"terms\":[{"
     "\"string\":\"610a6263\"}]}}]",
     ""},
    {"raw-condition", "x=select(f(`foo`),{default:\"x\"})",
     "[{\"append\":false,\"assignment\":\"x\",\"value\":{\"terms\":[{"
     "\"select\":{\"cases\":[{\"patterns\":[{\"default\":true}],\"value\":{"
     "\"terms\":[{\"string\":\"78\"}]}}],\"conditions\":[{\"args\":[\"666f6f\"]"
     ",\"function\":\"f\"}]}}]}}]",
     ""},
    {"raw-pattern", "x=select(f(),{`foo`:\"x\",default:\"y\"})", nullptr,
     "blueprint.pattern-raw"},
    {"int-min", "x=-9223372036854775808",
     "[{\"append\":false,\"assignment\":\"x\",\"value\":{\"terms\":[{"
     "\"integer\":\"-9223372036854775808\"}]}}]",
     ""},
    {"int-max", "x=9223372036854775807",
     "[{\"append\":false,\"assignment\":\"x\",\"value\":{\"terms\":[{"
     "\"integer\":\"9223372036854775807\"}]}}]",
     ""},
    {"int-overflow", "x=9223372036854775808", nullptr, "blueprint.integer"},
    {"int-negative-overflow", "x=-9223372036854775809", nullptr,
     "blueprint.integer"},
    {"int-huge",
     "x="
     "9999999999999999999999999999999999999999999999999999999999999999999999999"
     "999999999999999999999999999",
     nullptr, "blueprint.integer"},
    {"int-leading-zero", "x=0123",
     "[{\"append\":false,\"assignment\":\"x\",\"value\":{\"terms\":[{"
     "\"integer\":\"123\"}]}}]",
     ""},
    {"int-leading-bad-octal", "x=08", nullptr, "blueprint.integer"},
    {"int-hex", "x=0x10", nullptr, "blueprint.integer"},
    {"int-underscore", "x=1_000", nullptr, "blueprint.integer"},
    {"int-spaced-minus", "x=- /*c*/ 123",
     "[{\"append\":false,\"assignment\":\"x\",\"value\":{\"terms\":[{"
     "\"integer\":\"-123\"}]}}]",
     ""},
    {"append-spaced", "x=[] x + /*c*/ = [\"a\"]",
     "[{\"append\":false,\"assignment\":\"x\",\"value\":{\"terms\":[{\"list\":["
     "]}]}},{\"append\":true,\"assignment\":\"x\",\"value\":{\"terms\":[{"
     "\"list\":[{\"terms\":[{\"string\":\"61\"}]}]}]}}]",
     ""},
    {"unicode-identifier", "é٢=\"é\" m {名:é٢}",
     "[{\"append\":false,\"assignment\":\"é٢\",\"value\":{\"terms\":[{"
     "\"string\":\"c3a9\"}]}},{\"module\":\"m\",\"properties\":[{\"name\":"
     "\"名\",\"value\":{\"terms\":[{\"variable\":\"é٢\"}]}}]}]",
     ""},
    {"hyphen-identifier", "foo-bar=\"x\"", nullptr, "blueprint.identifier"},
    {"bom", "﻿x=1",
     "[{\"append\":false,\"assignment\":\"x\",\"value\":{\"terms\":[{"
     "\"integer\":\"1\"}]}}]",
     ""},
    {"plus-chain", "x=\"a\"+\"b\"+\"c\"",
     "[{\"append\":false,\"assignment\":\"x\",\"value\":{\"terms\":[{"
     "\"string\":\"61\"},{\"string\":\"62\"},{\"string\":\"63\"}]}}]",
     ""},
    {"list-nested", "x=[1,[2,3],{a:\"x\"},]",
     "[{\"append\":false,\"assignment\":\"x\",\"value\":{\"terms\":[{\"list\":["
     "{\"terms\":[{\"integer\":\"1\"}]},{\"terms\":[{\"list\":[{\"terms\":[{"
     "\"integer\":\"2\"}]},{\"terms\":[{\"integer\":\"3\"}]}]}]},{\"terms\":[{"
     "\"map\":[{\"name\":\"a\",\"value\":{\"terms\":[{\"string\":\"78\"}]}}]}]}"
     "]}]}}]",
     ""},
    {"map-merge", "x={a:[\"x\"]}+{a:[\"y\"],b:true}",
     "[{\"append\":false,\"assignment\":\"x\",\"value\":{\"terms\":[{\"map\":[{"
     "\"name\":\"a\",\"value\":{\"terms\":[{\"list\":[{\"terms\":[{\"string\":"
     "\"78\"}]}]}]}}]},{\"map\":[{\"name\":\"a\",\"value\":{\"terms\":[{"
     "\"list\":[{\"terms\":[{\"string\":\"79\"}]}]}]}},{\"name\":\"b\","
     "\"value\":{\"terms\":[true]}}]}]}}]",
     ""},
    {"select-int", "x=select(f(),{1:\"a\",2:\"b\",default:\"c\"})",
     "[{\"append\":false,\"assignment\":\"x\",\"value\":{\"terms\":[{"
     "\"select\":{\"cases\":[{\"patterns\":[{\"integer\":\"1\"}],\"value\":{"
     "\"terms\":[{\"string\":\"61\"}]}},{\"patterns\":[{\"integer\":\"2\"}],"
     "\"value\":{\"terms\":[{\"string\":\"62\"}]}},{\"patterns\":[{\"default\":"
     "true}],\"value\":{\"terms\":[{\"string\":\"63\"}]}}],\"conditions\":[{"
     "\"args\":[],\"function\":\"f\"}]}}]}}]",
     ""},
    {"select-zero-int", "x=select(f(),{001:\"a\",default:\"b\"})",
     "[{\"append\":false,\"assignment\":\"x\",\"value\":{\"terms\":[{"
     "\"select\":{\"cases\":[{\"patterns\":[{\"integer\":\"1\"}],\"value\":{"
     "\"terms\":[{\"string\":\"61\"}]}},{\"patterns\":[{\"default\":true}],"
     "\"value\":{\"terms\":[{\"string\":\"62\"}]}}],\"conditions\":[{\"args\":["
     "],\"function\":\"f\"}]}}]}}]",
     ""},
    {"select-negative-int", "x=select(f(),{-1:\"a\",default:\"b\"})", nullptr,
     "blueprint.pattern-negative"},
    {"select-any", "x=select(f(),{any @ value:value,default:unset})",
     "[{\"append\":false,\"assignment\":\"x\",\"value\":{\"terms\":[{"
     "\"select\":{\"cases\":[{\"patterns\":[{\"any\":\"value\"}],\"value\":{"
     "\"terms\":[{\"variable\":\"value\"}]}},{\"patterns\":[{\"default\":true}]"
     ",\"value\":null}],\"conditions\":[{\"args\":[],\"function\":\"f\"}]}}]}}"
     "]",
     ""},
    {"select-tuple",
     "x=select((f(),g(\"a\")),{(true,\"a\"):\"x\",(default,default):\"y\",})",
     "[{\"append\":false,\"assignment\":\"x\",\"value\":{\"terms\":[{"
     "\"select\":{\"cases\":[{\"patterns\":[true,{\"string\":\"61\"}],"
     "\"value\":{\"terms\":[{\"string\":\"78\"}]}},{\"patterns\":[{\"default\":"
     "true},{\"default\":true}],\"value\":{\"terms\":[{\"string\":\"79\"}]}}],"
     "\"conditions\":[{\"args\":[],\"function\":\"f\"},{\"args\":[\"61\"],"
     "\"function\":\"g\"}]}}]}}]",
     ""},
    {"select-empty", "x=select(f(),{})", nullptr, "blueprint.select-empty"},
    {"select-all-unset", "x=select(f(),{default:unset})", nullptr,
     "blueprint.select-empty"},
    {"select-dup-pattern", "x=select(f(),{\"a\":\"x\",\"a\":\"y\"})", nullptr,
     "blueprint.duplicate-pattern"},
    {"select-default-not-last", "x=select(f(),{default:\"x\",\"a\":\"y\"})",
     nullptr, "blueprint.default-order"},
    {"select-dup-condition", "x=select((f(),f()),{(default,default):\"x\"})",
     nullptr, "blueprint.duplicate-condition"},
    {"select-dup-condition-args",
     "x=select((f(\"a\"),f(\"a\")),{(default,default):\"x\"})",
     "[{\"append\":false,\"assignment\":\"x\",\"value\":{\"terms\":[{"
     "\"select\":{\"cases\":[{\"patterns\":[{\"default\":true},{\"default\":"
     "true}],\"value\":{\"terms\":[{\"string\":\"78\"}]}}],\"conditions\":[{"
     "\"args\":[\"61\"],\"function\":\"f\"},{\"args\":[\"61\"],\"function\":"
     "\"f\"}]}}]}}]",
     ""},
    {"select-dup-binding", "x=select((f(),g()),{(any @ a,any @ a):\"x\"})",
     nullptr, "blueprint.duplicate-binding"},
    {"select-pattern-arity", "x=select((f(),g()),{(true):\"x\"})", nullptr,
     "blueprint.pattern-arity"},
    {"select-pattern-form", "x=select((f(),g()),{true:\"x\"})", nullptr,
     "blueprint.pattern-arity,blueprint.pattern-shape"},
    {"select-single-tuple-condition", "x=select((f()),{(true):\"x\"})", nullptr,
     "blueprint.conditions-tuple"},
    {"select-single-tuple-pattern", "x=select(f(),{(true):\"x\"})", nullptr,
     "blueprint.pattern-shape"},
    {"select-internal-pattern", "x=select(f(),{\"__soong_private\":\"x\"})",
     nullptr, "blueprint.pattern-reserved"},
    {"select-missing-comma", "x=select(f(),{\"a\":\"x\" default:\"y\"})",
     nullptr, "blueprint.case-comma"},
    {"reserved-default", "default=1", nullptr, "blueprint.reserved-assignment"},
    {"reserved-unset", "unset=1", nullptr, "blueprint.reserved-assignment"},
    {"default-property", "m{default:1,unset:2}",
     "[{\"module\":\"m\",\"properties\":[{\"name\":\"default\",\"value\":{"
     "\"terms\":[{\"integer\":\"1\"}]}},{\"name\":\"unset\",\"value\":{"
     "\"terms\":[{\"integer\":\"2\"}]}}]}]",
     ""},
    {"bool-variable-name", "true=1",
     "[{\"append\":false,\"assignment\":\"true\",\"value\":{\"terms\":[{"
     "\"integer\":\"1\"}]}}]",
     ""},
    {"trailing-comma-empty-list", "x=[,]", nullptr, "blueprint.empty-comma"},
    {"trailing-comma-empty-map", "x={,}", nullptr, "blueprint.empty-comma"},
};
