#include "TestHarness.h"
#include "TypeOwnershipTestSupport.h"
#include "as_type_id_registry.h"

#include <memory>
#include <type_traits>


TEST_CASE("AngelscriptCore.TypeOwnership.TypeOwnershipDefinitionSet.UniqueCreate", "[TypeOwnership][TypeOwnershipDefinitionSet]")
{
	TUniquePtr<asCDefinitions> Created = asCDefinitions::Create();
	REQUIRE(Created.Get() != nullptr);
	CHECK(Created->GetState() == asEDefinitionState::Building);
}

TEST_CASE("AngelscriptCore.TypeOwnership.TypeOwnershipDefinitionSet.DiscardAfterAdopt", "[TypeOwnership][TypeOwnershipDefinitionSet]")
{
	using namespace TypeOwnershipTest;
	FDetachedDefinitionFixture Fixture;
	Fixture.Scope = TEXT("type-ownership-image");
	FPairMembers Pair;
	CHECK(AddPairType(Fixture, TEXT("Pair"), Pair, true));
	CHECK(Fixture.FinalizeAndFreeze());
	asCObjectType* Type = Pair.Type;
	asCScriptFunction* Sum = Pair.Sum;
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set)) == asERegistrationResult::Succeeded);
	CHECK(Fixture.Set.Get() == nullptr);
	REQUIRE(Type != nullptr);
	CHECK(Type->GetEngine() == Engine.Ptr);
	CHECK(Type->GetTypeId() > asTYPEID_LAST_PRIMITIVE);
	CHECK(BindPairMethods(*Engine.Ptr, Pair) == asEByteCodeLinkStatus::Succeeded);
	FTypeOwnershipPair Host;
	CHECK(ExecuteThiscall(Engine.Ptr, Pair.RunSum, Pair.Sum, Host) == PairSum);
	(void)Sum;
}

TEST_CASE("AngelscriptCore.TypeOwnership.TypeOwnershipDefinitionSet.NoSharedPtr", "[TypeOwnership][TypeOwnershipDefinitionSet]")
{
	static_assert(!std::is_base_of_v<std::enable_shared_from_this<asCDefinitions>, asCDefinitions>);
	static_assert(std::is_same_v<decltype(asCDefinitions::Create()), TUniquePtr<asCDefinitions>>);
	TUniquePtr<asCDefinitions> First = asCDefinitions::Create();
	TUniquePtr<asCDefinitions> Second = asCDefinitions::Create();
	CHECK(First.Get() != Second.Get());
	CHECK_FALSE(std::is_copy_constructible_v<asCDefinitions>);
}

TEST_CASE("AngelscriptCore.TypeOwnership.TypeOwnershipDefinitionSet.TwoUniqueHelpers", "[TypeOwnership][TypeOwnershipDefinitionSet]")
{
	using namespace TypeOwnershipTest;
	FDetachedDefinitionFixture First;
	FDetachedDefinitionFixture Second;
	First.Scope = TEXT("type-ownership-image-a");
	Second.Scope = TEXT("type-ownership-image-b");
	FPairMembers PairA;
	FPairMembers PairB;
	CHECK(AddPairType(First, TEXT("Pair"), PairA, true));
	CHECK(AddPairType(Second, TEXT("Pair"), PairB, true));
	CHECK(First.FinalizeAndFreeze());
	CHECK(Second.FinalizeAndFreeze());
	FNativeEngineOwner EngineA;
	FNativeEngineOwner EngineB;
	CHECK(RegisterCompiledDefinitions(*EngineA.Ptr, MoveTemp(First.Set)) == asERegistrationResult::Succeeded);
	CHECK(RegisterCompiledDefinitions(*EngineB.Ptr, MoveTemp(Second.Set)) == asERegistrationResult::Succeeded);
	CHECK(PairA.Type != PairB.Type);
	CHECK(PairA.Type->GetEngine() == EngineA.Ptr);
	CHECK(PairB.Type->GetEngine() == EngineB.Ptr);
	CHECK(BindPairMethods(*EngineA.Ptr, PairA) == asEByteCodeLinkStatus::Succeeded);
	CHECK(BindPairMethods(*EngineB.Ptr, PairB) == asEByteCodeLinkStatus::Succeeded);
	FTypeOwnershipPair Host;
	CHECK(ExecuteThiscall(EngineA.Ptr, PairA.RunSum, PairA.Sum, Host) == PairSum);
	CHECK(ExecuteThiscall(EngineB.Ptr, PairB.RunSum, PairB.Sum, Host) == PairSum);
}

