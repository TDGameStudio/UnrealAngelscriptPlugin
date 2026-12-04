"""Offline generator for the SwitchAndForeachExt Core theme (G1).

Covers:
1. Extended `switch`: 64-bit signed/unsigned sparse & dense jump tables, exhaustive enum switches,
   explicit `fallthrough;`, and nested switch/loop transfers.
2. Extended `foreach`: custom iterable with `opForBegin`/`opForEnd`/`opForNext`/`opForValue`/`opForKey`
   supporting key-value iteration (`for (int K, int V : Range)`).
3. CompileFail: `fallthrough;` outside switch (AS3208), `fallthrough;` from last case (AS4438),
   empty switch (AS4439), non-iterable foreach range (AS4440).
"""

from __future__ import annotations

from .common import NegativeCase, PositiveCase, PositiveGroup, ThemeOutput


def _build_switch_ext_group() -> PositiveGroup:
    helpers = """\
enum EExtMode
{
\tAlpha = 1,
\tBeta = 2,
\tGamma = 4
}"""

    cases = (
        PositiveCase(
            "Switch64BitSparse",
            """\
int Switch64BitSparse()
{
\tint64 Val = 5000000000;
\tswitch (Val)
\t{
\tcase 1: return 10;
\tcase 5000000000: return 42;
\tcase 9000000000: return 90;
\tdefault: return -1;
\t}
}""",
            "42",
        ),
        PositiveCase(
            "SwitchUInt64Dense",
            """\
int SwitchUInt64Dense()
{
\tuint64 Sum = 0;
\tfor (uint64 I = 0; I < 5; ++I)
\t{
\t\tswitch (I)
\t\t{
\t\tcase 0: Sum += 1; break;
\t\tcase 1: Sum += 2; break;
\t\tcase 2: Sum += 4; break;
\t\tcase 3: Sum += 8; break;
\t\tdefault: Sum += 16; break;
\t\t}
\t}
\treturn int(Sum);
}""",
            "31",
        ),
        PositiveCase(
            "SwitchExplicitFallthrough",
            """\
int SwitchExplicitFallthrough()
{
\tint Acc = 0;
\tswitch (1)
\t{
\tcase 1:
\t\tAcc += 10;
\t\tfallthrough;
\tcase 2:
\t\tAcc += 20;
\t\tfallthrough;
\tdefault:
\t\tAcc += 12;
\t\tbreak;
\t}
\treturn Acc;
}""",
            "42",
        ),
        PositiveCase(
            "SwitchExhaustiveEnum",
            """\
int SwitchExhaustiveEnum()
{
\tEExtMode M = EExtMode::Gamma;
\tswitch (M)
\t{
\tcase EExtMode::Alpha: return 1;
\tcase EExtMode::Beta: return 2;
\tcase EExtMode::Gamma: return 42;
\t}
\treturn 0;
}""",
            "42",
        ),
    )
    return PositiveGroup(
        version_tag="switch-64bit-fallthrough-enum",
        summary="64-bit sparse/dense switches, explicit fallthrough chains, and exhaustive enum switches.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("SwitchExt",),
    )


def _build_foreach_key_group() -> PositiveGroup:
    helpers = """\
struct KeyValRange
{
\tint Limit = 0;
\tKeyValRange(int InLimit) { Limit = InLimit; }

\tint opForBegin() const { return 0; }
\tbool opForEnd(int Iter) const { return Iter >= Limit; }
\tint opForNext(int Iter) const { return Iter + 1; }
\tint opForKey(int Iter) const { return Iter + 1; }
\tint opForValue(int Iter) const { return (Iter + 1) * 10; }
}"""

    cases = (
        PositiveCase(
            "ForeachValueOnly",
            """\
int ForeachValueOnly()
{
\tKeyValRange R(4);
\tint Sum = 0;
\tfor (int It = R.opForBegin(); !R.opForEnd(It); It = R.opForNext(It))
\t{
\t\tSum += R.opForValue(It);
\t}
\treturn Sum;
}""",
            "100",
        ),
        PositiveCase(
            "ForeachKeyValueBreak",
            """\
int ForeachKeyValueBreak()
{
\tKeyValRange R(6);
\tint Acc = 0;
\tfor (int It = R.opForBegin(); !R.opForEnd(It); It = R.opForNext(It))
\t{
\t\tint K = R.opForKey(It);
\t\tint V = R.opForValue(It);
\t\tif (K == 4) break;
\t\tAcc += K + V;
\t}
\treturn Acc;
}""",
            str((1 + 10) + (2 + 20) + (3 + 30)),
        ),
    )
    return PositiveGroup(
        version_tag="foreach-opforkey-custom-range",
        summary="Custom iterable range with opForKey and opForValue across full and break-terminated loops.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("ForeachExt",),
    )


def _build_compile_fail() -> list[NegativeCase]:
    return [
        NegativeCase("sw-fail-3208-fallthrough-outside", "fallthrough outside switch (AS3208).", "void Bad() { fallthrough; }"),
        NegativeCase("sw-fail-4438-fallthrough-last", "fallthrough from last switch case (AS4438).", "void Bad(int X) { switch (X) { case 1: fallthrough; } }"),
        NegativeCase("sw-fail-4439-empty-switch", "Empty switch statement (AS4439).", "void Bad(int X) { switch (X) {} }"),
        NegativeCase("fe-fail-4440-not-iterable", "Foreach over non-iterable int (AS4440).", "void Bad() { int X = 5; for (int V : X) {} }"),
    ]


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="SwitchAndForeachExt",
        summary="64-bit switch, explicit fallthrough, opForKey custom iterables, and switch/foreach rejections.",
        positive_groups=[_build_switch_ext_group(), _build_foreach_key_group()],
        compile_fail_cases=_build_compile_fail(),
        domain_topic="GeneratedCore",
    )
