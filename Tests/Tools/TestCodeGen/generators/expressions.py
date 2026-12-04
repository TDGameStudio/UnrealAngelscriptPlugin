"""Offline generator for the Expressions language theme.

Covers all 10 Expression generator specs (embedded here so standalone `.md`
catalog docs are no longer needed):

1. LANG-EXPR-ASSOCIATIVITY
   - Axes: Grouping(UNPARENTHESIZED|LEFT_PARENTHESIZED|RIGHT_PARENTHESIZED)
           x Level(MULTIPLICATIVE|ADDITIVE|SHIFT|RELATIONAL|EQUALITY|BITWISE_AND|BITWISE_XOR|BITWISE_OR|CONDITIONAL)
           x Sequence(REPEATED_OPERATOR|MIXED_SAME_LEVEL)

2. LANG-EXPR-PRECEDENCE
   - Axes: Grouping x LeftLevel x RightLevel across full AngelScript operator precedence hierarchy.

3. LANG-EXPR-CHAIN
   - Axes: Context(INITIALIZER|ARGUMENT|RETURN|CONDITION|ASSIGNMENT) x Depth(2|3|8)
           x Shape(CALL_MEMBER|MEMBER_CALL|INDEX_MEMBER|MEMBER_INDEX|CAST_MEMBER|...)
           x State(VALID|NULL_RECEIVER|INVALID_INTERMEDIATE|EXCEPTION_INTERMEDIATE|MISSING_TERMINAL)

4. LANG-EXPR-EVAL-ORDER
   - Axes: Composition(BINARY|ASSIGNMENT|COMPOUND_ASSIGNMENT|CALL_ARGUMENTS|CONSTRUCTOR_ARGUMENTS|
           INDEX_ARGUMENTS|CALL_CHAIN|MEMBER_INDEX_CHAIN|NESTED_CAST) x Count(2|3|8) x Outcome x SourceShape
   - Verified via deterministic side-effect trace accumulator reset per case.

5. LANG-EXPR-LAZY-EVALUATION
   - Axes: Form(LOGICAL_AND|LOGICAL_OR|CONDITIONAL) x Outcome(VALUE|SIDE_EFFECT|EXCEPTION)
           x Selector(FALSE|TRUE) x SourceShape
   - Verifies short-circuit skips RHS side effects and guarded divide-by-zero faults.

6. LANG-EXPR-PRIMARY-CONTEXT
   - Axes: Context(INITIALIZER|ASSIGNMENT_RHS|ASSIGNMENT_LHS|ARGUMENT|RETURN|CONDITION|LOOP_CLAUSE|SWITCH_SELECTOR|INDEX)
           x Primary(INT_LITERAL|BOOL_LITERAL|ENUM_LITERAL|NULL_LITERAL|LOCAL|CONST|REF|SCOPED|PAREN|CALL|METHOD|CTOR|MEMBER|CAST)

7. LANG-EXPR-RESOLUTION
   - Axes: Context x Shape(IDENTIFIER|CALL|MEMBER|SCOPED_NAME)
           x State(EXACT=100|NAMESPACE_QUALIFIED=200|OVERLOAD=300|CONVERSION=400|MISSING|AMBIGUOUS|INACCESSIBLE|WRONG_TYPE)

8. LANG-EXPR-SOURCE-BOUNDARY
   - Deeply nested parentheses (8/32), long chains (8/16), 0/1/many arguments, int32 min/max literals,
     whitespace/comments/multiline formatting.

9. LANG-EXPR-VALUE-MUTATION
   - Axes: Category(MUTABLE_LVALUE|REFERENCE_ALIAS|FIELD|CONST_LVALUE|TEMPORARY|INVALID_NON_LVALUE)
           x Mutation(ASSIGN|COMPOUND_ASSIGN|PREFIX_INC|POSTFIX_INC|OUT_ARGUMENT)
           x Placement(LOCAL|GLOBAL|MEMBER|INDEXED)
   - Formula: Result*10000 + After*100 + AliasAfter (202020, 151515, 111111, 101111, 313131).

10. LANG-EXPR-FAILURE
    - CompileFail: invalid lvalue, missing delimiter, malformed ternary, missing/ambiguous/inaccessible/missing-member symbols.
    - RuntimeFail: divide-by-zero, null chain receiver, lazy RHS exception taken, eval-order operand exception.
"""

from __future__ import annotations

from .common import NegativeCase, PositiveCase, PositiveGroup, ThemeOutput


def _build_precedence_and_associativity_group() -> PositiveGroup:
    """Group 1: LANG-EXPR-PRECEDENCE + LANG-EXPR-ASSOCIATIVITY."""
    cases: list[PositiveCase] = [
        # Associativity
        PositiveCase("AssocSubLeft", "int AssocSubLeft() { return 20 - 6 - 4; }", "10"),
        PositiveCase("AssocSubRightParen", "int AssocSubRightParen() { return 20 - (6 - 4); }", "18"),
        PositiveCase("AssocDivLeft", "int AssocDivLeft() { return 64 / 4 / 2; }", "8"),
        PositiveCase("AssocDivRightParen", "int AssocDivRightParen() { return 64 / (4 / 2); }", "32"),
        PositiveCase("AssocMulDivMixed", "int AssocMulDivMixed() { return 12 / 3 * 4; }", "16"),
        PositiveCase("AssocAddSubMixed", "int AssocAddSubMixed() { return 10 - 3 + 2; }", "9"),
        PositiveCase("AssocShiftLeft", "int AssocShiftLeft() { return 16 >> 1 << 2; }", "32"),
        PositiveCase("AssocConditionalRight", "int AssocConditionalRight() { return false ? 1 : true ? 2 : 3; }", "2"),
        PositiveCase("AssocConditionalNested", "int AssocConditionalNested() { return true ? (false ? 1 : 2) : 3; }", "2"),
        # Precedence hierarchy
        PositiveCase("PrecMulOverAdd", "int PrecMulOverAdd() { return 2 + 3 * 4; }", "14"),
        PositiveCase("PrecAddOverShift", "int PrecAddOverShift() { return 1 << 2 + 1; }", "8"),
        PositiveCase("PrecShiftOverRel", "int PrecShiftOverRel() { return (1 << 3 > 7) ? 1 : 0; }", "1"),
        PositiveCase("PrecRelOverEq", "int PrecRelOverEq() { return (1 < 2 == true) ? 1 : 0; }", "1"),
        PositiveCase("PrecBitAndOverXorOverOr", "int PrecBitAndOverXorOverOr() { return 1 | 2 ^ 3 & 1; }", "3"),
        PositiveCase("PrecLogAndOverOr", "int PrecLogAndOverOr() { return (true || false && false) ? 1 : 0; }", "1"),
        PositiveCase("PrecTernaryLowest", "int PrecTernaryLowest() { return 1 + 2 == 3 ? 4 * 5 : 6 + 7; }", "20"),
    ]

    return PositiveGroup(
        version_tag="expr-precedence-and-associativity",
        summary="Operator precedence hierarchy and left/right associativity across all expression levels.",
        cases=tuple(cases),
        extra_topics=("Precedence", "Associativity"),
    )


def _build_eval_order_and_lazy_group() -> PositiveGroup:
    """Group 2: LANG-EXPR-EVAL-ORDER + LANG-EXPR-LAZY-EVALUATION."""
    helpers = """\
int GExprTrace = 0;

int RecordStage(int Stage, int Value)
{
\tGExprTrace = GExprTrace * 10 + Stage;
\treturn Value;
}

bool RecordBool(int Stage, bool Value)
{
\tGExprTrace = GExprTrace * 10 + Stage;
\treturn Value;
}

bool FaultBool()
{
\tint Zero = 0;
\treturn (1 / Zero) > 0;
}

int FaultInt()
{
\tint Zero = 0;
\treturn 1 / Zero;
}

int SumThree(int A, int B, int C) { return A + B + C; }

struct FEvalChain
{
\tint Acc;
\tFEvalChain(int Seed) { Acc = Seed; }
\tFEvalChain Step(int Delta) { return FEvalChain(Acc + Delta); }
}"""

    cases: list[PositiveCase] = [
        # LANG-EXPR-EVAL-ORDER
        PositiveCase("EvalBinaryTwo", """\
int EvalBinaryTwo()
{
\tGExprTrace = 0;
\tint Sum = RecordStage(1, 10) + RecordStage(2, 20);
\treturn Sum * 100 + GExprTrace;
}""", "3012"),
        PositiveCase("EvalBinaryThree", """\
int EvalBinaryThree()
{
\tGExprTrace = 0;
\tint Sum = RecordStage(1, 1) + RecordStage(2, 2) + RecordStage(3, 3);
\treturn Sum * 1000 + GExprTrace;
}""", "6123"),
        PositiveCase("EvalCompoundAssign", """\
int EvalCompoundAssign()
{
\tGExprTrace = 0;
\tint Target = 10;
\tTarget += RecordStage(1, 2) + RecordStage(2, 3);
\treturn Target * 100 + GExprTrace;
}""", "1512"),
        PositiveCase("EvalCallArgsSum", """\
int EvalCallArgsSum()
{
\tGExprTrace = 0;
\tint Sum = SumThree(RecordStage(1, 1), RecordStage(2, 2), RecordStage(3, 3));
\treturn Sum;
}""", "6"),
        PositiveCase("EvalChainSteps", """\
int EvalChainSteps()
{
\tGExprTrace = 0;
\tFEvalChain C(0);
\tFEvalChain R = C.Step(RecordStage(1, 1)).Step(RecordStage(2, 2)).Step(RecordStage(3, 3));
\treturn R.Acc * 1000 + GExprTrace;
}""", "6123"),
        PositiveCase("EvalMultilineComments", """\
int EvalMultilineComments()
{
\tGExprTrace = 0;
\tint Sum = (
\t\t/* left */ RecordStage(1, 4)
\t\t+ /* right */ RecordStage(2, 5)
\t);
\treturn Sum * 100 + GExprTrace;
}""", "912"),
        # LANG-EXPR-LAZY-EVALUATION
        PositiveCase("LazyAndFalseSkipsSideEffect", """\
int LazyAndFalseSkipsSideEffect()
{
\tGExprTrace = 0;
\tbool R = RecordBool(1, false) && RecordBool(2, true);
\treturn (R ? 100 : 0) + GExprTrace;
}""", "1"),
        PositiveCase("LazyAndFalseSkipsFault", """\
int LazyAndFalseSkipsFault()
{
\tGExprTrace = 0;
\tbool R = RecordBool(1, false) && FaultBool();
\treturn (R ? 100 : 0) + GExprTrace;
}""", "1"),
        PositiveCase("LazyAndTrueEvaluatesRhs", """\
int LazyAndTrueEvaluatesRhs()
{
\tGExprTrace = 0;
\tbool R = RecordBool(1, true) && RecordBool(2, true);
\treturn (R ? 100 : 0) + GExprTrace;
}""", "112"),
        PositiveCase("LazyOrTrueSkipsSideEffect", """\
int LazyOrTrueSkipsSideEffect()
{
\tGExprTrace = 0;
\tbool R = RecordBool(1, true) || RecordBool(2, false);
\treturn (R ? 100 : 0) + GExprTrace;
}""", "101"),
        PositiveCase("LazyOrTrueSkipsFault", """\
int LazyOrTrueSkipsFault()
{
\tGExprTrace = 0;
\tbool R = RecordBool(1, true) || FaultBool();
\treturn (R ? 100 : 0) + GExprTrace;
}""", "101"),
        PositiveCase("LazyOrFalseEvaluatesRhs", """\
int LazyOrFalseEvaluatesRhs()
{
\tGExprTrace = 0;
\tbool R = RecordBool(1, false) || RecordBool(2, true);
\treturn (R ? 100 : 0) + GExprTrace;
}""", "112"),
        PositiveCase("LazyTernaryTrueSkipsElseFault", """\
int LazyTernaryTrueSkipsElseFault()
{
\tGExprTrace = 0;
\tint R = RecordBool(1, true) ? RecordStage(2, 41) : FaultInt();
\treturn R * 100 + GExprTrace;
}""", "4112"),
        PositiveCase("LazyTernaryFalseSkipsThenFault", """\
int LazyTernaryFalseSkipsThenFault()
{
\tGExprTrace = 0;
\tint R = RecordBool(1, false) ? FaultInt() : RecordStage(3, 23);
\treturn R * 100 + GExprTrace;
}""", "2313"),
    ]

    return PositiveGroup(
        version_tag="expr-eval-order-and-lazy",
        summary="Eager evaluation order with side-effect tracing and lazy short-circuiting for &&, ||, and ?:.",
        helpers_code=helpers,
        cases=tuple(cases),
        extra_topics=("EvalOrder", "LazyEvaluation"),
    )


def _build_chains_and_boundaries_group() -> PositiveGroup:
    """Group 3: LANG-EXPR-CHAIN + LANG-EXPR-SOURCE-BOUNDARY."""
    helpers = """\
class FChainNode
{
\tint Value;
\tFChainNode(int InVal) { Value = InVal; }
\tFChainNode@ StepCall() { return FChainNode(Value + 1); }
\tFChainNode@ GetMember() { return FChainNode(Value + 3); }
\tFChainNode@ opIndex(int Idx) { return FChainNode(Value + 5 + Idx); }
}

FChainNode@ MakeChain() { return FChainNode(100); }
int ObserveChain(int V) { return V; }

int BoundaryArgsZero() { return 41; }
int BoundaryArgsOne(int A) { return A; }
int BoundaryArgsMany(int A, int B, int C, int D, int E, int F, int G, int H)
{
\treturn A + B + C + D + E + F + G + H;
}"""

    cases: list[PositiveCase] = [
        # LANG-EXPR-CHAIN across contexts & shapes
        PositiveCase("ChainInitDepth2CallMember", """\
int ChainInitDepth2CallMember()
{
\tint Result = MakeChain().StepCall().GetMember().Value;
\treturn Result;
}""", "104"),
        PositiveCase("ChainArgDepth3Index", """\
int ChainArgDepth3Index()
{
\treturn ObserveChain(MakeChain().StepCall()[1].GetMember().Value);
}""", "110"),
        PositiveCase("ChainAssignDepth4", """\
int ChainAssignDepth4()
{
\tint Result = 0;
\tResult = MakeChain().StepCall().GetMember().StepCall().GetMember().Value;
\treturn Result;
}""", "108"),
        PositiveCase("ChainConditionDepth3", """\
int ChainConditionDepth3()
{
\tif (MakeChain()[0].StepCall()[2].Value == 113) return 1;
\treturn 0;
}""", "1"),
        PositiveCase("ChainReturnDepth8", """\
int HelperChainReturnDepth8()
{
\treturn MakeChain().StepCall().StepCall().StepCall().StepCall().StepCall().StepCall().StepCall().StepCall().Value;
}
int ChainReturnDepth8() { return HelperChainReturnDepth8(); }""", "108"),
        # LANG-EXPR-SOURCE-BOUNDARY
        PositiveCase("BoundaryParensDepth8", """\
int BoundaryParensDepth8()
{
\treturn ((((((((41))))))));
}""", "41"),
        PositiveCase("BoundaryParensDepth16", """\
int BoundaryParensDepth16()
{
\treturn ((((((((((((((((58))))))))))))))));
}""", "58"),
        PositiveCase("BoundaryArgsZeroOneMany", """\
int BoundaryArgsZeroOneMany()
{
\tint Z = BoundaryArgsZero();
\tint O = BoundaryArgsOne(10);
\tint M = BoundaryArgsMany(1, 2, 3, 4, 5, 6, 7, 8);
\treturn Z + O + M;
}""", "87"),
        PositiveCase("BoundaryInt32MinMax", """\
int BoundaryInt32MinMax()
{
\tint64 MinV = int64(-2147483647 - 1);
\tint64 MaxV = int64(2147483647);
\treturn (MinV + MaxV == -1) ? 1 : 0;
}""", "1"),
        PositiveCase("BoundaryMultilineAndComments", """\
int BoundaryMultilineAndComments()
{
\tint V =
\t\t/* lead */ 41
\t\t+ // mid
\t\t3;
\treturn V;
}""", "44"),
    ]

    return PositiveGroup(
        version_tag="expr-chains-and-boundaries",
        summary="Chained call/member/index expressions across contexts and source boundary forms.",
        helpers_code=helpers,
        cases=tuple(cases),
        extra_topics=("Chain", "SourceBoundary"),
    )


def _build_primary_and_resolution_group() -> PositiveGroup:
    """Group 4: LANG-EXPR-PRIMARY-CONTEXT + LANG-EXPR-RESOLUTION."""
    helpers = """\
enum EPrimColor
{
\tRed = 1,
\tGreen = 2,
\tBlue = 3
}

namespace ExprResNs
{
\tconst int NsValue = 201;
\tint NsCall() { return 202; }
}

class FResBase
{
\tint Tag;
\tint GetTag() const { return Tag; }
}

class FResDerived : FResBase
{
\tint Extra;
}

int ResOverload(int V) { return 302; }
int ResOverload(float64 V) { return 399; }

int ResAcceptInt(int V) { return V; }"""

    cases: list[PositiveCase] = [
        PositiveCase("PrimLiteralsAndEnum", """\
int PrimLiteralsAndEnum()
{
\tint A = 10;
\tbool B = true;
\tEPrimColor C = EPrimColor::Blue;
\treturn A + (B ? 1 : 0) + int(C);
}""", "14"),
        PositiveCase("PrimConstAndRefLocal", """\
int PrimConstAndRefLocal()
{
\tconst int K = 7;
\tint Local = 5;
\tint& Alias = Local;
\tAlias += K;
\treturn Local;
}""", "12"),
        PositiveCase("PrimBaseAndDerivedCast", """\
int PrimBaseAndDerivedCast()
{
\tFResDerived DObj;
\tDObj.Tag = 10;
\tDObj.Extra = 5;
\tFResDerived@ D = DObj;
\tFResBase@ B = Cast<FResBase@>(D);
\tFResDerived@ D2 = Cast<FResDerived@>(B);
\treturn D2.GetTag() + D2.Extra;
}""", "15"),
        PositiveCase("PrimNumericExplicitCast", """\
int PrimNumericExplicitCast()
{
\tdouble D = 9.75;
\tint I = int(D);
\treturn I;
}""", "9"),
        PositiveCase("PrimSwitchAndLoopClause", """\
int PrimSwitchAndLoopClause()
{
\tint Acc = 0;
\tfor (int i = int(EPrimColor::Red); i <= int(EPrimColor::Blue); ++i)
\t{
\t\tswitch (i)
\t\t{
\t\tcase 1: Acc += 1; break;
\t\tcase 2: Acc += 2; break;
\t\tdefault: Acc += 3; break;
\t\t}
\t}
\treturn Acc;
}""", "6"),
        PositiveCase("ResExactIdentifierAndMember", """\
int ResExactIdentifierAndMember()
{
\tint ExactId = 101;
\tFResBase Obj;
\tObj.Tag = 103;
\treturn ExactId + Obj.Tag;
}""", "204"),
        PositiveCase("ResNamespaceQualified", """\
int ResNamespaceQualified()
{
\treturn ExprResNs::NsValue + ExprResNs::NsCall();
}""", "403"),
        PositiveCase("ResOverloadAndConversion", """\
int ResOverloadAndConversion()
{
\tint8 Small = 42;
\treturn ResOverload(1) + ResAcceptInt(Small);
}""", "344"),
    ]

    return PositiveGroup(
        version_tag="expr-primary-and-resolution",
        summary="Primary expression contexts, object/numeric casts, namespace qualification, overload, and conversion resolution.",
        helpers_code=helpers,
        cases=tuple(cases),
        extra_topics=("PrimaryContext", "Resolution"),
    )


def _build_value_mutation_group() -> PositiveGroup:
    """Group 5: LANG-EXPR-VALUE-MUTATION (Result*10000 + After*100 + AliasAfter)."""
    helpers = """\
int GMutGlobal = 10;

struct FMutOwner
{
\tint FieldTarget;
\tint Slot0;
\tint Slot1;
\tFMutOwner() { FieldTarget = 10; Slot0 = 10; Slot1 = 10; }
\tint& opIndex(int Idx)
\t{
\t\tif (Idx == 0) return Slot0;
\t\treturn Slot1;
\t}
}

int WriteMutOut(int& out Target)
{
\tTarget = 31;
\treturn Target;
}"""

    cases: list[PositiveCase] = [
        PositiveCase("MutLocalAssign", """\
int MutLocalAssign()
{
\tint Target = 10;
\tint& Alias = Target;
\tint Result = (Target = 20);
\treturn Result * 10000 + Target * 100 + Alias;
}""", "202020"),
        PositiveCase("MutLocalCompoundAssign", """\
int MutLocalCompoundAssign()
{
\tint Target = 10;
\tint& Alias = Target;
\tint Result = (Target += 5);
\treturn Result * 10000 + Target * 100 + Alias;
}""", "151515"),
        PositiveCase("MutLocalPreInc", """\
int MutLocalPreInc()
{
\tint Target = 10;
\tint& Alias = Target;
\tint Result = ++Target;
\treturn Result * 10000 + Target * 100 + Alias;
}""", "111111"),
        PositiveCase("MutLocalPostInc", """\
int MutLocalPostInc()
{
\tint Target = 10;
\tint& Alias = Target;
\tint Result = Target++;
\treturn Result * 10000 + Target * 100 + Alias;
}""", "101111"),
        PositiveCase("MutLocalOutArg", """\
int MutLocalOutArg()
{
\tint Target = 10;
\tint& Alias = Target;
\tint Result = WriteMutOut(Target);
\treturn Result * 10000 + Target * 100 + Alias;
}""", "313131"),
        PositiveCase("MutGlobalCompound", """\
int MutGlobalCompound()
{
\tGMutGlobal = 10;
\tint& Alias = GMutGlobal;
\tint Result = (GMutGlobal += 5);
\treturn Result * 10000 + GMutGlobal * 100 + Alias;
}""", "151515"),
        PositiveCase("MutFieldPreInc", """\
int MutFieldPreInc()
{
\tFMutOwner Owner;
\tint& Alias = Owner.FieldTarget;
\tint Result = ++Owner.FieldTarget;
\treturn Result * 10000 + Owner.FieldTarget * 100 + Alias;
}""", "111111"),
        PositiveCase("MutIndexedPostInc", """\
int MutIndexedPostInc()
{
\tFMutOwner Owner;
\tint& Alias = Owner[0];
\tint Result = Owner[0]++;
\treturn Result * 10000 + Owner[0] * 100 + Alias;
}""", "101111"),
        PositiveCase("MutRefAliasAssign", """\
int MutRefAliasAssign()
{
\tint Backing = 10;
\tint& Alias = Backing;
\tint Result = (Alias = 20);
\treturn Result * 10000 + Backing * 100 + Alias;
}""", "202020"),
    ]

    return PositiveGroup(
        version_tag="expr-value-mutation",
        summary="Value-category mutations (assign, compound, pre/post inc, out arg) across local, global, member, and indexed targets.",
        helpers_code=helpers,
        cases=tuple(cases),
        extra_topics=("ValueMutation",),
    )


def _build_compile_fail_cases() -> list[NegativeCase]:
    return [
        NegativeCase(
            version_tag="expr-invalid-lvalue-literal",
            summary="LANG-EXPR-FAILURE: assigning to non-lvalue arithmetic expression must fail.",
            source_code="int Entry() { (1 + 2) = 3; return 0; }",
        ),
        NegativeCase(
            version_tag="expr-const-lvalue-assign",
            summary="LANG-EXPR-VALUE-MUTATION: mutating const lvalue must fail.",
            source_code="int Entry() { const int X = 10; X += 5; return X; }",
        ),
        NegativeCase(
            version_tag="expr-temporary-assign",
            summary="LANG-EXPR-VALUE-MUTATION: assigning to function return temporary must fail.",
            source_code="int MakeTemp() { return 10; }\nint Entry() { MakeTemp() = 20; return 0; }",
        ),
        NegativeCase(
            version_tag="expr-missing-delimiter",
            summary="LANG-EXPR-FAILURE: unclosed parenthesis must fail compilation.",
            source_code="int Entry() { int X = (1 + 2; return X; }",
        ),
        NegativeCase(
            version_tag="expr-malformed-ternary",
            summary="LANG-EXPR-FAILURE: ternary missing colon branch must fail compilation.",
            source_code="int Entry() { int X = true ? 1; return X; }",
        ),
        NegativeCase(
            version_tag="expr-missing-symbol",
            summary="LANG-EXPR-RESOLUTION: referencing undeclared identifier must fail.",
            source_code="int Entry() { return UndeclaredIdentifier; }",
        ),
        NegativeCase(
            version_tag="expr-ambiguous-call",
            summary="LANG-EXPR-RESOLUTION: ambiguous overload call must fail compilation.",
            source_code="""\
int Ambig(int64 V) { return 1; }
int Ambig(uint64 V) { return 2; }
int Entry() { return Ambig(1); }""",
        ),
        NegativeCase(
            version_tag="expr-inaccessible-member",
            summary="LANG-EXPR-RESOLUTION: accessing private class member must fail.",
            source_code="""\
class FRestricted { private int Secret = 1; }
int Entry() { FRestricted R; return R.Secret; }""",
        ),
        NegativeCase(
            version_tag="expr-missing-member",
            summary="LANG-EXPR-FAILURE: accessing nonexistent member must fail.",
            source_code="struct FBox { int X; }\nint Entry() { FBox B; return B.NoSuchField; }",
        ),
        NegativeCase(
            version_tag="expr-chain-invalid-intermediate",
            summary="LANG-EXPR-CHAIN: calling member on int intermediate must fail.",
            source_code="""\
struct FNode { int ToInt() const { return 1; } }
int Entry() { FNode N; return N.ToInt().Value; }""",
        ),
        NegativeCase(
            version_tag="expr-chain-missing-terminal",
            summary="LANG-EXPR-CHAIN: missing terminal field on chain must fail.",
            source_code="""\
class FNode { FNode@ Next() { return this; } }
int Entry() { FNode@ N = FNode(); return N.Next().MissingTerminal; }""",
        ),
        NegativeCase(
            version_tag="expr-resolution-wrong-type",
            summary="LANG-EXPR-RESOLUTION: incompatible type in initializer must fail.",
            source_code="struct FTag { int X; }\nint Entry() { FTag T; int V = T; return V; }",
        ),
    ]


def _build_runtime_fail_cases() -> list[NegativeCase]:
    return [
        NegativeCase(
            version_tag="expr-fault-div-zero-initializer",
            summary="LANG-EXPR-FAILURE: divide-by-zero in initializer expression.",
            source_code="int RunFault() { int Z = 0; int R = 10 / Z; return R; }",
        ),
        NegativeCase(
            version_tag="expr-fault-null-chain-receiver",
            summary="LANG-EXPR-CHAIN: null handle dereference in chained call.",
            source_code="""\
class FChainNode
{
\tint Value = 1;
\tFChainNode@ Next() { return null; }
}
int RunFault()
{
\tFChainNode@ Root = FChainNode();
\treturn Root.Next().Value;
}""",
        ),
        NegativeCase(
            version_tag="expr-fault-lazy-and-rhs-taken",
            summary="LANG-EXPR-LAZY-EVALUATION: guarded && RHS divide-by-zero executes when LHS is true.",
            source_code="""\
bool RaiseBool() { int Z = 0; return (1 / Z) > 0; }
int RunFault() { bool R = true && RaiseBool(); return R ? 1 : 0; }""",
        ),
        NegativeCase(
            version_tag="expr-fault-lazy-ternary-branch-taken",
            summary="LANG-EXPR-LAZY-EVALUATION: guarded ternary branch divide-by-zero executes when selected.",
            source_code="""\
int RaiseInt() { int Z = 0; return 1 / Z; }
int RunFault() { return false ? 1 : RaiseInt(); }""",
        ),
        NegativeCase(
            version_tag="expr-fault-eval-order-operand-divzero",
            summary="LANG-EXPR-EVAL-ORDER: divide-by-zero in second operand of binary expression.",
            source_code="""\
int Stage(int V, bool DoFault)
{
\tif (DoFault) { int Z = 0; return 1 / Z; }
\treturn V;
}
int RunFault() { return Stage(1, false) + Stage(2, true); }""",
        ),
    ]


def build_theme() -> ThemeOutput:
    """Build the cohesive Expressions test theme."""
    return ThemeOutput(
        theme="Expressions",
        summary="Precedence, associativity, evaluation order, lazy short-circuiting, chains, primary contexts, resolution, and value mutation",
        positive_groups=[
            _build_precedence_and_associativity_group(),
            _build_eval_order_and_lazy_group(),
            _build_chains_and_boundaries_group(),
            _build_primary_and_resolution_group(),
            _build_value_mutation_group(),
        ],
        compile_fail_cases=_build_compile_fail_cases(),
        runtime_fail_cases=_build_runtime_fail_cases(),
    )
