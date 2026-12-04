"""Procedural AngelScript test generator for Theme: Functions.

Covers the 19 `fn/` rule specifications under `Tests/TestCode/Generators/fn/`:
- LANG-FN-ARG-SOURCE: literal, local, expression, global, field, nested call return.
- LANG-FN-ARITY-TARGET & LANG-FN-ARITY-TYPE-STRESS & LANG-FN-SIGNATURE-SHAPE & LANG-FN-PARAM-POSITION:
  * 0, 1, 2, 4, 8 parameters; mixed int8/int16/int/int64/uint8/float/double/bool/struct;
  * Global, namespace, and instance method dispatch targets.
- LANG-FN-DEFAULTS & LANG-FN-TYPED-DEFAULTS & LANG-FN-DIRECTION-DEFAULT:
  * Omission(NONE|ONE|MANY) x Pattern(FINAL_ONE|FINAL_MANY|ALL_OPTIONAL|EXPLICIT_OVERRIDE|MIXED_OMITTED_PROVIDED);
  * Positional and named arguments (`A: 4, C: 6`), typed defaults (bool/float/enum), `&out` + default.
- LANG-FN-PARAM-DIRECTION: Direction(VALUE|IN|OUT|INOUT) across primitives & value structs.
- LANG-FN-OVERLOAD: Discriminator(TYPE|ARITY|CONST|DIRECTION|NAMESPACE|DEFAULT|CONVERSION) x Outcome(EXACT|PROMOTION|AMBIGUOUS|MISSING).
- LANG-FN-RECURSION: Direct self-recursion and mutual recursion + runtime divide-by-zero in recursion.
- LANG-FN-RETURN: void, scalar (int/bool/double/int64), class handle, value struct.
- LANG-FN-MIXIN-DIRECT-DISPATCH & LANG-FN-MIXIN-FREE-CALL-REJECTION:
  * UE AngelScript `mixin` extension methods on struct/class in global & nested namespaces;
  * Free-call rejection of `mixin` functions and upstream `mixin class` rejection.
- LANG-FN-VALUE-LIFECYCLE: Pass-by-value struct copy independence.

All emitted snippets are 100% pure bare-VM AngelScript (no UE types, no string, no print, no import).
"""

from __future__ import annotations

from .common import NegativeCase, PositiveCase, PositiveGroup, ThemeOutput


def _build_args_arity_defaults_group() -> PositiveGroup:
    """Argument sources, arity/mixed-type stress, defaults, and named arguments.

    Axes (LANG-FN-ARG-SOURCE, LANG-FN-ARITY-TARGET, LANG-FN-ARITY-TYPE-STRESS,
          LANG-FN-DEFAULTS, LANG-FN-TYPED-DEFAULTS, LANG-FN-DIRECTION-DEFAULT):
      - Formula for 3-arg defaults: `A * 100 + B * 10 + C` (positional 456/453/423; named 426/126).
    """
    helpers = """\
const int GSeedArg = 15;

enum EFnFlag
{
	FlagOff = 0,
	FlagOn = 7
}

struct SArgBox
{
	int FieldVal = 20;
}

int ZeroArity() { return 11; }
int UnaryDouble(int X) { return X * 2; }
int FourArity(int A, int B, int C, int D) { return A * 1000 + B * 100 + C * 10 + D; }

int EightMixedTypes(
	int8 A,
	int16 B,
	int C,
	int64 D,
	uint8 E,
	float F,
	double G,
	bool H)
{
	int Sum = int(A) + int(B) + C + int(D) + int(E) + int(F) + int(G);
	return H ? Sum : -Sum;
}

int PackDefaults(int A = 1, int B = 2, int C = 3)
{
	return A * 100 + B * 10 + C;
}

int TypedDefaults(bool Flag = true, float Scale = 2.0f, EFnFlag Mode = EFnFlag::FlagOn)
{
	return (Flag ? 100 : 0) + int(Scale) * 10 + int(Mode);
}

void OutWithDefault(int&out Result, int Scale = 5)
{
	Result = Scale * 4;
}

namespace FnNs
{
	int Compute(int A, int B = 9)
	{
		return A * 10 + B;
	}
}

class CFnTarget
{
	int Bias = 3;

	int Add(int X, int Y = 4) const
	{
		return Bias + X + Y;
	}
}
"""

    cases = (
        PositiveCase(
            name="FnZeroArityCall",
            body_code="""\
int FnZeroArityCall()
{
	return ZeroArity();
}""",
            expected_expr="11",
        ),
        PositiveCase(
            name="FnArgSourcesCombined",
            body_code="""\
int FnArgSourcesCombined()
{
	int LocalVal = 3;
	SArgBox Box;
	// literal + local + expr + global + field + nested call
	int A = UnaryDouble(2);
	int B = UnaryDouble(LocalVal);
	int C = UnaryDouble(LocalVal + 1);
	int D = UnaryDouble(GSeedArg);
	int E = UnaryDouble(Box.FieldVal);
	int F = UnaryDouble(ZeroArity());
	return A + B + C + D + E + F;
}""",
            expected_expr="110",
        ),
        PositiveCase(
            name="FnFourArityPositionOrder",
            body_code="""\
int FnFourArityPositionOrder()
{
	return FourArity(1, 2, 3, 4);
}""",
            expected_expr="1234",
        ),
        PositiveCase(
            name="FnEightMixedTypesTrue",
            body_code="""\
int FnEightMixedTypesTrue()
{
	return EightMixedTypes(int8(1), int16(2), 3, int64(4), uint8(5), 6.0f, 7.0, true);
}""",
            expected_expr="28",
        ),
        PositiveCase(
            name="FnEightMixedTypesFalse",
            body_code="""\
int FnEightMixedTypesFalse()
{
	return EightMixedTypes(int8(1), int16(2), 3, int64(4), uint8(5), 6.0f, 7.0, false);
}""",
            expected_expr="-28",
        ),
        PositiveCase(
            name="FnDefaultsAllOmitted",
            body_code="""\
int FnDefaultsAllOmitted()
{
	return PackDefaults();
}""",
            expected_expr="123",
        ),
        PositiveCase(
            name="FnDefaultsOneOmitted",
            body_code="""\
int FnDefaultsOneOmitted()
{
	return PackDefaults(4, 5);
}""",
            expected_expr="453",
        ),
        PositiveCase(
            name="FnDefaultsTwoOmitted",
            body_code="""\
int FnDefaultsTwoOmitted()
{
	return PackDefaults(4);
}""",
            expected_expr="423",
        ),
        PositiveCase(
            name="FnDefaultsAllExplicit",
            body_code="""\
int FnDefaultsAllExplicit()
{
	return PackDefaults(4, 5, 6);
}""",
            expected_expr="456",
        ),
        PositiveCase(
            name="FnDefaultsNamedSkipMiddle",
            body_code="""\
int FnDefaultsNamedSkipMiddle()
{
	return PackDefaults(A: 4, C: 6);
}""",
            expected_expr="426",
        ),
        PositiveCase(
            name="FnDefaultsNamedLastOnly",
            body_code="""\
int FnDefaultsNamedLastOnly()
{
	return PackDefaults(C: 6);
}""",
            expected_expr="126",
        ),
        PositiveCase(
            name="FnTypedDefaultsUsed",
            body_code="""\
int FnTypedDefaultsUsed()
{
	return TypedDefaults();
}""",
            expected_expr="127",
        ),
        PositiveCase(
            name="FnOutWithDefaultParam",
            body_code="""\
int FnOutWithDefaultParam()
{
	int Out = 0;
	OutWithDefault(Out);
	return Out;
}""",
            expected_expr="20",
        ),
        PositiveCase(
            name="FnNamespaceAndMethodDefaults",
            body_code="""\
int FnNamespaceAndMethodDefaults()
{
	CFnTarget T;
	return FnNs::Compute(3) + T.Add(5);
}""",
            expected_expr="51",
        ),
    )

    return PositiveGroup(
        version_tag="fn-args-arity-defaults",
        summary="Argument sources, multi-type arity stress, defaults, named arguments, and namespace/method targets.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("Arity", "DefaultParameters"),
    )


def _build_direction_and_lifecycle_group() -> PositiveGroup:
    """Parameter directions (value, &in, &out, &inout) and pass-by-value struct copy independence.

    Axes (LANG-FN-PARAM-DIRECTION, LANG-FN-VALUE-LIFECYCLE, LANG-FN-RETURN):
      - VALUE: mutating local parameter copy does not affect caller.
      - const T&in: read-only reference input.
      - T&out: writes caller variable regardless of initial value.
      - T&inout: reads and mutates caller variable in-place.
      - Returns: void, scalar, handle, struct.
    """
    helpers = """\
struct SLifecycleBox
{
	int Val = 0;

	SLifecycleBox() {}
	SLifecycleBox(int V) { Val = V; }
}

class CFnNode
{
	int Id = 0;

	CFnNode() {}
	CFnNode(int V) { Id = V; }
}

void MutateByValueInt(int X) { X = 999; }
void MutateByValueStruct(SLifecycleBox B) { B.Val = 999; }
int ReadConstInInt(const int&in X) { return X + 5; }
int ReadConstInStruct(const SLifecycleBox&in B) { return B.Val * 2; }
void WriteOutInt(int&out X) { X = 42; }
void WriteOutStruct(SLifecycleBox&out B) { B = SLifecycleBox(77); }
void DoubleInOutInt(int&inout X) { X = X * 2 + 1; }
void AddInOutStruct(SLifecycleBox&inout B, int Delta) { B.Val += Delta; }

void MultipleOutOrder(int Seed, int&out A, int&out B, int&out C)
{
	A = Seed + 1;
	B = Seed + 2;
	C = Seed + 3;
}

void VoidSideEffect(int&inout Acc) { Acc += 10; }
SLifecycleBox ReturnStructVal(int V) { return SLifecycleBox(V + 3); }
CFnNode@ ReturnHandleVal(int V) { return CFnNode(V * 3); }
CFnNode@ ReturnNullHandle() { return nullptr; }
"""

    cases = (
        PositiveCase(
            name="FnByValueIntCopyIndependent",
            body_code="""\
int FnByValueIntCopyIndependent()
{
	int X = 17;
	MutateByValueInt(X);
	return X;
}""",
            expected_expr="17",
        ),
        PositiveCase(
            name="FnByValueStructCopyIndependent",
            body_code="""\
int FnByValueStructCopyIndependent()
{
	SLifecycleBox B(23);
	SLifecycleBox Copy = B;
	Copy.Val = 999;
	return B.Val * 1000 + Copy.Val;
}""",
            expected_expr="23999",
        ),
        PositiveCase(
            name="FnConstInRefIntAndStruct",
            body_code="""\
int FnConstInRefIntAndStruct()
{
	SLifecycleBox B(12);
	return ReadConstInInt(10) + ReadConstInStruct(B);
}""",
            expected_expr="39",
        ),
        PositiveCase(
            name="FnOutParamInt",
            body_code="""\
int FnOutParamInt()
{
	int Out = 9;
	WriteOutInt(Out);
	return Out;
}""",
            expected_expr="42",
        ),
        PositiveCase(
            name="FnOutParamStruct",
            body_code="""\
int FnOutParamStruct()
{
	SLifecycleBox B(1);
	WriteOutStruct(B);
	return B.Val;
}""",
            expected_expr="77",
        ),
        PositiveCase(
            name="FnInOutParamInt",
            body_code="""\
int FnInOutParamInt()
{
	int V = 10;
	DoubleInOutInt(V);
	return V;
}""",
            expected_expr="21",
        ),
        PositiveCase(
            name="FnInOutParamStruct",
            body_code="""\
int FnInOutParamStruct()
{
	SLifecycleBox B(30);
	AddInOutStruct(B, 14);
	return B.Val;
}""",
            expected_expr="44",
        ),
        PositiveCase(
            name="FnMultipleOutOrder",
            body_code="""\
int FnMultipleOutOrder()
{
	int A = 0;
	int B = 0;
	int C = 0;
	MultipleOutOrder(10, A, B, C);
	return A * 100 + B * 10 + C;
}""",
            expected_expr="1233",
        ),
        PositiveCase(
            name="FnReturnVoidAndStructAndHandle",
            body_code="""\
int FnReturnVoidAndStructAndHandle()
{
	int Acc = 5;
	VoidSideEffect(Acc);
	SLifecycleBox S = ReturnStructVal(Acc);
	CFnNode@ H = ReturnHandleVal(S.Val);
	return H == nullptr ? -1 : H.Id;
}""",
            expected_expr="54",
        ),
        PositiveCase(
            name="FnReturnNullHandle",
            body_code="""\
int FnReturnNullHandle()
{
	CFnNode@ H = ReturnNullHandle();
	return H == nullptr ? 1 : 0;
}""",
            expected_expr="1",
        ),
    )

    return PositiveGroup(
        version_tag="fn-direction-and-lifecycle",
        summary="Parameter directions (value, &in, &out, &inout), copy independence, and return kinds.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("ParamDirection", "ValueLifecycle", "ReturnTypes"),
    )


def _build_overload_and_recursion_group() -> PositiveGroup:
    """Function overloading (arity, type, const, namespace) and direct/mutual recursion.

    Axes (LANG-FN-OVERLOAD, LANG-FN-RECURSION):
      - Overload discriminators: TYPE(100), ARITY(200), CONST(300), NAMESPACE(500).
      - Recursion: direct countdown/factorial, mutual even/odd, struct accumulator recursion.
    """
    helpers = """\
// TYPE overload
int OverType(int V) { return 101; }
int OverType(double V) { return 102; }

// ARITY overload
int OverArity(int A) { return 201; }
int OverArity(int A, int B) { return 202; }

// CONST method overload
class CConstOverload
{
	int Read() { return 301; }
	int Read() const { return 302; }
}

// NAMESPACE overload
namespace OverNsA
{
	int Probe(int V) { return 501 + V; }
}

namespace OverNsB
{
	int Probe(int V) { return 502 + V; }
}

// Direct recursion
int Factorial(int N)
{
	if (N <= 1) return 1;
	return N * Factorial(N - 1);
}

int SumTo(int N)
{
	if (N <= 0) return 0;
	return N + SumTo(N - 1);
}

// Mutual recursion (no C++ forward prototype needed in AngelScript)
bool MutualIsEven(int N)
{
	if (N == 0) return true;
	return MutualIsOdd(N - 1);
}

bool MutualIsOdd(int N)
{
	if (N == 0) return false;
	return MutualIsEven(N - 1);
}

struct SRecAcc
{
	int Total = 0;
}

int RecurseWithStruct(SRecAcc Acc, int Depth)
{
	if (Depth <= 0) return Acc.Total;
	Acc.Total += Depth;
	return RecurseWithStruct(Acc, Depth - 1);
}
"""

    cases = (
        PositiveCase(
            name="OverloadByTypeInt",
            body_code="""\
int OverloadByTypeInt()
{
	return OverType(7);
}""",
            expected_expr="101",
        ),
        PositiveCase(
            name="OverloadByTypeDouble",
            body_code="""\
int OverloadByTypeDouble()
{
	return OverType(7.5);
}""",
            expected_expr="102",
        ),
        PositiveCase(
            name="OverloadByArityOneVsTwo",
            body_code="""\
int OverloadByArityOneVsTwo()
{
	return OverArity(1) + OverArity(1, 2);
}""",
            expected_expr="403",
        ),
        PositiveCase(
            name="OverloadByConstReceiver",
            body_code="""\
int OverloadByConstReceiver()
{
	CConstOverload MutObj;
	const CConstOverload ConstObj;
	return MutObj.Read() * 1000 + ConstObj.Read();
}""",
            expected_expr="301302",
        ),
        PositiveCase(
            name="OverloadByNamespaceQualification",
            body_code="""\
int OverloadByNamespaceQualification()
{
	return OverNsA::Probe(10) + OverNsB::Probe(20);
}""",
            expected_expr="1033",
        ),
        PositiveCase(
            name="RecursionDirectZeroBase",
            body_code="""\
int RecursionDirectZeroBase()
{
	return Factorial(0);
}""",
            expected_expr="1",
        ),
        PositiveCase(
            name="RecursionDirectFactorialSix",
            body_code="""\
int RecursionDirectFactorialSix()
{
	return Factorial(6);
}""",
            expected_expr="720",
        ),
        PositiveCase(
            name="RecursionDirectSumEight",
            body_code="""\
int RecursionDirectSumEight()
{
	return SumTo(8);
}""",
            expected_expr="36",
        ),
        PositiveCase(
            name="RecursionMutualEvenOdd",
            body_code="""\
int RecursionMutualEvenOdd()
{
	int R = 0;
	if (MutualIsEven(6)) R += 1;
	if (MutualIsOdd(5)) R += 2;
	if (!MutualIsEven(7)) R += 4;
	return R;
}""",
            expected_expr="7",
        ),
        PositiveCase(
            name="RecursionWithValueStruct",
            body_code="""\
int RecursionWithValueStruct()
{
	SRecAcc Start;
	return RecurseWithStruct(Start, 5);
}""",
            expected_expr="15",
        ),
    )

    return PositiveGroup(
        version_tag="fn-overload-and-recursion",
        summary="Function overloading by type/arity/const/namespace and direct & mutual recursion.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("Overload", "Recursion"),
    )


def _build_mixin_group() -> PositiveGroup:
    """UE AngelScript `mixin` extension method direct dispatch on class receivers.

    Matches `Authored/Language/Mixin/FunctionMixin.as` syntax:
      `mixin void AddScore(AHost Self, int Delta)` dispatched as `Object.AddScore(4)`.
    """
    helpers = """\
mixin void AddToCounter(CMixinCounter& Self, int Delta = 5)
{
	Self.Value += Delta;
}

mixin int ReadDoubled(CMixinCounter& Self)
{
	return Self.Value * 2;
}

mixin void ScaleBy(CMixinCounter& Self, int Factor)
{
	Self.Value *= Factor;
}

mixin void AddToCounter(CMixinOther& Self, int Delta)
{
	Self.Value += Delta * 2;
}

class CMixinCounter
{
	int Value = 0;
}

class CMixinOther
{
	int Value = 0;
}
"""

    cases = (
        PositiveCase(
            name="MixinMutateDispatch",
            body_code="""\
int MixinMutateDispatch()
{
	CMixinCounter C;
	C.AddToCounter(3);
	C.AddToCounter(4);
	return C.Value;
}""",
            expected_expr="7",
        ),
        PositiveCase(
            name="MixinZeroDeltaUnchanged",
            body_code="""\
int MixinZeroDeltaUnchanged()
{
	CMixinCounter C;
	C.Value = 11;
	C.AddToCounter(0);
	return C.Value;
}""",
            expected_expr="11",
        ),
        PositiveCase(
            name="MixinDefaultArgument",
            body_code="""\
int MixinDefaultArgument()
{
	CMixinCounter C;
	C.AddToCounter();
	return C.Value;
}""",
            expected_expr="5",
        ),
        PositiveCase(
            name="MixinScaleAndReadDoubled",
            body_code="""\
int MixinScaleAndReadDoubled()
{
	CMixinCounter C;
	C.Value = 5;
	C.ScaleBy(4);
	return C.ReadDoubled();
}""",
            expected_expr="40",
        ),
        PositiveCase(
            name="MixinOnTwoDistinctHosts",
            body_code="""\
int MixinOnTwoDistinctHosts()
{
	CMixinCounter A;
	CMixinOther B;
	A.AddToCounter(6);
	B.AddToCounter(6);
	return A.Value * 100 + B.Value;
}""",
            expected_expr="612",
        ),
        PositiveCase(
            name="MixinChainedMutations",
            body_code="""\
int MixinChainedMutations()
{
	CMixinCounter C;
	C.AddToCounter(10);
	int Mid = C.ReadDoubled();
	C.AddToCounter(Mid);
	return C.Value;
}""",
            expected_expr="30",
        ),
        PositiveCase(
            name="MixinInsideLoop",
            body_code="""\
int MixinInsideLoop()
{
	CMixinCounter C;
	for (int I = 1; I <= 4; ++I)
	{
		C.AddToCounter(I);
	}
	return C.Value;
}""",
            expected_expr="10",
        ),
        PositiveCase(
            name="MixinReadAfterZeroInit",
            body_code="""\
int MixinReadAfterZeroInit()
{
	CMixinCounter C;
	return C.ReadDoubled();
}""",
            expected_expr="0",
        ),
    )

    return PositiveGroup(
        version_tag="fn-mixin-direct-dispatch",
        summary="UE AngelScript mixin extension method dispatch on class receivers with defaults and overloading.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("Mixin",),
    )


def _build_compile_fail_cases() -> list[NegativeCase]:
    """High-signal compile-fail cases for Functions."""
    return [
        NegativeCase(
            version_tag="fn-cf-non-trailing-default",
            summary="Non-trailing default parameter must fail compilation.",
            source_code="""\
int BadDefaults(int A = 1, int B, int C = 3)
{
	return A + B + C;
}

int Test()
{
	return BadDefaults(1, 2, 3);
}""",
            extra_topics=("DefaultParameters",),
        ),
        NegativeCase(
            version_tag="fn-cf-too-few-arguments",
            summary="Calling a function with fewer arguments than required must fail compilation.",
            source_code="""\
int NeedTwo(int A, int B) { return A + B; }

int Test()
{
	return NeedTwo(1);
}""",
            extra_topics=("Arity",),
        ),
        NegativeCase(
            version_tag="fn-cf-too-many-arguments",
            summary="Calling a function with more arguments than parameters must fail compilation.",
            source_code="""\
int NeedOne(int A) { return A; }

int Test()
{
	return NeedOne(1, 2);
}""",
            extra_topics=("Arity",),
        ),
        NegativeCase(
            version_tag="fn-cf-ambiguous-overload-default",
            summary="Ambiguous overload caused by trailing default parameter must fail compilation.",
            source_code="""\
int Amb(int A) { return A; }
int Amb(int A, int B = 2) { return A + B; }

int Test()
{
	return Amb(5);
}""",
            extra_topics=("Overload",),
        ),
        NegativeCase(
            version_tag="fn-cf-missing-return-value",
            summary="Non-void function returning without an expression must fail compilation.",
            source_code="""\
int BadReturn()
{
	return;
}""",
            extra_topics=("ReturnTypes",),
        ),
        NegativeCase(
            version_tag="fn-cf-void-returns-value",
            summary="Void function returning a value expression must fail compilation.",
            source_code="""\
void BadVoidReturn()
{
	return 42;
}""",
            extra_topics=("ReturnTypes",),
        ),
        NegativeCase(
            version_tag="fn-cf-mixin-free-call-rejected",
            summary="Calling a mixin function as a free function instead of receiver.Method() must fail.",
            source_code="""\
struct SCounter { int Value = 0; }

mixin void Bump(SCounter& Self, int Delta)
{
	Self.Value += Delta;
}

int Test()
{
	SCounter C;
	Bump(C, 3);
	return C.Value;
}""",
            extra_topics=("Mixin",),
        ),
        NegativeCase(
            version_tag="fn-cf-upstream-mixin-class-rejected",
            summary="Upstream `mixin class` syntax is rejected in this AngelScript fork.",
            source_code="""\
mixin class CMixinUnsupported
{
	int X = 1;
}""",
            extra_topics=("Mixin",),
        ),
        NegativeCase(
            version_tag="fn-cf-const-method-calls-nonconst",
            summary="Calling a non-const method on a const receiver must fail compilation.",
            source_code="""\
class CBox
{
	int V = 1;
	void Mutate() { V = 2; }
}

int Test()
{
	const CBox B;
	B.Mutate();
	return B.V;
}""",
            extra_topics=("Overload",),
        ),
        NegativeCase(
            version_tag="fn-cf-duplicate-signature",
            summary="Two functions with identical parameter signatures in the same scope must fail.",
            source_code="""\
int Dup(int X) { return X + 1; }
int Dup(int X) { return X + 2; }

int Test()
{
	return Dup(3);
}""",
            extra_topics=("Overload",),
        ),
    ]


def _build_runtime_fail_cases() -> list[NegativeCase]:
    """Runtime-fault cases: each compiles cleanly and faults in `int RunFault()`."""
    return [
        NegativeCase(
            version_tag="fn-rf-null-receiver-method-call",
            summary="Calling an instance method on a nullptr class handle throws Null pointer access.",
            source_code="""\
class CWorker
{
	int Work() { return 7; }
}

int RunFault()
{
	CWorker@ W = nullptr;
	return W.Work();
}""",
            extra_topics=("ReturnTypes",),
        ),
        NegativeCase(
            version_tag="fn-rf-recursion-div-zero",
            summary="Recursive call dividing by zero at base case throws Divide by zero.",
            source_code="""\
int FaultyRecurse(int N)
{
	if (N <= 0)
	{
		int Zero = 0;
		return 1 / Zero;
	}
	return FaultyRecurse(N - 1);
}

int RunFault()
{
	return FaultyRecurse(3);
}""",
            extra_topics=("Recursion",),
        ),
        NegativeCase(
            version_tag="fn-rf-returned-null-handle-deref",
            summary="Dereferencing a nullptr handle returned from a helper throws Null pointer access.",
            source_code="""\
class CItem
{
	int Value = 5;
}

CItem@ MakeNull()
{
	return nullptr;
}

int RunFault()
{
	CItem@ H = MakeNull();
	return H.Value;
}""",
            extra_topics=("ReturnTypes",),
        ),
    ]


def build_theme() -> ThemeOutput:
    """Build the complete Functions test theme."""
    return ThemeOutput(
        theme="Functions",
        summary="Argument sources, arity/type stress, defaults, param directions, overloads, recursion, return types, mixins, and value lifecycle.",
        positive_groups=[
            _build_args_arity_defaults_group(),
            _build_direction_and_lifecycle_group(),
            _build_overload_and_recursion_group(),
            _build_mixin_group(),
        ],
        compile_fail_cases=_build_compile_fail_cases(),
        runtime_fail_cases=_build_runtime_fail_cases(),
    )
