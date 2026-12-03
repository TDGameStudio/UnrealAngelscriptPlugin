#include "TestHarness.h"
#include "VM/NativeVMTestSupport.h"
#include "as_configgroup.h"
#include "as_objecttype.h"
#include "as_scriptengine.h"

namespace AngelscriptCoreTests_Registration_ConfigGroupLifecycleTests
{
	TEST_CASE("AngelscriptCore.Registration.ConfigGroup.EngineRetiredStubContract", "[Registration][ConfigGroup]")
	{
		FNativeEngineOwner Engine;
		// Engine-level config group APIs are retired no-ops in this fork
		CHECK(Engine.Ptr->BeginConfigGroup("GroupA") == asSUCCESS);
		CHECK(Engine.Ptr->EndConfigGroup() == asSUCCESS);
		CHECK(Engine.Ptr->RemoveConfigGroup("GroupA") == asSUCCESS);
	}

	TEST_CASE("AngelscriptCore.Registration.ConfigGroup.AddTypeFindTypeAndHasLiveObjects", "[Registration][ConfigGroup]")
	{
		FDetachedDefinitionFixture Fixture;
		Fixture.Scope = TEXT("config-group-types");
		asCObjectType* ItemType = Fixture.DefineType(TEXT("FGroupItem"), TEXT(""), asOBJ_VALUE | asOBJ_POD);
		REQUIRE(ItemType != nullptr);
		REQUIRE(Fixture.Set->SetNativeLayout(*ItemType, sizeof(int32), alignof(int32)) == asEDefinitionResult::Succeeded);
		REQUIRE(Fixture.FinalizeAndFreeze());

		asCConfigGroup Group;
		Group.groupName = "TestGroup";
		CHECK(Group.FindType("FGroupItem") == nullptr);
		CHECK_FALSE(Group.HasLiveObjects());

		Group.AddType(ItemType);
		CHECK(Group.FindType("FGroupItem") == ItemType);
		CHECK(Group.FindType("NonExistent") == nullptr);
		CHECK_FALSE(Group.HasLiveObjects());

		// Cleanly detach before Fixture releases definitions
		Group.typesByName.EraseAll();
	}

	TEST_CASE("AngelscriptCore.Registration.ConfigGroup.DirectRefCountAndDeduplication", "[Registration][ConfigGroup]")
	{
		asCConfigGroup BaseGroup;
		BaseGroup.groupName = "Base";
		asCConfigGroup DependentGroup;
		DependentGroup.groupName = "Dependent";

		const int InitialRef = BaseGroup.refCount;
		DependentGroup.RefConfigGroup(&BaseGroup);
		CHECK(BaseGroup.refCount == InitialRef + 1);

		// Duplicate RefConfigGroup should not double-increment refCount
		DependentGroup.RefConfigGroup(&BaseGroup);
		CHECK(BaseGroup.refCount == InitialRef + 1);

		// Self-reference is ignored
		BaseGroup.RefConfigGroup(&BaseGroup);
		CHECK(BaseGroup.refCount == InitialRef + 1);

		// Cleanly release before destruction
		DependentGroup.referencedConfigGroups.SetLength(0);
		BaseGroup.Release();
	}
}
