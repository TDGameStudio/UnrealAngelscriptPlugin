#include "TestHarness.h"
#include "frontend/Sema/as_type_identity.h"


namespace ClosedTemplateMemberIdentityTests
{
	using FRegistry = AS_NAMESPACE_QUALIFIER asCStableIdentityRegistry;
	using FKey = AS_NAMESPACE_QUALIFIER asSStableKey;
	using FNominal = AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor;
	using FTypeUse = AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor;
	using FFunction = AS_NAMESPACE_QUALIFIER asSFunctionIdentityDescriptor;
	using EResult = AS_NAMESPACE_QUALIFIER asETypeIdentityStatus;
	using EUse = AS_NAMESPACE_QUALIFIER asETypeUseKind;
	using EPrimitive = AS_NAMESPACE_QUALIFIER asEPrimitiveType;

	FTypeUse Primitive(EPrimitive Type)
	{
		FTypeUse Use; Use.Kind = EUse::Primitive; Use.Primitive = Type; return Use;
	}
	FNominal Box()
	{
		FNominal Type; Type.StableScope = TEXT("closed-template-member-tests");
		Type.Kind = AS_NAMESPACE_QUALIFIER asETypeDeclKind::Struct;
		Type.Name = TEXT("Box"); Type.GenericArity = 1; return Type;
	}
	FFunction Num(const FKey& Owner, const FKey& Return)
	{
		FFunction Function; Function.StableScope = TEXT("closed-template-member-tests");
		Function.Kind = AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind::Method;
		Function.Name = TEXT("Num"); Function.Owner = Owner; Function.ReturnType = Return;
		Function.Modifiers = AS_NAMESPACE_QUALIFIER asEFunctionIdentityModifiers::ConstMethod;
		return Function;
	}

TEST_CASE("AngelscriptCore.Identity.ClosedTemplateMembers.ClosedOwnersKeepOtherwiseIdenticalMethodsDistinct", "[Identity][ClosedTemplateMembers]")
{
	FRegistry Registry;
	FKey Declaration, Int, Float, IntBox, FloatBox, First, Second, Duplicate;
	CHECK(Registry.InternNominalType(Box(), Declaration) == (EResult::Succeeded));
	CHECK(Registry.InternTypeUse(Primitive(EPrimitive::Int32), Int) == (EResult::Succeeded));
	CHECK(Registry.InternTypeUse(Primitive(EPrimitive::Float32), Float) == (EResult::Succeeded));
	FTypeUse Use; Use.Kind = EUse::Nominal; Use.Declaration = Declaration; Use.Arguments = {Int};
	CHECK(Registry.InternTypeUse(Use, IntBox) == (EResult::Succeeded));
	Use.Arguments = {Float};
	CHECK(Registry.InternTypeUse(Use, FloatBox) == (EResult::Succeeded));
	CHECK(Registry.InternFunction(Num(IntBox, Int), First) == (EResult::Succeeded));
	CHECK(Registry.InternFunction(Num(FloatBox, Int), Second) == (EResult::Succeeded));
	CHECK_FALSE(First == Second);
	CHECK(Registry.InternFunction(Num(IntBox, Int), Duplicate) == (EResult::Succeeded));
	CHECK(First == Duplicate);
	FFunction Resolved;
	CHECK(Registry.ResolveFunction(First, Resolved) == (EResult::Succeeded));
	CHECK(Resolved.Owner == IntBox);
}

TEST_CASE("AngelscriptCore.Identity.ClosedTemplateMembers.NonNominalAndQualifiedUsesCannotBecomeMemberOwners", "[Identity][ClosedTemplateMembers]")
{
	FRegistry Registry;
	FKey Declaration, Int, Qualified, Callable, PlainDeclaration, PlainUse;
	CHECK(Registry.InternNominalType(Box(), Declaration) == (EResult::Succeeded));
	CHECK(Registry.InternTypeUse(Primitive(EPrimitive::Int32), Int) == (EResult::Succeeded));
	FTypeUse Use; Use.Kind = EUse::Nominal; Use.Declaration = Declaration; Use.Arguments = {Int};
	Use.Qualifiers = AS_NAMESPACE_QUALIFIER asETypeUseQualifiers::Const;
	CHECK(Registry.InternTypeUse(Use, Qualified) == (EResult::Succeeded));
	FTypeUse Signature; Signature.Kind = EUse::Callable; Signature.ReturnType = Int;
	CHECK(Registry.InternTypeUse(Signature, Callable) == (EResult::Succeeded));
	FNominal Plain = Box(); Plain.Name = TEXT("Plain"); Plain.GenericArity = 0;
	CHECK(Registry.InternNominalType(Plain, PlainDeclaration) == (EResult::Succeeded));
	FTypeUse PlainType; PlainType.Kind = EUse::Nominal; PlainType.Declaration = PlainDeclaration;
	CHECK(Registry.InternTypeUse(PlainType, PlainUse) == (EResult::Succeeded));
	const asUINT Before = Registry.GetIdentityCount();
	for (const FKey& Owner : {Int, Qualified, Callable, PlainUse})
	{
		FKey Function;
		CHECK(Registry.InternFunction(Num(Owner, Int), Function) == (EResult::InvalidOwner));
		CHECK(Function.IsZero());
	}
	CHECK(Registry.GetIdentityCount() == Before);
}

}
