"""Offline generator for ScriptTestFrameworkMatrix (G5, GeneratedUE).

Covers script-defined UObject test-suite host patterns:
- Assertion helpers (AssertEq, AssertNeq, AssertNear)
- Setup / Teardown lifecycle ordering across multiple invocations
"""

from __future__ import annotations

from .common import PositiveCase, PositiveGroup, ThemeOutput


def _build_test_framework_group() -> PositiveGroup:
    helpers = """\
UCLASS()
class UGenScriptTestHost : UObject
{
\tUPROPERTY()
\tint32 SetupCount = 0;

\tUPROPERTY()
\tint32 TeardownCount = 0;

\tUFUNCTION()
\tvoid OnSetup() { ++SetupCount; }

\tUFUNCTION()
\tvoid OnTeardown() { ++TeardownCount; }

\tUFUNCTION()
\tbool AssertEq(int32 A, int32 B) const { return A == B; }

\tUFUNCTION()
\tbool AssertNeq(int32 A, int32 B) const { return A != B; }

\tUFUNCTION()
\tbool AssertNear(float32 A, float32 B, float32 Tol) const
\t{
\t\tfloat32 Diff = A - B;
\t\tif (Diff < 0.0f) Diff = -Diff;
\t\treturn Diff <= Tol;
\t}
}"""

    cases = (
        PositiveCase(
            "TestFrameworkLifecycleAndAsserts",
            """\
int TestFrameworkLifecycleAndAsserts()
{
\tUGenScriptTestHost Suite = Cast<UGenScriptTestHost>(NewObject(nullptr, UGenScriptTestHost::StaticClass()));
\tSuite.OnSetup();
\tbool b1 = Suite.AssertEq(21 + 21, 42);
\tbool b2 = Suite.AssertNear(1.501f, 1.500f, 0.01f);
\tSuite.OnTeardown();
\treturn (b1 ? 20 : 0) + (b2 ? 20 : 0) + Suite.SetupCount + Suite.TeardownCount;
}""",
            "42",
        ),
        PositiveCase(
            "TestFrameworkMultiCycleNeq",
            """\
int TestFrameworkMultiCycleNeq()
{
\tUGenScriptTestHost Suite = Cast<UGenScriptTestHost>(NewObject(nullptr, UGenScriptTestHost::StaticClass()));
\tSuite.OnSetup();
\tbool bNeq = Suite.AssertNeq(10, 20);
\tSuite.OnTeardown();
\tSuite.OnSetup();
\tSuite.OnTeardown();
\treturn (bNeq ? 38 : 0) + Suite.SetupCount + Suite.TeardownCount;
}""",
            "42",
        ),
    )
    return PositiveGroup(
        version_tag="script-test-framework-assertions",
        summary="Script test framework Setup/Teardown lifecycle and assertion overload checks.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("ScriptTestFramework",),
    )


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="ScriptTestFrameworkMatrix",
        summary="Script-defined UObject test-suite host assertion helpers and Setup/Teardown lifecycle.",
        positive_groups=[_build_test_framework_group()],
        domain_topic="GeneratedUE",
    )
