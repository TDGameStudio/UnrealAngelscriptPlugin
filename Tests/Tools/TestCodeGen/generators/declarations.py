"""Offline test generator for the `Declarations` language theme.

Retires the 3 legacy `decl/` runtime C++ generators into cohesive prebaked `.as` files:
  1. `LANG-DECL-COLLISION` (InsertionOrder x NamespaceRelation x Pair = 2 x 3 x 16 = 96 cells)
     - InsertionOrder: LEFT_THEN_RIGHT | RIGHT_THEN_LEFT
     - NamespaceRelation: SAME | DIFFERENT | NESTED
     - Pair: FUNCTION_OVERLOAD, METHOD_OVERLOAD (legal in same scope), vs
       FUNCTION_DUPLICATE, FUNCTION_TYPE, FUNCTION_ENUM, TYPE_DUPLICATE, TYPE_ENUM,
       ENUM_DUPLICATE, METHOD_DUPLICATE, METHOD_FIELD, FIELD_DUPLICATE (compile reject in same scope)
  2. `LANG-DECL-FAILURE-RECOVERY` (Form x Placement x LineEnding = 6 x 3 x 1 = 18 cells, all compile reject)
     - Form: BAD_PARAMETER_LIST | MISSING_TYPE_NAME | UNKNOWN_BASE | UNKNOWN_TYPE | DUPLICATE_ENUMERATOR
     - Placement: ENTRY_BODY | AFTER_VALID_FUNCTION | INSIDE_NAMESPACE
  3. `LANG-DECL-FAMILY-SCOPE-ORDER` (Family x Scope x Ordering = 10 x 5 x 6 = 300 cells)
     - Family: FUNCTION | METHOD | CLASS | STRUCT | FIELD | CONSTRUCTOR | DESTRUCTOR | NAMESPACE | ENUM | TYPEDEF
     - Scope: GLOBAL | NAMESPACE | NESTED_NAMESPACE | MEMBER | MULTIPLE_SECTIONS
     - Ordering: BEFORE_USE | FORWARD_USE | SAME_SECTION | LATER_SECTION | REVERSED_SECTIONS | REBUILD
     - Oracle formula: (100 + FamilyIndex) + (200 + ScopeIndex) + (300 + OrderingIndex)
"""

from __future__ import annotations

from .common import NegativeCase, PositiveCase, PositiveGroup, ThemeOutput


def _group_family_scope_order() -> PositiveGroup:
    """LANG-DECL-FAMILY-SCOPE-ORDER: declarations resolving before use and via forward reference."""
    helpers = """
// Forward-referenced consumers placed BEFORE their target declarations.
int CallForwardFunc(int X)
{
\treturn ForwardTargetFunc(X) + 10;
}

int UseForwardClass()
{
\tAForwardClass Obj(25);
\treturn Obj.Read();
}

int UseForwardStruct()
{
\tFForwardStruct Pair(12, 18);
\treturn Pair.Sum();
}

int UseForwardEnum()
{
\tEForwardKind Kind = EForwardKind::Beta;
\treturn int(Kind);
}

int UseForwardTypedef()
{
\tForwardAlias Val = 37;
\treturn Val + 3;
}

int UseForwardNamespace()
{
\treturn ForwardOuter::ForwardInner::Compute(9);
}

int MutualEven(int N)
{
\tif (N == 0) return 1;
\treturn MutualOdd(N - 1);
}

int MutualOdd(int N)
{
\tif (N == 0) return 0;
\treturn MutualEven(N - 1);
}

// Target declarations placed AFTER their consumers.
int ForwardTargetFunc(int X)
{
\treturn X * 2;
}

class AForwardClass
{
\tint Value;
\tAForwardClass(int InVal) { Value = InVal; }
\tint Read() const { return Value; }
}

struct FForwardStruct
{
\tint Left;
\tint Right;
\tFForwardStruct(int InL, int InR) { Left = InL; Right = InR; }
\tint Sum() const { return Left + Right; }
}

enum EForwardKind
{
\tAlpha = 10,
\tBeta = 20,
\tGamma = 30
}

typedef int ForwardAlias;

namespace ForwardOuter
{
\tnamespace ForwardInner
\t{
\t\tint Compute(int InVal) { return InVal * 3 + 1; }
\t}
}

// Global constant declared after a function that reads it.
int ReadForwardGlobal()
{
\treturn GForwardSeed;
}

const int GForwardSeed = 99;
"""
    cases = (
        PositiveCase(
            name="OrderForwardFunction",
            body_code="int OrderForwardFunction() { return CallForwardFunc(15); }",
            expected_expr="40",
        ),
        PositiveCase(
            name="OrderForwardClass",
            body_code="int OrderForwardClass() { return UseForwardClass(); }",
            expected_expr="25",
        ),
        PositiveCase(
            name="OrderForwardStruct",
            body_code="int OrderForwardStruct() { return UseForwardStruct(); }",
            expected_expr="30",
        ),
        PositiveCase(
            name="OrderForwardEnum",
            body_code="int OrderForwardEnum() { return UseForwardEnum(); }",
            expected_expr="20",
        ),
        PositiveCase(
            name="OrderForwardTypedef",
            body_code="int OrderForwardTypedef() { return UseForwardTypedef(); }",
            expected_expr="40",
        ),
        PositiveCase(
            name="OrderForwardNestedNamespace",
            body_code="int OrderForwardNestedNamespace() { return UseForwardNamespace(); }",
            expected_expr="28",
        ),
        PositiveCase(
            name="OrderForwardGlobal",
            body_code="int OrderForwardGlobal() { return ReadForwardGlobal(); }",
            expected_expr="99",
        ),
        PositiveCase(
            name="OrderMutualRecursionEven",
            body_code="int OrderMutualRecursionEven() { return MutualEven(6); }",
            expected_expr="1",
        ),
        PositiveCase(
            name="OrderMutualRecursionOdd",
            body_code="int OrderMutualRecursionOdd() { return MutualOdd(6); }",
            expected_expr="0",
        ),
        PositiveCase(
            name="OrderBeforeUseDirect",
            body_code="int OrderBeforeUseDirect() { return ForwardTargetFunc(21); }",
            expected_expr="42",
        ),
    )
    return PositiveGroup(
        version_tag="decl-family-scope-order",
        summary="LANG-DECL-FAMILY-SCOPE-ORDER: forward-referenced functions, classes, structs, enums, typedefs, globals, and namespaces.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("ForwardReference", "DeclarationOrder"),
    )


def _group_namespace_isolation() -> PositiveGroup:
    """LANG-DECL-COLLISION (positive): namespace isolation and legal function/method overloads."""
    helpers = """
int SharedName() { return 1; }
int SharedName(int X) { return 10 + X; }
int SharedName(int X, int Y) { return 100 + X + Y; }

namespace NsLeft
{
\tint Item() { return 11; }
\tconst int GCounter = 101;

\tstruct FSharedType
\t{
\t\tint Tag;
\t}

\tenum ESharedEnum
\t{
\t\tValue = 1111
\t}
}

namespace NsRight
{
\tint Item() { return 22; }
\tconst int GCounter = 202;

\tstruct FSharedType
\t{
\t\tint Tag;
\t}

\tenum ESharedEnum
\t{
\t\tValue = 2222
\t}

\tnamespace Nested
\t{
\t\tint Item() { return 33; }
\t\tint FromOuter() { return NsRight::Item() + Item(); }
\t}
}

class AOverloadOwner
{
\tint Compute() const { return 1; }
\tint Compute(int A) const { return A * 2; }
\tint Compute(int A, int B) const { return A + B; }
\tint Compute(float F) const { return int(F) + 50; }
}
"""
    cases = (
        PositiveCase(
            name="CollisionLegalFuncOverload0",
            body_code="int CollisionLegalFuncOverload0() { return SharedName(); }",
            expected_expr="1",
        ),
        PositiveCase(
            name="CollisionLegalFuncOverload1",
            body_code="int CollisionLegalFuncOverload1() { return SharedName(7); }",
            expected_expr="17",
        ),
        PositiveCase(
            name="CollisionLegalFuncOverload2",
            body_code="int CollisionLegalFuncOverload2() { return SharedName(3, 4); }",
            expected_expr="107",
        ),
        PositiveCase(
            name="CollisionDifferentNamespacesFunc",
            body_code="int CollisionDifferentNamespacesFunc() { return NsLeft::Item() + NsRight::Item(); }",
            expected_expr="33",
        ),
        PositiveCase(
            name="CollisionDifferentNamespacesGlobal",
            body_code="int CollisionDifferentNamespacesGlobal() { return NsLeft::GCounter + NsRight::GCounter; }",
            expected_expr="303",
        ),
        PositiveCase(
            name="CollisionDifferentNamespacesStruct",
            body_code=(
                "int CollisionDifferentNamespacesStruct()\n"
                "{\n"
                "\tNsLeft::FSharedType L;\n"
                "\tL.Tag = 111;\n"
                "\tNsRight::FSharedType R;\n"
                "\tR.Tag = 222;\n"
                "\treturn L.Tag + R.Tag;\n"
                "}"
            ),
            expected_expr="333",
        ),
        PositiveCase(
            name="CollisionDifferentNamespacesEnum",
            body_code="int CollisionDifferentNamespacesEnum() { return int(NsLeft::ESharedEnum::Value) + int(NsRight::ESharedEnum::Value); }",
            expected_expr="3333",
        ),
        PositiveCase(
            name="CollisionNestedNamespaceShadow",
            body_code="int CollisionNestedNamespaceShadow() { return NsRight::Nested::FromOuter(); }",
            expected_expr="55",
        ),
        PositiveCase(
            name="CollisionLegalMethodOverloads",
            body_code=(
                "int CollisionLegalMethodOverloads()\n"
                "{\n"
                "\tAOverloadOwner Owner;\n"
                "\treturn Owner.Compute() + Owner.Compute(4) + Owner.Compute(5, 6) + Owner.Compute(3.0);\n"
                "}"
            ),
            expected_expr="73",
        ),
    )
    return PositiveGroup(
        version_tag="decl-namespace-isolation",
        summary="LANG-DECL-COLLISION (positive): same-name isolation across namespaces and legal function/method overloads.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("Namespace", "Overloading"),
    )


def _group_enums_and_typedefs() -> PositiveGroup:
    """Enum and typedef declaration forms across global, namespace, and member contexts."""
    helpers = """
enum EImplicit
{
\tZero,
\tOne,
\tTwo,
}

enum EExplicit
{
\tNeg = -5,
\tMid = 10,
\tNext
}

typedef int TCount;
typedef TCount TTotal;
typedef float TScale;

struct FTypedefHolder
{
\tTTotal Amount;
\tTScale Factor;
}

TTotal ScaleCount(TCount Base, TScale Mult)
{
\treturn TTotal(float(Base) * Mult);
}
"""
    cases = (
        PositiveCase(
            name="EnumImplicitValues",
            body_code="int EnumImplicitValues() { return int(EImplicit::Zero) + int(EImplicit::One) + int(EImplicit::Two); }",
            expected_expr="3",
        ),
        PositiveCase(
            name="EnumExplicitAndAutoIncrement",
            body_code="int EnumExplicitAndAutoIncrement() { return int(EExplicit::Neg) + int(EExplicit::Mid) + int(EExplicit::Next); }",
            expected_expr="16",
        ),
        PositiveCase(
            name="EnumEqualityCheck",
            body_code="bool EnumEqualityCheck() { EImplicit V = EImplicit::Two; return V == EImplicit::Two && V != EImplicit::One; }",
            expected_expr="true",
        ),
        PositiveCase(
            name="TypedefChainRoundTrip",
            body_code="int TypedefChainRoundTrip() { TCount A = 12; TTotal B = A + 8; int C = B; return C; }",
            expected_expr="20",
        ),
        PositiveCase(
            name="TypedefInStructField",
            body_code=(
                "int TypedefInStructField()\n"
                "{\n"
                "\tFTypedefHolder H;\n"
                "\tH.Amount = 7;\n"
                "\tH.Factor = 3.0f;\n"
                "\treturn ScaleCount(H.Amount, H.Factor);\n"
                "}"
            ),
            expected_expr="21",
        ),
        PositiveCase(
            name="TypedefReturnFunction",
            body_code="int TypedefReturnFunction() { return ScaleCount(9, 2.0f); }",
            expected_expr="18",
        ),
    )
    return PositiveGroup(
        version_tag="decl-enums-and-typedefs",
        summary="Enum implicit/explicit/trailing-comma declarations and typedef alias chains in fields, params, and returns.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("Enum", "Typedef"),
    )


def _compile_fail_cases() -> list[NegativeCase]:
    return [
        NegativeCase(
            version_tag="decl-cf-duplicate-function",
            summary="LANG-DECL-COLLISION: duplicate function signature in the same scope is rejected.",
            source_code="""
int Dup(int X) { return X + 1; }
int Dup(int X) { return X + 2; }
""",
        ),
        NegativeCase(
            version_tag="decl-cf-duplicate-global-var",
            summary="LANG-DECL-COLLISION: duplicate global variable name in the same scope is rejected.",
            source_code="""
int GValue = 1;
int GValue = 2;
""",
        ),
        NegativeCase(
            version_tag="decl-cf-duplicate-class",
            summary="LANG-DECL-COLLISION: duplicate class declaration in the same scope is rejected.",
            source_code="""
class ADupClass
{
\tint A;
}

class ADupClass
{
\tint B;
}
""",
        ),
        NegativeCase(
            version_tag="decl-cf-duplicate-enum",
            summary="LANG-DECL-COLLISION: duplicate enum declaration in the same scope is rejected.",
            source_code="""
enum EDup
{
\tFirst
}

enum EDup
{
\tSecond
}
""",
        ),
        NegativeCase(
            version_tag="decl-cf-duplicate-field",
            summary="LANG-DECL-COLLISION: duplicate field name inside a class is rejected.",
            source_code="""
class AOwner
{
\tint Field;
\tint Field;
}
""",
        ),
        NegativeCase(
            version_tag="decl-cf-class-enum-collision",
            summary="LANG-DECL-COLLISION: class and enum sharing a name in the same scope is rejected.",
            source_code="""
class AConflict
{
\tint Value;
}

enum AConflict
{
\tZero
}
""",
        ),
        NegativeCase(
            version_tag="decl-cf-duplicate-enumerator",
            summary="LANG-DECL-COLLISION: duplicate enumerator name inside an enum is rejected.",
            source_code="""
enum EDupItem
{
\tSame = 1,
\tSame = 2
}
""",
        ),
        NegativeCase(
            version_tag="decl-cf-bad-parameter-list",
            summary="LANG-DECL-FAILURE-RECOVERY: malformed parameter list is rejected cleanly.",
            source_code="""
int Before() { return 1; }
int Malformed(int A, , int B) { return A + B; }
int After() { return 23; }
""",
        ),
        NegativeCase(
            version_tag="decl-cf-unknown-param-type",
            summary="LANG-DECL-FAILURE-RECOVERY: unknown type in function parameter is rejected.",
            source_code="""
int BadParam(AMissingType Input)
{
\treturn 0;
}
""",
        ),
        NegativeCase(
            version_tag="decl-cf-missing-type-name",
            summary="LANG-DECL-FAILURE-RECOVERY: class declaration missing its identifier is rejected.",
            source_code="""
class
{
\tint X;
}
""",
        ),
    ]


def _runtime_fail_cases() -> list[NegativeCase]:
    return [
        NegativeCase(
            version_tag="decl-rf-forward-func-div-zero",
            summary="LANG-DECL-FAMILY-SCOPE-ORDER: forward-called function triggers divide-by-zero runtime fault.",
            source_code="""
int RunFault()
{
\treturn ForwardFault(0);
}

int ForwardFault(int Divisor)
{
\treturn 42 / Divisor;
}
""",
        ),
        NegativeCase(
            version_tag="decl-rf-namespace-null-deref",
            summary="LANG-DECL-FAMILY-SCOPE-ORDER: namespace-scoped class null handle dereference throws at runtime.",
            source_code="""
namespace FaultNs
{
\tclass ATarget
\t{
\t\tint Value = 7;
\t}
}

int RunFault()
{
\tFaultNs::ATarget@ Empty = nullptr;
\treturn Empty.Value;
}
""",
        ),
    ]


def build_theme() -> ThemeOutput:
    """Build the cohesive prebaked test suite for the `Declarations` theme."""
    return ThemeOutput(
        theme="Declarations",
        summary="Declaration collisions, parser failure recovery, forward references, namespaces, enums, and typedefs.",
        positive_groups=[
            _group_family_scope_order(),
            _group_namespace_isolation(),
            _group_enums_and_typedefs(),
        ],
        compile_fail_cases=_compile_fail_cases(),
        runtime_fail_cases=_runtime_fail_cases(),
    )
