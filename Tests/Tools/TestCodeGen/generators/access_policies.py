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
class AccessBase
{
\taccess Internal = class, AccessFriend;
\taccess ReadOnly = class, AccessReader (readonly);

\taccess:Internal
\tint SecretValue = 10;

\taccess:ReadOnly
\tint ExposedValue = 25;

\tprotected int ProtectedValue = 7;

\tint ReadOwn() const
\t{
\t\treturn SecretValue + ExposedValue + ProtectedValue;
\t}

\tvoid MutateOwn(int Delta)
\t{
\t\tSecretValue += Delta;
\t\tExposedValue += Delta;
\t}
}

class AccessDerived : AccessBase
{
\tint ReadProtected() const
\t{
\t\treturn ProtectedValue;
\t}
}

class AccessFriend
{
\tint BumpSecret(AccessBase& Target, int Delta)
\t{
\t\tTarget.SecretValue += Delta;
\t\treturn Target.SecretValue;
\t}
}

class AccessReader
{
\tint Inspect(const AccessBase& Target)
\t{
\t\treturn Target.ExposedValue;
\t}
}"""

    cases = (
        PositiveCase(
            "AccessOwnRead",
            """\
int AccessOwnRead()
{
\tAccessBase Obj;
\treturn Obj.ReadOwn();
}""",
            "42",
        ),
        PositiveCase(
            "AccessOwnMutate",
            """\
int AccessOwnMutate()
{
\tAccessBase Obj;
\tObj.MutateOwn(3);
\treturn Obj.ReadOwn();
}""",
            "48",
        ),
        PositiveCase(
            "AccessDerivedProtected",
            """\
int AccessDerivedProtected()
{
\tAccessDerived Obj;
\treturn Obj.ReadProtected();
}""",
            "7",
        ),
        PositiveCase(
            "AccessFriendWrite",
            """\
int AccessFriendWrite()
{
\tAccessBase Obj;
\tAccessFriend Friend;
\treturn Friend.BumpSecret(Obj, 5);
}""",
            "15",
        ),
        PositiveCase(
            "AccessReaderReadOnly",
            """\
int AccessReaderReadOnly()
{
\tAccessBase Obj;
\tAccessReader Reader;
\treturn Reader.Inspect(Obj);
}""",
            "25",
        ),
    )
    return PositiveGroup(
        version_tag="access-policy-truth-table",
        summary="Permitted own, derived, friend-write, and readonly access policy combinations.",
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
\taccess Ro = class, RoWriter (readonly);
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
\taccess P = class;
\taccess P = class;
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
\taccess OnlySelf = class;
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
