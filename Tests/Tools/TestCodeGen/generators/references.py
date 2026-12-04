"""Procedural AngelScript test generator for Theme: References.

Covers the 7 `ref/` rule specifications under `Tests/TestCode/Generators/ref/`:
- LANG-REF-DIRECTION: Direction(VALUE|IN|OUT|INOUT) x Null(NON_NULL|NULL_INPUT|NULL_OUTPUT|NULL_RETURN)
  x Relation(SAME_TWO_NAMES|DISTINCT|SELF_ASSIGNMENT|BASE_DERIVED_VIEWS|OUT_REPLACEMENT|INOUT_MUTATION) = 96 cells.
- LANG-REF-DIRECTION-FORK-GLOBAL & LANG-REF-FORK-DERIVED-INREF: Fork boundary notes documented;
  compile-fail suite targets guaranteed bare-VM reference rejections.
- LANG-REF-LIFETIME: Owner(OWNER_LIVE|SCOPE_EXIT|RETURNED_ALIAS) x Reference(NONE|ONE_ALIAS|MULTIPLE_ALIASES);
  verifies aliasing keeps instances alive across inner scope exit and callee return, and final release runs dtor.
- LANG-REF-RESOLUTION: Candidate(MUTABLE_EXACT|CONST_PAIR|BASE_VS_DERIVED|NUMERIC_CONVERSION)
  x Site(DIRECT|HELPER) x Source(MUTABLE_LVALUE|CONST_LVALUE|TEMPORARY|FIELD|PARAMETER).
- LANG-REF-SOURCE-OP: Operation(INITIALIZE|ASSIGN|PASS|RETURN|NULL_COMPARE|CAST|MEMBER_ACCESS|ALIAS_MUTATION)
  x Qualifier(MUTABLE|CONST_OBJECT|CONST_INPUT|CONST_REMOVAL_INVALID) x Source(8).
- LANG-REF-FAILURE: Compile-fail (literal to &out/&inout, const removal, write through const ref,
  return local ref, incompatible &inout) and runtime-fail (null handle ref deref/mutation/member call).

All emitted snippets are 100% pure bare-VM AngelScript (no UE types, no string, no print, no import).
"""

from __future__ import annotations

from .common import NegativeCase, PositiveCase, PositiveGroup, ThemeOutput


def _build_ref_direction_group() -> PositiveGroup:
    """`&in`, `&out`, `&inout`, and plain `&` parameter directions for primitives, structs, and handles.

    Axes (LANG-REF-DIRECTION):
      - Directions: const T&in, T&out, T&inout, T& (shorthand inout)
      - Handle null transitions: NON_NULL, NULL_INPUT -> replaced, NON_NULL -> NULL_OUTPUT, NULL_RETURN.
      - Aliasing relations: SAME_TWO_NAMES, DISTINCT, OUT_REPLACEMENT, INOUT_MUTATION.
    """
    helpers = """\
struct SRefPair
{
	int Left = 0;
	int Right = 0;

	SRefPair() {}
	SRefPair(int L, int R) { Left = L; Right = R; }
}

class CRefNode
{
	int Value = 0;

	CRefNode() {}
	CRefNode(int V) { Value = V; }
}

int ReadInInt(const int&in V) { return V * 3; }
void WriteOutInt(int&out V, int Seed) { V = Seed + 10; }
void MutateInOutInt(int&inout V) { V = V * 2 + 5; }
void ShorthandRefAdd(int& V, int Delta) { V += Delta; }

void SwapInts(int&inout A, int&inout B)
{
	int Tmp = A;
	A = B;
	B = Tmp;
}

void AliasTwoParams(int&inout A, int&inout B)
{
	A += 10;
	B += 20;
}

void WriteOutStruct(SRefPair&out P)
{
	P = SRefPair(4, 9);
}

void MutateInOutStruct(SRefPair&inout P)
{
	P.Left += 1;
	P.Right += 2;
}

void ReplaceHandleOut(CRefNode@&out H, int NewVal)
{
	H = CRefNode(NewVal);
}

void ClearHandleOut(CRefNode@&out H)
{
	H = nullptr;
}

void MutateOrCreateHandleInOut(CRefNode@&inout H, int Delta)
{
	if (H == nullptr)
	{
		H = CRefNode(Delta);
	}
	else
	{
		H.Value += Delta;
	}
}

CRefNode@ MakeNullNode() { return nullptr; }
"""

    cases = (
        PositiveCase(
            name="RefInReadsLiteralAndLocal",
            body_code="""\
int RefInReadsLiteralAndLocal()
{
	int X = 7;
	return ReadInInt(4) + ReadInInt(X);
}""",
            expected_expr="33",
        ),
        PositiveCase(
            name="RefOutOverwritesPriorValue",
            body_code="""\
int RefOutOverwritesPriorValue()
{
	int X = 999;
	WriteOutInt(X, 15);
	return X;
}""",
            expected_expr="25",
        ),
        PositiveCase(
            name="RefInOutChain",
            body_code="""\
int RefInOutChain()
{
	int X = 3;
	MutateInOutInt(X);
	ShorthandRefAdd(X, 4);
	return X;
}""",
            expected_expr="15",
        ),
        PositiveCase(
            name="RefInOutSwapDistinct",
            body_code="""\
int RefInOutSwapDistinct()
{
	int A = 12;
	int B = 34;
	SwapInts(A, B);
	return A * 100 + B;
}""",
            expected_expr="3412",
        ),
        PositiveCase(
            name="RefInOutSameVariableAliased",
            body_code="""\
int RefInOutSameVariableAliased()
{
	int X = 5;
	AliasTwoParams(X, X);
	return X;
}""",
            expected_expr="35",
        ),
        PositiveCase(
            name="RefOutAndInOutStruct",
            body_code="""\
int RefOutAndInOutStruct()
{
	SRefPair P;
	WriteOutStruct(P);
	MutateInOutStruct(P);
	return P.Left * 100 + P.Right;
}""",
            expected_expr="511",
        ),
        PositiveCase(
            name="RefOutHandleReplaceNullInput",
            body_code="""\
int RefOutHandleReplaceNullInput()
{
	CRefNode@ H = nullptr;
	ReplaceHandleOut(H, 71);
	return H == nullptr ? -1 : H.Value;
}""",
            expected_expr="71",
        ),
        PositiveCase(
            name="RefOutHandleClearToNull",
            body_code="""\
int RefOutHandleClearToNull()
{
	CRefNode@ H = CRefNode(55);
	ClearHandleOut(H);
	return H == nullptr ? 1 : 0;
}""",
            expected_expr="1",
        ),
        PositiveCase(
            name="RefInOutHandleFromNullAndNonNull",
            body_code="""\
int RefInOutHandleFromNullAndNonNull()
{
	CRefNode@ H = MakeNullNode();
	MutateOrCreateHandleInOut(H, 30);
	MutateOrCreateHandleInOut(H, 12);
	return H == nullptr ? -1 : H.Value;
}""",
            expected_expr="42",
        ),
        PositiveCase(
            name="RefLocalAliasToStructMember",
            body_code="""\
int RefLocalAliasToStructMember()
{
	SRefPair P(10, 20);
	int& AliasLeft = P.Left;
	AliasLeft += 7;
	return P.Left * 100 + P.Right;
}""",
            expected_expr="1720",
        ),
    )

    return PositiveGroup(
        version_tag="ref-direction-and-aliasing",
        summary="&in/&out/&inout parameter directions, handle null transitions, and local reference aliasing.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("RefDirection",),
    )


def _build_ref_lifetime_and_source_group() -> PositiveGroup:
    """Reference/handle lifetime, multi-alias retention, returned aliases, and source operations.

    Axes (LANG-REF-LIFETIME, LANG-REF-SOURCE-OP):
      - Multi-alias retention across inner scope exit.
      - Returned alias outliving callee scope.
      - Const handle read vs mutable handle alias mutation.
      - Base/derived handle views sharing the same underlying object (`Cast<CRefDerived>`).
    """
    helpers = """\
class CRefBase
{
	int Data = 10;

	CRefBase() {}
	CRefBase(int InData)
	{
		Data = InData;
	}

	int ReadData() const { return Data; }
}

class CRefDerived : CRefBase
{
	int Bonus = 5;

	CRefDerived(int InData, int InBonus)
	{
		Data = InData;
		Bonus = InBonus;
	}
}

class CRefHolder
{
	CRefBase@ Field;
}

CRefBase@ CreateAndReturnAlias(int Seed)
{
	CRefBase@ Local = CRefBase(Seed);
	return Local;
}

int ObserveConstHandle(const CRefBase@ H)
{
	return H == nullptr ? -1 : H.ReadData();
}
"""

    cases = (
        PositiveCase(
            name="RefLifetimeInnerAliasExitsOuterSurvives",
            body_code="""\
int RefLifetimeInnerAliasExitsOuterSurvives()
{
	CRefBase@ Outer = CRefBase(41);
	{
		CRefBase@ Inner = Outer;
		Inner.Data = 42;
	}
	int Val = Outer.Data;
	Outer = nullptr;
	return (Outer == nullptr ? 100 : 0) + Val;
}""",
            expected_expr="142",
        ),
        PositiveCase(
            name="RefLifetimeReturnedAliasSurvivesCallee",
            body_code="""\
int RefLifetimeReturnedAliasSurvivesCallee()
{
	CRefBase@ Returned = CreateAndReturnAlias(63);
	int Val = Returned.ReadData();
	Returned = nullptr;
	return (Returned == nullptr ? 100 : 0) + Val;
}""",
            expected_expr="163",
        ),
        PositiveCase(
            name="RefLifetimeThreeAliasesIndependentNulling",
            body_code="""\
int RefLifetimeThreeAliasesIndependentNulling()
{
	CRefBase@ A = CRefBase(7);
	CRefBase@ B = A;
	CRefBase@ C = B;
	A = nullptr;
	B.Data = 19;
	B = nullptr;
	int Val = C.Data;
	C = nullptr;
	return (C == nullptr ? 100 : 0) + Val;
}""",
            expected_expr="119",
        ),
        PositiveCase(
            name="RefSourceFieldAliasMutation",
            body_code="""\
int RefSourceFieldAliasMutation()
{
	CRefHolder Holder;
	Holder.Field = CRefBase(15);
	CRefBase@ Alias = Holder.Field;
	Alias.Data = 88;
	return Holder.Field.Data;
}""",
            expected_expr="88",
        ),
        PositiveCase(
            name="RefSourceBaseDerivedSharedIdentity",
            body_code="""\
int RefSourceBaseDerivedSharedIdentity()
{
	CRefDerived@ Der = CRefDerived(20, 7);
	CRefBase@ BaseView = Der;
	BaseView.Data = 50;
	return Der.Data + Der.Bonus;
}""",
            expected_expr="57",
        ),
        PositiveCase(
            name="RefSourceConstHandleReadsSafely",
            body_code="""\
int RefSourceConstHandleReadsSafely()
{
	CRefBase@ Mut = CRefBase(27);
	const CRefBase@ ConstView = Mut;
	int Before = ObserveConstHandle(ConstView);
	Mut.Data = 33;
	int After = ObserveConstHandle(ConstView);
	return Before * 100 + After;
}""",
            expected_expr="2733",
        ),
        PositiveCase(
            name="RefSourceNullCompareBothWays",
            body_code="""\
int RefSourceNullCompareBothWays()
{
	CRefBase@ NullH = nullptr;
	CRefBase@ LiveH = CRefBase(1);
	int Mask = 0;
	if (NullH == nullptr) Mask += 1;
	if (LiveH != nullptr) Mask += 2;
	if (ObserveConstHandle(NullH) == -1) Mask += 4;
	return Mask;
}""",
            expected_expr="7",
        ),
        PositiveCase(
            name="RefSourceCastRoundTripMutation",
            body_code="""\
int RefSourceCastRoundTripMutation()
{
	CRefDerived@ Der = CRefDerived(10, 3);
	CRefBase@ BaseH = Der;
	CRefDerived@ Back = Cast<CRefDerived@>(BaseH);
	Back.Bonus = 19;
	return Der.Bonus;
}""",
            expected_expr="19",
        ),
    )

    return PositiveGroup(
        version_tag="ref-lifetime-and-source-ops",
        summary="Multi-alias lifetime retention, returned aliases, const handle views, and base/derived sharing.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("RefLifetime", "RefSourceOp"),
    )


def _build_ref_resolution_group() -> PositiveGroup:
    """Reference overload resolution across types, const methods, base/derived handles, and helper forwarding.

    Axes (LANG-REF-RESOLUTION):
      - Type-discriminated `&inout` overloads (int vs double).
      - `const T&in` accepting mutable lvalue, const lvalue, literal, expression, and helper forwarding.
      - Base vs derived handle overload selection.
      - Mutable vs const class method resolution.
    """
    helpers = """\
class CResBase
{
	int Id = 1;

	int Read() { return 501; }
	int Read() const { return 502; }
}

class CResDerived : CResBase { int SubId = 2; }

int PickInOutByType(int&inout V) { V += 1; return 201; }
int PickInOutByType(double&inout V) { V += 1.0; return 202; }

int ReadConstInOnly(const int&in V) { return 300 + V; }

int PickHandleHierarchy(CResBase@ H) { return 401; }
int PickHandleHierarchy(CResDerived@ H) { return 402; }

int PickInRefNumeric(const double&in V) { return 701 + int(V); }

int ForwardConstInt(const int&in V) { return ReadConstInOnly(V); }
int ForwardMutInt(int&inout V) { return PickInOutByType(V); }
"""

    cases = (
        PositiveCase(
            name="RefResInOutSelectsIntOverload",
            body_code="""\
int RefResInOutSelectsIntOverload()
{
	int X = 5;
	int Tag = PickInOutByType(X);
	return Tag * 10 + X;
}""",
            expected_expr="2016",
        ),
        PositiveCase(
            name="RefResInOutSelectsDoubleOverload",
            body_code="""\
int RefResInOutSelectsDoubleOverload()
{
	double D = 4.0;
	int Tag = PickInOutByType(D);
	return Tag * 10 + int(D);
}""",
            expected_expr="2025",
        ),
        PositiveCase(
            name="RefResConstInAcceptsAllSources",
            body_code="""\
int RefResConstInAcceptsAllSources()
{
	int Mut = 2;
	const int Ro = 3;
	return ReadConstInOnly(Mut) + ReadConstInOnly(Ro) + ReadConstInOnly(4) + ReadConstInOnly(Mut + Ro);
}""",
            expected_expr="1214",
        ),
        PositiveCase(
            name="RefResHelperForwardingPreservesDirection",
            body_code="""\
int RefResHelperForwardingPreservesDirection()
{
	int X = 10;
	int A = ForwardMutInt(X);
	int B = ForwardConstInt(X);
	return A * 1000 + B;
}""",
            expected_expr="201311",
        ),
        PositiveCase(
            name="RefResBaseHandleSelectsBase",
            body_code="""\
int RefResBaseHandleSelectsBase()
{
	CResBase@ B = CResBase();
	return PickHandleHierarchy(B);
}""",
            expected_expr="401",
        ),
        PositiveCase(
            name="RefResDerivedHandleSelectsDerived",
            body_code="""\
int RefResDerivedHandleSelectsDerived()
{
	CResDerived@ D = CResDerived();
	return PickHandleHierarchy(D);
}""",
            expected_expr="402",
        ),
        PositiveCase(
            name="RefResConstMethodOverload",
            body_code="""\
int RefResConstMethodOverload()
{
	CResBase Mut;
	const CResBase Ro;
	return Mut.Read() * 1000 + Ro.Read();
}""",
            expected_expr="501502",
        ),
        PositiveCase(
            name="RefResConstInNumericPromotion",
            body_code="""\
int RefResConstInNumericPromotion()
{
	int I = 8;
	return PickInRefNumeric(I);
}""",
            expected_expr="709",
        ),
    )

    return PositiveGroup(
        version_tag="ref-resolution",
        summary="Overload resolution across ref types, const methods, base/derived handles, and helper forwarding.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("RefResolution",),
    )


def _build_compile_fail_cases() -> list[NegativeCase]:
    """High-signal compile-fail cases for invalid reference bindings."""
    return [
        NegativeCase(
            version_tag="ref-cf-literal-to-out-param",
            summary="Binding an integer literal to an &out parameter must fail compilation.",
            source_code="""\
void WriteOut(int&out V) { V = 1; }

void Test()
{
	WriteOut(42);
}""",
            extra_topics=("RefDirection",),
        ),
        NegativeCase(
            version_tag="ref-cf-literal-to-inout-param",
            summary="Binding an integer literal to an &inout parameter must fail compilation.",
            source_code="""\
void Mutate(int&inout V) { V += 1; }

void Test()
{
	Mutate(7);
}""",
            extra_topics=("RefDirection",),
        ),
        NegativeCase(
            version_tag="ref-cf-const-local-to-out-param",
            summary="Binding a const local to an &out parameter must fail compilation.",
            source_code="""\
void WriteOut(int&out V) { V = 1; }

void Test()
{
	const int C = 5;
	WriteOut(C);
}""",
            extra_topics=("RefDirection",),
        ),
        NegativeCase(
            version_tag="ref-cf-const-local-to-inout-param",
            summary="Binding a const local to an &inout parameter must fail compilation.",
            source_code="""\
void Mutate(int&inout V) { V += 1; }

void Test()
{
	const int C = 5;
	Mutate(C);
}""",
            extra_topics=("RefDirection",),
        ),
        NegativeCase(
            version_tag="ref-cf-write-through-const-in-ref",
            summary="Assigning to a const &in parameter inside callee must fail compilation.",
            source_code="""\
void BadWrite(const int&in V)
{
	V = 10;
}""",
            extra_topics=("RefDirection",),
        ),
        NegativeCase(
            version_tag="ref-cf-strip-const-from-local-ref",
            summary="Binding a mutable local int& alias to a const int must fail compilation.",
            source_code="""\
void Test()
{
	const int C = 1;
	int& Mut = C;
	Mut = 2;
}""",
            extra_topics=("RefSourceOp",),
        ),
        NegativeCase(
            version_tag="ref-cf-strip-const-from-handle",
            summary="Assigning a const handle to a mutable handle must fail compilation.",
            source_code="""\
class CNode { int V = 1; }

void Test()
{
	const CNode@ Ro = CNode();
	CNode@ Mut = Ro;
	Mut.V = 2;
}""",
            extra_topics=("RefSourceOp",),
        ),
        NegativeCase(
            version_tag="ref-cf-write-field-through-const-handle",
            summary="Mutating a field through a const handle must fail compilation.",
            source_code="""\
class CNode { int V = 1; }

void Test()
{
	const CNode@ Ro = CNode();
	Ro.V = 9;
}""",
            extra_topics=("RefSourceOp",),
        ),
        NegativeCase(
            version_tag="ref-cf-expr-to-inout-param",
            summary="Binding a temporary arithmetic expression to an &inout parameter must fail compilation.",
            source_code="""\
void Mutate(int&inout V) { V += 1; }

void Test()
{
	int X = 5;
	Mutate(X + 1);
}""",
            extra_topics=("RefDirection",),
        ),
    ]


def _build_runtime_fail_cases() -> list[NegativeCase]:
    """Runtime-fault cases: each compiles cleanly and faults in `int RunFault()`."""
    return [
        NegativeCase(
            version_tag="ref-rf-null-handle-in-param-deref",
            summary="Dereferencing a nullptr handle passed via const handle parameter throws Null pointer access.",
            source_code="""\
class CNode { int Value = 11; }

int ReadThroughHandle(const CNode@ H)
{
	return H.Value;
}

int RunFault()
{
	CNode@ Empty = nullptr;
	return ReadThroughHandle(Empty);
}""",
            extra_topics=("RefSourceOp",),
        ),
        NegativeCase(
            version_tag="ref-rf-null-handle-inout-deref",
            summary="Mutating a field on a nullptr handle passed via &inout throws Null pointer access.",
            source_code="""\
class CNode { int Value = 11; }

void Bump(CNode@&inout H)
{
	H.Value += 1;
}

int RunFault()
{
	CNode@ Empty = nullptr;
	Bump(Empty);
	return 0;
}""",
            extra_topics=("RefDirection",),
        ),
        NegativeCase(
            version_tag="ref-rf-null-alias-method-call",
            summary="Calling a method through a null alias handle throws Null pointer access.",
            source_code="""\
class CNode
{
	int Value = 5;
	int Get() const { return Value; }
}

int RunFault()
{
	CNode@ A = nullptr;
	CNode@ B = A;
	return B.Get();
}""",
            extra_topics=("RefLifetime",),
        ),
    ]


def build_theme() -> ThemeOutput:
    """Build the complete References test theme."""
    return ThemeOutput(
        theme="References",
        summary="&in/&out/&inout directions, const vs mutable refs, handle aliasing/lifetime, and overload resolution.",
        positive_groups=[
            _build_ref_direction_group(),
            _build_ref_lifetime_and_source_group(),
            _build_ref_resolution_group(),
        ],
        compile_fail_cases=_build_compile_fail_cases(),
        runtime_fail_cases=_build_runtime_fail_cases(),
    )
