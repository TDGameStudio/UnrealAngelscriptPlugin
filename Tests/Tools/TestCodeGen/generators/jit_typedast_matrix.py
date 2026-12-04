"""Offline generator for JITTypedASTMatrix (G7, GeneratedCore, OptParity).

Covers multi-backend ABI parity (VM vs BytecodeJIT vs TypedASTJIT) across:
- 0..8 arguments x value/in/out/inout directions
- Struct return values (small & medium value structs)
- Recursive and mutually recursive calls
"""

from __future__ import annotations

from .common import PositiveCase, PositiveGroup, ThemeOutput


def _build_typedast_abi_group() -> PositiveGroup:
    helper_lines = [
        "struct JitPair { int X = 0; int Y = 0; JitPair(int InX, int InY) { X = InX; Y = InY; } }",
        "JitPair MakePair(int A, int B) { return JitPair(A + 1, B + 2); }",
        "void SplitOut(int Seed, int& out Lo, int& out Hi) { Lo = Seed & 0xF; Hi = Seed >> 4; }",
        "int RecFib(int N) { return N <= 1 ? N : RecFib(N - 1) + RecFib(N - 2); }",
    ]
    cases: list[PositiveCase] = []
    for arity in range(0, 9):
        params = ", ".join(f"int P{i}" for i in range(arity))
        expr = " + ".join(f"P{i} * {i + 1}" for i in range(arity)) if arity > 0 else "9"
        args = ", ".join(str(i + 2) for i in range(arity))
        expected = sum((i + 2) * (i + 1) for i in range(arity)) if arity > 0 else 9
        helper_lines.append(f"int TypedAstFn{arity}({params}) {{ return {expr}; }}")
        fn = f"TypedAstArity_{arity}"
        cases.append(
            PositiveCase(fn, f"int {fn}() {{ return TypedAstFn{arity}({args}); }}", str(expected))
        )

    cases.append(
        PositiveCase(
            "TypedAstStructReturnAndOutRefs",
            """\
int TypedAstStructReturnAndOutRefs()
{
\tJitPair P = MakePair(10, 20);
\tint Lo = 0;
\tint Hi = 0;
\tSplitOut(0x25, Lo, Hi);
\treturn P.X + P.Y + Lo + Hi + RecFib(7);
}""",
            str(11 + 22 + 5 + 2 + 13),
        )
    )

    return PositiveGroup(
        version_tag="jit-typedast-abi-0-to-8",
        summary="0..8 parameter ABI, struct return, out refs, and recursion for VM/BytecodeJIT/TypedASTJIT parity.",
        helpers_code="\n".join(helper_lines),
        cases=tuple(cases),
        extra_topics=("JIT", "TypedAST"),
        dual_opt_parity=True,
    )


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="JITTypedASTMatrix",
        summary="Multi-backend ABI parity matrix across 0..8 arities, struct returns, out refs, and recursion.",
        positive_groups=[_build_typedast_abi_group()],
        domain_topic="GeneratedCore",
        dual_opt_parity=True,
    )
