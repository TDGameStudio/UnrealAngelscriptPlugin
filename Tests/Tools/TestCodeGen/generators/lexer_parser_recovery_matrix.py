"""Offline generator for the LexerParserRecoveryMatrix Core theme (G1).

Covers:
1. Lexer boundary cases: long identifiers (64/128 chars), dense comments, adjacent operators,
   nested parentheses, and empty statements.
2. CompileFail recovery matrix: non-cascading syntax recovery, unexpected characters,
   unterminated block comments, missing semicolons, malformed declarations.
"""

from __future__ import annotations

from .common import NegativeCase, PositiveCase, PositiveGroup, ThemeOutput


def _build_lexer_boundary_group() -> PositiveGroup:
    long_id_64 = "Id_" + ("a" * 61)
    long_id_120 = "LongVar_" + ("b" * 112)
    cases = (
        PositiveCase(
            "LongIdentifier64",
            f"""\
int LongIdentifier64()
{{
\tint {long_id_64} = 42;
\treturn {long_id_64};
}}""",
            "42",
        ),
        PositiveCase(
            "LongIdentifier120",
            f"""\
int LongIdentifier120()
{{
\tint {long_id_120} = 99;
\treturn {long_id_120};
}}""",
            "99",
        ),
        PositiveCase(
            "AdjacentTokensAndComments",
            """\
int AdjacentTokensAndComments()
{
\tint A=10/*mid*/+/*end*/20;
\tint B=(A)+(12);
\t;
\treturn B;
}""",
            "42",
        ),
        PositiveCase(
            "DeepParenthesesValid",
            """\
int DeepParenthesesValid()
{
\tint V = ((((((((20 + 22))))))));
\treturn V;
}""",
            "42",
        ),
    )
    return PositiveGroup(
        version_tag="lexer-boundaries-valid",
        summary="Long identifiers, adjacent tokens/comments, empty statements, and deep valid parentheses.",
        cases=cases,
        extra_topics=("LexerBoundaries",),
    )


def _build_compile_fail() -> list[NegativeCase]:
    return [
        NegativeCase("lex-fail-unexpected-char", "Unexpected lexical character '@' in expression.", "int Bad() { return 1 $ 2; }"),
        NegativeCase("lex-fail-unterminated-block-comment", "Unterminated block comment (AS1006).", "int Bad() { /* unterminated\n return 1; }"),
        NegativeCase("parse-fail-missing-semi", "Missing semicolon after statement (AS3236).", "int Bad() { int A = 1 return A; }"),
        NegativeCase("parse-fail-unclosed-paren", "Unclosed parenthesized expression (AS3139).", "int Bad() { return (1 + 2; }"),
        NegativeCase("parse-fail-unclosed-brace", "Unterminated compound statement (AS3241).", "int Bad() { int A = 1;"),
        NegativeCase("parse-fail-trailing-comma-call", "Trailing comma in function call (AS3105).", "int Id(int X) { return X; }\nint Bad() { return Id(1,); }"),
        NegativeCase("parse-fail-multi-recovery", "Multiple independent syntax errors in one file for non-cascading recovery.", "int Bad1() { return (1 + ; }\nint GoodMiddle() { return 42; }\nint Bad2() { int X = ; return X; }"),
    ]


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="LexerParserRecoveryMatrix",
        summary="Lexer edge tokens, long identifiers, and parser error recovery matrix.",
        positive_groups=[_build_lexer_boundary_group()],
        compile_fail_cases=_build_compile_fail(),
        domain_topic="GeneratedCore",
    )
