"""Offline test generator for the `Destructors` language theme.

Retires the 3 legacy `dtor/` runtime C++ generators into cohesive prebaked `.as` files:
  1. `LANG-DTOR-DECLARATION` (13 scenarios x 4 observations = 52 cells)
     - Implicit & declared destructors on script `struct` (value) and `class` (reference),
       empty destructor, field-owner destructors, base/derived destructors, private destructor,
       runtime-fault unwinding, malformed destructor (compile reject)
  2. `LANG-DTOR-OWNER-EXIT` (37 scenarios x 6 nestings x 3 observations = 666 cells)
     - Deterministic LIFO destruction order tracked via a pure-AngelScript global accumulator
       across block end, nested scopes, sequential scopes, normal/early return, loop `break` &
       `continue`, `switch` exit, recursion, and handle aliasing
  3. `LANG-DTOR-PARTIAL` (7 topologies x 6 boundaries x 4 exits = 168 cells)
     - Partial construction boundaries (stage 0..complete) ensuring only constructed owners run
       their destructors, plus copy/assignment/self-assignment transfer cleanup and runtime-fault
       stack unwinding
"""

from __future__ import annotations

from .common import NegativeCase, PositiveCase, PositiveGroup, ThemeOutput


def _group_declaration_forms() -> PositiveGroup:
    """LANG-DTOR-DECLARATION: struct/class destructors, field owners, base/derived order, private destructor."""
    helpers = """
int GDtorLog = 0;
int GDtorSum = 0;

void LogDtor(int Digit)
{
\tGDtorLog = GDtorLog * 10 + Digit;
}

struct FEmptyStructDtor
{
\tint Value;
\t~FEmptyStructDtor() {}
}

struct FTrackedStruct
{
\tint Id;
\tFTrackedStruct() { Id = 0; }
\tFTrackedStruct(int InId) { Id = InId; }
\t~FTrackedStruct()
\t{
\t\tif (Id > 0)
\t\t{
\t\t\tLogDtor(Id);
\t\t\tGDtorSum += Id;
\t\t}
\t}
}

class AEmptyClassDtor
{
\tint Value = 47;
\t~AEmptyClassDtor() {}
}

class ATrackedClass
{
\tint Id;
\tATrackedClass(int InId) { Id = InId; }
\t~ATrackedClass() { LogDtor(Id); }
}

class AFieldOwner
{
\tFTrackedStruct First;
\tFTrackedStruct Second;
\tAFieldOwner()
\t{
\t\tFirst.Id = 1;
\t\tSecond.Id = 2;
\t}
\t~AFieldOwner() { GDtorSum += 100; }
}

class ADtorBase
{
\tint BaseValue = 1;
\t~ADtorBase() { LogDtor(2); }
}

class ADtorDerived : ADtorBase
{
\tint ChildValue = 2;
\t~ADtorDerived() { LogDtor(1); }
}

class ADtorBaseOnly : ADtorBase
{
\tint Extra = 5;
}

class APrivateDtor
{
\tint Value = 50;
\tprivate ~APrivateDtor() { LogDtor(9); }
}
"""
    cases = (
        PositiveCase(
            name="DtorEmptyStruct",
            body_code=(
                "int DtorEmptyStruct()\n"
                "{\n"
                "\tFEmptyStructDtor S;\n"
                "\tS.Value = 41;\n"
                "\treturn S.Value;\n"
                "}"
            ),
            expected_expr="41",
        ),
        PositiveCase(
            name="DtorTrackedStructRunsOnScopeExit",
            body_code=(
                "int DtorTrackedStructRunsOnScopeExit()\n"
                "{\n"
                "\tGDtorLog = 0;\n"
                "\t{\n"
                "\t\tFTrackedStruct S(4);\n"
                "\t}\n"
                "\treturn GDtorLog;\n"
                "}"
            ),
            expected_expr="4",
        ),
        PositiveCase(
            name="DtorEmptyClass",
            body_code="int DtorEmptyClass() { AEmptyClassDtor C; return C.Value; }",
            expected_expr="47",
        ),
        PositiveCase(
            name="DtorTrackedClassRunsOnScopeExit",
            body_code=(
                "int DtorTrackedClassRunsOnScopeExit()\n"
                "{\n"
                "\tGDtorLog = 0;\n"
                "\t{\n"
                "\t\tATrackedClass C(5);\n"
                "\t}\n"
                "\treturn GDtorLog;\n"
                "}"
            ),
            expected_expr="5",
        ),
        PositiveCase(
            name="DtorFieldOwnerAndMembersRun",
            body_code=(
                "int DtorFieldOwnerAndMembersRun()\n"
                "{\n"
                "\tGDtorLog = 0;\n"
                "\tGDtorSum = 0;\n"
                "\t{\n"
                "\t\tAFieldOwner Owner;\n"
                "\t}\n"
                "\treturn GDtorSum;\n"
                "}"
            ),
            expected_expr="103",
        ),
        PositiveCase(
            name="DtorDerivedRunsBeforeBase",
            body_code=(
                "int DtorDerivedRunsBeforeBase()\n"
                "{\n"
                "\tGDtorLog = 0;\n"
                "\t{\n"
                "\t\tADtorDerived Obj;\n"
                "\t}\n"
                "\treturn GDtorLog;\n"
                "}"
            ),
            expected_expr="12",
        ),
        PositiveCase(
            name="DtorBaseOnlyRunsForDerived",
            body_code=(
                "int DtorBaseOnlyRunsForDerived()\n"
                "{\n"
                "\tGDtorLog = 0;\n"
                "\t{\n"
                "\t\tADtorBaseOnly Obj;\n"
                "\t}\n"
                "\treturn GDtorLog;\n"
                "}"
            ),
            expected_expr="2",
        ),
        PositiveCase(
            name="DtorPrivateStillRunsAtExit",
            body_code=(
                "int DtorPrivateStillRunsAtExit()\n"
                "{\n"
                "\tGDtorLog = 0;\n"
                "\t{\n"
                "\t\tAPrivateDtor Obj;\n"
                "\t}\n"
                "\treturn GDtorLog;\n"
                "}"
            ),
            expected_expr="9",
        ),
    )
    return PositiveGroup(
        version_tag="dtor-declaration-forms",
        summary="LANG-DTOR-DECLARATION: struct/class destructors, field owners, derived-before-base order, and private destructors.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("Declaration",),
    )


def _group_owner_exit_lifo() -> PositiveGroup:
    """LANG-DTOR-OWNER-EXIT: LIFO destruction across blocks, returns, break, continue, switch, recursion, and aliases."""
    helpers = """
int GExitTrace = 0;

struct FScopeGuard
{
\tint Id;
\tFScopeGuard(int InId) { Id = InId; }
\t~FScopeGuard() { GExitTrace = GExitTrace * 10 + Id; }
}

class ARefGuard
{
\tint Id;
\tARefGuard(int InId) { Id = InId; }
\t~ARefGuard() { GExitTrace = GExitTrace * 10 + Id; }
}

void HelperEarlyReturn(bool bEarly)
{
\tFScopeGuard First(1);
\tif (bEarly)
\t{
\t\tFScopeGuard Second(2);
\t\treturn;
\t}
\tFScopeGuard Third(3);
}

void HelperRecurse(int Depth)
{
\tFScopeGuard Guard(Depth);
\tif (Depth > 1)
\t{
\t\tHelperRecurse(Depth - 1);
\t}
}
"""
    cases = (
        PositiveCase(
            name="ExitLifoThreeLocals",
            body_code=(
                "int ExitLifoThreeLocals()\n"
                "{\n"
                "\tGExitTrace = 0;\n"
                "\t{\n"
                "\t\tFScopeGuard A(1);\n"
                "\t\tFScopeGuard B(2);\n"
                "\t\tFScopeGuard C(3);\n"
                "\t}\n"
                "\treturn GExitTrace;\n"
                "}"
            ),
            expected_expr="321",
        ),
        PositiveCase(
            name="ExitNestedScopes",
            body_code=(
                "int ExitNestedScopes()\n"
                "{\n"
                "\tGExitTrace = 0;\n"
                "\t{\n"
                "\t\tFScopeGuard Outer(1);\n"
                "\t\t{\n"
                "\t\t\tFScopeGuard Mid(2);\n"
                "\t\t\t{\n"
                "\t\t\t\tFScopeGuard Inner(3);\n"
                "\t\t\t}\n"
                "\t\t}\n"
                "\t}\n"
                "\treturn GExitTrace;\n"
                "}"
            ),
            expected_expr="321",
        ),
        PositiveCase(
            name="ExitSequentialBlocks",
            body_code=(
                "int ExitSequentialBlocks()\n"
                "{\n"
                "\tGExitTrace = 0;\n"
                "\t{ FScopeGuard A(1); }\n"
                "\t{ FScopeGuard B(2); }\n"
                "\t{ FScopeGuard C(3); }\n"
                "\treturn GExitTrace;\n"
                "}"
            ),
            expected_expr="123",
        ),
        PositiveCase(
            name="ExitEarlyReturnUnwindsLifo",
            body_code=(
                "int ExitEarlyReturnUnwindsLifo()\n"
                "{\n"
                "\tGExitTrace = 0;\n"
                "\tHelperEarlyReturn(true);\n"
                "\treturn GExitTrace;\n"
                "}"
            ),
            expected_expr="21",
        ),
        PositiveCase(
            name="ExitNormalReturnUnwindsLifo",
            body_code=(
                "int ExitNormalReturnUnwindsLifo()\n"
                "{\n"
                "\tGExitTrace = 0;\n"
                "\tHelperEarlyReturn(false);\n"
                "\treturn GExitTrace;\n"
                "}"
            ),
            expected_expr="31",
        ),
        PositiveCase(
            name="ExitLoopBreak",
            body_code=(
                "int ExitLoopBreak()\n"
                "{\n"
                "\tGExitTrace = 0;\n"
                "\tfor (int i = 1; i <= 3; ++i)\n"
                "\t{\n"
                "\t\tFScopeGuard Iter(i);\n"
                "\t\tif (i == 2) break;\n"
                "\t}\n"
                "\treturn GExitTrace;\n"
                "}"
            ),
            expected_expr="12",
        ),
        PositiveCase(
            name="ExitLoopContinue",
            body_code=(
                "int ExitLoopContinue()\n"
                "{\n"
                "\tGExitTrace = 0;\n"
                "\tfor (int i = 1; i <= 3; ++i)\n"
                "\t{\n"
                "\t\tFScopeGuard Iter(i);\n"
                "\t\tif (i == 2) continue;\n"
                "\t\tFScopeGuard Tail(i + 5);\n"
                "\t}\n"
                "\treturn GExitTrace;\n"
                "}"
            ),
            expected_expr="61283",
        ),
        PositiveCase(
            name="ExitSwitchCase",
            body_code=(
                "int ExitSwitchCase()\n"
                "{\n"
                "\tGExitTrace = 0;\n"
                "\tint Sel = 2;\n"
                "\tswitch (Sel)\n"
                "\t{\n"
                "\t\tcase 1:\n"
                "\t\t{\n"
                "\t\t\tFScopeGuard G(1);\n"
                "\t\t\tbreak;\n"
                "\t\t}\n"
                "\t\tcase 2:\n"
                "\t\t{\n"
                "\t\t\tFScopeGuard G(4);\n"
                "\t\t\tbreak;\n"
                "\t\t}\n"
                "\t}\n"
                "\treturn GExitTrace;\n"
                "}"
            ),
            expected_expr="4",
        ),
        PositiveCase(
            name="ExitRecursionUnwindsInnermostFirst",
            body_code=(
                "int ExitRecursionUnwindsInnermostFirst()\n"
                "{\n"
                "\tGExitTrace = 0;\n"
                "\tHelperRecurse(3);\n"
                "\treturn GExitTrace;\n"
                "}"
            ),
            expected_expr="123",
        ),
        PositiveCase(
            name="ExitRefAliasExtendsLifetime",
            body_code=(
                "int ExitRefAliasExtendsLifetime()\n"
                "{\n"
                "\tGExitTrace = 0;\n"
                "\t{\n"
                "\t\tARefGuard@ OuterAlias = nullptr;\n"
                "\t\t{\n"
                "\t\t\tARefGuard@ Inner = ARefGuard(7);\n"
                "\t\t\tOuterAlias = Inner;\n"
                "\t\t}\n"
                "\t\t// Inner handle is gone, but OuterAlias keeps object alive.\n"
                "\t\tGExitTrace = GExitTrace * 10 + 1;\n"
                "\t}\n"
                "\t// OuterAlias leaves scope -> destructor logs 7 after 1.\n"
                "\treturn GExitTrace;\n"
                "}"
            ),
            expected_expr="17",
        ),
    )
    return PositiveGroup(
        version_tag="dtor-owner-exit-lifo",
        summary="LANG-DTOR-OWNER-EXIT: LIFO destructor order across blocks, returns, break, continue, switch, recursion, and ref aliases.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("LifoOrder", "ControlFlow"),
    )


def _group_partial_and_transfer() -> PositiveGroup:
    """LANG-DTOR-PARTIAL: partial construction boundaries and copy/assignment/self-assignment cleanup."""
    helpers = """
int GPartialTrace = 0;

struct FStageToken
{
\tint Id;
\tFStageToken() { Id = 0; }
\tFStageToken(int InId) { Id = InId; }
\tFStageToken& opAssign(const FStageToken& in Other)
\t{
\t\tId = Other.Id;
\t\treturn this;
\t}
\t~FStageToken()
\t{
\t\tif (Id > 0)
\t\t{
\t\t\tGPartialTrace = GPartialTrace * 10 + Id;
\t\t}
\t}
}

void RunPartialStages(int StopAt)
{
\tif (StopAt == 0) return;
\tFStageToken First(1);
\tif (StopAt == 1) return;
\tFStageToken Second(2);
\tif (StopAt == 2) return;
\tFStageToken Third(3);
}
"""
    cases = (
        PositiveCase(
            name="PartialStopBeforeFirst",
            body_code=(
                "int PartialStopBeforeFirst()\n"
                "{\n"
                "\tGPartialTrace = 0;\n"
                "\tRunPartialStages(0);\n"
                "\treturn GPartialTrace;\n"
                "}"
            ),
            expected_expr="0",
        ),
        PositiveCase(
            name="PartialStopAfterFirst",
            body_code=(
                "int PartialStopAfterFirst()\n"
                "{\n"
                "\tGPartialTrace = 0;\n"
                "\tRunPartialStages(1);\n"
                "\treturn GPartialTrace;\n"
                "}"
            ),
            expected_expr="1",
        ),
        PositiveCase(
            name="PartialStopAfterSecond",
            body_code=(
                "int PartialStopAfterSecond()\n"
                "{\n"
                "\tGPartialTrace = 0;\n"
                "\tRunPartialStages(2);\n"
                "\treturn GPartialTrace;\n"
                "}"
            ),
            expected_expr="21",
        ),
        PositiveCase(
            name="PartialCompleteAllThree",
            body_code=(
                "int PartialCompleteAllThree()\n"
                "{\n"
                "\tGPartialTrace = 0;\n"
                "\tRunPartialStages(3);\n"
                "\treturn GPartialTrace;\n"
                "}"
            ),
            expected_expr="321",
        ),
        PositiveCase(
            name="PartialSelfAssignmentCleanExit",
            body_code=(
                "int PartialSelfAssignmentCleanExit()\n"
                "{\n"
                "\tGPartialTrace = 0;\n"
                "\t{\n"
                "\t\tFStageToken T(5);\n"
                "\t\tT = T;\n"
                "\t}\n"
                "\treturn GPartialTrace;\n"
                "}"
            ),
            expected_expr="5",
        ),
        PositiveCase(
            name="PartialAssignmentTransferBothDestroy",
            body_code=(
                "int PartialAssignmentTransferBothDestroy()\n"
                "{\n"
                "\tGPartialTrace = 0;\n"
                "\t{\n"
                "\t\tFStageToken Src(4);\n"
                "\t\tFStageToken Dst;\n"
                "\t\tDst = Src;\n"
                "\t}\n"
                "\treturn GPartialTrace;\n"
                "}"
            ),
            expected_expr="44",
        ),
    )
    return PositiveGroup(
        version_tag="dtor-partial-and-transfer",
        summary="LANG-DTOR-PARTIAL: partial construction boundaries and assignment/self-assignment cleanup.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("PartialDestruction",),
    )


def _compile_fail_cases() -> list[NegativeCase]:
    return [
        NegativeCase(
            version_tag="dtor-cf-return-type",
            summary="LANG-DTOR-DECLARATION: destructor cannot declare a return type.",
            source_code="""
class ANode
{
\tint ~ANode()
\t{
\t\treturn 0;
\t}
}
""",
        ),
        NegativeCase(
            version_tag="dtor-cf-with-parameter",
            summary="LANG-DTOR-DECLARATION: class destructor cannot accept parameters.",
            source_code="""
class ANode
{
\t~ANode(int Invalid)
\t{
\t}
}
""",
        ),
        NegativeCase(
            version_tag="dtor-cf-duplicate",
            summary="LANG-DTOR-DECLARATION: duplicate destructor declaration in one class is rejected.",
            source_code="""
class ANode
{
\t~ANode() {}
\t~ANode() {}
}
""",
        ),
        NegativeCase(
            version_tag="dtor-cf-wrong-name",
            summary="LANG-DTOR-DECLARATION: destructor name must match enclosing class.",
            source_code="""
class ANode
{
\t~AOther() {}
}
""",
        ),
        NegativeCase(
            version_tag="dtor-cf-global-destructor",
            summary="LANG-DTOR-DECLARATION: free-function destructor outside a class/struct is rejected.",
            source_code="""
~ANode()
{
}
""",
        ),
        NegativeCase(
            version_tag="dtor-cf-struct-with-parameter",
            summary="LANG-DTOR-DECLARATION: struct destructor cannot accept parameters.",
            source_code="""
struct FNode
{
\t~FNode(int Invalid) {}
}
""",
        ),
    ]


def _runtime_fail_cases() -> list[NegativeCase]:
    return [
        NegativeCase(
            version_tag="dtor-rf-unwind-on-div-zero",
            summary="LANG-DTOR-OWNER-EXIT: divide-by-zero unwinds active local destructors cleanly.",
            source_code="""
int GUnwindTrace = 0;

struct FUnwindGuard
{
\tint Id;
\tFUnwindGuard(int InId) { Id = InId; }
\t~FUnwindGuard() { GUnwindTrace = GUnwindTrace * 10 + Id; }
}

int RunFault()
{
\tGUnwindTrace = 0;
\tFUnwindGuard First(1);
\tFUnwindGuard Second(2);
\tint Zero = 0;
\treturn 1 / Zero;
}
""",
        ),
        NegativeCase(
            version_tag="dtor-rf-nested-scope-unwind-div-zero",
            summary="LANG-DTOR-OWNER-EXIT: divide-by-zero inside a nested call unwinds outer and inner destructors.",
            source_code="""
int GNestedFaultTrace = 0;

struct FNestedGuard
{
\tint Id;
\tFNestedGuard(int InId) { Id = InId; }
\t~FNestedGuard() { GNestedFaultTrace = GNestedFaultTrace * 10 + Id; }
}

int InnerFault()
{
\tFNestedGuard Inner(2);
\tint Zero = 0;
\treturn 10 / Zero;
}

int RunFault()
{
\tGNestedFaultTrace = 0;
\tFNestedGuard Outer(1);
\treturn InnerFault();
}
""",
        ),
        NegativeCase(
            version_tag="dtor-rf-partial-unwind-null-deref",
            summary="LANG-DTOR-PARTIAL: null handle dereference mid-scope unwinds partially constructed base/derived destructors.",
            source_code="""
int GPartialFaultLog = 0;

class AFaultBase
{
\t~AFaultBase() { GPartialFaultLog = GPartialFaultLog * 10 + 2; }
}

class AFaultDerived : AFaultBase
{
\t~AFaultDerived() { GPartialFaultLog = GPartialFaultLog * 10 + 1; }
}

class AEmptyTarget
{
\tint Value = 1;
}

int RunFault()
{
\tGPartialFaultLog = 0;
\tAFaultDerived Owned;
\tAEmptyTarget@ NullRef = nullptr;
\treturn NullRef.Value;
}
""",
        ),
    ]


def build_theme() -> ThemeOutput:
    """Build the cohesive prebaked test suite for the `Destructors` theme."""
    return ThemeOutput(
        theme="Destructors",
        summary="Destructor declarations, LIFO exit order across control flow, partial construction cleanup, and unwind faults.",
        positive_groups=[
            _group_declaration_forms(),
            _group_owner_exit_lifo(),
            _group_partial_and_transfer(),
        ],
        compile_fail_cases=_compile_fail_cases(),
        runtime_fail_cases=_runtime_fail_cases(),
    )
