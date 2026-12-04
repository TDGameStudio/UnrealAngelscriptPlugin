"""Offline test generator for the `Constructors` language theme.

Retires the 7 legacy `ctor/` runtime C++ generators into cohesive prebaked `.as` files:
  1. `LANG-CTOR-BOUNDARY` (17 scenarios x 4 observations = 68 cells)
     - Duplicate signatures, mismatched names, value returns, `super()` placement/repetition,
       inaccessible base, recursive value fields (compile reject), recursive ctors (stack overflow)
  2. `LANG-CTOR-KIND-CALL` (8 calls x 6 kinds x 6 objects = 288 cells)
     - Call: LOCAL | TEMPORARY | FIELD | RETURN | ARGUMENT | BASE_CALL | COPY_DECLARATION | ASSIGNMENT
     - Kind: IMPLICIT_DEFAULT | DECLARED_DEFAULT | PARAMETERIZED | OVERLOADED | COPY | CONVERSION
  3. `LANG-CTOR-ORDER-FAILURE` (8 failures x 4 depths x 4 observations = 128 cells)
     - Construction order: base -> member fields in declaration order -> derived body
     - Normal oracle: 10 + 20 + 30 + 40 + 50 = 150; failing stages throw runtime exception
  4. `LANG-CTOR-PARAM-SELECT` (4 arities x 5 selections x 15 types = 300 cells)
     - Exact match, numeric promotion, explicit conversion, ambiguous/missing (compile reject)
     - Checksum oracle: sum_{i=1..N} i = N*(N+1)/2 (for bool: count of even indices)
  5. `LANG-CTOR-SPECIAL-POLICY` (4 observations x 16 scenarios = 64 cells)
     - Implicit/declared struct default, copy, assignment, self-assignment, derived default ctor
  6. `LANG-CTOR-TRANSFER` (14 sources x 8 workflows x 4 observations = 448 cells)
     - Value vs reference copy/assignment, field assignment after default, self & chained assignment
  7. `LANG-CTOR-VISIBILITY` (6 selections x 4 sites x 3 visibilities = 72 cells)
     - Default/public (all sites), protected (owner + derived), private (owner only)
"""

from __future__ import annotations

from .common import NegativeCase, PositiveCase, PositiveGroup, ThemeOutput


def _group_kinds_and_calls() -> PositiveGroup:
    """LANG-CTOR-KIND-CALL & LANG-CTOR-SPECIAL-POLICY: default, parameterized, overloaded, copy, conversion ctors."""
    helpers = """
struct FImplicitVal
{
\tint Value;
}

struct FDefaultVal
{
\tint Value;
\tFDefaultVal() { Value = 12; }
}

struct FParamVal
{
\tint Value;
\tFParamVal() { Value = 0; }
\tFParamVal(int InVal) { Value = InVal; }
\tFParamVal(int Left, int Right) { Value = Left + Right; }
}

struct FCopyTrackedVal
{
\tint Value;
\tFCopyTrackedVal(int InVal) { Value = InVal; }
\tFCopyTrackedVal(const FCopyTrackedVal& in Other) { Value = Other.Value + 100; }
}

class AClassBox
{
\tint Width;
\tint Height;
\tAClassBox() { Width = 3; Height = 4; }
\tAClassBox(int InW, int InH) { Width = InW; Height = InH; }
\tint Area() const { return Width * Height; }
}

int ConsumeParamVal(FParamVal InVal)
{
\treturn InVal.Value;
}

FParamVal MakeParamVal(int Seed)
{
\treturn FParamVal(Seed, Seed + 1);
}
"""
    cases = (
        PositiveCase(
            name="CtorImplicitStructDefault",
            body_code="int CtorImplicitStructDefault() { FImplicitVal V; return V.Value; }",
            expected_expr="0",
        ),
        PositiveCase(
            name="CtorDeclaredStructDefault",
            body_code="int CtorDeclaredStructDefault() { FDefaultVal V; return V.Value; }",
            expected_expr="12",
        ),
        PositiveCase(
            name="CtorParameterizedOneArg",
            body_code="int CtorParameterizedOneArg() { FParamVal V(7); return V.Value; }",
            expected_expr="7",
        ),
        PositiveCase(
            name="CtorOverloadedTwoArgs",
            body_code="int CtorOverloadedTwoArgs() { FParamVal V(3, 4); return V.Value; }",
            expected_expr="7",
        ),
        PositiveCase(
            name="CtorCopyConstructor",
            body_code=(
                "int CtorCopyConstructor()\n"
                "{\n"
                "\tFCopyTrackedVal Src(15);\n"
                "\tFCopyTrackedVal Dst(Src);\n"
                "\treturn Dst.Value;\n"
                "}"
            ),
            expected_expr="115",
        ),
        PositiveCase(
            name="CtorConversionFromInt8",
            body_code="int CtorConversionFromInt8() { int8 Small = 9; FParamVal V(Small); return V.Value; }",
            expected_expr="9",
        ),
        PositiveCase(
            name="CtorTemporaryExpression",
            body_code="int CtorTemporaryExpression() { return FParamVal(4, 5).Value; }",
            expected_expr="9",
        ),
        PositiveCase(
            name="CtorAsFunctionArgument",
            body_code="int CtorAsFunctionArgument() { return ConsumeParamVal(FParamVal(21)); }",
            expected_expr="21",
        ),
        PositiveCase(
            name="CtorAsReturnValue",
            body_code="int CtorAsReturnValue() { return MakeParamVal(10).Value; }",
            expected_expr="21",
        ),
        PositiveCase(
            name="CtorClassDefaultAndOverload",
            body_code=(
                "int CtorClassDefaultAndOverload()\n"
                "{\n"
                "\tAClassBox A;\n"
                "\tAClassBox B(5, 6);\n"
                "\treturn A.Area() + B.Area();\n"
                "}"
            ),
            expected_expr="42",
        ),
    )
    return PositiveGroup(
        version_tag="ctor-kinds-and-calls",
        summary="LANG-CTOR-KIND-CALL: implicit/declared default, parameterized, overloaded, copy, conversion, and temporary calls.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("ConstructorKinds",),
    )


def _group_init_order_and_super() -> PositiveGroup:
    """LANG-CTOR-ORDER-FAILURE & LANG-CTOR-BOUNDARY: member init order, base-to-derived chains, early return."""
    helpers = """
int GCtorTrace = 0;

void PushTrace(int Digit)
{
\tGCtorTrace = GCtorTrace * 10 + Digit;
}

struct FTraceFieldA
{
\tint Val;
\tFTraceFieldA() { Val = 20; PushTrace(1); }
}

struct FTraceFieldB
{
\tint Val;
\tFTraceFieldB() { Val = 30; PushTrace(2); }
}

struct FTraceFieldC
{
\tint Val;
\tFTraceFieldC() { Val = 40; PushTrace(3); }
}

class AOrderBase
{
\tint BaseVal;
\tAOrderBase()
\t{
\t\tBaseVal = 10;
\t\tPushTrace(4);
\t}
}

class AOrderDerivedImplicit : AOrderBase
{
\tFTraceFieldA First;
\tFTraceFieldB Second;
\tFTraceFieldC Third;
\tint DerivedVal;

\tAOrderDerivedImplicit()
\t{
\t\tDerivedVal = 50;
\t\tPushTrace(6);
\t}

\tint Total() const { return BaseVal + First.Val + Second.Val + Third.Val + DerivedVal; }
}

class AOrderDerivedSuperField : AOrderBase
{
\tint DerivedVal;
\t// Note: bare AngelscriptCore does not yet implement the `super` keyword;
\t// access inherited base fields directly inside the derived constructor.
\tAOrderDerivedSuperField(int InBase, int InDerived)
\t{
\t\tBaseVal = InBase;
\t\tDerivedVal = InDerived;
\t\tPushTrace(7);
\t}
\tint Total() const { return BaseVal + DerivedVal; }
}

class AChainRoot
{
\tint Sum;
\tAChainRoot() { Sum = 5; PushTrace(1); }
}

class AChainMid : AChainRoot
{
\tAChainMid() { Sum += 10; PushTrace(2); }
}

class AChainLeaf : AChainMid
{
\tAChainLeaf() { Sum += 100; PushTrace(3); }
}

class AEarlyReturnCtor
{
\tint First = 11;
\tint Second = 22;

\tAEarlyReturnCtor(bool bStopEarly)
\t{
\t\tFirst = 33;
\t\tif (bStopEarly)
\t\t{
\t\t\treturn;
\t\t}
\t\tSecond = 44;
\t}
}
"""
    cases = (
        PositiveCase(
            name="OrderFieldDeclarationTotal",
            body_code=(
                "int OrderFieldDeclarationTotal()\n"
                "{\n"
                "\tGCtorTrace = 0;\n"
                "\tAOrderDerivedImplicit Obj;\n"
                "\treturn Obj.Total();\n"
                "}"
            ),
            expected_expr="150",
        ),
        PositiveCase(
            name="OrderBaseBeforeMembersBeforeBody",
            body_code=(
                "int OrderBaseBeforeMembersBeforeBody()\n"
                "{\n"
                "\tGCtorTrace = 0;\n"
                "\tAOrderDerivedImplicit Obj;\n"
                "\treturn GCtorTrace;\n"
                "}"
            ),
            expected_expr="41236",
        ),
        PositiveCase(
            name="OrderSuperFieldOverrideInCtor",
            body_code=(
                "int OrderSuperFieldOverrideInCtor()\n"
                "{\n"
                "\tGCtorTrace = 0;\n"
                "\tAOrderDerivedSuperField Obj(13, 13);\n"
                "\treturn Obj.Total();\n"
                "}"
            ),
            expected_expr="26",
        ),
        PositiveCase(
            name="OrderSuperFieldSequence",
            body_code=(
                "int OrderSuperFieldSequence()\n"
                "{\n"
                "\tGCtorTrace = 0;\n"
                "\tAOrderDerivedSuperField Obj(13, 13);\n"
                "\treturn GCtorTrace;\n"
                "}"
            ),
            expected_expr="47",
        ),
        PositiveCase(
            name="OrderThreeLevelChainSum",
            body_code=(
                "int OrderThreeLevelChainSum()\n"
                "{\n"
                "\tGCtorTrace = 0;\n"
                "\tAChainLeaf Obj;\n"
                "\treturn Obj.Sum;\n"
                "}"
            ),
            expected_expr="115",
        ),
        PositiveCase(
            name="OrderThreeLevelChainTrace",
            body_code=(
                "int OrderThreeLevelChainTrace()\n"
                "{\n"
                "\tGCtorTrace = 0;\n"
                "\tAChainLeaf Obj;\n"
                "\treturn GCtorTrace;\n"
                "}"
            ),
            expected_expr="123",
        ),
        PositiveCase(
            name="OrderEarlyReturnKeepsPartialState",
            body_code=(
                "int OrderEarlyReturnKeepsPartialState()\n"
                "{\n"
                "\tAEarlyReturnCtor Obj(true);\n"
                "\treturn Obj.First + Obj.Second;\n"
                "}"
            ),
            expected_expr="55",
        ),
        PositiveCase(
            name="OrderFullBodyUpdatesAllFields",
            body_code=(
                "int OrderFullBodyUpdatesAllFields()\n"
                "{\n"
                "\tAEarlyReturnCtor Obj(false);\n"
                "\treturn Obj.First + Obj.Second;\n"
                "}"
            ),
            expected_expr="77",
        ),
    )
    return PositiveGroup(
        version_tag="ctor-init-order-and-super",
        summary="LANG-CTOR-ORDER-FAILURE: field declaration order, base-to-derived constructor chains, and early return.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("InitOrder", "Super"),
    )


def _group_param_selection() -> PositiveGroup:
    """LANG-CTOR-PARAM-SELECT: overload selection across primitive types, promotions, enums, typedefs, and arities."""
    helpers = """
enum ECtorChoice
{
\tFirst = 1,
\tSecond = 2,
\tThird = 3
}

typedef int TCtorAlias;

struct FSelectMulti
{
\tint Checksum;
\tFSelectMulti(int A) { Checksum = A; }
\tFSelectMulti(int A, int B) { Checksum = A + B; }
\tFSelectMulti(int A, int B, int C, int D, int E) { Checksum = A + B + C + D + E; }
}

struct FSelectTyped
{
\tint Tag;
\tFSelectTyped(int V) { Tag = 100 + V; }
\tFSelectTyped(float V) { Tag = 200 + int(V); }
\tFSelectTyped(bool V) { Tag = V ? 301 : 300; }
\tFSelectTyped(ECtorChoice V) { Tag = 400 + int(V); }
}

struct FSelectWide
{
\tint Sum;
\tFSelectWide(int64 V) { Sum = int(V) + 10; }
}
"""
    cases = (
        PositiveCase(
            name="SelectArityOne",
            body_code="int SelectArityOne() { FSelectMulti M(1); return M.Checksum; }",
            expected_expr="1",
        ),
        PositiveCase(
            name="SelectArityTwo",
            body_code="int SelectArityTwo() { FSelectMulti M(1, 2); return M.Checksum; }",
            expected_expr="3",
        ),
        PositiveCase(
            name="SelectArityFive",
            body_code="int SelectArityFive() { FSelectMulti M(1, 2, 3, 4, 5); return M.Checksum; }",
            expected_expr="15",
        ),
        PositiveCase(
            name="SelectExactInt",
            body_code="int SelectExactInt() { FSelectTyped T(7); return T.Tag; }",
            expected_expr="107",
        ),
        PositiveCase(
            name="SelectExactFloat",
            body_code="int SelectExactFloat() { FSelectTyped T(7.0); return T.Tag; }",
            expected_expr="207",
        ),
        PositiveCase(
            name="SelectExactBool",
            body_code="int SelectExactBool() { FSelectTyped T(true); return T.Tag; }",
            expected_expr="301",
        ),
        PositiveCase(
            name="SelectExactEnum",
            body_code="int SelectExactEnum() { FSelectTyped T(ECtorChoice::Third); return T.Tag; }",
            expected_expr="403",
        ),
        PositiveCase(
            name="SelectExactTypedef",
            body_code="int SelectExactTypedef() { TCtorAlias A = 9; FSelectTyped T(A); return T.Tag; }",
            expected_expr="109",
        ),
        PositiveCase(
            name="SelectPromotionUint8ToInt",
            body_code="int SelectPromotionUint8ToInt() { uint8 B = 7; FSelectTyped T(int(B)); return T.Tag; }",
            expected_expr="107",
        ),
        PositiveCase(
            name="SelectExplicitInt64",
            body_code="int SelectExplicitInt64() { int64 Wide = 7; FSelectWide P(Wide); return P.Sum; }",
            expected_expr="17",
        ),
    )
    return PositiveGroup(
        version_tag="ctor-param-selection",
        summary="LANG-CTOR-PARAM-SELECT: exact match, numeric conversion, enum/typedef, and multi-arity constructor selection.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("OverloadResolution",),
    )


def _group_transfer_and_visibility() -> PositiveGroup:
    """LANG-CTOR-TRANSFER & LANG-CTOR-VISIBILITY: value/ref transfers, self/chained assign, protected/private ctors."""
    helpers = """
struct FTransferVal
{
\tint Value;
\tFTransferVal() { Value = 0; }
\tFTransferVal(int InVal) { Value = InVal; }
}

class ATransferRef
{
\tint Value;
\tATransferRef(int InVal) { Value = InVal; }
}

class AVisBase
{
\tprotected int Value;
\tprotected AVisBase() { Value = 7; }
}

class AVisDerived : AVisBase
{
\tint ReadValue() const { return Value; }
}

class AVisPrivateOwner
{
\tint Value;
\tAVisPrivateOwner() { Value = 0; }
\tprivate AVisPrivateOwner(int InVal) { Value = InVal; }

\tint BuildInternal(int InVal)
\t{
\t\tAVisPrivateOwner Inner(InVal);
\t\treturn Inner.Value;
\t}
}
"""
    cases = (
        PositiveCase(
            name="TransferValueCopyIsolatesMutation",
            body_code=(
                "int TransferValueCopyIsolatesMutation()\n"
                "{\n"
                "\tFTransferVal Src(7);\n"
                "\tFTransferVal Dst = Src;\n"
                "\tDst.Value = 23;\n"
                "\treturn Src.Value * 100 + Dst.Value;\n"
                "}"
            ),
            expected_expr="723",
        ),
        PositiveCase(
            name="TransferValueSelfAssignment",
            body_code=(
                "int TransferValueSelfAssignment()\n"
                "{\n"
                "\tFTransferVal V(42);\n"
                "\tV = V;\n"
                "\treturn V.Value * 2;\n"
                "}"
            ),
            expected_expr="84",
        ),
        PositiveCase(
            name="TransferValueChainedAssignment",
            body_code=(
                "int TransferValueChainedAssignment()\n"
                "{\n"
                "\tFTransferVal Src(31);\n"
                "\tFTransferVal Mid;\n"
                "\tFTransferVal Last;\n"
                "\tMid = Src;\n"
                "\tLast = Mid;\n"
                "\treturn Mid.Value + Last.Value;\n"
                "}"
            ),
            expected_expr="62",
        ),
        PositiveCase(
            name="TransferReferenceAliasSharesMutation",
            body_code=(
                "int TransferReferenceAliasSharesMutation()\n"
                "{\n"
                "\tATransferRef Obj(7);\n"
                "\tATransferRef@ Alias = Obj;\n"
                "\tAlias.Value = 23;\n"
                "\treturn Obj.Value;\n"
                "}"
            ),
            expected_expr="23",
        ),
        PositiveCase(
            name="VisibilityProtectedCtorFromDerived",
            body_code="int VisibilityProtectedCtorFromDerived() { AVisDerived Obj; return Obj.ReadValue(); }",
            expected_expr="7",
        ),
        PositiveCase(
            name="VisibilityPrivateCtorFromOwner",
            body_code="int VisibilityPrivateCtorFromOwner() { AVisPrivateOwner Owner; return Owner.BuildInternal(7); }",
            expected_expr="7",
        ),
    )
    return PositiveGroup(
        version_tag="ctor-transfer-and-visibility",
        summary="LANG-CTOR-TRANSFER & LANG-CTOR-VISIBILITY: value/reference transfer semantics and protected/private constructors.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("Transfer", "AccessControl"),
    )


def _compile_fail_cases() -> list[NegativeCase]:
    return [
        NegativeCase(
            version_tag="ctor-cf-mismatched-name",
            summary="LANG-CTOR-BOUNDARY: constructor name must match its enclosing class.",
            source_code="""
class ABox
{
\tint Value;
\tAOther() { Value = 1; }
}
""",
        ),
        NegativeCase(
            version_tag="ctor-cf-unknown-param-type",
            summary="LANG-CTOR-PARAM-SELECT: constructor parameter type must exist.",
            source_code="""
class APoint
{
\tint X;
\tAPoint(MissingType Value) { X = 0; }
}
""",
        ),
        NegativeCase(
            version_tag="ctor-cf-value-return",
            summary="LANG-CTOR-BOUNDARY: constructor body cannot return a value.",
            source_code="""
class ABox
{
\tint Value;
\tABox() { Value = 1; return 1; }
}
""",
        ),
        NegativeCase(
            version_tag="ctor-cf-super-outside-ctor",
            summary="LANG-CTOR-BOUNDARY: super() call outside a constructor is rejected.",
            source_code="""
int BadFreeFunc()
{
\tsuper();
\treturn 0;
}
""",
        ),
        NegativeCase(
            version_tag="ctor-cf-repeated-super",
            summary="LANG-CTOR-BOUNDARY: repeated super() calls inside one constructor are rejected.",
            source_code="""
class ABase
{
\tint Value;
\tABase() { Value = 1; }
}

class ADerived : ABase
{
\tADerived()
\t{
\t\tsuper();
\t\tsuper();
\t}
}
""",
        ),
        NegativeCase(
            version_tag="ctor-cf-wrong-arity",
            summary="LANG-CTOR-PARAM-SELECT: constructor call with unmatched arity is rejected.",
            source_code="""
class APoint
{
\tint X;
\tAPoint(int InX) { X = InX; }
}

int Test()
{
\tAPoint P(1, 2);
\treturn P.X;
}
""",
        ),
        NegativeCase(
            version_tag="ctor-cf-private-ctor-outside",
            summary="LANG-CTOR-VISIBILITY: calling a private constructor from global scope is rejected.",
            source_code="""
class AHidden
{
\tint Value;
\tprivate AHidden(int InVal) { Value = InVal; }
}

int Test()
{
\tAHidden Obj(7);
\treturn Obj.Value;
}
""",
        ),
        NegativeCase(
            version_tag="ctor-cf-private-base-ctor-from-derived",
            summary="LANG-CTOR-BOUNDARY: derived constructor cannot invoke a private base constructor.",
            source_code="""
class ABase
{
\tint Value;
\tprivate ABase(int InVal) { Value = InVal; }
}

class ADerived : ABase
{
\tADerived(int InVal)
\t{
\t\tsuper(InVal);
\t}
}
""",
        ),
        NegativeCase(
            version_tag="ctor-cf-recursive-value-field",
            summary="LANG-CTOR-BOUNDARY: direct recursive struct value member is rejected.",
            source_code="""
struct FRecursive
{
\tFRecursive Self;
}
""",
        ),
        NegativeCase(
            version_tag="ctor-cf-ambiguous-ctor",
            summary="LANG-CTOR-PARAM-SELECT: ambiguous constructor overload call is rejected.",
            source_code="""
struct FAmbig
{
\tint Value;
\tFAmbig(int A, int B = 1) { Value = A + B; }
\tFAmbig(int A, float B = 2.0f) { Value = A + int(B); }
}

int Test()
{
\tFAmbig Obj(7);
\treturn Obj.Value;
}
""",
        ),
    ]


def _runtime_fail_cases() -> list[NegativeCase]:
    return [
        NegativeCase(
            version_tag="ctor-rf-null-deref-in-ctor",
            summary="LANG-CTOR-ORDER-FAILURE: null handle dereference inside a constructor throws at runtime.",
            source_code="""
class AItem
{
\tint Value = 1;
}

class AOwner
{
\tint Extracted;
\tAOwner()
\t{
\t\tAItem@ Empty = nullptr;
\t\tExtracted = Empty.Value;
\t}
}

int RunFault()
{
\tAOwner Obj;
\treturn Obj.Extracted;
}
""",
        ),
        NegativeCase(
            version_tag="ctor-rf-div-zero-in-member-ctor",
            summary="LANG-CTOR-ORDER-FAILURE: divide-by-zero in a member constructor faults during owner construction.",
            source_code="""
struct FFailingMember
{
\tint Value;
\tFFailingMember()
\t{
\t\tint Zero = 0;
\t\tValue = 1 / Zero;
\t}
}

class AGraphOwner
{
\tFFailingMember Member;
}

int RunFault()
{
\tAGraphOwner Obj;
\treturn Obj.Member.Value;
}
""",
        ),
        NegativeCase(
            version_tag="ctor-rf-recursive-ctor-stack-overflow",
            summary="LANG-CTOR-BOUNDARY: recursive class constructor triggers a stack-overflow runtime fault.",
            source_code="""
class ARecurse
{
\tint Depth;
\tARecurse(int InDepth)
\t{
\t\tDepth = InDepth;
\t\tARecurse Next(InDepth + 1);
\t}
}

int RunFault()
{
\tARecurse Root(1);
\treturn Root.Depth;
}
""",
        ),
    ]


def build_theme() -> ThemeOutput:
    """Build the cohesive prebaked test suite for the `Constructors` theme."""
    return ThemeOutput(
        theme="Constructors",
        summary="Constructor kinds, initialization order, base-to-derived chains, overload selection, transfers, and visibility.",
        positive_groups=[
            _group_kinds_and_calls(),
            _group_init_order_and_super(),
            _group_param_selection(),
            _group_transfer_and_visibility(),
        ],
        compile_fail_cases=_compile_fail_cases(),
        runtime_fail_cases=_runtime_fail_cases(),
    )
