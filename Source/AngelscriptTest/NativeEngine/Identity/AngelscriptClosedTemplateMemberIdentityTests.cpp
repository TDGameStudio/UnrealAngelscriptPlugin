#include "CQTest.h"
#include "frontend/Sema/as_type_identity.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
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

TEST_CLASS_WITH_FLAGS(ClosedTemplateMembers, "Angelscript.UnitTest.NativeEngine.Identity",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(ClosedOwnersKeepOtherwiseIdenticalMethodsDistinct)
	{
		FRegistry Registry;
		FKey Declaration, Int, Float, IntBox, FloatBox, First, Second, Duplicate;
		ASSERT_THAT(AreEqual(EResult::Succeeded, Registry.InternNominalType(Box(), Declaration)));
		ASSERT_THAT(AreEqual(EResult::Succeeded, Registry.InternTypeUse(Primitive(EPrimitive::Int32), Int)));
		ASSERT_THAT(AreEqual(EResult::Succeeded, Registry.InternTypeUse(Primitive(EPrimitive::Float32), Float)));
		FTypeUse Use; Use.Kind = EUse::Nominal; Use.Declaration = Declaration; Use.Arguments = {Int};
		ASSERT_THAT(AreEqual(EResult::Succeeded, Registry.InternTypeUse(Use, IntBox)));
		Use.Arguments = {Float};
		ASSERT_THAT(AreEqual(EResult::Succeeded, Registry.InternTypeUse(Use, FloatBox)));
		ASSERT_THAT(AreEqual(EResult::Succeeded, Registry.InternFunction(Num(IntBox, Int), First)));
		ASSERT_THAT(AreEqual(EResult::Succeeded, Registry.InternFunction(Num(FloatBox, Int), Second)));
		ASSERT_THAT(IsFalse(First == Second));
		ASSERT_THAT(AreEqual(EResult::Succeeded, Registry.InternFunction(Num(IntBox, Int), Duplicate)));
		ASSERT_THAT(IsTrue(First == Duplicate));
		FFunction Resolved;
		ASSERT_THAT(AreEqual(EResult::Succeeded, Registry.ResolveFunction(First, Resolved)));
		ASSERT_THAT(IsTrue(Resolved.Owner == IntBox));
	}
	TEST_METHOD(NonNominalAndQualifiedUsesCannotBecomeMemberOwners)
	{
		FRegistry Registry;
		FKey Declaration, Int, Qualified, Callable, PlainDeclaration, PlainUse;
		ASSERT_THAT(AreEqual(EResult::Succeeded, Registry.InternNominalType(Box(), Declaration)));
		ASSERT_THAT(AreEqual(EResult::Succeeded, Registry.InternTypeUse(Primitive(EPrimitive::Int32), Int)));
		FTypeUse Use; Use.Kind = EUse::Nominal; Use.Declaration = Declaration; Use.Arguments = {Int};
		Use.Qualifiers = AS_NAMESPACE_QUALIFIER asETypeUseQualifiers::Const;
		ASSERT_THAT(AreEqual(EResult::Succeeded, Registry.InternTypeUse(Use, Qualified)));
		FTypeUse Signature; Signature.Kind = EUse::Callable; Signature.ReturnType = Int;
		ASSERT_THAT(AreEqual(EResult::Succeeded, Registry.InternTypeUse(Signature, Callable)));
		FNominal Plain = Box(); Plain.Name = TEXT("Plain"); Plain.GenericArity = 0;
		ASSERT_THAT(AreEqual(EResult::Succeeded, Registry.InternNominalType(Plain, PlainDeclaration)));
		FTypeUse PlainType; PlainType.Kind = EUse::Nominal; PlainType.Declaration = PlainDeclaration;
		ASSERT_THAT(AreEqual(EResult::Succeeded, Registry.InternTypeUse(PlainType, PlainUse)));
		const asUINT Before = Registry.GetIdentityCount();
		for (const FKey& Owner : {Int, Qualified, Callable, PlainUse})
		{
			FKey Function;
			ASSERT_THAT(AreEqual(EResult::InvalidOwner, Registry.InternFunction(Num(Owner, Int), Function)));
			ASSERT_THAT(IsTrue(Function.IsZero()));
		}
		ASSERT_THAT(AreEqual(Before, Registry.GetIdentityCount()));
	}
};
}
#endif
