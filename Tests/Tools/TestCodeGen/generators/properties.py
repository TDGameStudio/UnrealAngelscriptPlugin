"""Procedural AngelScript test generator for Theme: Properties.

Covers the 9 `prop/` rule specifications under `Tests/TestCode/Generators/prop/`:
- LANG-PROP-FORK-SEMANTICS: Documents this AngelScript fork's removal of the `property` decorator,
  virtual `get`/`set` blocks, and automatic `Obj.Value` -> `get_Value()`/`set_Value()` dispatch;
  direct `get_Value()`/`set_Value()` method calls succeed while removed virtual-property syntax fails compilation.
- LANG-PROP-ACCESSOR: Getter/setter method access on mutable & const receivers, compound updates,
  and throwing accessors (divide-by-zero runtime fault).
- LANG-PROP-INDEXED: Script-defined `opIndex(int)` (both `int& opIndex(int)` for read/write/compound
  and `int opIndex(int) const` for const receivers) plus typed index overloads (`int`, `bool`, `enum`).
- LANG-PROP-VALUE-OP: Operation(DEFAULT_READ|WRITE|COMPOUND_WRITE|COPY|REFERENCE_MUTATION)
  x Receiver(MUTABLE|CONST|BASE_VIEW|DERIVED_VIEW) across primitives, enums, typedefs, and structs.
- LANG-PROP-COPY-INDEPENDENCE: Mutation(SOURCE_AFTER_TRANSFER|TARGET_AFTER_TRANSFER|NESTED_MEMBER)
  x Transfer(COPY_CONSTRUCT|ASSIGN|SELF_ASSIGN) across value structs (independent) vs class handles (aliased).
- LANG-PROP-INIT-ORDER: Observation(BASE_ENTRY|BASE_EXIT|DERIVED_ENTRY|DERIVED_EXIT)
  x Position x Source(DEFAULT_VALUE|DECLARATION_INITIALIZER|OWNER_LITERAL_ASSIGNMENT|DERIVED_REASSIGNMENT).
- LANG-PROP-VISIBILITY: AccessPath(10) x Operation(READ|WRITE) x Visibility(DEFAULT|PRIVATE|PROTECTED) = 60 cells.
- LANG-PROP-REBUILD & LANG-PROP-FAILURE: Compile-fail (removed `property` decorator, removed virtual property,
  private/protected external access, derived access to base private, const field write, compound write on const)
  and runtime-fail (null object field read/write, throwing getter divide-by-zero).

All emitted snippets are 100% pure bare-VM AngelScript (no UE types, no string, no print, no import).
"""

from __future__ import annotations

from .common import NegativeCase, PositiveCase, PositiveGroup, ThemeOutput


def _build_accessor_and_indexed_group() -> PositiveGroup:
    """Direct `get_X`/`set_X` accessor methods and `opIndex` indexed properties.

    Axes (LANG-PROP-FORK-SEMANTICS, LANG-PROP-ACCESSOR, LANG-PROP-INDEXED):
      - Direct accessor methods (`get_Value() const`, `set_Value(int)`) on mutable & const receivers.
      - Indexed access via `int& opIndex(int)` and `int opIndex(int) const` (read, write, compound `+=`, `++`).
      - Enum & bool index overloads on `opIndex`.
    """
    helpers = """\
enum ESlotIndex
{
	SlotFirst = 0,
	SlotSecond = 1,
	SlotThird = 2
}

class CAccessorCarrier
{
	private int Backing = 31;

	CAccessorCarrier() {}
	CAccessorCarrier(int InVal) { Backing = InVal; }

	int get_Value() const { return Backing; }
	void set_Value(int InVal) { Backing = InVal; }
	void add_Value(int Delta) { Backing += Delta; }
}

struct SIndexedTriplet
{
	int A = 10;
	int B = 20;
	int C = 30;

	int& opIndex(int Idx)
	{
		if (Idx == 0) return A;
		if (Idx == 1) return B;
		return C;
	}

	int opIndex(int Idx) const
	{
		if (Idx == 0) return A;
		if (Idx == 1) return B;
		return C;
	}

	int opIndex(bool PickHigh) const
	{
		return PickHigh ? C : A;
	}
}

struct SEnumIndexed
{
	int A = 10;
	int B = 20;
	int C = 30;

	int opIndex(ESlotIndex Slot) const
	{
		if (Slot == ESlotIndex::SlotFirst) return A + 100;
		if (Slot == ESlotIndex::SlotSecond) return B + 100;
		return C + 100;
	}
}
"""

    cases = (
        PositiveCase(
            name="PropDirectGetterMutableAndConst",
            body_code="""\
int PropDirectGetterMutableAndConst()
{
	CAccessorCarrier Mut(31);
	const CAccessorCarrier Ro(41);
	return Mut.get_Value() * 100 + Ro.get_Value();
}""",
            expected_expr="3141",
        ),
        PositiveCase(
            name="PropDirectSetterAndCompound",
            body_code="""\
int PropDirectSetterAndCompound()
{
	CAccessorCarrier C(10);
	C.set_Value(73);
	C.add_Value(5);
	return C.get_Value();
}""",
            expected_expr="78",
        ),
        PositiveCase(
            name="PropIndexedReadMutable",
            body_code="""\
int PropIndexedReadMutable()
{
	SIndexedTriplet T;
	return T[0] + T[1] + T[2];
}""",
            expected_expr="60",
        ),
        PositiveCase(
            name="PropIndexedReadConst",
            body_code="""\
int PropIndexedReadConst()
{
	const SIndexedTriplet T;
	return T[0] * 100 + T[2];
}""",
            expected_expr="1030",
        ),
        PositiveCase(
            name="PropIndexedWriteAndReread",
            body_code="""\
int PropIndexedWriteAndReread()
{
	SIndexedTriplet T;
	T[1] = 73;
	return T[0] * 100 + T[1];
}""",
            expected_expr="1073",
        ),
        PositiveCase(
            name="PropIndexedCompoundAddAndIncrement",
            body_code="""\
int PropIndexedCompoundAddAndIncrement()
{
	SIndexedTriplet T;
	T[0] += 5;
	++T[2];
	return T[0] * 100 + T[2];
}""",
            expected_expr="1531",
        ),
        PositiveCase(
            name="PropIndexedEnumOverload",
            body_code="""\
int PropIndexedEnumOverload()
{
	const SEnumIndexed T;
	return T[ESlotIndex::SlotSecond];
}""",
            expected_expr="120",
        ),
        PositiveCase(
            name="PropIndexedBoolOverload",
            body_code="""\
int PropIndexedBoolOverload()
{
	const SIndexedTriplet T;
	return T[false] * 100 + T[true];
}""",
            expected_expr="1030",
        ),
    )

    return PositiveGroup(
        version_tag="prop-accessor-and-indexed",
        summary="Direct get_X/set_X accessor methods and opIndex indexed property read/write/compound/overloads.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("Accessor", "IndexedProperty"),
    )


def _build_value_ops_and_copy_group() -> PositiveGroup:
    """Stored property value operations (`+=`, `++`, `&inout`) and value-vs-handle copy independence.

    Axes (LANG-PROP-VALUE-OP, LANG-PROP-COPY-INDEPENDENCE):
      - Stored field default read, write, compound write, increment, reference mutation.
      - Mutable/const/base/derived views.
      - Struct copy-construct, assign, self-assign, nested struct member independence vs class handle aliasing.
    """
    helpers = """\
struct SNestedPayload
{
	int Stored = 11;
}

struct SValueRecord
{
	int Counter = 11;
	SNestedPayload Nested;
}

class CPropBase
{
	int Stored = 11;
	int Marker = 11;
}

class CPropDerived : CPropBase
{
	int Extra = 22;

	CPropDerived()
	{
		Marker = 22;
	}
}

void MutateFieldByRef(int&inout Target)
{
	Target += 18;
}
"""

    cases = (
        PositiveCase(
            name="PropValueDefaultReadAndWrite",
            body_code="""\
int PropValueDefaultReadAndWrite()
{
	SValueRecord R;
	int Before = R.Counter;
	R.Counter = 29;
	return Before * 100 + R.Counter;
}""",
            expected_expr="1129",
        ),
        PositiveCase(
            name="PropValueCompoundOpsAndIncrement",
            body_code="""\
int PropValueCompoundOpsAndIncrement()
{
	SValueRecord R;
	R.Counter += 9;
	R.Counter *= 2;
	++R.Counter;
	R.Counter--;
	return R.Counter;
}""",
            expected_expr="40",
        ),
        PositiveCase(
            name="PropValueReferenceMutation",
            body_code="""\
int PropValueReferenceMutation()
{
	SValueRecord R;
	MutateFieldByRef(R.Counter);
	return R.Counter;
}""",
            expected_expr="29",
        ),
        PositiveCase(
            name="PropValueBaseAndDerivedView",
            body_code="""\
int PropValueBaseAndDerivedView()
{
	CPropDerived@ Der = CPropDerived();
	CPropBase@ BaseView = Der;
	BaseView.Stored += 18;
	return Der.Stored * 100 + BaseView.Marker;
}""",
            expected_expr="2922",
        ),
        PositiveCase(
            name="PropCopyIndependenceSourceAfterCopyCtor",
            body_code="""\
int PropCopyIndependenceSourceAfterCopyCtor()
{
	SValueRecord Src;
	Src.Counter = 11;
	SValueRecord Dst = Src;
	Src.Counter = 37;
	return Src.Counter * 1000 + Dst.Counter;
}""",
            expected_expr="37011",
        ),
        PositiveCase(
            name="PropCopyIndependenceTargetAfterAssign",
            body_code="""\
int PropCopyIndependenceTargetAfterAssign()
{
	SValueRecord Src;
	Src.Counter = 11;
	SValueRecord Dst;
	Dst = Src;
	Dst.Counter = 37;
	return Src.Counter * 1000 + Dst.Counter;
}""",
            expected_expr="11037",
        ),
        PositiveCase(
            name="PropCopyIndependenceNestedStructMember",
            body_code="""\
int PropCopyIndependenceNestedStructMember()
{
	SValueRecord Src;
	Src.Nested.Stored = 11;
	SValueRecord Dst = Src;
	Src.Nested.Stored = 37;
	return Src.Nested.Stored * 1000 + Dst.Nested.Stored;
}""",
            expected_expr="37011",
        ),
        PositiveCase(
            name="PropCopySelfAssignPreservesValue",
            body_code="""\
int PropCopySelfAssignPreservesValue()
{
	SValueRecord R;
	R.Counter = 25;
	R = R;
	return R.Counter;
}""",
            expected_expr="25",
        ),
        PositiveCase(
            name="PropHandleReferenceSharesIdentity",
            body_code="""\
int PropHandleReferenceSharesIdentity()
{
	CPropBase@ Src = CPropBase();
	CPropBase@ Dst = Src;
	Src.Stored = 37;
	return Src.Stored * 1000 + Dst.Stored;
}""",
            expected_expr="37037",
        ),
        PositiveCase(
            name="PropConstStructFieldCopyRead",
            body_code="""\
int PropConstStructFieldCopyRead()
{
	const SValueRecord Ro;
	int Copy = Ro.Counter;
	Copy += 26;
	return Ro.Counter * 100 + Copy;
}""",
            expected_expr="1137",
        ),
    )

    return PositiveGroup(
        version_tag="prop-value-ops-and-copy",
        summary="Stored property value ops (+=, ++, &inout) and value-struct vs handle copy independence.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("PropertyValueOp", "CopyIndependence"),
    )


def _build_init_order_group() -> PositiveGroup:
    """Field initialization order across default values, declaration initializers, and base/derived ctors.

    Axes (LANG-PROP-INIT-ORDER):
      - Sources: DEFAULT_VALUE, DECLARATION_INITIALIZER, OWNER_LITERAL_ASSIGNMENT, DERIVED_REASSIGNMENT.
      - Checkpoints: base ctor entry/exit, derived ctor entry/exit.
    """
    helpers = """\
struct SStructInitOrder
{
	int Defaulted;
	int DeclInit = 7;
	int CtorAssigned = 1;

	SStructInitOrder()
	{
		CtorAssigned = DeclInit + 10;
	}
}

class CInitBase
{
	int BaseDefault;
	int BaseDecl = 12;
	int BaseCtorSeenDecl = 0;

	CInitBase()
	{
		BaseCtorSeenDecl = BaseDecl;
		BaseDecl = 20;
	}
}

class CInitDerived : CInitBase
{
	int DerivedDefault;
	int DerivedDecl = 30;
	int DerivedSeenBase = 0;

	CInitDerived()
	{
		DerivedSeenBase = BaseDecl;
		BaseDecl = 40;
		DerivedDecl = 50;
	}
}

class CInitParamCtor : CInitBase
{
	int Custom = 9;

	CInitParamCtor(int Seed)
	{
		Custom = BaseDecl + Seed;
	}
}
"""

    cases = (
        PositiveCase(
            name="InitOrderStructDefaultZero",
            body_code="""\
int InitOrderStructDefaultZero()
{
	SStructInitOrder S;
	return S.Defaulted;
}""",
            expected_expr="0",
        ),
        PositiveCase(
            name="InitOrderStructDeclRunsBeforeCtor",
            body_code="""\
int InitOrderStructDeclRunsBeforeCtor()
{
	SStructInitOrder S;
	return S.DeclInit * 100 + S.CtorAssigned;
}""",
            expected_expr="717",
        ),
        PositiveCase(
            name="InitOrderBaseDeclRunsBeforeBaseCtor",
            body_code="""\
int InitOrderBaseDeclRunsBeforeBaseCtor()
{
	CInitBase B;
	return B.BaseCtorSeenDecl * 100 + B.BaseDecl;
}""",
            expected_expr="1220",
        ),
        PositiveCase(
            name="InitOrderBaseDefaultZero",
            body_code="""\
int InitOrderBaseDefaultZero()
{
	CInitBase B;
	return B.BaseDefault;
}""",
            expected_expr="0",
        ),
        PositiveCase(
            name="InitOrderBaseCtorRunsBeforeDerivedCtor",
            body_code="""\
int InitOrderBaseCtorRunsBeforeDerivedCtor()
{
	CInitDerived D;
	return D.DerivedSeenBase * 100 + D.BaseDecl;
}""",
            expected_expr="2040",
        ),
        PositiveCase(
            name="InitOrderDerivedDeclAndReassignment",
            body_code="""\
int InitOrderDerivedDeclAndReassignment()
{
	CInitDerived D;
	return D.DerivedDefault * 100 + D.DerivedDecl;
}""",
            expected_expr="50",
        ),
        PositiveCase(
            name="InitOrderDerivedParamCtorSeesBaseCtor",
            body_code="""\
int InitOrderDerivedParamCtorSeesBaseCtor()
{
	CInitParamCtor P(5);
	return P.Custom;
}""",
            expected_expr="25",
        ),
        PositiveCase(
            name="InitOrderBaseHandleToDerivedPreservesFinalState",
            body_code="""\
int InitOrderBaseHandleToDerivedPreservesFinalState()
{
	CInitDerived@ D = CInitDerived();
	CInitBase@ B = D;
	return B.BaseDecl;
}""",
            expected_expr="40",
        ),
    )

    return PositiveGroup(
        version_tag="prop-init-order",
        summary="Field initialization order across default values, declaration initializers, and base/derived constructors.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("InitOrder",),
    )


def _build_visibility_group() -> PositiveGroup:
    """Field visibility (`public`/default, `protected`, `private`) across legal access paths.

    Axes (LANG-PROP-VISIBILITY):
      - Legal paths: owner method, owner ctor, direct derived (default & protected),
        deep derived (default & protected), unrelated/global (default only).
      - Oracle: read = 41, write = 67.
    """
    helpers = """\
class CVisOwner
{
	int PublicVal = 41;
	protected int ProtectedVal = 41;
	private int PrivateVal = 41;

	int ReadPrivateFromOwner() const { return PrivateVal; }
	void WritePrivateFromOwner(int V) { PrivateVal = V; }

	int ReadProtectedFromOwner() const { return ProtectedVal; }
	void WriteProtectedFromOwner(int V) { ProtectedVal = V; }
}

class CVisDerived : CVisOwner
{
	int ReadProtectedFromDerived() const { return ProtectedVal; }
	void WriteProtectedFromDerived(int V) { ProtectedVal = V; }
	int ReadPublicFromDerived() const { return PublicVal; }
}

class CVisDeepDerived : CVisDerived
{
	int ReadProtectedFromDeep() const { return ProtectedVal; }
	void WriteProtectedFromDeep(int V) { ProtectedVal = V; }
}

class CVisUnrelated
{
	int ReadOwnerPublic(const CVisOwner@ O) const { return O.PublicVal; }
	void WriteOwnerPublic(CVisOwner@ O, int V) const { O.PublicVal = V; }
}
"""

    cases = (
        PositiveCase(
            name="VisOwnerReadWritePrivate",
            body_code="""\
int VisOwnerReadWritePrivate()
{
	CVisOwner O;
	int Before = O.ReadPrivateFromOwner();
	O.WritePrivateFromOwner(67);
	return Before * 100 + O.ReadPrivateFromOwner();
}""",
            expected_expr="4167",
        ),
        PositiveCase(
            name="VisOwnerReadWriteProtected",
            body_code="""\
int VisOwnerReadWriteProtected()
{
	CVisOwner O;
	int Before = O.ReadProtectedFromOwner();
	O.WriteProtectedFromOwner(67);
	return Before * 100 + O.ReadProtectedFromOwner();
}""",
            expected_expr="4167",
        ),
        PositiveCase(
            name="VisDirectDerivedReadWriteProtected",
            body_code="""\
int VisDirectDerivedReadWriteProtected()
{
	CVisDerived D;
	int Before = D.ReadProtectedFromDerived();
	D.WriteProtectedFromDerived(67);
	return Before * 100 + D.ReadProtectedFromDerived();
}""",
            expected_expr="4167",
        ),
        PositiveCase(
            name="VisDeepDerivedReadWriteProtected",
            body_code="""\
int VisDeepDerivedReadWriteProtected()
{
	CVisDeepDerived D;
	int Before = D.ReadProtectedFromDeep();
	D.WriteProtectedFromDeep(67);
	return Before * 100 + D.ReadProtectedFromDeep();
}""",
            expected_expr="4167",
        ),
        PositiveCase(
            name="VisGlobalReadWritePublic",
            body_code="""\
int VisGlobalReadWritePublic()
{
	CVisOwner O;
	int Before = O.PublicVal;
	O.PublicVal = 67;
	return Before * 100 + O.PublicVal;
}""",
            expected_expr="4167",
        ),
        PositiveCase(
            name="VisUnrelatedClassReadWritePublic",
            body_code="""\
int VisUnrelatedClassReadWritePublic()
{
	CVisOwner@ O = CVisOwner();
	CVisUnrelated U;
	int Before = U.ReadOwnerPublic(O);
	U.WriteOwnerPublic(O, 67);
	return Before * 100 + U.ReadOwnerPublic(O);
}""",
            expected_expr="4167",
        ),
        PositiveCase(
            name="VisDerivedReadBasePublic",
            body_code="""\
int VisDerivedReadBasePublic()
{
	CVisDerived D;
	D.PublicVal = 67;
	return D.ReadPublicFromDerived();
}""",
            expected_expr="67",
        ),
        PositiveCase(
            name="VisDerivedViewFromGlobalPublic",
            body_code="""\
int VisDerivedViewFromGlobalPublic()
{
	CVisDeepDerived D;
	int Before = D.PublicVal;
	D.PublicVal = 67;
	return Before * 100 + D.PublicVal;
}""",
            expected_expr="4167",
        ),
    )

    return PositiveGroup(
        version_tag="prop-visibility",
        summary="Field visibility (public/protected/private) across owner, direct/deep derived, unrelated, and global paths.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("Visibility",),
    )


def _build_compile_fail_cases() -> list[NegativeCase]:
    """High-signal compile-fail cases for Properties (including fork-removed virtual property syntax)."""
    return [
        NegativeCase(
            version_tag="prop-cf-removed-property-decorator",
            summary="Removed `property` function decorator must fail compilation in this AngelScript fork.",
            source_code="""\
class CCarrier
{
	int Backing = 1;
	int get_Value() const property { return Backing; }
}""",
            extra_topics=("ForkSemantics",),
        ),
        NegativeCase(
            version_tag="prop-cf-removed-virtual-property-block",
            summary="Removed virtual property `get { ... }` block syntax must fail compilation.",
            source_code="""\
class CCarrier
{
	int Backing = 1;
	int Value
	{
		get const { return Backing; }
		set { Backing = value; }
	}
}""",
            extra_topics=("ForkSemantics",),
        ),
        NegativeCase(
            version_tag="prop-cf-automatic-accessor-access-removed",
            summary="Automatic Obj.Value dispatch to get_Value() is removed and must fail compilation.",
            source_code="""\
class CCarrier
{
	private int Backing = 5;
	int get_Value() const { return Backing; }
}

int Test()
{
	CCarrier C;
	return C.Value;
}""",
            extra_topics=("ForkSemantics",),
        ),
        NegativeCase(
            version_tag="prop-cf-private-field-from-global",
            summary="Reading a private class field from a free function must fail compilation.",
            source_code="""\
class COwner { private int Secret = 41; }

int Test()
{
	COwner O;
	return O.Secret;
}""",
            extra_topics=("Visibility",),
        ),
        NegativeCase(
            version_tag="prop-cf-protected-field-from-global",
            summary="Reading a protected class field from a free function must fail compilation.",
            source_code="""\
class COwner { protected int Secret = 41; }

int Test()
{
	COwner O;
	return O.Secret;
}""",
            extra_topics=("Visibility",),
        ),
        NegativeCase(
            version_tag="prop-cf-private-field-from-derived",
            summary="Reading a base class private field from a derived class must fail compilation.",
            source_code="""\
class CBase { private int Secret = 41; }
class CDerived : CBase
{
	int Leak() const { return Secret; }
}""",
            extra_topics=("Visibility",),
        ),
        NegativeCase(
            version_tag="prop-cf-protected-field-from-unrelated",
            summary="Writing a protected field from an unrelated class must fail compilation.",
            source_code="""\
class COwner { protected int Secret = 41; }
class CStranger
{
	void Poke(COwner@ O) { O.Secret = 99; }
}""",
            extra_topics=("Visibility",),
        ),
        NegativeCase(
            version_tag="prop-cf-write-const-struct-field",
            summary="Writing a field on a const struct receiver must fail compilation.",
            source_code="""\
struct SBox { int V = 1; }

void Test()
{
	const SBox B;
	B.V = 2;
}""",
            extra_topics=("PropertyValueOp",),
        ),
        NegativeCase(
            version_tag="prop-cf-compound-write-const-field",
            summary="Compound += on a field of a const receiver must fail compilation.",
            source_code="""\
struct SBox { int V = 1; }

void Test()
{
	const SBox B;
	B.V += 3;
}""",
            extra_topics=("PropertyValueOp",),
        ),
        NegativeCase(
            version_tag="prop-cf-indexed-write-on-const-receiver",
            summary="Writing through opIndex on a const receiver must fail compilation.",
            source_code="""\
struct SIndexed
{
	int A = 1;
	int& opIndex(int I) { return A; }
	int opIndex(int I) const { return A; }
}

void Test()
{
	const SIndexed S;
	S[0] = 9;
}""",
            extra_topics=("IndexedProperty",),
        ),
    ]


def _build_runtime_fail_cases() -> list[NegativeCase]:
    """Runtime-fault cases: each compiles cleanly and faults in `int RunFault()`."""
    return [
        NegativeCase(
            version_tag="prop-rf-null-object-field-read",
            summary="Reading a field on a nullptr object handle throws Null pointer access.",
            source_code="""\
class CHolder { int Value = 41; }

int RunFault()
{
	CHolder@ H = nullptr;
	return H.Value;
}""",
            extra_topics=("PropertyValueOp",),
        ),
        NegativeCase(
            version_tag="prop-rf-null-object-field-write",
            summary="Writing a field on a nullptr object handle throws Null pointer access.",
            source_code="""\
class CHolder { int Value = 41; }

int RunFault()
{
	CHolder@ H = nullptr;
	H.Value = 67;
	return H.Value;
}""",
            extra_topics=("PropertyValueOp",),
        ),
        NegativeCase(
            version_tag="prop-rf-throwing-getter-div-zero",
            summary="Accessor method dividing by zero throws Divide by zero at runtime.",
            source_code="""\
class CFaultyAccessor
{
	int get_Value() const
	{
		int Zero = 0;
		return 1 / Zero;
	}
}

int RunFault()
{
	CFaultyAccessor A;
	return A.get_Value();
}""",
            extra_topics=("Accessor",),
        ),
    ]


def build_theme() -> ThemeOutput:
    """Build the complete Properties test theme."""
    return ThemeOutput(
        theme="Properties",
        summary="Direct get_X/set_X accessors, opIndex indexed properties, value ops, copy independence, init order, visibility, and fork property rejections.",
        positive_groups=[
            _build_accessor_and_indexed_group(),
            _build_value_ops_and_copy_group(),
            _build_init_order_group(),
            _build_visibility_group(),
        ],
        compile_fail_cases=_build_compile_fail_cases(),
        runtime_fail_cases=_build_runtime_fail_cases(),
    )
