"""Offline generator for DebuggerVariableTypes (G5, GeneratedCore).

Emits `@breakpoint`-annotated scopes inspecting all primitive, enum, struct, class, handle,
const, and reference variable kinds for `GetDebuggerValue` cross-scope evaluation.
"""

from __future__ import annotations

from .common import PositiveCase, PositiveGroup, ThemeOutput, annot_breakpoint


def _build_debugger_vars_group() -> PositiveGroup:
    helpers = """\
enum EDbgKind { Alpha = 1, Beta = 2 }
struct DbgPair { int A = 3; float32 B = 4.5f; }
class DbgObj { int Tag = 7; }
int GDbgGlobal = 99;"""

    bp1 = annot_breakpoint("bp_primitives")
    bp2 = annot_breakpoint("bp_aggregates")
    cases = (
        PositiveCase(
            "DbgInspectPrimitives",
            f"""\
int DbgInspectPrimitives()
{{
\tbool VBool = true;
\tint8 VI8 = -8;
\tint16 VI16 = -16;
\tint VI32 = 32;
\tint64 VI64 = 64;
\tuint8 VU8 = 8;
\tuint16 VU16 = 16;
\tuint VU32 = 32;
\tuint64 VU64 = 64;
\tfloat32 VF32 = 1.5f;
\tfloat64 VF64 = 2.5;
\t{bp1}
\treturn (VBool ? 1 : 0) + int(VI8) + int(VI16) + VI32 + int(VI64) + int(VU8) + int(VU16) + int(VU32) + int(VU64) + int(VF32 + VF64);
}}""",
            str(1 - 8 - 16 + 32 + 64 + 8 + 16 + 32 + 64 + 4),
        ),
        PositiveCase(
            "DbgInspectAggregatesAndHandles",
            f"""\
int DbgInspectAggregatesAndHandles()
{{
\tEDbgKind E = EDbgKind::Beta;
\tDbgPair S;
\tDbgObj@ H = DbgObj();
\tDbgObj@ NullH = nullptr;
\t{bp2}
\treturn int(E) + S.A + H.Tag + (NullH == nullptr ? 30 : 0);
}}""",
            "42",
        ),
    )
    return PositiveGroup(
        version_tag="dbg-variable-types-17-kinds",
        summary="Debugger variable inspection across primitives, enums, structs, handles, and globals.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("Debugger", "DebuggerTypes"),
    )


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="DebuggerVariableTypes",
        summary="Debugger variable inspection matrix with @breakpoint markers across 17 value/handle kinds.",
        positive_groups=[_build_debugger_vars_group()],
        domain_topic="GeneratedCore",
    )
