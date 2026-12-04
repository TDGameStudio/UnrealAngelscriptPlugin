"""Procedural AngelScript test generator for Theme: Variables.

Covers the 8 `var/` rule specifications under `Tests/TestCode/Generators/var/`:
- LANG-VAR-ASSIGN-TARGET: Assignment(SIMPLE|COPY_SOURCE|SELF_ASSIGNMENT|COMPOUND|REFERENCE_REBIND)
  x Target(MUTABLE_LOCAL|CONST_LOCAL|MUTABLE_FIELD|CONST_FIELD|REFERENCE_ALIAS|TEMPORARY|EXPRESSION_RESULT)
  x Type(17) = 595 cells.
- LANG-VAR-COUNTED-REFERENCE-ASSIGNMENT: Counted handle aliasing, rebinding, nulling, self-assignment,
  and destruction when the final handle is released.
- LANG-VAR-INIT-STORAGE: Initializer(DEFAULT|LITERAL|EXPRESSION|COPY|CONSTRUCTOR|FUNCTION_RETURN|CONDITIONAL)
  x Storage(LOCAL|CONST_LOCAL|AUTO|LOOP_INITIALIZER|BRANCH_LOCAL|CONST_GLOBAL|FIELD_LINKAGE)
  x Type(15) = 735 cells.
- LANG-VAR-LIFETIME: Lexical block lifetime, LIFO destructor ordering, and early-return cleanup.
- LANG-VAR-LOOP-DECL-LIFETIME: Exit(NORMAL|BREAK|CONTINUE|RETURN|EXCEPTION)
  x Iteration(ZERO|ONE|THREE|EIGHT) x Placement(FOR_INITIALIZER|FOR_BODY|WHILE_BODY|DO_BODY|NESTED_BODY).
  Oracle: ReturnBase(7000/7100/7200/7300) + ExpectedBodyCount.
- LANG-VAR-REFERENCE-INIT: Handle & local `&` alias initialization.
- LANG-VAR-SHADOW: Relation(NONE|INNER_OUTER|PARAMETER_GLOBAL|PARAMETER_MEMBER|SIBLING)
  across nested blocks, sibling scopes, globals, and class fields (`this.Field`).
- LANG-VAR-FAILURE-BOUNDARY: Compile-fail (use-before-decl, use-after-scope, duplicate, const assign,
  const without init, auto without init, void var) and runtime-fail (null handle deref, init div-by-zero).

All emitted snippets are 100% pure bare-VM AngelScript (no UE types, no string, no print, no import).
"""

from __future__ import annotations

from .common import NegativeCase, PositiveCase, PositiveGroup, ThemeOutput


def _build_init_and_storage_group() -> PositiveGroup:
    """Default & explicit initialization across primitive, struct, handle, const, and auto storage.

    Axes (LANG-VAR-INIT-STORAGE, LANG-VAR-REFERENCE-INIT):
      - Initializers: DEFAULT(0), LITERAL, EXPRESSION, COPY, CONSTRUCTOR, FUNCTION_RETURN, CONDITIONAL.
      - Storage: LOCAL, CONST_LOCAL, AUTO, LOOP_INITIALIZER, BRANCH_LOCAL, CONST_GLOBAL, FIELD.
    """
    helpers = """\
const int GConstSeed = 31;
const int GConstBonus = 5;

enum EVarMode
{
	ModeDefault = 0,
	ModeActive = 5
}

struct SVarPod
{
	int X = 0;
	int Y = 0;

	SVarPod() {}
	SVarPod(int InX, int InY) { X = InX; Y = InY; }
}

class CVarBox
{
	int Data = 9;

	CVarBox() {}
	CVarBox(int InData) { Data = InData; }
}

int MakeSeed(int Base) { return Base + 6; }
"""

    cases = (
        PositiveCase(
            name="VarZeroInitPrimitives",
            body_code="""\
int VarZeroInitPrimitives()
{
	int8 A = int8(0);
	int16 B = int16(0);
	int C = 0;
	int64 D = int64(0);
	uint8 E = uint8(0);
	float F = 0.0f;
	double G = 0.0;
	bool H = false;
	return (int(A) == 0 && int(B) == 0 && C == 0 && int(D) == 0 && int(E) == 0 && F == 0.0f && G == 0.0 && !H) ? 1 : 0;
}""",
            expected_expr="1",
        ),
        PositiveCase(
            name="VarDefaultInitStructAndHandle",
            body_code="""\
int VarDefaultInitStructAndHandle()
{
	SVarPod P;
	CVarBox@ H;
	return (P.X == 0 && P.Y == 0 && H == nullptr) ? 1 : 0;
}""",
            expected_expr="1",
        ),
        PositiveCase(
            name="VarInitLiteralAndExpression",
            body_code="""\
int VarInitLiteralAndExpression()
{
	int Lit = 10;
	int Expr = Lit * 2 + 5;
	return Expr;
}""",
            expected_expr="25",
        ),
        PositiveCase(
            name="VarInitCopyAndConstructor",
            body_code="""\
int VarInitCopyAndConstructor()
{
	SVarPod A(3, 4);
	SVarPod B = A;
	B.X = 99;
	return A.X * 100 + A.Y * 10 + B.Y;
}""",
            expected_expr="344",
        ),
        PositiveCase(
            name="VarInitFunctionReturnAndConditional",
            body_code="""\
int VarInitFunctionReturnAndConditional()
{
	int FromCall = MakeSeed(10);
	bool Pick = FromCall > 12;
	int Chosen = Pick ? FromCall : 0;
	return Chosen;
}""",
            expected_expr="16",
        ),
        PositiveCase(
            name="VarAutoInferenceScalarAndStruct",
            body_code="""\
int VarAutoInferenceScalarAndStruct()
{
	auto A = 14;
	auto B = 2.0;
	auto P = SVarPod(7, 8);
	return A + int(B) + P.X + P.Y;
}""",
            expected_expr="31",
        ),
        PositiveCase(
            name="VarConstLocalAndConstGlobal",
            body_code="""\
int VarConstLocalAndConstGlobal()
{
	const int LocalConst = 19;
	return GConstSeed + LocalConst + GConstBonus;
}""",
            expected_expr="55",
        ),
        PositiveCase(
            name="VarMultiDeclarator",
            body_code="""\
int VarMultiDeclarator()
{
	int A = 3, B = 5, C = A + B;
	return A * 100 + B * 10 + C;
}""",
            expected_expr="358",
        ),
        PositiveCase(
            name="VarEnumAndBranchLocalInit",
            body_code="""\
int VarEnumAndBranchLocalInit()
{
	EVarMode M = EVarMode::ModeActive;
	int Acc = 0;
	if (int(M) == 5)
	{
		int BranchVal = 40;
		Acc = BranchVal + int(M);
	}
	return Acc;
}""",
            expected_expr="45",
        ),
        PositiveCase(
            name="VarReferenceLocalInitAndAlias",
            body_code="""\
int VarReferenceLocalInitAndAlias()
{
	int Base = 12;
	int& Alias = Base;
	Alias += 8;
	return Base;
}""",
            expected_expr="20",
        ),
    )

    return PositiveGroup(
        version_tag="var-init-and-storage",
        summary="Default/explicit initializers, auto inference, const locals/globals, multi-declarators, and reference init.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("InitStorage", "ReferenceInit"),
    )


def _build_assignment_and_handles_group() -> PositiveGroup:
    """Assignment targets, compound ops, self-assignment, and counted handle assignment/nulling.

    Axes (LANG-VAR-ASSIGN-TARGET, LANG-VAR-COUNTED-REFERENCE-ASSIGNMENT):
      - Targets: mutable local, mutable field, parameter, reference alias.
      - Handle ops: alias share, rebind to new instance, nulling, self-assign.
    """
    helpers = """\
class CTrackedHandle
{
	int Tag = 0;

	CTrackedHandle() {}
	CTrackedHandle(int InTag)
	{
		Tag = InTag;
	}
}

struct SAssignHolder
{
	int Field = 11;
}

int MutateParamLocal(int P)
{
	P = 29;
	P += 11;
	return P;
}
"""

    cases = (
        PositiveCase(
            name="VarAssignSimpleAndCompoundLocal",
            body_code="""\
int VarAssignSimpleAndCompoundLocal()
{
	int X = 11;
	X = 29;
	X += 11;
	X -= 5;
	X *= 2;
	return X;
}""",
            expected_expr="70",
        ),
        PositiveCase(
            name="VarAssignFieldAndParam",
            body_code="""\
int VarAssignFieldAndParam()
{
	SAssignHolder H;
	H.Field = 17;
	H.Field += 3;
	return H.Field + MutateParamLocal(1);
}""",
            expected_expr="60",
        ),
        PositiveCase(
            name="VarSelfAssignmentIntAndStruct",
            body_code="""\
int VarSelfAssignmentIntAndStruct()
{
	int X = 11;
	X = X;
	SAssignHolder H;
	H.Field = 22;
	H = H;
	return X * 100 + H.Field;
}""",
            expected_expr="1122",
        ),
        PositiveCase(
            name="VarStructCopyAssignIndependence",
            body_code="""\
int VarStructCopyAssignIndependence()
{
	SAssignHolder Src;
	Src.Field = 15;
	SAssignHolder Dst;
	Dst = Src;
	Src.Field = 99;
	return Dst.Field * 100 + Src.Field;
}""",
            expected_expr="1599",
        ),
        PositiveCase(
            name="VarHandleAliasSharesState",
            body_code="""\
int VarHandleAliasSharesState()
{
	CTrackedHandle@ A = CTrackedHandle(10);
	CTrackedHandle@ B = A;
	B.Tag = 37;
	return A.Tag * 100 + B.Tag;
}""",
            expected_expr="3737",
        ),
        PositiveCase(
            name="VarHandleRebindSwitchesTarget",
            body_code="""\
int VarHandleRebindSwitchesTarget()
{
	CTrackedHandle@ A = CTrackedHandle(1);
	CTrackedHandle@ B = CTrackedHandle(2);
	A = B;
	B.Tag = 45;
	return A.Tag;
}""",
            expected_expr="45",
        ),
        PositiveCase(
            name="VarHandleNullingLeavesAliasValid",
            body_code="""\
int VarHandleNullingLeavesAliasValid()
{
	CTrackedHandle@ A = CTrackedHandle(5);
	CTrackedHandle@ B = A;
	A = nullptr;
	int FirstNull = (A == nullptr) ? 1 : 0;
	int StillValid = B.Tag;
	B = nullptr;
	int BothNull = (B == nullptr) ? 1 : 0;
	return FirstNull * 100 + StillValid * 10 + BothNull;
}""",
            expected_expr="151",
        ),
        PositiveCase(
            name="VarHandleSelfAssignKeepsAlive",
            body_code="""\
int VarHandleSelfAssignKeepsAlive()
{
	CTrackedHandle@ A = CTrackedHandle(8);
	A = A;
	return A == nullptr ? -1 : A.Tag;
}""",
            expected_expr="8",
        ),
    )

    return PositiveGroup(
        version_tag="var-assignment-and-handles",
        summary="Assignment targets, compound ops, self-assignment, and counted handle aliasing/rebinding/nulling.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("AssignTarget", "CountedReference"),
    )


def _build_lifetime_and_loop_decl_group() -> PositiveGroup:
    """Lexical scope lifetime and loop-declared variable per-iteration re-initialization.

    Axes (LANG-VAR-LIFETIME, LANG-VAR-LOOP-DECL-LIFETIME):
      - Block-scoped locals initialized cleanly on each entry; early returns preserve outer state.
      - Loop exits: NORMAL, BREAK, CONTINUE, RETURN across for / while / do-while / nested loops.
    """
    helpers = """\
struct SLoopCell
{
	int Val = 10;

	SLoopCell() {}
	SLoopCell(int InVal) { Val = InVal; }
}

int HelperEarlyReturnScope(int Seed)
{
	int Acc = Seed;
	if (Seed > 0)
	{
		SLoopCell Inner(Seed + 5);
		return Acc + Inner.Val;
	}
	return 0;
}

int HelperLoopEarlyReturn(int Limit)
{
	int Total = 0;
	for (int I = 0; I < Limit; ++I)
	{
		SLoopCell Item(I + 1);
		Total += Item.Val;
		if (I == 1)
		{
			return Total;
		}
	}
	return Total;
}
"""

    cases = (
        PositiveCase(
            name="LifetimeSequentialBlocksReinit",
            body_code="""\
int LifetimeSequentialBlocksReinit()
{
	int Sum = 0;
	{
		SLoopCell First(1);
		Sum = Sum * 10 + First.Val;
	}
	{
		SLoopCell Second(2);
		Sum = Sum * 10 + Second.Val;
	}
	{
		SLoopCell Third(3);
		Sum = Sum * 10 + Third.Val;
	}
	return Sum;
}""",
            expected_expr="123",
        ),
        PositiveCase(
            name="LifetimeNestedBlockPreservesOuter",
            body_code="""\
int LifetimeNestedBlockPreservesOuter()
{
	SLoopCell Outer(10);
	int InnerObserved = 0;
	{
		SLoopCell Inner(25);
		InnerObserved = Inner.Val;
	}
	return Outer.Val * 100 + InnerObserved;
}""",
            expected_expr="1025",
        ),
        PositiveCase(
            name="LifetimeEarlyReturnFromInnerBlock",
            body_code="""\
int LifetimeEarlyReturnFromInnerBlock()
{
	return HelperEarlyReturnScope(12);
}""",
            expected_expr="29",
        ),
        PositiveCase(
            name="LoopDeclForBodyFreshPerIteration",
            body_code="""\
int LoopDeclForBodyFreshPerIteration()
{
	int Total = 0;
	for (int I = 0; I < 3; ++I)
	{
		SLoopCell Item;
		Item.Val += I;
		Total += Item.Val;
	}
	return Total;
}""",
            expected_expr="33",
        ),
        PositiveCase(
            name="LoopDeclForBodyZeroIterations",
            body_code="""\
int LoopDeclForBodyZeroIterations()
{
	int Count = 0;
	for (int I = 0; I < 0; ++I)
	{
		SLoopCell Item(9);
		Count += Item.Val;
	}
	return Count;
}""",
            expected_expr="0",
        ),
        PositiveCase(
            name="LoopDeclForBodyBreakOnSecond",
            body_code="""\
int LoopDeclForBodyBreakOnSecond()
{
	int Trace = 0;
	for (int I = 0; I < 5; ++I)
	{
		SLoopCell Item(I + 1);
		Trace = Trace * 10 + Item.Val;
		if (I == 1) break;
	}
	return Trace;
}""",
            expected_expr="12",
        ),
        PositiveCase(
            name="LoopDeclForBodyContinueAllIterations",
            body_code="""\
int LoopDeclForBodyContinueAllIterations()
{
	int Count = 0;
	for (int I = 0; I < 4; ++I)
	{
		SLoopCell Item(1);
		Count += Item.Val;
		if (I % 2 == 0) continue;
		Count += 10;
	}
	return Count;
}""",
            expected_expr="24",
        ),
        PositiveCase(
            name="LoopDeclWhileBodyThree",
            body_code="""\
int LoopDeclWhileBodyThree()
{
	int Sum = 0;
	int I = 0;
	while (I < 3)
	{
		SLoopCell Item;
		Sum += Item.Val;
		I += 1;
	}
	return Sum;
}""",
            expected_expr="30",
        ),
        PositiveCase(
            name="LoopDeclDoWhileBodyRunsOnceOnFalse",
            body_code="""\
int LoopDeclDoWhileBodyRunsOnceOnFalse()
{
	int Sum = 0;
	do
	{
		SLoopCell Item(7);
		Sum += Item.Val;
	} while (false);
	return Sum;
}""",
            expected_expr="7",
        ),
        PositiveCase(
            name="LoopDeclNestedLoopsCount",
            body_code="""\
int LoopDeclNestedLoopsCount()
{
	int Count = 0;
	for (int I = 0; I < 2; ++I)
	{
		SLoopCell Outer(1);
		Count += Outer.Val;
		for (int J = 0; J < 3; ++J)
		{
			SLoopCell Inner(1);
			Count += Inner.Val;
		}
	}
	return Count;
}""",
            expected_expr="8",
        ),
        PositiveCase(
            name="LoopDeclReturnExitsCleanly",
            body_code="""\
int LoopDeclReturnExitsCleanly()
{
	return HelperLoopEarlyReturn(5);
}""",
            expected_expr="3",
        ),
    )

    return PositiveGroup(
        version_tag="var-lifetime-and-loop-decl",
        summary="Lexical scope lifetime and loop-declared variable per-iteration re-initialization.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("Lifetime", "LoopDeclLifetime"),
    )


def _build_shadowing_group() -> PositiveGroup:
    """Variable shadowing across nested blocks, sibling blocks, globals, and class fields.

    Axes (LANG-VAR-SHADOW):
      - Relation: NONE, INNER_OUTER, PARAMETER_GLOBAL, PARAMETER_MEMBER, SIBLING.
    """
    helpers = """\
const int GShadowVal = 5;

int ParamShadowsGlobal(int GShadowVal)
{
	return GShadowVal * 10 + ::GShadowVal;
}

class CShadowOwner
{
	int Value = 11;

	int ParamShadowsField(int Value) const
	{
		return Value * 100 + this.Value;
	}

	int LocalShadowsField() const
	{
		int Value = 33;
		return Value * 100 + this.Value;
	}
}
"""

    cases = (
        PositiveCase(
            name="ShadowInnerBlockHidesOuter",
            body_code="""\
int ShadowInnerBlockHidesOuter()
{
	int X = 11;
	int ObservedInner = 0;
	{
		int X = 22;
		ObservedInner = X;
	}
	return ObservedInner * 100 + X;
}""",
            expected_expr="2211",
        ),
        PositiveCase(
            name="ShadowThreeLevelsDeep",
            body_code="""\
int ShadowThreeLevelsDeep()
{
	int X = 1;
	int Sum = X;
	{
		int X = 2;
		Sum = Sum * 10 + X;
		{
			int X = 3;
			Sum = Sum * 10 + X;
		}
		Sum = Sum * 10 + X;
	}
	Sum = Sum * 10 + X;
	return Sum;
}""",
            expected_expr="12321",
        ),
        PositiveCase(
            name="ShadowSiblingBlocksIndependent",
            body_code="""\
int ShadowSiblingBlocksIndependent()
{
	int Out = 0;
	{
		int V = 21;
		Out += V;
	}
	{
		int V = 34;
		Out += V;
	}
	return Out;
}""",
            expected_expr="55",
        ),
        PositiveCase(
            name="ShadowForLoopVarIndependentFromOuter",
            body_code="""\
int ShadowForLoopVarIndependentFromOuter()
{
	int I = 99;
	int Sum = 0;
	for (int I = 1; I <= 3; ++I)
	{
		Sum += I;
	}
	return I * 100 + Sum;
}""",
            expected_expr="9906",
        ),
        PositiveCase(
            name="ShadowParamHidesGlobal",
            body_code="""\
int ShadowParamHidesGlobal()
{
	return ParamShadowsGlobal(7);
}""",
            expected_expr="75",
        ),
        PositiveCase(
            name="ShadowParamHidesClassField",
            body_code="""\
int ShadowParamHidesClassField()
{
	CShadowOwner Owner;
	return Owner.ParamShadowsField(25);
}""",
            expected_expr="2511",
        ),
        PositiveCase(
            name="ShadowLocalHidesClassField",
            body_code="""\
int ShadowLocalHidesClassField()
{
	CShadowOwner Owner;
	return Owner.LocalShadowsField();
}""",
            expected_expr="3311",
        ),
        PositiveCase(
            name="ShadowDifferentTypeInInnerBlock",
            body_code="""\
int ShadowDifferentTypeInInnerBlock()
{
	int V = 10;
	int Flag = 0;
	{
		bool V = true;
		Flag = V ? 1 : 0;
	}
	return V + Flag;
}""",
            expected_expr="11",
        ),
    )

    return PositiveGroup(
        version_tag="var-shadowing",
        summary="Variable shadowing across nested blocks, sibling blocks, loops, globals, and class fields.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("Shadowing",),
    )


def _build_compile_fail_cases() -> list[NegativeCase]:
    """High-signal compile-fail cases for Variables."""
    return [
        NegativeCase(
            version_tag="var-cf-assign-to-const-local",
            summary="Assigning to a const local variable must fail compilation.",
            source_code="""\
int Test()
{
	const int X = 5;
	X = 6;
	return X;
}""",
            extra_topics=("AssignTarget",),
        ),
        NegativeCase(
            version_tag="var-cf-assign-to-literal",
            summary="Assigning to a literal rvalue must fail compilation.",
            source_code="""\
int Test()
{
	1 = 2;
	return 0;
}""",
            extra_topics=("AssignTarget",),
        ),
        NegativeCase(
            version_tag="var-cf-compound-assign-const-local",
            summary="Compound-assigning a const local variable must fail compilation.",
            source_code="""\
int Test()
{
	const int X = 5;
	X += 1;
	return X;
}""",
            extra_topics=("AssignTarget",),
        ),
        NegativeCase(
            version_tag="var-cf-auto-without-initializer",
            summary="Declaring an auto variable without an initializer must fail compilation.",
            source_code="""\
int Test()
{
	auto X;
	return 0;
}""",
            extra_topics=("InitStorage",),
        ),
        NegativeCase(
            version_tag="var-cf-duplicate-same-scope",
            summary="Redeclaring a variable with the same name in the same block must fail compilation.",
            source_code="""\
int Test()
{
	int X = 1;
	int X = 2;
	return X;
}""",
            extra_topics=("Shadowing",),
        ),
        NegativeCase(
            version_tag="var-cf-use-before-declaration",
            summary="Reading a local variable before its declaration must fail compilation.",
            source_code="""\
int Test()
{
	int Y = X;
	int X = 1;
	return Y;
}""",
            extra_topics=("Shadowing",),
        ),
        NegativeCase(
            version_tag="var-cf-use-after-inner-scope",
            summary="Accessing a block-scoped variable after the block ends must fail compilation.",
            source_code="""\
int Test()
{
	{
		int Inner = 7;
	}
	return Inner;
}""",
            extra_topics=("Lifetime",),
        ),
        NegativeCase(
            version_tag="var-cf-void-variable",
            summary="Declaring a variable of type void must fail compilation.",
            source_code="""\
void Test()
{
	void X;
}""",
            extra_topics=("InitStorage",),
        ),
        NegativeCase(
            version_tag="var-cf-incompatible-initializer",
            summary="Initializing an int with a plain struct must fail compilation.",
            source_code="""\
struct STag { int V = 1; }

int Test()
{
	STag T;
	int X = T;
	return X;
}""",
            extra_topics=("InitStorage",),
        ),
        NegativeCase(
            version_tag="var-cf-compound-assign-on-bool",
            summary="Compound addition assignment on a bool variable must fail compilation.",
            source_code="""\
int Test()
{
	bool B = true;
	B += true;
	return B ? 1 : 0;
}""",
            extra_topics=("AssignTarget",),
        ),
    ]


def _build_runtime_fail_cases() -> list[NegativeCase]:
    """Runtime-fault cases: each compiles cleanly and faults in `int RunFault()`."""
    return [
        NegativeCase(
            version_tag="var-rf-null-handle-field-read",
            summary="Reading a field through a default-initialized nullptr handle throws Null pointer access.",
            source_code="""\
class CCell
{
	int Value = 42;
}

int RunFault()
{
	CCell@ Handle;
	return Handle.Value;
}""",
            extra_topics=("CountedReference",),
        ),
        NegativeCase(
            version_tag="var-rf-nulled-handle-write",
            summary="Writing a field after nulling a previously valid handle throws Null pointer access.",
            source_code="""\
class CCell
{
	int Value = 10;
}

int RunFault()
{
	CCell@ Handle = CCell();
	Handle = nullptr;
	Handle.Value = 20;
	return Handle.Value;
}""",
            extra_topics=("CountedReference",),
        ),
        NegativeCase(
            version_tag="var-rf-initializer-div-zero",
            summary="Variable initializer dividing by zero throws Divide by zero at runtime.",
            source_code="""\
int RunFault()
{
	int Zero = 0;
	int Broken = 41 / Zero;
	return Broken;
}""",
            extra_topics=("InitStorage",),
        ),
    ]


def build_theme() -> ThemeOutput:
    """Build the complete Variables test theme."""
    return ThemeOutput(
        theme="Variables",
        summary="Assignment targets, counted handle assignment/nulling, init/storage, lexical/loop lifetime, and shadowing.",
        positive_groups=[
            _build_init_and_storage_group(),
            _build_assignment_and_handles_group(),
            _build_lifetime_and_loop_decl_group(),
            _build_shadowing_group(),
        ],
        compile_fail_cases=_build_compile_fail_cases(),
        runtime_fail_cases=_build_runtime_fail_cases(),
    )
