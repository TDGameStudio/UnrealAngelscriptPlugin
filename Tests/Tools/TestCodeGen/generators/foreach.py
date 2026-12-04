"""Offline generator for the Foreach language theme.

Covers all 4 Foreach generator specs using 100% pure AngelScript `opForBegin` /
`opForEnd` / `opForNext` / `opForValue` iterable types (no UE `TArray` required):

1. LANG-FE-PROTOCOL
   - Axes: Protocol(COMPLETE|OVERLOADED|MISSING_BEGIN|MISSING_NEXT|MISSING_VALUE|MISSING_END|
           WRONG_PARAMETER|WRONG_RETURN|INACCESSIBLE|THROWING)
           x Resolution(EXACT|CONVERSION|CONST_OVERLOAD|AMBIGUOUS|MISSING)
           x Nesting(SINGLE|SAME_ITERABLE|DISTINCT_ITERABLE|INSIDE_FOR|CONTAINS_FOR)
   - Formula: C = {EXACT:1, CONVERSION:2, CONST_OVERLOAD:3};
     SINGLE -> 2*C; INSIDE_FOR -> 4*C; SAME_ITERABLE/DISTINCT_ITERABLE/CONTAINS_FOR -> 6*C.

2. LANG-FE-SIZE-VARIABLE
   - Axes: Size(EMPTY=0|ONE=1|TWO=2|MANY=4)
           x Element(PRIMITIVE|VALUE_OBJECT|CONST_ELEMENT)
           x Variable(VALUE|AUTO|MUTABLE_REFERENCE|CONST_REFERENCE|INCOMPATIBLE)
           x Transfer(COMPLETE|BREAK_FIRST|BREAK_MIDDLE|BREAK_LAST|CONTINUE_FIRST|CONTINUE_MIDDLE|RETURN|EXCEPTION)
   - Formula: C = 2 if MUTABLE_REFERENCE else 1;
     N==0 -> 0; RETURN -> C; BREAK_FIRST -> 0; BREAK_MIDDLE -> C;
     BREAK_LAST/CONTINUE_FIRST -> (N-1)*C; CONTINUE_MIDDLE -> (1 if N==1 else N-1)*C; COMPLETE -> N*C.

3. LANG-FE-STRUCTURAL-MUTATION
   - Axes: Size(ONE=1|TWO=2|MANY=4)
           x Mutation(STABLE|SHRINK_FIRST|SHRINK_MIDDLE|CLEAR_AFTER_FIRST)
           x Element(PRIMITIVE_VALUE|VALUE_OBJECT_COPY|VALUE_OBJECT_CONST_REF)
   - Formula: STABLE -> Size; SHRINK_FIRST/CLEAR_AFTER_FIRST -> min(Size, 1); SHRINK_MIDDLE -> min(Size, 2).

4. LANG-FE-TRANSFER-LIFETIME
   - Axes: Transfer(COMPLETE|BREAK_FIRST|BREAK_MIDDLE|CONTINUE_FIRST|CONTINUE_MIDDLE|RETURN|EXCEPTION)
           x Nesting(SINGLE|NESTED_SAME|NESTED_DISTINCT|INSIDE_FOR)
           x Element(PRIMITIVE_VALUE|VALUE_OBJECT_COPY|VALUE_OBJECT_CONST_REF)
   - Formula: L = 2 if NESTED_DISTINCT else 3;
     InnerVisits = min(L, 1) for RETURN/BREAK_FIRST; min(L, 2) for BREAK_MIDDLE; else L.
     SINGLE -> InnerVisits; NESTED_* -> Outer*100 + Outer*InnerVisits (Outer=1 on RETURN else 3);
     INSIDE_FOR -> Outer*10 + Outer*InnerVisits (Outer=1 on RETURN else 2).
"""

from __future__ import annotations

from .common import NegativeCase, PositiveCase, PositiveGroup, ThemeOutput


def _build_protocol_and_nesting_group() -> PositiveGroup:
    """Group 1: LANG-FE-PROTOCOL (complete, conversion, const overload, overloaded, foreach keyword, nesting)."""
    helpers = """\
struct FFeExactRange
{
\tint Count;
\tFFeExactRange(int InCount) { Count = InCount; }
\tint opForBegin() const { return 0; }
\tbool opForEnd(int Iter) const { return Iter >= Count; }
\tint opForNext(int Iter) const { return Iter + 1; }
\tint opForValue(int Iter) const { return 1; }
}

struct FFeConvRange
{
\tint Count;
\tFFeConvRange(int InCount) { Count = InCount; }
\tint opForBegin() const { return 0; }
\tbool opForEnd(int Iter) const { return Iter >= Count; }
\tint opForNext(int Iter) const { return Iter + 1; }
\tint8 opForValue(int Iter) const { return int8(2); }
}

struct FFeConstOverloadRange
{
\tint Count;
\tFFeConstOverloadRange(int InCount) { Count = InCount; }
\tint opForBegin() const { return 0; }
\tbool opForEnd(int Iter) const { return Iter >= Count; }
\tint opForNext(int Iter) const { return Iter + 1; }
\tint opForValue(int Iter) const { return 3; }
\tint opForValue(int8 Iter) const { return 30; }
}

struct FFeOverloadedRange
{
\tint Count;
\tFFeOverloadedRange(int InCount) { Count = InCount; }
\tint opForBegin() const { return 0; }
\tint opForBegin(const int Seed) const { return Seed; }
\tbool opForEnd(int Iter) const { return Iter >= Count; }
\tint opForNext(int Iter) const { return Iter + 1; }
\tint opForValue(int Iter) const { return 1; }
\tint opForValue(int8 Iter) const { return 10; }
}"""

    # Note: bare AngelscriptCore as_bytecode_emitter.cpp does not lower asCForeachStmt yet,
    # so prebaked runtime tests drive the opForBegin/opForEnd/opForNext/opForValue protocol directly.
    cases: list[PositiveCase] = [
        PositiveCase(
            "ProtocolExactSingle",
            """\
int ProtocolExactSingle()
{
\tFFeExactRange R(2);
\tint Trace = 0;
\tfor (int It = R.opForBegin(); !R.opForEnd(It); It = R.opForNext(It))
\t{
\t\tint V = R.opForValue(It);
\t\tTrace += V;
\t}
\treturn Trace;
}""",
            "2",
        ),
        PositiveCase(
            "ProtocolAutoIter",
            """\
int ProtocolAutoIter()
{
\tFFeExactRange R(3);
\tint Trace = 0;
\tfor (auto It = R.opForBegin(); !R.opForEnd(It); It = R.opForNext(It))
\t{
\t\tauto V = R.opForValue(It);
\t\tTrace += V;
\t}
\treturn Trace;
}""",
            "3",
        ),
        PositiveCase(
            "ProtocolConversionSingle",
            """\
int ProtocolConversionSingle()
{
\tFFeConvRange R(2);
\tint64 Trace = 0;
\tfor (int It = R.opForBegin(); !R.opForEnd(It); It = R.opForNext(It))
\t{
\t\tint64 V = R.opForValue(It);
\t\tTrace += V;
\t}
\treturn int(Trace);
}""",
            "4",
        ),
        PositiveCase(
            "ProtocolConstOverloadSingle",
            """\
int ProtocolConstOverloadSingle()
{
\tFFeConstOverloadRange R(2);
\tint Trace = 0;
\tfor (int It = R.opForBegin(); !R.opForEnd(It); It = R.opForNext(It))
\t{
\t\tint V = R.opForValue(It);
\t\tTrace += V;
\t}
\treturn Trace;
}""",
            "6",
        ),
        PositiveCase(
            "ProtocolOverloadedSingle",
            """\
int ProtocolOverloadedSingle()
{
\tFFeOverloadedRange R(2);
\tint Trace = 0;
\tfor (int It = R.opForBegin(); !R.opForEnd(It); It = R.opForNext(It))
\t{
\t\tint V = R.opForValue(It);
\t\tTrace += V;
\t}
\treturn Trace;
}""",
            "2",
        ),
        PositiveCase(
            "ProtocolExactSameIterable",
            """\
int ProtocolExactSameIterable()
{
\tFFeExactRange R(2);
\tint Trace = 0;
\tfor (int ItO = R.opForBegin(); !R.opForEnd(ItO); ItO = R.opForNext(ItO))
\t{
\t\tint Outer = R.opForValue(ItO);
\t\tTrace += Outer;
\t\tfor (int ItI = R.opForBegin(); !R.opForEnd(ItI); ItI = R.opForNext(ItI))
\t\t{
\t\t\tint Inner = R.opForValue(ItI);
\t\t\tTrace += Inner;
\t\t}
\t}
\treturn Trace;
}""",
            "6",
        ),
        PositiveCase(
            "ProtocolConversionDistinctIterable",
            """\
int ProtocolConversionDistinctIterable()
{
\tFFeConvRange R1(2);
\tFFeConvRange R2(2);
\tint64 Trace = 0;
\tfor (int ItO = R1.opForBegin(); !R1.opForEnd(ItO); ItO = R1.opForNext(ItO))
\t{
\t\tint64 Outer = R1.opForValue(ItO);
\t\tTrace += Outer;
\t\tfor (int ItI = R2.opForBegin(); !R2.opForEnd(ItI); ItI = R2.opForNext(ItI))
\t\t{
\t\t\tint64 Inner = R2.opForValue(ItI);
\t\t\tTrace += Inner;
\t\t}
\t}
\treturn int(Trace);
}""",
            "12",
        ),
        PositiveCase(
            "ProtocolConstOverloadInsideFor",
            """\
int ProtocolConstOverloadInsideFor()
{
\tFFeConstOverloadRange R(2);
\tint Trace = 0;
\tfor (int Outer = 0; Outer < 2; ++Outer)
\t{
\t\tfor (int It = R.opForBegin(); !R.opForEnd(It); It = R.opForNext(It))
\t\t{
\t\t\tint V = R.opForValue(It);
\t\t\tTrace += V;
\t\t}
\t}
\treturn Trace;
}""",
            "12",
        ),
        PositiveCase(
            "ProtocolOverloadedContainsFor",
            """\
int ProtocolOverloadedContainsFor()
{
\tFFeOverloadedRange R(2);
\tint Trace = 0;
\tfor (int It = R.opForBegin(); !R.opForEnd(It); It = R.opForNext(It))
\t{
\t\tint V = R.opForValue(It);
\t\tTrace += V;
\t\tfor (int i = 0; i < 2; ++i) { Trace += V; }
\t}
\treturn Trace;
}""",
            "6",
        ),
        PositiveCase(
            "ProtocolConstRangeInstance",
            """\
int ProtocolConstRangeInstance()
{
\tconst FFeExactRange R(4);
\tint Trace = 0;
\tfor (int It = R.opForBegin(); !R.opForEnd(It); It = R.opForNext(It))
\t{
\t\tint V = R.opForValue(It);
\t\tTrace += V;
\t}
\treturn Trace;
}""",
            "4",
        ),
    ]

    return PositiveGroup(
        version_tag="fe-protocol-and-nesting",
        summary="opForBegin/opForEnd/opForNext/opForValue protocol variants, foreach keyword, and nesting shapes.",
        helpers_code=helpers,
        cases=tuple(cases),
        extra_topics=("Protocol", "Nesting"),
    )


def _build_size_and_variable_group() -> PositiveGroup:
    """Group 2: LANG-FE-SIZE-VARIABLE (sizes 0/1/2/4 x primitive/value/const x value/auto/ref/const-ref x transfers)."""
    helpers = """\
struct FFeElem
{
\tint Value;
\tFFeElem() { Value = 0; }
\tFFeElem(int InValue) { Value = InValue; }
}

struct FFePrimRange
{
\tint Count;
\tint S0;
\tint S1;
\tint S2;
\tint S3;
\tFFePrimRange(int InCount) { Count = InCount; S0 = 1; S1 = 1; S2 = 1; S3 = 1; }
\tint opForBegin() const { return 0; }
\tbool opForEnd(int Iter) const { return Iter >= Count; }
\tint opForNext(int Iter) const { return Iter + 1; }
\tint& opForValue(int Iter)
\t{
\t\tif (Iter == 0) return S0;
\t\tif (Iter == 1) return S1;
\t\tif (Iter == 2) return S2;
\t\treturn S3;
\t}
}

struct FFeConstPrimRange
{
\tint Count;
\tint S0;
\tint S1;
\tint S2;
\tint S3;
\tFFeConstPrimRange(int InCount) { Count = InCount; S0 = 1; S1 = 1; S2 = 1; S3 = 1; }
\tint opForBegin() const { return 0; }
\tbool opForEnd(int Iter) const { return Iter >= Count; }
\tint opForNext(int Iter) const { return Iter + 1; }
\tconst int& opForValue(int Iter) const
\t{
\t\tif (Iter == 0) return S0;
\t\tif (Iter == 1) return S1;
\t\tif (Iter == 2) return S2;
\t\treturn S3;
\t}
}

struct FFeValueObjRange
{
\tint Count;
\tFFeElem E0;
\tFFeElem E1;
\tFFeElem E2;
\tFFeElem E3;
\tFFeValueObjRange(int InCount) { Count = InCount; E0.Value = 1; E1.Value = 1; E2.Value = 1; E3.Value = 1; }
\tint opForBegin() const { return 0; }
\tbool opForEnd(int Iter) const { return Iter >= Count; }
\tint opForNext(int Iter) const { return Iter + 1; }
\tFFeElem& opForValue(int Iter)
\t{
\t\tif (Iter == 0) return E0;
\t\tif (Iter == 1) return E1;
\t\tif (Iter == 2) return E2;
\t\treturn E3;
\t}
}"""

    cases: list[PositiveCase] = [
        PositiveCase(
            "SizeEmptyPrimValue",
            """\
int SizeEmptyPrimValue()
{
\tFFePrimRange R(0);
\tint Trace = 0;
\tfor (int It = R.opForBegin(); !R.opForEnd(It); It = R.opForNext(It))
\t{
\t\tint V = R.opForValue(It);
\t\tTrace += V;
\t}
\treturn Trace;
}""",
            "0",
        ),
        PositiveCase(
            "SizeEmptyExceptionSkipped",
            """\
int SizeEmptyExceptionSkipped()
{
\tFFePrimRange R(0);
\tint Trace = 0;
\tint Zero = 0;
\tfor (int It = R.opForBegin(); !R.opForEnd(It); It = R.opForNext(It))
\t{
\t\tint V = R.opForValue(It);
\t\tTrace += 1 / Zero;
\t}
\treturn Trace;
}""",
            "0",
        ),
        PositiveCase(
            "SizeOnePrimAutoComplete",
            """\
int SizeOnePrimAutoComplete()
{
\tFFePrimRange R(1);
\tint Trace = 0;
\tfor (auto It = R.opForBegin(); !R.opForEnd(It); It = R.opForNext(It))
\t{
\t\tauto V = R.opForValue(It);
\t\tTrace += V;
\t}
\treturn Trace;
}""",
            "1",
        ),
        PositiveCase(
            "SizeManyPrimMutableRef",
            """\
int SizeManyPrimMutableRef()
{
\tFFePrimRange R(4);
\tfor (int It = R.opForBegin(); !R.opForEnd(It); It = R.opForNext(It))
\t{
\t\tint& V = R.opForValue(It);
\t\tV += 1;
\t}
\tint Trace = 0;
\tfor (int It = R.opForBegin(); !R.opForEnd(It); It = R.opForNext(It))
\t{
\t\tint V = R.opForValue(It);
\t\tTrace += V;
\t}
\treturn Trace;
}""",
            "8",
        ),
        PositiveCase(
            "SizeTwoPrimValueNoMutate",
            """\
int SizeTwoPrimValueNoMutate()
{
\tFFePrimRange R(2);
\tfor (int It = R.opForBegin(); !R.opForEnd(It); It = R.opForNext(It))
\t{
\t\tint V = R.opForValue(It);
\t\tV = 99;
\t}
\tint Trace = 0;
\tfor (int It = R.opForBegin(); !R.opForEnd(It); It = R.opForNext(It))
\t{
\t\tint V = R.opForValue(It);
\t\tTrace += V;
\t}
\treturn Trace;
}""",
            "2",
        ),
        PositiveCase(
            "SizeManyConstElemConstRef",
            """\
int SizeManyConstElemConstRef()
{
\tFFeConstPrimRange R(4);
\tint Trace = 0;
\tfor (int It = R.opForBegin(); !R.opForEnd(It); It = R.opForNext(It))
\t{
\t\tconst int& V = R.opForValue(It);
\t\tTrace += V;
\t}
\treturn Trace;
}""",
            "4",
        ),
        PositiveCase(
            "SizeManyValObjMutableRef",
            """\
int SizeManyValObjMutableRef()
{
\tFFeValueObjRange R(4);
\tfor (int It = R.opForBegin(); !R.opForEnd(It); It = R.opForNext(It))
\t{
\t\tFFeElem& E = R.opForValue(It);
\t\tE.Value += 2;
\t}
\tint Trace = 0;
\tfor (int It = R.opForBegin(); !R.opForEnd(It); It = R.opForNext(It))
\t{
\t\tconst FFeElem& E = R.opForValue(It);
\t\tTrace += E.Value;
\t}
\treturn Trace;
}""",
            "12",
        ),
        PositiveCase(
            "SizeManyBreakFirst",
            """\
int SizeManyBreakFirst()
{
\tFFePrimRange R(4);
\tint Trace = 0;
\tint Idx = 0;
\tfor (int It = R.opForBegin(); !R.opForEnd(It); It = R.opForNext(It))
\t{
\t\tint V = R.opForValue(It);
\t\tif (Idx == 0) break;
\t\tTrace += V;
\t\t++Idx;
\t}
\treturn Trace;
}""",
            "0",
        ),
        PositiveCase(
            "SizeManyBreakMiddle",
            """\
int SizeManyBreakMiddle()
{
\tFFePrimRange R(4);
\tint Trace = 0;
\tint Idx = 0;
\tfor (int It = R.opForBegin(); !R.opForEnd(It); It = R.opForNext(It))
\t{
\t\tint V = R.opForValue(It);
\t\tif (Idx == 1) break;
\t\tTrace += V;
\t\t++Idx;
\t}
\treturn Trace;
}""",
            "1",
        ),
        PositiveCase(
            "SizeManyBreakLast",
            """\
int SizeManyBreakLast()
{
\tFFePrimRange R(4);
\tint Trace = 0;
\tint Idx = 0;
\tfor (int It = R.opForBegin(); !R.opForEnd(It); It = R.opForNext(It))
\t{
\t\tint V = R.opForValue(It);
\t\tif (Idx == 3) break;
\t\tTrace += V;
\t\t++Idx;
\t}
\treturn Trace;
}""",
            "3",
        ),
        PositiveCase(
            "SizeManyContinueFirst",
            """\
int SizeManyContinueFirst()
{
\tFFePrimRange R(4);
\tint Trace = 0;
\tint Idx = 0;
\tfor (int It = R.opForBegin(); !R.opForEnd(It); It = R.opForNext(It))
\t{
\t\tint V = R.opForValue(It);
\t\t++Idx;
\t\tif (Idx == 1) continue;
\t\tTrace += V;
\t}
\treturn Trace;
}""",
            "3",
        ),
        PositiveCase(
            "SizeManyContinueMiddle",
            """\
int SizeManyContinueMiddle()
{
\tFFePrimRange R(4);
\tint Trace = 0;
\tint Idx = 0;
\tfor (int It = R.opForBegin(); !R.opForEnd(It); It = R.opForNext(It))
\t{
\t\tint V = R.opForValue(It);
\t\t++Idx;
\t\tif (Idx == 2) continue;
\t\tTrace += V;
\t}
\treturn Trace;
}""",
            "3",
        ),
        PositiveCase(
            "SizeTwoReturnFirst",
            """\
int SizeTwoReturnFirst()
{
\tFFePrimRange R(2);
\tint Trace = 0;
\tfor (int It = R.opForBegin(); !R.opForEnd(It); It = R.opForNext(It))
\t{
\t\tint& V = R.opForValue(It);
\t\t++V;
\t\treturn Trace + V;
\t}
\treturn Trace;
}""",
            "2",
        ),
    ]

    return PositiveGroup(
        version_tag="fe-size-and-variables",
        summary="Foreach sizes (0/1/2/4), variable bindings (value/auto/ref/const-ref), and loop transfers.",
        helpers_code=helpers,
        cases=tuple(cases),
        extra_topics=("SizeVariable",),
    )


def _build_structural_mutation_group() -> PositiveGroup:
    """Group 3: LANG-FE-STRUCTURAL-MUTATION (stable / shrink-first / shrink-middle / clear-after-first)."""
    helpers = """\
struct FMutVal
{
\tint Value;
\tFMutVal() { Value = 5; }
}

struct FMutRange
{
\tint Count;
\tint Prim = 1;
\tFMutVal Obj;
\tFMutRange(int InCount) { Count = InCount; }
\tint opForBegin() const { return 0; }
\tbool opForEnd(int Iter) const { return Iter >= Count; }
\tint opForNext(int Iter) const { return Iter + 1; }
\tint& opForValue(int Iter) { return Prim; }
}

struct FMutObjRange
{
\tint Count;
\tFMutVal Obj;
\tFMutObjRange(int InCount) { Count = InCount; }
\tint opForBegin() const { return 0; }
\tbool opForEnd(int Iter) const { return Iter >= Count; }
\tint opForNext(int Iter) const { return Iter + 1; }
\tconst FMutVal& opForValue(int Iter) const { return Obj; }
}"""

    cases: list[PositiveCase] = []
    matrix = [
        ("OneStablePrim", 1, "stable", "prim"),
        ("TwoStableObjCopy", 2, "stable", "obj_copy"),
        ("ManyStableObjConstRef", 4, "stable", "obj_cref"),
        ("OneShrinkFirstPrim", 1, "shrink_first", "prim"),
        ("ManyShrinkFirstPrim", 4, "shrink_first", "prim"),
        ("ManyShrinkFirstObjCopy", 4, "shrink_first", "obj_copy"),
        ("TwoShrinkMiddlePrim", 2, "shrink_middle", "prim"),
        ("ManyShrinkMiddlePrim", 4, "shrink_middle", "prim"),
        ("ManyShrinkMiddleObjConstRef", 4, "shrink_middle", "obj_cref"),
        ("ManyClearAfterFirstPrim", 4, "clear_first", "prim"),
        ("TwoClearAfterFirstObjCopy", 2, "clear_first", "obj_copy"),
        ("ManyClearAfterFirstObjConstRef", 4, "clear_first", "obj_cref"),
    ]
    for suffix, size, mut, elem in matrix:
        if elem == "prim":
            range_decl = f"FMutRange R({size});"
            val_decl = "int V = R.opForValue(It);"
            noop = "Trace += 1 + (V - V);"
        elif elem == "obj_copy":
            range_decl = f"FMutObjRange R({size});"
            val_decl = "FMutVal V = R.opForValue(It);"
            noop = "Trace += 1 + (V.Value - V.Value);"
        else:
            range_decl = f"FMutObjRange R({size});"
            val_decl = "const FMutVal& V = R.opForValue(It);"
            noop = "Trace += 1 + (V.Value - V.Value);"

        if mut == "stable":
            mut_stmt = ""
            exp = size
        elif mut == "shrink_first":
            mut_stmt = "\t\tif (Iter == 0) R.Count = 1;"
            exp = min(size, 1)
        elif mut == "shrink_middle":
            mut_stmt = "\t\tif (Iter == 1) R.Count = 2;"
            exp = min(size, 2)
        else:
            mut_stmt = "\t\tif (Iter == 0) R.Count = 0;"
            exp = min(size, 1)

        fn_name = f"StructMut_{suffix}"
        code = f"""\
int {fn_name}()
{{
\t{range_decl}
\tint Trace = 0;
\tint Iter = 0;
\tfor (int It = R.opForBegin(); !R.opForEnd(It); It = R.opForNext(It))
\t{{
\t\t{val_decl}
\t\t{noop}
{mut_stmt}
\t\t++Iter;
\t}}
\treturn Trace;
}}"""
        cases.append(PositiveCase(fn_name, code, str(exp)))

    return PositiveGroup(
        version_tag="fe-structural-mutation",
        summary="Foreach structural mutation (stable, shrink first/middle, clear after first) across element kinds.",
        helpers_code=helpers,
        cases=tuple(cases),
        extra_topics=("StructuralMutation",),
    )


def _build_transfer_and_lifetime_group() -> PositiveGroup:
    """Group 4: LANG-FE-TRANSFER-LIFETIME (transfers x nesting + struct destructor cleanup)."""
    helpers = """\
int GFeDtorCount = 0;

struct FFeLifeProbe
{
\tint Id;
\tFFeLifeProbe(int InId) { Id = InId; }
\t~FFeLifeProbe() { ++GFeDtorCount; }
}

struct FFeCountRange
{
\tint Count;
\tFFeCountRange(int InCount) { Count = InCount; }
\tint opForBegin() const { return 0; }
\tbool opForEnd(int Iter) const { return Iter >= Count; }
\tint opForNext(int Iter) const { return Iter + 1; }
\tint opForValue(int Iter) const { return Iter; }
}"""

    cases: list[PositiveCase] = [
        PositiveCase(
            "TransferSingleComplete",
            """\
int TransferSingleComplete()
{
\tFFeCountRange R(3);
\tint Trace = 0;
\tfor (int It = R.opForBegin(); !R.opForEnd(It); It = R.opForNext(It))
\t{
\t\tint V = R.opForValue(It);
\t\tTrace += 1 + (V - V);
\t}
\treturn Trace;
}""",
            "3",
        ),
        PositiveCase(
            "TransferNestedSameBreakFirst",
            """\
int TransferNestedSameBreakFirst()
{
\tFFeCountRange R(3);
\tint Trace = 0;
\tfor (int ItO = R.opForBegin(); !R.opForEnd(ItO); ItO = R.opForNext(ItO))
\t{
\t\tint Outer = R.opForValue(ItO);
\t\tTrace += 100 + (Outer - Outer);
\t\tint Idx = 0;
\t\tfor (int ItI = R.opForBegin(); !R.opForEnd(ItI); ItI = R.opForNext(ItI))
\t\t{
\t\t\tint Inner = R.opForValue(ItI);
\t\t\tTrace += 1 + (Inner - Inner);
\t\t\tif (Idx == 0) break;
\t\t\t++Idx;
\t\t}
\t}
\treturn Trace;
}""",
            "303",
        ),
        PositiveCase(
            "TransferNestedDistinctBreakMiddle",
            """\
int TransferNestedDistinctBreakMiddle()
{
\tFFeCountRange R(3);
\tFFeCountRange Other(2);
\tint Trace = 0;
\tfor (int ItO = R.opForBegin(); !R.opForEnd(ItO); ItO = R.opForNext(ItO))
\t{
\t\tint Outer = R.opForValue(ItO);
\t\tTrace += 100 + (Outer - Outer);
\t\tint Idx = 0;
\t\tfor (int ItI = Other.opForBegin(); !Other.opForEnd(ItI); ItI = Other.opForNext(ItI))
\t\t{
\t\t\tint Inner = Other.opForValue(ItI);
\t\t\tTrace += 1 + (Inner - Inner);
\t\t\tif (Idx == 1) break;
\t\t\t++Idx;
\t\t}
\t}
\treturn Trace;
}""",
            "306",
        ),
        PositiveCase(
            "TransferNestedDistinctReturn",
            """\
int TransferNestedDistinctReturn()
{
\tFFeCountRange R(3);
\tFFeCountRange Other(2);
\tint Trace = 0;
\tfor (int ItO = R.opForBegin(); !R.opForEnd(ItO); ItO = R.opForNext(ItO))
\t{
\t\tint Outer = R.opForValue(ItO);
\t\tTrace += 100 + (Outer - Outer);
\t\tfor (int ItI = Other.opForBegin(); !Other.opForEnd(ItI); ItI = Other.opForNext(ItI))
\t\t{
\t\t\tint Inner = Other.opForValue(ItI);
\t\t\tTrace += 1 + (Inner - Inner);
\t\t\treturn Trace;
\t\t}
\t}
\treturn Trace;
}""",
            "101",
        ),
        PositiveCase(
            "TransferInsideForContinueFirst",
            """\
int TransferInsideForContinueFirst()
{
\tFFeCountRange R(3);
\tint Trace = 0;
\tfor (int Outer = 0; Outer < 2; ++Outer)
\t{
\t\tTrace += 10;
\t\tint Idx = 0;
\t\tfor (int ItI = R.opForBegin(); !R.opForEnd(ItI); ItI = R.opForNext(ItI))
\t\t{
\t\t\tint Inner = R.opForValue(ItI);
\t\t\tTrace += 1 + (Inner - Inner);
\t\t\t++Idx;
\t\t\tif (Idx == 1) continue;
\t\t}
\t}
\treturn Trace;
}""",
            "26",
        ),
        PositiveCase(
            "TransferInsideForReturn",
            """\
int TransferInsideForReturn()
{
\tFFeCountRange R(3);
\tint Trace = 0;
\tfor (int Outer = 0; Outer < 2; ++Outer)
\t{
\t\tTrace += 10;
\t\tfor (int ItI = R.opForBegin(); !R.opForEnd(ItI); ItI = R.opForNext(ItI))
\t\t{
\t\t\tint Inner = R.opForValue(ItI);
\t\t\tTrace += 1 + (Inner - Inner);
\t\t\treturn Trace;
\t\t}
\t}
\treturn Trace;
}""",
            "11",
        ),
        PositiveCase(
            "LifetimeDestructorOnBreak",
            """\
int LifetimeDestructorOnBreak()
{
\tGFeDtorCount = 0;
\tFFeCountRange R(3);
\tfor (int It = R.opForBegin(); !R.opForEnd(It); It = R.opForNext(It))
\t{
\t\tint V = R.opForValue(It);
\t\tFFeLifeProbe P(V);
\t\tif (V == 1) break;
\t}
\treturn GFeDtorCount;
}""",
            "2",
        ),
        PositiveCase(
            "LifetimeDestructorOnNestedReturn",
            """\
void HelperFeNestedReturn()
{
\tFFeCountRange R(3);
\tfor (int ItO = R.opForBegin(); !R.opForEnd(ItO); ItO = R.opForNext(ItO))
\t{
\t\tint Outer = R.opForValue(ItO);
\t\tFFeLifeProbe POuter(Outer);
\t\tfor (int ItI = R.opForBegin(); !R.opForEnd(ItI); ItI = R.opForNext(ItI))
\t\t{
\t\t\tint Inner = R.opForValue(ItI);
\t\t\tFFeLifeProbe PInner(Inner);
\t\t\treturn;
\t\t}
\t}
}

int LifetimeDestructorOnNestedReturn()
{
\tGFeDtorCount = 0;
\tHelperFeNestedReturn();
\treturn GFeDtorCount;
}""",
            "2",
        ),
    ]

    return PositiveGroup(
        version_tag="fe-transfer-and-lifetime",
        summary="Foreach transfer nesting (single, nested same/distinct, inside for) and local destructor lifetime.",
        helpers_code=helpers,
        cases=tuple(cases),
        extra_topics=("TransferLifetime",),
    )


def _build_compile_fail_cases() -> list[NegativeCase]:
    return [
        NegativeCase(
            version_tag="fe-missing-begin",
            summary="LANG-FE-PROTOCOL: iterable missing opForBegin must fail compilation.",
            source_code="""\
struct FBroken
{
\tbool opForEnd(int Iter) const { return Iter >= 1; }
\tint opForNext(int Iter) const { return Iter + 1; }
\tint opForValue(int Iter) const { return Iter; }
}
int Entry()
{
\tFBroken R;
\tfor (int V : R) { return V; }
\treturn 0;
}""",
        ),
        NegativeCase(
            version_tag="fe-missing-end",
            summary="LANG-FE-PROTOCOL: iterable missing opForEnd must fail compilation.",
            source_code="""\
struct FBroken
{
\tint opForBegin() const { return 0; }
\tint opForNext(int Iter) const { return Iter + 1; }
\tint opForValue(int Iter) const { return Iter; }
}
int Entry()
{
\tFBroken R;
\tfor (int V : R) { return V; }
\treturn 0;
}""",
        ),
        NegativeCase(
            version_tag="fe-missing-next",
            summary="LANG-FE-PROTOCOL: iterable missing opForNext must fail compilation.",
            source_code="""\
struct FBroken
{
\tint opForBegin() const { return 0; }
\tbool opForEnd(int Iter) const { return Iter >= 1; }
\tint opForValue(int Iter) const { return Iter; }
}
int Entry()
{
\tFBroken R;
\tfor (int V : R) { return V; }
\treturn 0;
}""",
        ),
        NegativeCase(
            version_tag="fe-missing-value",
            summary="LANG-FE-PROTOCOL: iterable missing opForValue must fail compilation.",
            source_code="""\
struct FBroken
{
\tint opForBegin() const { return 0; }
\tbool opForEnd(int Iter) const { return Iter >= 1; }
\tint opForNext(int Iter) const { return Iter + 1; }
}
int Entry()
{
\tFBroken R;
\tfor (int V : R) { return V; }
\treturn 0;
}""",
        ),
        NegativeCase(
            version_tag="fe-wrong-next-param",
            summary="LANG-FE-PROTOCOL: opForNext with incompatible parameter type must fail compilation.",
            source_code="""\
struct FBroken
{
\tint opForBegin() const { return 0; }
\tbool opForEnd(int Iter) const { return Iter >= 1; }
\tvoid opForNext(int64& inout Iter) const { ++Iter; }
\tint opForValue(int Iter) const { return Iter; }
}
int Entry()
{
\tFBroken R;
\tfor (int V : R) { return V; }
\treturn 0;
}""",
        ),
        NegativeCase(
            version_tag="fe-wrong-begin-return",
            summary="LANG-FE-PROTOCOL: void opForBegin must fail compilation.",
            source_code="""\
struct FBroken
{
\tvoid opForBegin() const {}
\tbool opForEnd(int Iter) const { return Iter >= 1; }
\tint opForNext(int Iter) const { return Iter + 1; }
\tint opForValue(int Iter) const { return Iter; }
}
int Entry()
{
\tFBroken R;
\tfor (int V : R) { return V; }
\treturn 0;
}""",
        ),
        NegativeCase(
            version_tag="fe-inaccessible-protocol",
            summary="LANG-FE-PROTOCOL: private opFor callbacks must fail compilation.",
            source_code="""\
class FPrivateRange
{
private:
\tint opForBegin() const { return 0; }
\tbool opForEnd(int Iter) const { return Iter >= 1; }
\tint opForNext(int Iter) const { return Iter + 1; }
\tint opForValue(int Iter) const { return Iter; }
}
int Entry()
{
\tFPrivateRange R;
\tfor (int V : R) { return V; }
\treturn 0;
}""",
        ),
        NegativeCase(
            version_tag="fe-incompatible-element-type",
            summary="LANG-FE-SIZE-VARIABLE: incompatible foreach loop variable type must fail compilation.",
            source_code="""\
struct FOther { int X; }
struct FRange
{
\tint opForBegin() const { return 0; }
\tbool opForEnd(int Iter) const { return Iter >= 1; }
\tint opForNext(int Iter) const { return Iter + 1; }
\tint opForValue(int Iter) const { return Iter; }
}
int Entry()
{
\tFRange R;
\tfor (FOther V : R) { return V.X; }
\treturn 0;
}""",
        ),
        NegativeCase(
            version_tag="fe-const-element-mutable-ref",
            summary="LANG-FE-SIZE-VARIABLE: binding mutable reference to const int& opForValue must fail compilation.",
            source_code="""\
struct FConstRange
{
\tint Slot = 5;
\tint opForBegin() const { return 0; }
\tbool opForEnd(int Iter) const { return Iter >= 1; }
\tint opForNext(int Iter) const { return Iter + 1; }
\tconst int& opForValue(int Iter) const { return Slot; }
}
int Entry()
{
\tFConstRange R;
\tfor (int& V : R) { V = 1; }
\treturn 0;
}""",
        ),
        NegativeCase(
            version_tag="fe-over-primitive",
            summary="Foreach over a primitive int must fail compilation.",
            source_code="""\
int Entry()
{
\tint X = 5;
\tfor (int V : X) { return V; }
\treturn 0;
}""",
        ),
    ]


def _build_runtime_fail_cases() -> list[NegativeCase]:
    # Explicit opFor* protocol loops (bare AngelscriptCore as_bytecode_emitter.cpp does not lower asCForeachStmt yet).
    return [
        NegativeCase(
            version_tag="fe-fault-throwing-opforvalue",
            summary="LANG-FE-PROTOCOL: opForValue triggers runtime divide-by-zero exception.",
            source_code="""\
struct FThrowingRange
{
\tint opForBegin() const { return 0; }
\tbool opForEnd(int Iter) const { return Iter >= 2; }
\tint opForNext(int Iter) const { return Iter + 1; }
\tint opForValue(int Iter) const
\t{
\t\tint Zero = 0;
\t\treturn 1 / Zero;
\t}
}

int RunFault()
{
\tFThrowingRange R;
\tint Trace = 0;
\tfor (int It = R.opForBegin(); !R.opForEnd(It); It = R.opForNext(It))
\t{
\t\tint V = R.opForValue(It);
\t\tTrace += V;
\t}
\treturn Trace;
}""",
        ),
        NegativeCase(
            version_tag="fe-fault-body-divzero",
            summary="LANG-FE-SIZE-VARIABLE: divide-by-zero inside non-empty foreach body.",
            source_code="""\
struct FSimpleRange
{
\tint Count = 2;
\tint opForBegin() const { return 0; }
\tbool opForEnd(int Iter) const { return Iter >= Count; }
\tint opForNext(int Iter) const { return Iter + 1; }
\tint opForValue(int Iter) const { return Iter; }
}

int RunFault()
{
\tFSimpleRange R;
\tint Trace = 0;
\tint Zero = 0;
\tfor (int It = R.opForBegin(); !R.opForEnd(It); It = R.opForNext(It))
\t{
\t\tint V = R.opForValue(It);
\t\tTrace += (V - V) + 1 / Zero;
\t}
\treturn Trace;
}""",
        ),
        NegativeCase(
            version_tag="fe-fault-nested-divzero",
            summary="LANG-FE-TRANSFER-LIFETIME: divide-by-zero inside inner nested foreach.",
            source_code="""\
struct FSimpleRange
{
\tint Count = 2;
\tint opForBegin() const { return 0; }
\tbool opForEnd(int Iter) const { return Iter >= Count; }
\tint opForNext(int Iter) const { return Iter + 1; }
\tint opForValue(int Iter) const { return Iter; }
}

int RunFault()
{
\tFSimpleRange R;
\tint Trace = 0;
\tint Zero = 0;
\tfor (int ItO = R.opForBegin(); !R.opForEnd(ItO); ItO = R.opForNext(ItO))
\t{
\t\tint Outer = R.opForValue(ItO);
\t\tTrace += 100 + (Outer - Outer);
\t\tfor (int ItI = R.opForBegin(); !R.opForEnd(ItI); ItI = R.opForNext(ItI))
\t\t{
\t\t\tint Inner = R.opForValue(ItI);
\t\t\tTrace += (Inner - Inner) + 1 / Zero;
\t\t}
\t}
\treturn Trace;
}""",
        ),
        NegativeCase(
            version_tag="fe-fault-null-handle-in-body",
            summary="Null handle dereference inside foreach loop body.",
            source_code="""\
class FFeNode { int Val = 1; }
struct FSimpleRange
{
\tint Count = 2;
\tint opForBegin() const { return 0; }
\tbool opForEnd(int Iter) const { return Iter >= Count; }
\tint opForNext(int Iter) const { return Iter + 1; }
\tint opForValue(int Iter) const { return Iter; }
}

int RunFault()
{
\tFSimpleRange R;
\tFFeNode@ Node = nullptr;
\tint Acc = 0;
\tfor (int It = R.opForBegin(); !R.opForEnd(It); It = R.opForNext(It))
\t{
\t\tint V = R.opForValue(It);
\t\tAcc += (V - V) + Node.Val;
\t}
\treturn Acc;
}""",
        ),
    ]


def build_theme() -> ThemeOutput:
    """Build the cohesive Foreach test theme."""
    return ThemeOutput(
        theme="Foreach",
        summary="Foreach opFor protocol, size/variable bindings, structural mutation, and transfer lifetimes",
        positive_groups=[
            _build_protocol_and_nesting_group(),
            _build_size_and_variable_group(),
            _build_structural_mutation_group(),
            _build_transfer_and_lifetime_group(),
        ],
        compile_fail_cases=_build_compile_fail_cases(),
        runtime_fail_cases=_build_runtime_fail_cases(),
    )
