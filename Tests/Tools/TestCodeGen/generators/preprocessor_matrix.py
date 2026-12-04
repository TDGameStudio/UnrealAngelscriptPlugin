"""Offline generator for the PreprocessorMatrix Core theme (G1).

Covers:
1. `#if`, `#elif`, `#else`, `#endif`, boolean combinators (`!`, `&&`, `||`), nested blocks.
2. `#restrict` directive forms and valid conditional compilation branches.
3. CompileFail matrix covering AS2001..AS2014 (malformed conditions, stray #elif/#else/#endif,
   duplicate #else, missing #endif, unsupported directives, #include rejection, invalid #restrict).
"""

from __future__ import annotations

from .common import NegativeCase, PositiveCase, PositiveGroup, ThemeOutput


def _build_preprocessor_positive_group() -> PositiveGroup:
    cases = (
        PositiveCase(
            "PpIfElseTrue",
            """\
int PpIfElseTrue()
{
\tint Result = 0;
#if 1
\tResult = 11;
#else
\tResult = 22;
#endif
\treturn Result;
}""",
            "11",
        ),
        PositiveCase(
            "PpIfElseFalse",
            """\
int PpIfElseFalse()
{
\tint Result = 0;
#if 0
\tResult = 11;
#else
\tResult = 22;
#endif
\treturn Result;
}""",
            "22",
        ),
        PositiveCase(
            "PpElifChain",
            """\
int PpElifChain()
{
\tint Result = 0;
#if 0
\tResult = 1;
#elif 0
\tResult = 2;
#elif 1
\tResult = 3;
#else
\tResult = 4;
#endif
\treturn Result;
}""",
            "3",
        ),
        PositiveCase(
            "PpNestedBranches",
            """\
int PpNestedBranches()
{
\tint Result = 0;
#if 1
#if 0
\tResult = 10;
#else
\tResult = 20;
#endif
#else
\tResult = 30;
#endif
\treturn Result;
}""",
            "20",
        ),
        PositiveCase(
            "PpLogicalNotAndOr",
            """\
int PpLogicalNotAndOr()
{
\tint Result = 0;
#if !0 && (0 || 1)
\tResult = 42;
#else
\tResult = 0;
#endif
\treturn Result;
}""",
            "42",
        ),
    )
    return PositiveGroup(
        version_tag="pp-conditionals-matrix",
        summary="Valid #if/#elif/#else/#endif nesting and boolean preprocessor expressions.",
        cases=cases,
        extra_topics=("Preprocessor",),
    )


def _build_compile_fail() -> list[NegativeCase]:
    return [
        NegativeCase("pp-fail-2001-unknown-flag", "Unknown preprocessor flag (AS2001).", "#if UNKNOWN_PREPROC_FLAG_XYZ\nint A() { return 1; }\n#endif"),
        NegativeCase("pp-fail-2002-malformed-cond", "Malformed preprocessor condition (AS2002).", "#if (\nint A() { return 1; }\n#endif"),
        NegativeCase("pp-fail-2003-unexpected-elif", "Stray #elif without #if (AS2003).", "#elif 1\nint A() { return 1; }\n#endif"),
        NegativeCase("pp-fail-2004-unexpected-else", "Stray #else without #if (AS2004).", "#else\nint A() { return 1; }\n#endif"),
        NegativeCase("pp-fail-2005-unexpected-endif", "Stray #endif without #if (AS2005).", "#endif\nint A() { return 1; }"),
        NegativeCase("pp-fail-2006-elif-after-else", "#elif appearing after #else (AS2006).", "#if 1\nint A() { return 1; }\n#else\nint A() { return 2; }\n#elif 1\nint A() { return 3; }\n#endif"),
        NegativeCase("pp-fail-2007-dup-else", "Duplicate #else in single #if block (AS2007).", "#if 1\nint A() { return 1; }\n#else\nint A() { return 2; }\n#else\nint A() { return 3; }\n#endif"),
        NegativeCase("pp-fail-2008-missing-endif", "Unterminated #if block missing #endif (AS2008).", "#if 1\nint A() { return 1; }"),
        NegativeCase("pp-fail-2009-unsupported-dir", "Unsupported preprocessor directive (AS2009).", "#pragma unknown\nint A() { return 1; }"),
        NegativeCase("pp-fail-2010-restrict-op", "Invalid #restrict operation (AS2010).", "#restrict BadOp Allow *\nint A() { return 1; }"),
        NegativeCase("pp-fail-2011-restrict-policy", "Invalid #restrict policy (AS2011).", "#restrict Allow BadPolicy *\nint A() { return 1; }"),
        NegativeCase("pp-fail-2014-include", "Unsupported #include directive (AS2014).", '#include "foo.as"\nint A() { return 1; }'),
    ]


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="PreprocessorMatrix",
        summary="Preprocessor #if/#elif/#else/#endif matrix and AS2001-AS2014 syntax rejection cases.",
        positive_groups=[_build_preprocessor_positive_group()],
        compile_fail_cases=_build_compile_fail(),
        domain_topic="GeneratedCore",
    )
