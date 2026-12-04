"""Offline generator for DiagnosticsSyntax (AS1004..AS3246) with exact `@range` spans (G1).

Covers all reachable syntax & preprocessor diagnostic codes defined in:
- `as_diagnostic_catalog.def` (Lexer 1004-1006, Preprocessor 2001-2014, Parser 3004-3008)
- `as_diagnostic_syntax.def` (3101-3146, 3201-3246)

Each diagnostic case emits a `/** @range-begin diag */.../** @range-end diag */` span so
`AngelscriptCLI` / `asCToolingSession` can verify diagnostic code, line, column, and range offset.
"""

from __future__ import annotations

from .common import NegativeCase, ThemeOutput, annot_range


def _diag_case(code: int, slug: str, desc: str, source: str) -> NegativeCase:
    return NegativeCase(
        version_tag=f"diag-as{code}-{slug}",
        summary=f"AS{code}: {desc}",
        source_code=source,
        extra_topics=(f"AS{code}", "DiagnosticsSyntax"),
    )


def _build_syntax_diagnostics() -> list[NegativeCase]:
    r = lambda text: annot_range("diag", text)
    entries: list[tuple[int, str, str, str]] = [
        # Lexer 1004-1006
        (1004, "unexpected-char", "unexpected character", f"int F() {{ return 1 {r('$')} 2; }}"),
        (1005, "unterminated-string", "unterminated string", f'void F() {{ auto S = {r("\"abc")}; }}'),
        (1006, "unterminated-comment", "unterminated block comment", f"int F() {{ {r('/* unclosed')}\nreturn 1; }}"),
        # Preprocessor 2001-2014
        (2001, "unknown-flag", "unknown preprocessor flag", f"#if {r('NO_SUCH_FLAG')}\nint F() {{ return 1; }}\n#endif"),
        (2002, "malformed-cond", "malformed preprocessor condition", f"#if {r('(')}\nint F() {{ return 1; }}\n#endif"),
        (2003, "unexpected-elif", "unexpected #elif", f"{r('#elif 1')}\nint F() {{ return 1; }}\n#endif"),
        (2004, "unexpected-else", "unexpected #else", f"{r('#else')}\nint F() {{ return 1; }}\n#endif"),
        (2005, "unexpected-endif", "unexpected #endif", f"{r('#endif')}\nint F() {{ return 1; }}"),
        (2006, "elif-after-else", "#elif after #else", f"#if 1\nint A(){{return 1;}}\n#else\nint A(){{return 2;}}\n{r('#elif 1')}\n#endif"),
        (2007, "duplicate-else", "duplicate #else", f"#if 1\nint A(){{return 1;}}\n#else\nint A(){{return 2;}}\n{r('#else')}\n#endif"),
        (2008, "missing-endif", "missing #endif", f"{r('#if 1')}\nint A() {{ return 1; }}"),
        (2009, "unsupported-directive", "unsupported preprocessor directive", f"{r('#define X 1')}\nint A() {{ return 1; }}"),
        (2010, "invalid-restrict-op", "invalid restriction operation", f"#restrict {r('BogusOp')} Allow *\nint A() {{ return 1; }}"),
        (2011, "invalid-restrict-policy", "invalid restriction policy", f"#restrict Allow {r('BogusPolicy')} *\nint A() {{ return 1; }}"),
        (2012, "missing-restrict-pattern", "missing restriction pattern", f"{r('#restrict Allow All')}\nint A() {{ return 1; }}"),
        (2014, "unsupported-include", "unsupported #include", f'{r("#include")} "a.as"\nint A() {{ return 1; }}'),
        # Parser / Syntax 3101-3146
        (3101, "access-policy-ann", "access policy does not accept annotations", f"class C {{ {r('UFUNCTION()')} access P = class; }}"),
        (3102, "ann-requires-decl", "annotation requires declaration", f"{r('UFUNCTION()')}\n;"),
        (3103, "ann-requires-parens", "annotation requires parentheses", f"{r('UCLASS')} class C {{}}"),
        (3104, "asset-removed", "removed asset syntax", f"{r('asset')} Foo of Bar {{}}"),
        (3105, "call-trailing-comma", "trailing comma in call", f"int Id(int X){{return X;}}\nint F(){{return Id(1{r(',')});}}"),
        (3106, "cast-missing-angle", "expected '>' after cast type", f"class A{{}}\nvoid F(A@ X){{ auto Y = cast<{r('A')}(X); }}"),
        (3107, "cast-missing-operand", "expected cast operand", f"class A{{}}\nvoid F(){{ auto Y = cast<A>({r(')')}; }}"),
        (3108, "cast-missing-paren", "expected ')' after cast", f"class A{{}}\nvoid F(A@ X){{ auto Y = cast<A>({r('X')}; }}"),
        (3109, "cast-target-req", "cast requires a target type", f"void F(int X){{ auto Y = cast<{r('>')}(X); }}"),
        (3110, "cond-missing-colon", "expected ':' in conditional", f"int F(bool B){{ return B ? 1 {r('2')}; }}"),
        (3111, "cond-missing-false", "expected false expression", f"int F(bool B){{ return B ? 1 : {r(';')}}}"),
        (3112, "enum-name-expected", "expected enumerator name", f"enum E {{ {r('123')} }}"),
        (3113, "enum-sep-expected", "expected ',' or '}' after enumerator", f"enum E {{ A = 1 {r('B')} }}"),
        (3114, "enum-init-expected", "expected enumerator initializer", f"enum E {{ A = {r('}')} }}"),
        (3117, "import-removed", "removed import syntax", f"{r('import')} Foo;"),
        (3120, "local-name-req", "local declaration requires a name", f"void F() {{ int {r('= 1')}; }}"),
        (3122, "malformed-base", "malformed base specifier", f"class C : {r('123')} {{}}"),
        (3133, "malformed-typedef", "malformed type alias", f"typedef {r('123')} BadAlias;"),
        (3135, "missing-binary-op", "expected binary operand", f"int F() {{ return 1 + {r(';')}}}"),
        (3136, "missing-local-init", "expected local initializer", f"void F() {{ int X = {r(';')}}}"),
        (3137, "missing-unary-op", "expected unary operand", f"int F() {{ return !{r(';')}}}"),
        (3139, "paren-missing-close", "expected ')' after expression", f"int F() {{ return (1 + 2{r(';')}}}"),
        (3140, "qual-missing-comp", "expected name after '::'", f"int F() {{ return NS::{r(';')}}}"),
        (3141, "typedef-missing-semi", "expected ';' after type alias", f"typedef int MyInt {r('int')} F() {{ return 0; }}"),
        # Statements 3202-3246
        (3202, "body-missing-brace", "expected '{' to start a body", f"int F() {r('return')} 1;"),
        (3203, "break-missing-semi", "expected ';' after break", f"void F() {{ while(true) {{ break {r('}')} }} }}"),
        (3204, "continue-missing-semi", "expected ';' after continue", f"void F() {{ while(true) {{ continue {r('}')} }} }}"),
        (3205, "default-missing-colon", "expected ':' after default", f"void F(int X) {{ switch(X) {{ default {r('break')}; }} }}"),
        (3206, "do-missing-while", "expected 'while' after do body", f"void F() {{ do {{ break; }} {r(';')}}}"),
        (3207, "fallthrough-missing-semi", "expected ';' after fallthrough", f"void F(int X) {{ switch(X) {{ case 1: fallthrough {r('case')} 2: break; }} }}"),
        (3208, "fallthrough-outside", "fallthrough outside switch", f"void F() {{ {r('fallthrough;')} }}"),
        (3209, "for-missing-rparen", "expected ')' after for header", f"void F() {{ for (int I = 0; I < 1; ++I {r('{')} }} }}"),
        (3210, "for-missing-cond-semi", "expected ';' after for condition", f"void F() {{ for (int I = 0; I < 1 {r(')')} {{}} }}"),
        (3211, "for-missing-init-semi", "expected ';' after for initializer", f"void F() {{ for (int I = 0 {r('I')} < 1; ++I) {{}} }}"),
        (3212, "for-missing-lparen", "expected '(' after for", f"void F() {{ for {r('int')} I = 0; }} }}"),
        (3217, "foreach-missing-colon", "expected ':' in foreach", f"void F() {{ for (int X {r(')')} {{}} }}"),
        (3221, "local-missing-semi", "expected ';' after local declaration", f"void F() {{ int X = 1 {r('int')} Y = 2; }}"),
        (3235, "return-missing-semi", "expected ';' after return", f"int F() {{ return 1 {r('}')} }}"),
        (3236, "stmt-missing-semi", "expected ';' after statement", f"void F() {{ int X = 1; X = 2 {r('X')} = 3; }}"),
        (3238, "switch-label-outside", "case or default outside switch", f"void F() {{ {r('case 1:')} break; }}"),
        (3239, "switch-missing-brace", "expected '{' after switch", f"void F(int X) {{ switch (X) {r('case')} 1: break; }}"),
        (3241, "unterminated-compound", "unterminated compound statement", f"void F() {{ int X = 1; {r('')}"),
        (3244, "removed-delegate-kw", "removed delegate or event keyword", f"{r('delegate')} void OldCb();"),
        (3246, "unexpected-param-token", "unexpected parameter token", f"void F(int A {r('int')} B) {{}}"),
    ]
    return [_diag_case(code, slug, desc, src) for code, slug, desc, src in entries]


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="DiagnosticsSyntax",
        summary="1-to-1 syntax, lexer, and preprocessor diagnostic matrix (AS1004-AS3246) with @range spans.",
        compile_fail_cases=_build_syntax_diagnostics(),
        domain_topic="GeneratedCore",
    )
