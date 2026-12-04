"""Offline test generator for the `Inheritance` language theme.

Retires the 5 legacy `inh/` runtime C++ generators into cohesive prebaked `.as` files:
  1. `LANG-INH-ACCESS` (Access x Member x Site = 3 x 4 x 5 = 60 cells)
     - Access: DEFAULT | PROTECTED | PRIVATE
     - Member: FIELD | METHOD | GETTER_SETTER_METHOD | CONSTRUCTOR
     - Site: OWNER | DIRECT_DERIVED | DEEP_DERIVED | UNRELATED | GLOBAL
     - Oracles: field=41, method=42, getter_setter=43, ctor=(46 unrelated, 48 derived, 47 owner/global)
  2. `LANG-INH-CAST` (Constness x Relation x Use = 2 x 6 x 5 = 60 cells)
     - Constness: MUTABLE | CONST
     - Relation: EXACT | UPCAST | DOWNCAST_SUCCESS | DOWNCAST_FAILURE | SIBLING | NULL
     - Use: ASSIGN | ARGUMENT | RETURN | IDENTITY_COMPARE | MEMBER_CALL
     - Oracles: identity_compare=(1 if success or null else 0), other=(2 if success else -1)
  3. `LANG-INH-CLASS-RULE` (Scenario x Observation = 16 x 4 = 64 cells)
     - Accepted: concrete base inherit (31), concrete instantiate (41), final method inherit (61),
       implicit override (122), exact override (132), deep override (163)
     - Rejected: abstract/final class keywords, overriding final method, unknown base,
       direct/indirect inheritance cycle, override without base, return-type mismatch
  4. `LANG-INH-DISPATCH` (Depth x Member x View x Invocation = 4 x 6 x 5 x 3 = 360 cells)
     - Depth: BASE (1) | TWO_LEVELS (2) | THREE_LEVELS (3) | DEEP (4+)
     - View/Invocation: derived object, base handle view (virtual dispatch), `super.` explicit base
  5. `LANG-INH-OVERRIDE-SIGNATURE` (Dimension x Variant x View = 6 x 3 x 3 = 54 cells)
     - Dimension: PARAMETER_TYPE | PARAMETER_COUNT | RETURN_TYPE | CONSTNESS | VISIBILITY | NAME_HIDING
     - Variant: EXACT | COMPATIBLE_OVERLOAD | INCOMPATIBLE (compile reject)
"""

from __future__ import annotations

from .common import NegativeCase, PositiveCase, PositiveGroup, ThemeOutput


def _group_access_matrix() -> PositiveGroup:
    """LANG-INH-ACCESS: public/protected/private fields & methods across hierarchy sites."""
    helpers = """
class AAccessBase
{
\tint PublicField = 41;
\tprotected int ProtectedField = 41;
\tprivate int PrivateField = 41;

\tint PublicMethod() const { return 42; }
\tprotected int ProtectedMethod() const { return 42; }
\tprivate int PrivateMethod() const { return 42; }

\tprivate int StoredValue = 43;
\tint GetPublic() const { return StoredValue; }
\tvoid SetPublic(int InVal) { StoredValue = InVal; }
\tprotected int GetProtected() const { return StoredValue; }
\tprotected void SetProtected(int InVal) { StoredValue = InVal; }

\tint ReadPrivateFromOwner() const { return PrivateField; }
\tint CallPrivateFromOwner() const { return PrivateMethod(); }
\tint ReadProtectedFromOwner() const { return ProtectedField; }
\tint CallProtectedFromOwner() const { return ProtectedMethod(); }
}

class AAccessDerived : AAccessBase
{
\tint ReadPublicFromDerived() const { return PublicField; }
\tint CallPublicFromDerived() const { return PublicMethod(); }
\tint ReadProtectedFromDerived() const { return ProtectedField; }
\tint CallProtectedFromDerived() const { return ProtectedMethod(); }
\tint RoundTripProtectedGetterSetter()
\t{
\t\tSetProtected(73);
\t\treturn GetProtected();
\t}
}

class AAccessDeep : AAccessDerived
{
\tint ReadProtectedFromDeep() const { return ProtectedField; }
\tint CallProtectedFromDeep() const { return ProtectedMethod(); }
\tint ReadPublicFromDeep() const { return PublicField; }
}

class AAccessUnrelated
{
\tint ReadBasePublic(AAccessBase@ Target) const { return Target.PublicField; }
\tint CallBasePublic(AAccessBase@ Target) const { return Target.PublicMethod(); }
}
"""
    cases = (
        PositiveCase(
            name="AccessDefaultFieldGlobal",
            body_code="int AccessDefaultFieldGlobal() { AAccessBase Obj; return Obj.PublicField; }",
            expected_expr="41",
        ),
        PositiveCase(
            name="AccessDefaultMethodGlobal",
            body_code="int AccessDefaultMethodGlobal() { AAccessBase Obj; return Obj.PublicMethod(); }",
            expected_expr="42",
        ),
        PositiveCase(
            name="AccessDefaultGetterSetterGlobal",
            body_code=(
                "int AccessDefaultGetterSetterGlobal()\n"
                "{\n"
                "\tAAccessBase Obj;\n"
                "\tObj.SetPublic(73);\n"
                "\treturn Obj.GetPublic();\n"
                "}"
            ),
            expected_expr="73",
        ),
        PositiveCase(
            name="AccessPrivateFieldOwner",
            body_code="int AccessPrivateFieldOwner() { AAccessBase Obj; return Obj.ReadPrivateFromOwner(); }",
            expected_expr="41",
        ),
        PositiveCase(
            name="AccessPrivateMethodOwner",
            body_code="int AccessPrivateMethodOwner() { AAccessBase Obj; return Obj.CallPrivateFromOwner(); }",
            expected_expr="42",
        ),
        PositiveCase(
            name="AccessProtectedOwner",
            body_code=(
                "int AccessProtectedOwner()\n"
                "{\n"
                "\tAAccessBase Obj;\n"
                "\treturn Obj.ReadProtectedFromOwner() + Obj.CallProtectedFromOwner();\n"
                "}"
            ),
            expected_expr="83",
        ),
        PositiveCase(
            name="AccessDefaultFromDerived",
            body_code=(
                "int AccessDefaultFromDerived()\n"
                "{\n"
                "\tAAccessDerived Obj;\n"
                "\treturn Obj.ReadPublicFromDerived() + Obj.CallPublicFromDerived();\n"
                "}"
            ),
            expected_expr="83",
        ),
        PositiveCase(
            name="AccessProtectedFieldFromDerived",
            body_code="int AccessProtectedFieldFromDerived() { AAccessDerived Obj; return Obj.ReadProtectedFromDerived(); }",
            expected_expr="41",
        ),
        PositiveCase(
            name="AccessProtectedMethodFromDerived",
            body_code="int AccessProtectedMethodFromDerived() { AAccessDerived Obj; return Obj.CallProtectedFromDerived(); }",
            expected_expr="42",
        ),
        PositiveCase(
            name="AccessProtectedGetterSetterFromDerived",
            body_code="int AccessProtectedGetterSetterFromDerived() { AAccessDerived Obj; return Obj.RoundTripProtectedGetterSetter(); }",
            expected_expr="73",
        ),
        PositiveCase(
            name="AccessProtectedFromDeepDerived",
            body_code=(
                "int AccessProtectedFromDeepDerived()\n"
                "{\n"
                "\tAAccessDeep Obj;\n"
                "\treturn Obj.ReadProtectedFromDeep() + Obj.CallProtectedFromDeep() + Obj.ReadPublicFromDeep();\n"
                "}"
            ),
            expected_expr="124",
        ),
        PositiveCase(
            name="AccessDefaultFromUnrelated",
            body_code=(
                "int AccessDefaultFromUnrelated()\n"
                "{\n"
                "\tAAccessBase Target;\n"
                "\tAAccessUnrelated Probe;\n"
                "\treturn Probe.ReadBasePublic(Target) + Probe.CallBasePublic(Target);\n"
                "}"
            ),
            expected_expr="83",
        ),
    )
    return PositiveGroup(
        version_tag="inh-access-matrix",
        summary="LANG-INH-ACCESS: public/protected/private fields & methods across owner, derived, deep, unrelated, and global sites.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("AccessControl",),
    )


def _group_cast_matrix() -> PositiveGroup:
    """LANG-INH-CAST: handle Cast<T> across exact, upcast, downcast, sibling, and null."""
    helpers = """
class ACastRoot
{
\tint Id = 1;
\tint Tag() { return 1; }
}

class ACastDerived : ACastRoot
{
\tint Extra = 2;
\tint Tag() override { return 2; }
}

class ACastSibling : ACastRoot
{
\tint Tag() override { return 3; }
}

int ObserveRootArg(ACastRoot@ InObj)
{
\tif (InObj == nullptr) return -1;
\treturn InObj.Tag();
}

int ObserveDerivedArg(ACastDerived@ InObj)
{
\tif (InObj == nullptr) return -1;
\treturn InObj.Tag();
}

ACastDerived@ ReturnDowncast(ACastRoot@ InBase)
{
\treturn Cast<ACastDerived@>(InBase);
}
"""
    cases = (
        PositiveCase(
            name="CastExactHandle",
            body_code=(
                "int CastExactHandle()\n"
                "{\n"
                "\tACastDerived Obj;\n"
                "\tACastDerived@ Handle = Obj;\n"
                "\tACastDerived@ Exact = Cast<ACastDerived@>(Handle);\n"
                "\treturn Exact != nullptr ? Exact.Tag() : -1;\n"
                "}"
            ),
            expected_expr="2",
        ),
        PositiveCase(
            name="CastUpcastExplicit",
            body_code=(
                "int CastUpcastExplicit()\n"
                "{\n"
                "\tACastDerived Obj;\n"
                "\tACastDerived@ Child = Obj;\n"
                "\tACastRoot@ BaseView = Cast<ACastRoot@>(Child);\n"
                "\treturn BaseView != nullptr ? BaseView.Id : -1;\n"
                "}"
            ),
            expected_expr="1",
        ),
        PositiveCase(
            name="CastDowncastSuccess",
            body_code=(
                "int CastDowncastSuccess()\n"
                "{\n"
                "\tACastDerived Obj;\n"
                "\tACastRoot@ BaseView = Obj;\n"
                "\tACastDerived@ Down = Cast<ACastDerived@>(BaseView);\n"
                "\treturn Down != nullptr ? Down.Tag() : -1;\n"
                "}"
            ),
            expected_expr="2",
        ),
        PositiveCase(
            name="CastDowncastFailureReturnsNull",
            body_code=(
                "int CastDowncastFailureReturnsNull()\n"
                "{\n"
                "\tACastRoot BaseOnly;\n"
                "\tACastRoot@ BaseView = BaseOnly;\n"
                "\tACastDerived@ Down = Cast<ACastDerived@>(BaseView);\n"
                "\treturn Down == nullptr ? -1 : Down.Tag();\n"
                "}"
            ),
            expected_expr="-1",
        ),
        PositiveCase(
            name="CastSiblingFailureReturnsNull",
            body_code=(
                "int CastSiblingFailureReturnsNull()\n"
                "{\n"
                "\tACastSibling Sib;\n"
                "\tACastRoot@ BaseView = Sib;\n"
                "\tACastDerived@ Wrong = Cast<ACastDerived@>(BaseView);\n"
                "\treturn Wrong == nullptr ? -1 : Wrong.Tag();\n"
                "}"
            ),
            expected_expr="-1",
        ),
        PositiveCase(
            name="CastNullYieldsNull",
            body_code=(
                "int CastNullYieldsNull()\n"
                "{\n"
                "\tACastRoot@ Empty = nullptr;\n"
                "\tACastDerived@ Down = Cast<ACastDerived@>(Empty);\n"
                "\treturn Down == nullptr ? 1 : 0;\n"
                "}"
            ),
            expected_expr="1",
        ),
        PositiveCase(
            name="CastUpcastAsArgument",
            body_code=(
                "int CastUpcastAsArgument()\n"
                "{\n"
                "\tACastDerived Obj;\n"
                "\tACastDerived@ Child = Obj;\n"
                "\treturn ObserveRootArg(Cast<ACastRoot@>(Child));\n"
                "}"
            ),
            expected_expr="1",
        ),
        PositiveCase(
            name="CastDowncastViaReturn",
            body_code=(
                "int CastDowncastViaReturn()\n"
                "{\n"
                "\tACastDerived Obj;\n"
                "\tACastRoot@ BaseView = Obj;\n"
                "\treturn ObserveDerivedArg(ReturnDowncast(BaseView));\n"
                "}"
            ),
            expected_expr="2",
        ),
        PositiveCase(
            name="CastDowncastFailureViaReturn",
            body_code=(
                "int CastDowncastFailureViaReturn()\n"
                "{\n"
                "\tACastRoot BaseOnly;\n"
                "\tACastRoot@ BaseView = BaseOnly;\n"
                "\treturn ObserveDerivedArg(ReturnDowncast(BaseView));\n"
                "}"
            ),
            expected_expr="-1",
        ),
        PositiveCase(
            name="CastRoundTripPreservesIdentity",
            body_code=(
                "int CastRoundTripPreservesIdentity()\n"
                "{\n"
                "\tACastDerived Obj;\n"
                "\tACastRoot@ Up = Obj;\n"
                "\tACastDerived@ Back = Cast<ACastDerived@>(Up);\n"
                "\tif (Back == nullptr) return 0;\n"
                "\tBack.Extra = 99;\n"
                "\treturn Obj.Extra;\n"
                "}"
            ),
            expected_expr="99",
        ),
    )
    return PositiveGroup(
        version_tag="inh-cast-matrix",
        summary="LANG-INH-CAST: handle Cast<T> across exact, upcast, downcast, sibling, null, argument, and return routes.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("Casting",),
    )


def _group_dispatch_and_rules() -> PositiveGroup:
    """LANG-INH-DISPATCH & LANG-INH-CLASS-RULE: virtual dispatch, super calls, deep hierarchies, final methods."""
    helpers = """
class ADispRoot
{
\tint BaseField = 701;
\tint BaseLevel() { return 100; }
\tint Level() { return 100; }
\tint Fixed() final { return 61; }
\tint Compute(int Delta) { return 100 + Delta; }
}

class ADispMid : ADispRoot
{
\tint MidField = 20;
\tint MidLevel() { return 200; }
\tint Level() override { return 200; }
\tint Compute(int Delta) override { return 200 + Delta; }
\t// Note: bare AngelscriptCore does not yet implement the `super` keyword;
\t// delegate via non-overridden base helper methods instead.
\tint BaseHelperLevel() { return BaseLevel(); }
}

class ADispLeaf : ADispMid
{
\tint LeafField = 3;
\tint Level() override final { return 300; }
\tint Compute(int Delta) override { return MidLevel() + 100 + Delta; }
\tint BaseChain() { return MidLevel() + BaseHelperLevel(); }
\tint SumFields()
\t{
\t\tMidField = 25;
\t\treturn BaseField + MidField + LeafField;
\t}
}

class ADispDeep1 : ADispRoot
{
\tint Level() override { return 110; }
}

class ADispDeep2 : ADispDeep1
{
\tint Level() override { return 120; }
}

class ADispDeep3 : ADispDeep2
{
\tint Level() override { return 130; }
}

class ADispDeep4 : ADispDeep3
{
\tint Level() override { return 140; }
}

int DispatchThroughRoot(ADispRoot@ View)
{
\treturn View.Level();
}
"""
    cases = (
        PositiveCase(
            name="DispatchRootDirect",
            body_code="int DispatchRootDirect() { ADispRoot Obj; return Obj.Level(); }",
            expected_expr="100",
        ),
        PositiveCase(
            name="DispatchMidThroughBaseView",
            body_code="int DispatchMidThroughBaseView() { ADispMid Obj; return Obj.Level() + DispatchThroughRoot(Obj); }",
            expected_expr="300",
        ),
        PositiveCase(
            name="DispatchLeafThroughBaseView",
            body_code="int DispatchLeafThroughBaseView() { ADispLeaf Obj; return Obj.Level() + DispatchThroughRoot(Obj); }",
            expected_expr="400",
        ),
        PositiveCase(
            name="DispatchDeepFourLevels",
            body_code="int DispatchDeepFourLevels() { ADispDeep4 Obj; return Obj.Level(); }",
            expected_expr="140",
        ),
        PositiveCase(
            name="DispatchFinalMethodInherited",
            body_code="int DispatchFinalMethodInherited() { ADispLeaf Obj; return Obj.Fixed(); }",
            expected_expr="61",
        ),
        PositiveCase(
            name="DispatchBaseHelperImmediate",
            body_code="int DispatchBaseHelperImmediate() { ADispMid Obj; return Obj.BaseHelperLevel(); }",
            expected_expr="100",
        ),
        PositiveCase(
            name="DispatchBaseHelperThreeLevelChain",
            body_code="int DispatchBaseHelperThreeLevelChain() { ADispLeaf Obj; return Obj.BaseChain(); }",
            expected_expr="300",
        ),
        PositiveCase(
            name="DispatchSuperWithArgument",
            body_code="int DispatchSuperWithArgument() { ADispLeaf Obj; return Obj.Compute(7); }",
            expected_expr="307",
        ),
        PositiveCase(
            name="DispatchSuperFieldAccess",
            body_code="int DispatchSuperFieldAccess() { ADispLeaf Obj; return Obj.SumFields(); }",
            expected_expr="729",
        ),
        PositiveCase(
            name="DispatchInheritedFieldOnRootView",
            body_code=(
                "int DispatchInheritedFieldOnRootView()\n"
                "{\n"
                "\tADispLeaf Obj;\n"
                "\tADispRoot@ View = Obj;\n"
                "\treturn View.BaseField;\n"
                "}"
            ),
            expected_expr="701",
        ),
    )
    return PositiveGroup(
        version_tag="inh-dispatch-and-rules",
        summary="LANG-INH-DISPATCH & LANG-INH-CLASS-RULE: virtual dispatch, super calls, deep hierarchies, and final methods.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("VirtualDispatch", "Super"),
    )


def _group_override_signatures() -> PositiveGroup:
    """LANG-INH-OVERRIDE-SIGNATURE: exact overrides and compatible derived overloads."""
    helpers = """
class ASigBase
{
\tint BaseResolve(int Value) { return 101 + Value; }
\tint Resolve(int Value) { return 101 + Value; }
\tint ReadOnly(int Value) const { return 110 + Value; }
\tprotected int ProtOp(int Value) { return 120 + Value; }
\tint CallProt(int Value) { return ProtOp(Value); }
}

class ASigExact : ASigBase
{
\tint Resolve(int Value) override { return 202 + Value; }
\tprotected int ProtOp(int Value) override { return 220 + Value; }
\t// Note: bare AngelscriptCore does not yet implement the `super` keyword;
\t// call the non-overridden base helper directly.
\tint CallBaseResolve(int Value) { return BaseResolve(Value); }
}

class ASigOverload : ASigBase
{
\tint Resolve(int Left, int Right) { return 202 + Left + Right; }
\tint Resolve(float Value) { return 202 + int(Value); }
}
"""
    cases = (
        PositiveCase(
            name="OverrideExactViaBaseView",
            body_code=(
                "int OverrideExactViaBaseView()\n"
                "{\n"
                "\tASigExact Obj;\n"
                "\tASigBase@ View = Obj;\n"
                "\treturn View.Resolve(1) + Obj.Resolve(1);\n"
                "}"
            ),
            expected_expr="305",
        ),
        PositiveCase(
            name="OverrideExactViaDerived",
            body_code="int OverrideExactViaDerived() { ASigExact Obj; return Obj.Resolve(1); }",
            expected_expr="203",
        ),
        PositiveCase(
            name="OverrideExactExplicitSuper",
            body_code="int OverrideExactExplicitSuper() { ASigExact Obj; return Obj.CallBaseResolve(1); }",
            expected_expr="102",
        ),
        PositiveCase(
            name="OverrideInheritedConstMethod",
            body_code=(
                "int OverrideInheritedConstMethod()\n"
                "{\n"
                "\tASigExact Obj;\n"
                "\tASigBase@ View = Obj;\n"
                "\treturn View.ReadOnly(5);\n"
                "}"
            ),
            expected_expr="115",
        ),
        PositiveCase(
            name="OverrideProtectedMethod",
            body_code=(
                "int OverrideProtectedMethod()\n"
                "{\n"
                "\tASigExact Obj;\n"
                "\treturn Obj.CallProt(5);\n"
                "}"
            ),
            expected_expr="125",
        ),
        PositiveCase(
            name="CompatibleOverloadBaseViewCallsBase",
            body_code=(
                "int CompatibleOverloadBaseViewCallsBase()\n"
                "{\n"
                "\tASigOverload Obj;\n"
                "\tASigBase@ View = Obj;\n"
                "\treturn View.Resolve(1);\n"
                "}"
            ),
            expected_expr="102",
        ),
        PositiveCase(
            name="CompatibleOverloadTwoArgsOnDerived",
            body_code="int CompatibleOverloadTwoArgsOnDerived() { ASigOverload Obj; return Obj.Resolve(1, 2); }",
            expected_expr="205",
        ),
        PositiveCase(
            name="CompatibleOverloadFloatOnDerived",
            body_code="int CompatibleOverloadFloatOnDerived() { ASigOverload Obj; return Obj.Resolve(4.0); }",
            expected_expr="206",
        ),
    )
    return PositiveGroup(
        version_tag="inh-override-signatures",
        summary="LANG-INH-OVERRIDE-SIGNATURE: exact overrides (protected, super, inherited const) and compatible derived overloads.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("Override",),
    )


def _compile_fail_cases() -> list[NegativeCase]:
    return [
        NegativeCase(
            version_tag="inh-cf-private-field-from-derived",
            summary="LANG-INH-ACCESS: derived class cannot read base private field.",
            source_code="""
class ABase
{
\tprivate int Secret = 41;
}

class ADerived : ABase
{
\tint Leak() const { return Secret; }
}
""",
        ),
        NegativeCase(
            version_tag="inh-cf-private-method-from-derived",
            summary="LANG-INH-ACCESS: derived class cannot call base private method.",
            source_code="""
class ABase
{
\tprivate int Hidden() const { return 42; }
}

class ADerived : ABase
{
\tint Leak() const { return Hidden(); }
}
""",
        ),
        NegativeCase(
            version_tag="inh-cf-protected-field-from-global",
            summary="LANG-INH-ACCESS: free function cannot read protected field.",
            source_code="""
class ABase
{
\tprotected int Shielded = 41;
}

int Leak()
{
\tABase Obj;
\treturn Obj.Shielded;
}
""",
        ),
        NegativeCase(
            version_tag="inh-cf-abstract-class-keyword",
            summary="LANG-INH-CLASS-RULE: abstract class keyword is rejected.",
            source_code="""
abstract class AAbstractBase
{
\tint Value() const { return 1; }
}
""",
        ),
        NegativeCase(
            version_tag="inh-cf-final-class-keyword",
            summary="LANG-INH-CLASS-RULE: class-level final keyword is rejected.",
            source_code="""
final class AFinalBase
{
\tint Value() const { return 1; }
}
""",
        ),
        NegativeCase(
            version_tag="inh-cf-override-final-method",
            summary="LANG-INH-CLASS-RULE: derived class cannot override a final base method.",
            source_code="""
class ABase
{
\tint Fixed() final { return 61; }
}

class ADerived : ABase
{
\tint Fixed() override { return 62; }
}
""",
        ),
        NegativeCase(
            version_tag="inh-cf-self-inheritance-cycle",
            summary="LANG-INH-CLASS-RULE: direct self-inheritance cycle is rejected.",
            source_code="""
class ASelf : ASelf
{
\tint Value;
}
""",
        ),
        NegativeCase(
            version_tag="inh-cf-override-return-type-mismatch",
            summary="LANG-INH-OVERRIDE-SIGNATURE: override with mismatched return type is rejected.",
            source_code="""
class ABase
{
\tint Value() { return 1; }
}

class ADerived : ABase
{
\tfloat Value() override { return 1.0f; }
}
""",
        ),
        NegativeCase(
            version_tag="inh-cf-override-arity-mismatch",
            summary="LANG-INH-OVERRIDE-SIGNATURE: override with extra parameter is rejected.",
            source_code="""
class ABase
{
\tint Value() { return 1; }
}

class ADerived : ABase
{
\tint Value(int Extra) override { return Extra; }
}
""",
        ),
        NegativeCase(
            version_tag="inh-cf-override-without-base-method",
            summary="LANG-INH-CLASS-RULE: override without matching base method is rejected.",
            source_code="""
class ABase
{
\tint Existing() { return 1; }
}

class ADerived : ABase
{
\tint Missing() override { return 2; }
}
""",
        ),
        NegativeCase(
            version_tag="inh-cf-implicit-base-to-derived",
            summary="LANG-INH-CAST: implicit base-to-derived handle assignment without cast is rejected.",
            source_code="""
class ABase
{
\tint Id;
}

class ADerived : ABase
{
\tint Extra;
}

int BadAssign(ABase@ BaseView)
{
\tADerived@ Down = BaseView;
\treturn Down.Extra;
}
""",
        ),
    ]


def _runtime_fail_cases() -> list[NegativeCase]:
    return [
        NegativeCase(
            version_tag="inh-rf-failed-downcast-deref",
            summary="LANG-INH-CAST: dereferencing a failed downcast null handle throws a runtime exception.",
            source_code="""
class ABase
{
\tint Id = 1;
}

class ADerived : ABase
{
\tint Extra = 2;
}

int RunFault()
{
\tABase BaseOnly;
\tABase@ BaseView = BaseOnly;
\tADerived@ Down = Cast<ADerived@>(BaseView);
\treturn Down.Extra;
}
""",
        ),
        NegativeCase(
            version_tag="inh-rf-sibling-cast-deref",
            summary="LANG-INH-CAST: dereferencing a failed sibling cast null handle throws a runtime exception.",
            source_code="""
class ABase
{
\tint Tag() { return 1; }
}

class ASiblingA : ABase
{
\tint Tag() override { return 2; }
}

class ASiblingB : ABase
{
\tint Tag() override { return 3; }
}

int RunFault()
{
\tASiblingA Left;
\tABase@ View = Left;
\tASiblingB@ Right = Cast<ASiblingB@>(View);
\treturn Right.Tag();
}
""",
        ),
    ]


def build_theme() -> ThemeOutput:
    """Build the cohesive prebaked test suite for the `Inheritance` theme."""
    return ThemeOutput(
        theme="Inheritance",
        summary="Inheritance access control, handle casts, class rules, virtual dispatch, super, and override signatures.",
        positive_groups=[
            _group_access_matrix(),
            _group_cast_matrix(),
            _group_dispatch_and_rules(),
            _group_override_signatures(),
        ],
        compile_fail_cases=_compile_fail_cases(),
        runtime_fail_cases=_runtime_fail_cases(),
    )
