"""Offline generator for DiagnosticsSemantic (AS4003..AS4450) with exact `@range` spans (G1).

Covers reachable semantic error diagnostic codes defined in:
- `as_diagnostic_catalog.def` (4003-4006)
- `as_diagnostic_semantic.def` (4401-4450)

Each case emits a deterministic `/** @range-begin diag */.../** @range-end diag */` span.
"""

from __future__ import annotations

from .common import NegativeCase, ThemeOutput, annot_range


def _diag_case(code: int, slug: str, desc: str, source: str) -> NegativeCase:
    return NegativeCase(
        version_tag=f"diag-as{code}-{slug}",
        summary=f"AS{code}: {desc}",
        source_code=source,
        extra_topics=(f"AS{code}", "DiagnosticsSemantic"),
    )


def _build_semantic_errors() -> list[NegativeCase]:
    r = lambda text: annot_range("diag", text)
    entries: list[tuple[int, str, str, str]] = [
        (4003, "unresolved-ref", "unresolved reference", f"int F() {{ return {r('NoSuchSymbol')}; }}"),
        (4004, "unknown-type", "unknown type", f"void F() {{ {r('NoSuchType')} X; }}"),
        (4005, "duplicate-decl", "duplicate declaration", f"int Dup() {{ return 1; }}\nint {r('Dup')}() {{ return 2; }}"),
        (4006, "incompat-conv", "incompatible conversion", f"struct S {{ int X; }}\nint F() {{ S V; return {r('V')}; }}"),
        (4401, "enum-div-zero", "division by zero in enumerator", f"enum E {{ A = {r('1 / 0')} }}"),
        (4402, "enum-bad-shift", "invalid shift in enumerator", f"enum E {{ A = {r('1 << -1')} }}"),
        (4404, "enum-non-integral", "enumerator initializer is not integral", f"enum E {{ A = {r('1.5')} }}"),
        (4405, "enum-cycle", "enumerator dependency cycle", f"enum E {{ A = {r('B')}, B = A }}"),
        (4406, "inheritance-cycle", "inheritance cycle", f"class A : {r('B')} {{}}\nclass B : A {{}}"),
        (4408, "dup-base", "duplicate base type", f"class Base {{}}\nclass Sub : Base, {r('Base')} {{}}"),
        (4409, "invalid-base", "invalid base type", f"class Sub : {r('int')} {{}}"),
        (4410, "multi-object-bases", "multiple object bases", f"class B1 {{}}\nclass B2 {{}}\nclass Sub : B1, {r('B2')} {{}}"),
        (4411, "iface-needs-iface", "interface requires interface base", f"class Cls {{}}\ninterface ISub : {r('Cls')} {{}}"),
        (4412, "override-final", "cannot override final method", f"class B {{ void Foo() final {{}} }}\nclass D : B {{ void {r('Foo')}() override {{}} }}"),
        (4413, "override-ret-mismatch", "override return type mismatch", f"class B {{ int Foo() {{ return 1; }} }}\nclass D : B {{ float32 {r('Foo')}() override {{ return 1.0f; }} }}"),
        (4414, "method-not-override", "method does not override", f"class B {{}}\nclass D : B {{ void {r('Ghost')}() override {{}} }}"),
        (4415, "dup-access-policy", "duplicate access policy", f"class C {{ access P = class; access {r('P')} = class; }}"),
        (4416, "unknown-access-policy", "unknown access policy", f"class C {{ access:{r('Missing')} int X; }}"),
        (4419, "cyclic-typedef", "cyclic type alias", f"typedef {r('B')} A;\ntypedef A B;"),
        (4420, "incompat-assign", "incompatible assignment", f"struct S {{ int X; }}\nvoid F() {{ int A = 0; S B; A = {r('B')}; }}"),
        (4421, "incompat-return", "incompatible return value", f"struct S {{ int X; }}\nint F() {{ S B; return {r('B')}; }}"),
        (4422, "incompat-local-init", "incompatible local initializer", f"struct S {{ int X; }}\nvoid F() {{ S B; int A = {r('B')}; }}"),
        (4424, "unresolved-call", "unresolved call", f"void F() {{ {r('MissingFunc')}(1, 2); }}"),
        (4426, "inaccessible-fn", "inaccessible function", f"class C {{ private void Hide() {{}} }}\nvoid F() {{ C X; X.{r('Hide')}(); }}"),
        (4427, "inaccessible-member", "inaccessible member", f"class C {{ private int Sec = 1; }}\nint F() {{ C X; return X.{r('Sec')}; }}"),
        (4428, "break-outside", "break outside loop or switch", f"void F() {{ {r('break;')} }}"),
        (4429, "continue-outside", "continue outside loop", f"void F() {{ {r('continue;')} }}"),
        (4430, "dup-local", "duplicate local variable", f"void F() {{ int X = 1; int {r('X')} = 2; }}"),
        (4431, "cond-needs-bool", "condition requires bool", f"struct S {{ int X; }}\nvoid F() {{ S V; if ({r('V')}) {{}} }}"),
        (4432, "assign-modifiable", "assignment requires modifiable lvalue", f"void F() {{ const int X = 1; {r('X')} = 2; }}"),
        (4433, "inc-modifiable", "increment requires modifiable lvalue", f"void F() {{ const int X = 1; ++{r('X')}; }}"),
        (4435, "dup-case", "duplicate case value", f"void F(int X) {{ switch(X) {{ case 1: break; case {r('1')}: break; }} }}"),
        (4436, "dup-default", "duplicate default clause", f"void F(int X) {{ switch(X) {{ default: break; {r('default')}: break; }} }}"),
        (4439, "empty-switch", "empty switch", f"void F(int X) {{ {r('switch(X) {}')} }}"),
        (4440, "foreach-not-iter", "foreach range not iterable", f"void F() {{ int X = 0; for (int V : {r('X')}) {{}} }}"),
        (4447, "auto-needs-init", "auto requires initializer", f"void F() {{ {r('auto X;')} }}"),
        (4449, "unresolved-base", "unresolved base type", f"class D : {r('GhostBase')} {{}}"),
        (4450, "unresolved-return", "unresolved return type", f"{r('GhostType')} F() {{}}"),
    ]
    return [_diag_case(code, slug, desc, src) for code, slug, desc, src in entries]


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="DiagnosticsSemantic",
        summary="1-to-1 semantic error diagnostic matrix (AS4003-AS4450) with @range spans.",
        compile_fail_cases=_build_semantic_errors(),
        domain_topic="GeneratedCore",
    )
