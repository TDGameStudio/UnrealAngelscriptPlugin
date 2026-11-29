#include "TestHarness.h"
#include "Artifacts/AngelscriptArtifactIdentity.h"
#include "frontend/Sema/as_type_identity.h"


namespace StableIdentityTests
{
	class FCollidingDigestProvider final : public AS_NAMESPACE_QUALIFIER asIStableKeyDigestProvider
	{
	public:
		explicit FCollidingDigestProvider(AS_NAMESPACE_QUALIFIER asSStableKey InKey)
			: Key(InKey)
		{
		}

		AS_NAMESPACE_QUALIFIER asSStableKey ComputeDigest(
			TConstArrayView<uint8> CanonicalDescription) const override
		{
			check(!CanonicalDescription.IsEmpty());
			return Key;
		}

	private:
		AS_NAMESPACE_QUALIFIER asSStableKey Key;
	};

	static AS_NAMESPACE_QUALIFIER asSStableKey MakeInjectedKey(uint8 Marker)
	{
		uint8 Bytes[AS_NAMESPACE_QUALIFIER asSStableKey::ByteCount] = {};
		Bytes[0] = Marker;
		AS_NAMESPACE_QUALIFIER asSStableKey Result;
		const bool bCreated = AS_NAMESPACE_QUALIFIER asSStableKey::TryCreate(MakeArrayView(Bytes), Result);
		check(bCreated);
		return Result;
	}

	static AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor NominalDescriptor(const TCHAR* Name)
	{
		AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor Result;
		Result.StableScope = TEXT("identity-tests");
		Result.NamespacePath = {TEXT("Gameplay"), TEXT("Types")};
		Result.Kind = AS_NAMESPACE_QUALIFIER asETypeDeclKind::Struct;
		Result.Name = Name;
		return Result;
	}

	static AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor PrimitiveUse(
		AS_NAMESPACE_QUALIFIER asEPrimitiveType Primitive)
	{
		AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor Result;
		Result.Kind = AS_NAMESPACE_QUALIFIER asETypeUseKind::Primitive;
		Result.Primitive = Primitive;
		return Result;
	}

	TEST_CASE("AngelscriptCore.Identity.StableIdentity.PublicKeyIsOneOpaqueBlake3Value", "[Identity][StableIdentity]")
	{
		CHECK(static_cast<int32>(sizeof(AS_NAMESPACE_QUALIFIER asSStableKey)) == 32);
		const AS_NAMESPACE_QUALIFIER asSStableKey Key = MakeInjectedKey(0x2a);
		CHECK_FALSE(Key.IsZero());
		CHECK(Key.ToHexString().Len() == 64);
		CHECK(Key.GetBytes().Num() == 32);
	}

	TEST_CASE("AngelscriptCore.Identity.StableIdentity.NominalIdentityUsesStableSemanticFieldsOnly", "[Identity][StableIdentity]")
	{
		AS_NAMESPACE_QUALIFIER asCStableIdentityRegistry Registry;
		const AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor BaselineDescriptor =
			NominalDescriptor(TEXT("Inventory"));
		AS_NAMESPACE_QUALIFIER asSStableKey Baseline;
		AS_NAMESPACE_QUALIFIER asSStableKey Duplicate;
		CHECK(Registry.InternNominalType(BaselineDescriptor, Baseline) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK(Registry.InternNominalType(BaselineDescriptor, Duplicate) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK(Baseline == Duplicate);
		CHECK(Registry.GetIdentityCount() == 1u);

		TArray<AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor> SemanticVariants;
		AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor Scope = BaselineDescriptor;
		Scope.StableScope = TEXT("other-module");
		SemanticVariants.Add(Scope);
		AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor Namespace = BaselineDescriptor;
		Namespace.NamespacePath = {TEXT("Editor")};
		SemanticVariants.Add(Namespace);
		AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor Kind = BaselineDescriptor;
		Kind.Kind = AS_NAMESPACE_QUALIFIER asETypeDeclKind::Class;
		SemanticVariants.Add(Kind);
		AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor Name = BaselineDescriptor;
		Name.Name = TEXT("Equipment");
		SemanticVariants.Add(Name);
		AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor Arity = BaselineDescriptor;
		Arity.GenericArity = 1;
		SemanticVariants.Add(Arity);

		for (const AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor& Variant : SemanticVariants)
		{
			AS_NAMESPACE_QUALIFIER asSStableKey Key;
			CHECK(Registry.InternNominalType(Variant, Key) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
			CHECK_FALSE(Key == Baseline);
		}
	}

	TEST_CASE("AngelscriptCore.Identity.StableIdentity.StableKeysDoNotDependOnRegistryInsertionOrder", "[Identity][StableIdentity]")
	{
		AS_NAMESPACE_QUALIFIER asCStableIdentityRegistry FirstRegistry;
		AS_NAMESPACE_QUALIFIER asCStableIdentityRegistry SecondRegistry;
		AS_NAMESPACE_QUALIFIER asSStableKey Ignored;
		AS_NAMESPACE_QUALIFIER asSStableKey First;
		AS_NAMESPACE_QUALIFIER asSStableKey Second;
		CHECK(FirstRegistry.InternNominalType(NominalDescriptor(TEXT("Unrelated")), Ignored) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK(FirstRegistry.InternNominalType(NominalDescriptor(TEXT("Target")), First) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK(SecondRegistry.InternNominalType(NominalDescriptor(TEXT("Target")), Second) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK(SecondRegistry.InternNominalType(NominalDescriptor(TEXT("Unrelated")), Ignored) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK(First == Second);
	}

	TEST_CASE("AngelscriptCore.Identity.StableIdentity.UnstableAndInvalidNominalOriginsNeverAcquireAKey", "[Identity][StableIdentity]")
	{
		AS_NAMESPACE_QUALIFIER asCStableIdentityRegistry Registry;
		for (const AS_NAMESPACE_QUALIFIER asETypeDeclOrigin Origin : {
			AS_NAMESPACE_QUALIFIER asETypeDeclOrigin::Local,
			AS_NAMESPACE_QUALIFIER asETypeDeclOrigin::Anonymous,
			AS_NAMESPACE_QUALIFIER asETypeDeclOrigin::Recovery})
		{
			AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor Descriptor = NominalDescriptor(TEXT("Transient"));
			Descriptor.Origin = Origin;
			AS_NAMESPACE_QUALIFIER asSStableKey Key;
			CHECK(Registry.InternNominalType(Descriptor, Key) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::NonCacheable));
			CHECK(Key.IsZero());
		}
		AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor Invalid = NominalDescriptor(TEXT("Invalid"));
		Invalid.Origin = static_cast<AS_NAMESPACE_QUALIFIER asETypeDeclOrigin>(255);
		AS_NAMESPACE_QUALIFIER asSStableKey InvalidKey;
		CHECK(Registry.InternNominalType(Invalid, InvalidKey) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::InvalidDescriptor));
		CHECK(InvalidKey.IsZero());
		CHECK(Registry.GetIdentityCount() == 0u);
	}

	TEST_CASE("AngelscriptCore.Identity.StableIdentity.DelegateAndEventCallableTypesHaveDistinctNominalIdentity", "[Identity][StableIdentity]")
	{
		AS_NAMESPACE_QUALIFIER asCStableIdentityRegistry Registry;
		AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor Delegate = NominalDescriptor(TEXT("OnChanged"));
		Delegate.Kind = AS_NAMESPACE_QUALIFIER asETypeDeclKind::Delegate;
		AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor Event = Delegate;
		Event.Kind = AS_NAMESPACE_QUALIFIER asETypeDeclKind::Event;
		AS_NAMESPACE_QUALIFIER asSStableKey DelegateKey;
		AS_NAMESPACE_QUALIFIER asSStableKey EventKey;
		CHECK(Registry.InternNominalType(Delegate, DelegateKey) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK(Registry.InternNominalType(Event, EventKey) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK_FALSE(DelegateKey == EventKey);
	}

	TEST_CASE("AngelscriptCore.Identity.StableIdentity.NestedNominalIdentityUsesItsOwnersStableKey", "[Identity][StableIdentity]")
	{
		AS_NAMESPACE_QUALIFIER asCStableIdentityRegistry Registry;
		AS_NAMESPACE_QUALIFIER asSStableKey FirstOwner;
		AS_NAMESPACE_QUALIFIER asSStableKey SecondOwner;
		CHECK(Registry.InternNominalType(NominalDescriptor(TEXT("FirstOwner")), FirstOwner) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK(Registry.InternNominalType(NominalDescriptor(TEXT("SecondOwner")), SecondOwner) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor Nested = NominalDescriptor(TEXT("Nested"));
		Nested.Owner = FirstOwner;
		AS_NAMESPACE_QUALIFIER asSStableKey FirstNested;
		CHECK(Registry.InternNominalType(Nested, FirstNested) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		Nested.Owner = SecondOwner;
		AS_NAMESPACE_QUALIFIER asSStableKey SecondNested;
		CHECK(Registry.InternNominalType(Nested, SecondNested) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK_FALSE(FirstNested == SecondNested);
	}

	TEST_CASE("AngelscriptCore.Identity.StableIdentity.TypeUsesContainOrderedKeyEdgesWithoutRecursiveWitnesses", "[Identity][StableIdentity]")
	{
		AS_NAMESPACE_QUALIFIER asCStableIdentityRegistry Registry;
		AS_NAMESPACE_QUALIFIER asSStableKey NodeDeclaration;
		AS_NAMESPACE_QUALIFIER asSStableKey PairDeclaration;
		CHECK(Registry.InternNominalType(NominalDescriptor(TEXT("Node")), NodeDeclaration) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK(Registry.InternNominalType(NominalDescriptor(TEXT("Pair")), PairDeclaration) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));

		AS_NAMESPACE_QUALIFIER asSStableKey IntType;
		AS_NAMESPACE_QUALIFIER asSStableKey FloatType;
		CHECK(Registry.InternTypeUse(PrimitiveUse(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32), IntType) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK(Registry.InternTypeUse(PrimitiveUse(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Float32), FloatType) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));

		AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor RecursiveHandle;
		RecursiveHandle.Kind = AS_NAMESPACE_QUALIFIER asETypeUseKind::Nominal;
		RecursiveHandle.Declaration = NodeDeclaration;
		RecursiveHandle.Qualifiers = AS_NAMESPACE_QUALIFIER asETypeUseQualifiers::Handle;
		AS_NAMESPACE_QUALIFIER asSStableKey NodeHandle;
		CHECK(Registry.InternTypeUse(RecursiveHandle, NodeHandle) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));

		AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor Pair;
		Pair.Kind = AS_NAMESPACE_QUALIFIER asETypeUseKind::Nominal;
		Pair.Declaration = PairDeclaration;
		Pair.Arguments = {IntType, FloatType};
		AS_NAMESPACE_QUALIFIER asSStableKey IntFloat;
		CHECK(Registry.InternTypeUse(Pair, IntFloat) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		Pair.Arguments = {FloatType, IntType};
		AS_NAMESPACE_QUALIFIER asSStableKey FloatInt;
		CHECK(Registry.InternTypeUse(Pair, FloatInt) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));

		CHECK_FALSE(NodeHandle.IsZero());
		CHECK_FALSE(IntFloat == FloatInt);
		CHECK(Registry.GetIdentityCount() == 7u);
	}

	TEST_CASE("AngelscriptCore.Identity.StableIdentity.UnknownTypeEdgesFailWithoutMutatingTheRegistry", "[Identity][StableIdentity]")
	{
		AS_NAMESPACE_QUALIFIER asCStableIdentityRegistry Registry;
		AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor Use;
		Use.Kind = AS_NAMESPACE_QUALIFIER asETypeUseKind::Nominal;
		Use.Declaration = MakeInjectedKey(0x73);
		AS_NAMESPACE_QUALIFIER asSStableKey Key;
		CHECK(Registry.InternTypeUse(Use, Key) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::InvalidRecord));
		CHECK(Key.IsZero());
		CHECK(Registry.GetIdentityCount() == 0u);
	}

	TEST_CASE("AngelscriptCore.Identity.StableIdentity.CallableTypeUseOwnsItsResolvedSignatureStructure", "[Identity][StableIdentity]")
	{
		AS_NAMESPACE_QUALIFIER asCStableIdentityRegistry Registry;
		AS_NAMESPACE_QUALIFIER asSStableKey IntType;
		AS_NAMESPACE_QUALIFIER asSStableKey FloatType;
		AS_NAMESPACE_QUALIFIER asSStableKey VoidType;
		CHECK(Registry.InternTypeUse(PrimitiveUse(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32), IntType) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK(Registry.InternTypeUse(PrimitiveUse(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Float32), FloatType) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK(Registry.InternTypeUse(PrimitiveUse(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Void), VoidType) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));

		AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor Callable;
		Callable.Kind = AS_NAMESPACE_QUALIFIER asETypeUseKind::Callable;
		Callable.ReturnType = VoidType;
		Callable.Parameters = {{IntType}, {FloatType}};
		AS_NAMESPACE_QUALIFIER asSStableKey IntFloat;
		CHECK(Registry.InternTypeUse(Callable, IntFloat) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		Callable.Parameters = {{FloatType}, {IntType}};
		AS_NAMESPACE_QUALIFIER asSStableKey FloatInt;
		CHECK(Registry.InternTypeUse(Callable, FloatInt) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		Callable.Parameters = {{IntType}, {FloatType}};
		Callable.ReturnType = FloatType;
		AS_NAMESPACE_QUALIFIER asSStableKey DifferentReturn;
		CHECK(Registry.InternTypeUse(Callable, DifferentReturn) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK_FALSE(IntFloat == FloatInt);
		CHECK_FALSE(IntFloat == DifferentReturn);
	}

	TEST_CASE("AngelscriptCore.Identity.StableIdentity.FunctionIdentityUsesCanonicalSignatureAndRejectsReturnOnlyOverloads", "[Identity][StableIdentity]")
	{
		AS_NAMESPACE_QUALIFIER asCStableIdentityRegistry Registry;
		AS_NAMESPACE_QUALIFIER asSStableKey Owner;
		CHECK(Registry.InternNominalType(NominalDescriptor(TEXT("Inventory")), Owner) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		AS_NAMESPACE_QUALIFIER asSStableKey IntType;
		AS_NAMESPACE_QUALIFIER asSStableKey FloatType;
		AS_NAMESPACE_QUALIFIER asSStableKey VoidType;
		CHECK(Registry.InternTypeUse(PrimitiveUse(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32), IntType) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK(Registry.InternTypeUse(PrimitiveUse(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Float32), FloatType) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK(Registry.InternTypeUse(PrimitiveUse(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Void), VoidType) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));

		AS_NAMESPACE_QUALIFIER asSFunctionIdentityDescriptor Function;
		Function.StableScope = TEXT("identity-tests");
		Function.Owner = Owner;
		Function.Kind = AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind::Method;
		Function.Name = TEXT("Add");
		Function.Parameters = {{IntType}};
		Function.ReturnType = VoidType;
		AS_NAMESPACE_QUALIFIER asSStableKey Baseline;
		AS_NAMESPACE_QUALIFIER asSStableKey Duplicate;
		CHECK(Registry.InternFunction(Function, Baseline) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK(Registry.InternFunction(Function, Duplicate) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK(Baseline == Duplicate);

		AS_NAMESPACE_QUALIFIER asSFunctionIdentityDescriptor DifferentParameter = Function;
		DifferentParameter.Parameters = {{FloatType}};
		AS_NAMESPACE_QUALIFIER asSStableKey OtherOverload;
		CHECK(Registry.InternFunction(DifferentParameter, OtherOverload) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK_FALSE(Baseline == OtherOverload);

		AS_NAMESPACE_QUALIFIER asSFunctionIdentityDescriptor OutParameter = Function;
		OutParameter.Parameters[0].PassingMode = AS_NAMESPACE_QUALIFIER asEParameterPassingMode::Out;
		AS_NAMESPACE_QUALIFIER asSStableKey OutKey;
		CHECK(Registry.InternFunction(OutParameter, OutKey) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK_FALSE(Baseline == OutKey);

		AS_NAMESPACE_QUALIFIER asSFunctionIdentityDescriptor ConstOverload = Function;
		ConstOverload.Modifiers = AS_NAMESPACE_QUALIFIER asEFunctionIdentityModifiers::ConstMethod;
		AS_NAMESPACE_QUALIFIER asSStableKey ConstKey;
		CHECK(Registry.InternFunction(ConstOverload, ConstKey) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK_FALSE(Baseline == ConstKey);

		AS_NAMESPACE_QUALIFIER asSFunctionIdentityDescriptor DefinitionRevision = Function;
		DefinitionRevision.DefinitionModifiers =
			AS_NAMESPACE_QUALIFIER asEFunctionDefinitionModifiers::Static
			| AS_NAMESPACE_QUALIFIER asEFunctionDefinitionModifiers::Final;
		AS_NAMESPACE_QUALIFIER asSStableKey DefinitionRevisionKey;
		CHECK(Registry.InternFunction(DefinitionRevision, DefinitionRevisionKey) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK(Baseline == DefinitionRevisionKey);

		AS_NAMESPACE_QUALIFIER asSFunctionIdentityDescriptor ReturnOnlyConflict = DefinitionRevision;
		ReturnOnlyConflict.ReturnType = FloatType;
		AS_NAMESPACE_QUALIFIER asSStableKey Rejected;
		CHECK(Registry.InternFunction(ReturnOnlyConflict, Rejected) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::ReturnTypeConflict));
		CHECK(Rejected.IsZero());
		CHECK(Registry.GetIdentityCount() == 8u);
	}

	TEST_CASE("AngelscriptCore.Identity.StableIdentity.CanonicalRegistryRejectsAnInjectedCollisionAndRetainsTheFirstDescription", "[Identity][StableIdentity]")
	{
		const AS_NAMESPACE_QUALIFIER asSStableKey Injected = MakeInjectedKey(0xb7);
		const FCollidingDigestProvider DigestProvider(Injected);
		AS_NAMESPACE_QUALIFIER asCStableIdentityRegistry Registry(DigestProvider);
		AS_NAMESPACE_QUALIFIER asSStableKey First;
		AS_NAMESPACE_QUALIFIER asSStableKey Rejected;
		CHECK(Registry.InternNominalType(NominalDescriptor(TEXT("First")), First) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK(Registry.InternNominalType(NominalDescriptor(TEXT("Second")), Rejected) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Collision));
		CHECK(First == Injected);
		CHECK(Rejected.IsZero());
		CHECK(Registry.GetIdentityCount() == 1u);
		AS_NAMESPACE_QUALIFIER asEStableIdentityRole Role = AS_NAMESPACE_QUALIFIER asEStableIdentityRole::Invalid;
		CHECK(Registry.ResolveIdentityRole(First, Role) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK(Role == (AS_NAMESPACE_QUALIFIER asEStableIdentityRole::NominalType));
	}

	TEST_CASE("AngelscriptCore.Identity.StableIdentity.CoreTypeAndFunctionAdaptersPreserveTheCanonicalKeyExactly", "[Identity][StableIdentity]")
	{
		AS_NAMESPACE_QUALIFIER asCStableIdentityRegistry Registry;
		AS_NAMESPACE_QUALIFIER asSStableKey Owner;
		CHECK(Registry.InternNominalType(NominalDescriptor(TEXT("AdapterOwner")), Owner) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		AS_NAMESPACE_QUALIFIER asSStableKey VoidType;
		CHECK(Registry.InternTypeUse(PrimitiveUse(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Void), VoidType) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		AS_NAMESPACE_QUALIFIER asSFunctionIdentityDescriptor Function;
		Function.StableScope = TEXT("identity-tests");
		Function.Owner = Owner;
		Function.Kind = AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind::Method;
		Function.Name = TEXT("Reset");
		Function.ReturnType = VoidType;
		AS_NAMESPACE_QUALIFIER asSStableKey FunctionKey;
		CHECK(Registry.InternFunction(Function, FunctionKey) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));

		const FAngelscriptStableTypeKey CoreType =
			FAngelscriptArtifactIdentityBuilder::ProjectTypeKey(Owner);
		const FAngelscriptStableFunctionKey CoreFunction =
			FAngelscriptArtifactIdentityBuilder::ProjectFunctionKey(FunctionKey);
		CHECK(CoreType.Hash.ToHexString() == Owner.ToHexString());
		CHECK(CoreFunction.Hash.ToHexString() == FunctionKey.ToHexString());
	}

}
