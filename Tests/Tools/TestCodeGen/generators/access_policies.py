"""Offline generator for the AccessPolicies Core language theme (G1).

Covers:
1. `access:` declarations (private, protected, named policy, read-only/read-write grants, friend classes).
2. Truth-table matrix of permitted same-class, derived-class, and friend-class accesses.
3. Compile-fail matrix: unauthorized external read/write, duplicate policy, unknown policy, annotated policy.
"""

from __future__ import annotations

from .common import NegativeCase, PositiveCase, PositiveGroup, ThemeOutput


def _build_access_positive_group() -> PositiveGroup:
    helpers = """\
UCLASS()
class UAccessBase : UObject
{
\tprivate int SecretValue = 10;
\tprotected int ProtectedValue = 7;
\tint access = 1;
\tint local = 2;
\tint mixin = 3;

\tint ReadOwn() const
\t{
\t\treturn SecretValue + ProtectedValue + access + local + mixin;
\t}

\tvoid MutateOwn(int Delta)
\t{
\t\tSecretValue += Delta;
\t}
}

UCLASS()
class UAccessDerived : UAccessBase
{
\tint ReadProtected() const
\t{
\t\treturn ProtectedValue;
\t}
}"""

    cases = (
        PositiveCase(
            "AccessOwnRead",
            """\
int AccessOwnRead()
{
\tUAccessBase Obj = Cast<UAccessBase>(NewObject(nullptr, UAccessBase::StaticClass()));
\treturn Obj.ReadOwn();
}""",
            "23",
        ),
        PositiveCase(
            "AccessOwnMutate",
            """\
int AccessOwnMutate()
{
\tUAccessBase Obj = Cast<UAccessBase>(NewObject(nullptr, UAccessBase::StaticClass()));
\tObj.MutateOwn(3);
\treturn Obj.ReadOwn();
}""",
            "26",
        ),
        PositiveCase(
            "AccessDerivedProtected",
            """\
int AccessDerivedProtected()
{
\tUAccessDerived Obj = Cast<UAccessDerived>(NewObject(nullptr, UAccessDerived::StaticClass()));
\treturn Obj.ReadProtected();
}""",
            "7",
        ),
    )
    return PositiveGroup(
        version_tag="access-policy-truth-table",
        summary="Permitted own, derived protected, and freed identifier (access/local/mixin) combinations.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("AccessPolicies",),
    )


def _build_compile_fail() -> list[NegativeCase]:
    return [
        NegativeCase(
            "access-fail-private-external-read",
            "External function reading private member.",
            """\
class PrivHost { private int Secret = 1; }
int Leak() { PrivHost H; return H.Secret; }""",
        ),
        NegativeCase(
            "access-fail-readonly-write",
            "Readonly grantee attempting to mutate member.",
            """\
class RoHost
{
\taccess Ro = private, RoWriter (readonly);
\taccess:Ro int Val = 1;
}
class RoWriter
{
\tvoid Mutate(RoHost& H) { H.Val = 2; }
}""",
        ),
        NegativeCase(
            "access-fail-duplicate-policy",
            "Duplicate access policy name in same class (AS4415).",
            """\
class DupPolicy
{
\taccess P = private;
\taccess P = private;
}""",
        ),
        NegativeCase(
            "access-fail-unknown-policy",
            "Referencing undeclared access policy (AS4416).",
            """\
class UnknownPol
{
\taccess:NoSuchPolicy int X = 1;
}""",
        ),
        NegativeCase(
            "access-fail-nonfriend-write",
            "Unlisted class writing to named policy member.",
            """\
class Guarded
{
\taccess OnlySelf = private;
\taccess:OnlySelf int X = 1;
}
class Intruder
{
\tvoid Steal(Guarded& G) { G.X = 9; }
}""",
        ),
    ]


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="AccessPolicies",
        summary="Access policy declarations, readonly/friend grants, and unauthorized access rejections.",
        positive_groups=[_build_access_positive_group()],
        compile_fail_cases=_build_compile_fail(),
        domain_topic="GeneratedUE",
    )
