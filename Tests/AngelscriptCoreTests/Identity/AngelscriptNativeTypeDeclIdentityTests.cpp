#include "TestHarness.h"

#include "frontend/Sema/as_type_identity.h"


namespace TypeDeclIdentityTests
{
	static AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor MakeDescriptor()
	{
		AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor Descriptor;
		Descriptor.StableScope = TEXT("game");
		Descriptor.NamespacePath = {TEXT("Gameplay"), TEXT("Items")};
		Descriptor.Kind = AS_NAMESPACE_QUALIFIER asETypeDeclKind::Class;
		Descriptor.Name = TEXT("InventoryItem");
		return Descriptor;
	}

	TEST_CASE("AngelscriptCore.Identity.IdentityTypeDecl.NominalIdentityIsDeterministicAndSemantic", "[Identity][IdentityTypeDecl]")
	{
		AS_NAMESPACE_QUALIFIER asCStableIdentityRegistry Registry;
		AS_NAMESPACE_QUALIFIER asSStableKey Baseline;
		AS_NAMESPACE_QUALIFIER asSStableKey Duplicate;
		CHECK(Registry.InternNominalType(MakeDescriptor(), Baseline) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK(Registry.InternNominalType(MakeDescriptor(), Duplicate) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK(Baseline == Duplicate);
		CHECK(Registry.GetIdentityCount() == 1u);

		TArray<AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor> Variants;
		AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor Scope = MakeDescriptor();
		Scope.StableScope = TEXT("plugin");
		Variants.Add(Scope);
		AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor Namespace = MakeDescriptor();
		Namespace.NamespacePath = {TEXT("Editor")};
		Variants.Add(Namespace);
		AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor Kind = MakeDescriptor();
		Kind.Kind = AS_NAMESPACE_QUALIFIER asETypeDeclKind::Struct;
		Variants.Add(Kind);
		AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor Name = MakeDescriptor();
		Name.Name = TEXT("Weapon");
		Variants.Add(Name);
		AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor Arity = MakeDescriptor();
		Arity.GenericArity = 1;
		Variants.Add(Arity);

		for (const AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor& Variant : Variants)
		{
			AS_NAMESPACE_QUALIFIER asSStableKey Key;
			CHECK(Registry.InternNominalType(Variant, Key) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
			CHECK_FALSE(Baseline == Key);
		}
	}

	TEST_CASE("AngelscriptCore.Identity.IdentityTypeDecl.UnstableDeclarationsAreExplicitlyNonCacheable", "[Identity][IdentityTypeDecl]")
	{
		AS_NAMESPACE_QUALIFIER asCStableIdentityRegistry Registry;
		for (const AS_NAMESPACE_QUALIFIER asETypeDeclOrigin Origin : {
			AS_NAMESPACE_QUALIFIER asETypeDeclOrigin::Local,
			AS_NAMESPACE_QUALIFIER asETypeDeclOrigin::Anonymous,
			AS_NAMESPACE_QUALIFIER asETypeDeclOrigin::Recovery})
		{
			AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor Descriptor = MakeDescriptor();
			Descriptor.Origin = Origin;
			AS_NAMESPACE_QUALIFIER asSStableKey Key;
			CHECK(Registry.InternNominalType(Descriptor, Key) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::NonCacheable));
			CHECK(Key.IsZero());
		}
		CHECK(Registry.GetIdentityCount() == 0u);
	}

	TEST_CASE("AngelscriptCore.Identity.IdentityTypeDecl.GeneratedNominalsRequireAStableGeneratorIdentity", "[Identity][IdentityTypeDecl]")
	{
		AS_NAMESPACE_QUALIFIER asCStableIdentityRegistry Registry;
		AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor Generated = MakeDescriptor();
		Generated.Origin = AS_NAMESPACE_QUALIFIER asETypeDeclOrigin::StableGenerated;
		AS_NAMESPACE_QUALIFIER asSStableKey Rejected;
		CHECK(Registry.InternNominalType(Generated, Rejected) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::InvalidDescriptor));
		CHECK(Rejected.IsZero());

		Generated.StableGeneratorIdentity = TEXT("reflection:v4:InventoryItem");
		AS_NAMESPACE_QUALIFIER asSStableKey First;
		CHECK(Registry.InternNominalType(Generated, First) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		Generated.StableGeneratorIdentity = TEXT("reflection:v5:InventoryItem");
		AS_NAMESPACE_QUALIFIER asSStableKey Second;
		CHECK(Registry.InternNominalType(Generated, Second) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded));
		CHECK_FALSE(First == Second);
	}

	TEST_CASE("AngelscriptCore.Identity.IdentityTypeDecl.InvalidEnumsAndBudgetsFailWithoutPublishingKeys", "[Identity][IdentityTypeDecl]")
	{
		AS_NAMESPACE_QUALIFIER asCStableIdentityRegistry Registry;
		TArray<AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor> InvalidDescriptors;
		AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor InvalidKind = MakeDescriptor();
		InvalidKind.Kind = static_cast<AS_NAMESPACE_QUALIFIER asETypeDeclKind>(255);
		InvalidDescriptors.Add(InvalidKind);
		AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor InvalidOrigin = MakeDescriptor();
		InvalidOrigin.Origin = static_cast<AS_NAMESPACE_QUALIFIER asETypeDeclOrigin>(255);
		InvalidDescriptors.Add(InvalidOrigin);
		AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor EmptyScope = MakeDescriptor();
		EmptyScope.StableScope.Reset();
		InvalidDescriptors.Add(EmptyScope);
		AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor EmptyPathSegment = MakeDescriptor();
		EmptyPathSegment.NamespacePath = {TEXT("Gameplay"), TEXT("")};
		InvalidDescriptors.Add(EmptyPathSegment);

		for (const AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor& Descriptor : InvalidDescriptors)
		{
			AS_NAMESPACE_QUALIFIER asSStableKey Key;
			CHECK(Registry.InternNominalType(Descriptor, Key) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::InvalidDescriptor));
			CHECK(Key.IsZero());
		}

		AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor TooManyNamespaces = MakeDescriptor();
		TooManyNamespaces.NamespacePath.SetNum(
			AS_NAMESPACE_QUALIFIER asCStableIdentityRegistry::MaxDescriptorEdges + 1);
		for (FString& Segment : TooManyNamespaces.NamespacePath)
		{
			Segment = TEXT("N");
		}
		AS_NAMESPACE_QUALIFIER asSStableKey Key;
		CHECK(Registry.InternNominalType(TooManyNamespaces, Key) == (AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::BudgetExceeded));
		CHECK(Registry.GetIdentityCount() == 0u);
	}

}
