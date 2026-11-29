#include "TestHarness.h"

#include "frontend/Sema/as_type_identity.h"


namespace TypeUseIdentityTests
{
	static AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor NominalDeclaration(const TCHAR* Name)
	{
		AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor Descriptor;
		Descriptor.StableScope = TEXT("game");
		Descriptor.NamespacePath = {TEXT("Types")};
		Descriptor.Kind = AS_NAMESPACE_QUALIFIER asETypeDeclKind::Class;
		Descriptor.Name = Name;
		return Descriptor;
	}

	static AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor Primitive(
		AS_NAMESPACE_QUALIFIER asEPrimitiveType PrimitiveType)
	{
		AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor Descriptor;
		Descriptor.Kind = AS_NAMESPACE_QUALIFIER asETypeUseKind::Primitive;
		Descriptor.Primitive = PrimitiveType;
		return Descriptor;
	}

	static AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor Nominal(
		const AS_NAMESPACE_QUALIFIER asSStableKey& Declaration,
		TArray<AS_NAMESPACE_QUALIFIER asSStableKey> Arguments = {})
	{
		AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor Descriptor;
		Descriptor.Kind = AS_NAMESPACE_QUALIFIER asETypeUseKind::Nominal;
		Descriptor.Declaration = Declaration;
		Descriptor.Arguments = MoveTemp(Arguments);
		return Descriptor;
	}

	static AS_NAMESPACE_QUALIFIER asSStableKey InternDeclaration(
		AS_NAMESPACE_QUALIFIER asCStableIdentityRegistry& Registry,
		const TCHAR* Name,
		AS_NAMESPACE_QUALIFIER asETypeDeclKind Kind = AS_NAMESPACE_QUALIFIER asETypeDeclKind::Class)
	{
		AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor Descriptor = NominalDeclaration(Name);
		Descriptor.Kind = Kind;
		AS_NAMESPACE_QUALIFIER asSStableKey Key;
		check(Registry.InternNominalType(Descriptor, Key)
			== AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded);
		return Key;
	}

	static AS_NAMESPACE_QUALIFIER asSStableKey InternPrimitive(
		AS_NAMESPACE_QUALIFIER asCStableIdentityRegistry& Registry,
		AS_NAMESPACE_QUALIFIER asEPrimitiveType PrimitiveType)
	{
		AS_NAMESPACE_QUALIFIER asSStableKey Key;
		check(Registry.InternTypeUse(Primitive(PrimitiveType), Key)
			== AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded);
		return Key;
	}

	TEST_CASE("AngelscriptCore.Identity.IdentityTypeUse.PrimitiveAndNominalUsesEncodeDeterministically", "[Identity][IdentityTypeUse]")
	{
		AS_NAMESPACE_QUALIFIER asCStableIdentityRegistry Registry;
		AS_NAMESPACE_QUALIFIER asSStableKey IntFirst;
		AS_NAMESPACE_QUALIFIER asSStableKey IntSecond;
		CHECK(Registry.InternTypeUse(Primitive(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32), IntFirst) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK(Registry.InternTypeUse(Primitive(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32), IntSecond) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK(IntFirst == IntSecond);

		const AS_NAMESPACE_QUALIFIER asSStableKey ObjectDeclaration =
			InternDeclaration(Registry, TEXT("Object"));
		AS_NAMESPACE_QUALIFIER asSStableKey Object;
		CHECK(Registry.InternTypeUse(Nominal(ObjectDeclaration), Object) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK_FALSE(IntFirst == Object);
	}

	TEST_CASE("AngelscriptCore.Identity.IdentityTypeUse.OrderedGenericArgumentsRemainStableKeyEdges", "[Identity][IdentityTypeUse]")
	{
		AS_NAMESPACE_QUALIFIER asCStableIdentityRegistry Registry;
		const AS_NAMESPACE_QUALIFIER asSStableKey PairDeclaration =
			InternDeclaration(Registry, TEXT("Pair"));
		const AS_NAMESPACE_QUALIFIER asSStableKey BoxDeclaration =
			InternDeclaration(Registry, TEXT("Box"));
		const AS_NAMESPACE_QUALIFIER asSStableKey IntType =
			InternPrimitive(Registry, AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32);
		const AS_NAMESPACE_QUALIFIER asSStableKey FloatType =
			InternPrimitive(Registry, AS_NAMESPACE_QUALIFIER asEPrimitiveType::Float32);

		AS_NAMESPACE_QUALIFIER asSStableKey IntFloat;
		AS_NAMESPACE_QUALIFIER asSStableKey FloatInt;
		AS_NAMESPACE_QUALIFIER asSStableKey Nested;
		CHECK(Registry.InternTypeUse(Nominal(PairDeclaration, {IntType, FloatType}), IntFloat) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK(Registry.InternTypeUse(Nominal(PairDeclaration, {FloatType, IntType}), FloatInt) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK_FALSE(IntFloat == FloatInt);
		CHECK(Registry.InternTypeUse(Nominal(BoxDeclaration, {IntFloat}), Nested) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK_FALSE(Nested == IntFloat);

		AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor Resolved;
		CHECK(Registry.ResolveTypeUse(Nested, Resolved) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK(Resolved.Arguments.Num() == 1);
		CHECK(Resolved.Arguments[0] == IntFloat);
	}

	TEST_CASE("AngelscriptCore.Identity.IdentityTypeUse.LegalUseQualifiersHaveIndependentIdentity", "[Identity][IdentityTypeUse]")
	{
		AS_NAMESPACE_QUALIFIER asCStableIdentityRegistry Registry;
		const AS_NAMESPACE_QUALIFIER asSStableKey ObjectDeclaration =
			InternDeclaration(Registry, TEXT("Object"));
		const TArray<AS_NAMESPACE_QUALIFIER asETypeUseQualifiers> Qualifiers = {
			AS_NAMESPACE_QUALIFIER asETypeUseQualifiers::None,
			AS_NAMESPACE_QUALIFIER asETypeUseQualifiers::Const,
			AS_NAMESPACE_QUALIFIER asETypeUseQualifiers::Reference,
			AS_NAMESPACE_QUALIFIER asETypeUseQualifiers::Handle,
			AS_NAMESPACE_QUALIFIER asETypeUseQualifiers::Handle
				| AS_NAMESPACE_QUALIFIER asETypeUseQualifiers::Nullable,
		};
		TArray<AS_NAMESPACE_QUALIFIER asSStableKey> Keys;
		for (const AS_NAMESPACE_QUALIFIER asETypeUseQualifiers Qualifier : Qualifiers)
		{
			AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor Descriptor = Nominal(ObjectDeclaration);
			Descriptor.Qualifiers = Qualifier;
			AS_NAMESPACE_QUALIFIER asSStableKey& Key = Keys.AddDefaulted_GetRef();
			CHECK(Registry.InternTypeUse(Descriptor, Key) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		}
		for (int32 Left = 0; Left < Keys.Num(); ++Left)
		{
			for (int32 Right = Left + 1; Right < Keys.Num(); ++Right)
			{
				CHECK_FALSE(Keys[Left] == Keys[Right]);
			}
		}
	}

	TEST_CASE("AngelscriptCore.Identity.IdentityTypeUse.AliasSpellingIsNotASecondIdentityAuthority", "[Identity][IdentityTypeUse]")
	{
		AS_NAMESPACE_QUALIFIER asCStableIdentityRegistry Registry;
		const AS_NAMESPACE_QUALIFIER asSStableKey Target = InternDeclaration(Registry, TEXT("Vector"));
		AS_NAMESPACE_QUALIFIER asSStableKey Direct;
		AS_NAMESPACE_QUALIFIER asSStableKey AuthoredAliasProjection;
		CHECK(Registry.InternTypeUse(Nominal(Target), Direct) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK(Registry.InternTypeUse(Nominal(Target), AuthoredAliasProjection) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK(Direct == AuthoredAliasProjection);

		const AS_NAMESPACE_QUALIFIER asSStableKey StrongAliasDeclaration = InternDeclaration(
			Registry, TEXT("Position"), AS_NAMESPACE_QUALIFIER asETypeDeclKind::Typedef);
		AS_NAMESPACE_QUALIFIER asSStableKey StrongAlias;
		CHECK(Registry.InternTypeUse(Nominal(StrongAliasDeclaration), StrongAlias) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK_FALSE(Direct == StrongAlias);
	}

	TEST_CASE("AngelscriptCore.Identity.IdentityTypeUse.InvalidQualifierRolesAndUnknownEdgesFailClosed", "[Identity][IdentityTypeUse]")
	{
		AS_NAMESPACE_QUALIFIER asCStableIdentityRegistry Registry;
		for (const AS_NAMESPACE_QUALIFIER asETypeUseQualifiers InvalidRole : {
			AS_NAMESPACE_QUALIFIER asETypeUseQualifiers::ParameterOut,
			AS_NAMESPACE_QUALIFIER asETypeUseQualifiers::OwnershipTransfer,
			AS_NAMESPACE_QUALIFIER asETypeUseQualifiers::TargetABILowering})
		{
			AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor Descriptor =
				Primitive(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32);
			Descriptor.Qualifiers = InvalidRole;
			AS_NAMESPACE_QUALIFIER asSStableKey Key;
			CHECK(Registry.InternTypeUse(Descriptor, Key) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::InvalidRole));
			CHECK(Key.IsZero());
		}

		AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor Unknown =
			Nominal(AS_NAMESPACE_QUALIFIER asSStableKey());
		AS_NAMESPACE_QUALIFIER asSStableKey Key;
		CHECK(Registry.InternTypeUse(Unknown, Key) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::InvalidDescriptor));
		const AS_NAMESPACE_QUALIFIER asSStableKey PrimitiveKey =
			InternPrimitive(Registry, AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32);
		CHECK(Registry.InternTypeUse(Nominal(PrimitiveKey), Key) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::InvalidRole));
	}

	TEST_CASE("AngelscriptCore.Identity.IdentityTypeUse.ResourceBudgetsAndCallableStructureAreEnforced", "[Identity][IdentityTypeUse]")
	{
		AS_NAMESPACE_QUALIFIER asCStableIdentityRegistry Registry;
		const AS_NAMESPACE_QUALIFIER asSStableKey ManyDeclaration =
			InternDeclaration(Registry, TEXT("Many"));
		const AS_NAMESPACE_QUALIFIER asSStableKey IntType =
			InternPrimitive(Registry, AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32);
		AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor TooMany = Nominal(ManyDeclaration);
		TooMany.Arguments.Init(
			IntType, AS_NAMESPACE_QUALIFIER asCStableIdentityRegistry::MaxDescriptorEdges + 1);
		AS_NAMESPACE_QUALIFIER asSStableKey Key;
		CHECK(Registry.InternTypeUse(TooMany, Key) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::BudgetExceeded));

		const AS_NAMESPACE_QUALIFIER asSStableKey FloatType =
			InternPrimitive(Registry, AS_NAMESPACE_QUALIFIER asEPrimitiveType::Float32);
		const AS_NAMESPACE_QUALIFIER asSStableKey VoidType =
			InternPrimitive(Registry, AS_NAMESPACE_QUALIFIER asEPrimitiveType::Void);
		AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor Callable;
		Callable.Kind = AS_NAMESPACE_QUALIFIER asETypeUseKind::Callable;
		Callable.ReturnType = VoidType;
		Callable.Parameters = {
			{IntType, AS_NAMESPACE_QUALIFIER asEParameterPassingMode::In},
			{FloatType, AS_NAMESPACE_QUALIFIER asEParameterPassingMode::Out},
		};
		AS_NAMESPACE_QUALIFIER asSStableKey First;
		CHECK(Registry.InternTypeUse(Callable, First) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		Callable.Parameters[1].PassingMode = AS_NAMESPACE_QUALIFIER asEParameterPassingMode::InOut;
		AS_NAMESPACE_QUALIFIER asSStableKey DifferentPassingMode;
		CHECK(Registry.InternTypeUse(Callable, DifferentPassingMode) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK_FALSE(First == DifferentPassingMode);
	}

}
