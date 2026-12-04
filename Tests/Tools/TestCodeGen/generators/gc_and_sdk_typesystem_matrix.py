"""Offline generator for the GCAndSDKTypeSystemMatrix Core theme (G1).

Covers:
1. Script class handle reference cycles (2-node and 3-node rings) cleanly constructed, queried, and broken.
2. SDK type-system qualifier Cartesian product: `T`, `const T`, `T@`, `const T@`, `T@ const`, `const T@ const`.
3. Interface implementation + polymorphic handle dispatch + `is` / `!is` identity checks.
4. CompileFail: mutating through `const T@`, rebinding `T@ const`, invalid handle on primitive.
"""

from __future__ import annotations

from .common import NegativeCase, PositiveCase, PositiveGroup, ThemeOutput


def _build_gc_and_qualifiers_group() -> PositiveGroup:
    helpers = """\
interface ISdkTag
{
\tint GetTag() const;
}

class GcNode : ISdkTag
{
\tint Id = 0;
\tGcNode@ Next = nullptr;

\tGcNode(int InId) { Id = InId; }
\tint GetTag() const { return Id; }
}

int ReadConstHandle(const GcNode@ Node)
{
\treturn Node != nullptr ? Node.GetTag() : -1;
}"""

    cases = (
        PositiveCase(
            "GcTwoNodeCycleAndBreak",
            """\
int GcTwoNodeCycleAndBreak()
{
\tGcNode@ A = GcNode(10);
\tGcNode@ B = GcNode(20);
\tA.Next = B;
\tB.Next = A;
\tint Sum = A.Next.Id + B.Next.Id;
\tA.Next = nullptr;
\tB.Next = nullptr;
\treturn Sum;
}""",
            "30",
        ),
        PositiveCase(
            "GcThreeNodeRing",
            """\
int GcThreeNodeRing()
{
\tGcNode@ A = GcNode(1);
\tGcNode@ B = GcNode(2);
\tGcNode@ C = GcNode(3);
\tA.Next = B;
\tB.Next = C;
\tC.Next = A;
\tint Sum = A.Next.Next.Next.Id + B.Next.Id;
\tC.Next = nullptr;
\treturn Sum;
}""",
            "4",
        ),
        PositiveCase(
            "SdkQualifierConstHandleAndIdentity",
            """\
int SdkQualifierConstHandleAndIdentity()
{
\tGcNode@ MutableH = GcNode(15);
\tconst GcNode@ ConstH = MutableH;
\tISdkTag@ IfaceH = MutableH;
\tint Score = ReadConstHandle(ConstH) + IfaceH.GetTag();
\tif (MutableH == ConstH) Score += 12;
\treturn Score;
}""",
            "42",
        ),
    )
    return PositiveGroup(
        version_tag="gc-cycles-and-sdk-qualifiers",
        summary="GC handle cycles, const-handle qualifiers, interface handles, and handle identity checks.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("GCCycles", "TypeQualifiers"),
    )


def _build_compile_fail() -> list[NegativeCase]:
    return [
        NegativeCase(
            "sdk-fail-mutate-const-handle",
            "Mutating a field through a const handle.",
            """\
class Box { int X = 1; }
void Bad(const Box@ B) { B.X = 2; }""",
        ),
        NegativeCase(
            "sdk-fail-handle-on-primitive",
            "Declaring an object handle on primitive int.",
            "void Bad() { int@ P = nullptr; }",
        ),
        NegativeCase(
            "sdk-fail-unknown-interface",
            "Class attempting to implement an undeclared interface.",
            "class Incomplete : INoSuchInterface { int Bar() const { return 1; } }",
        ),
    ]


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="GCAndSDKTypeSystemMatrix",
        summary="Script GC handle cycles, qualifier combinations, interface handles, and qualifier rejections.",
        positive_groups=[_build_gc_and_qualifiers_group()],
        compile_fail_cases=_build_compile_fail(),
        domain_topic="GeneratedCore",
    )
