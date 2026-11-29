#include "TestHarness.h"
#include "NativeDetachedDefinitionTestSupport.h"
#include "as_metadata_fingerprint.h"
#include "as_scriptengine.h"
#include "Async/ParallelFor.h"


TEST_CASE("AngelscriptCore.Definitions.VMDetachedMetadata.HandBuiltCounterNeedsNoEngineOrNumericIds", "[Definitions][VMDetachedMetadata]")
{
	FDetachedDefinitionFixture Fixture;
	asCObjectType* Counter = Fixture.DefineType(TEXT("Counter"), TEXT("Gameplay"), asOBJ_REF | asOBJ_SCRIPT_OBJECT);
	REQUIRE(Counter != nullptr);
	asCObjectProperty* Value = Fixture.DefineProperty(*Counter, "Value", Fixture.Set->Primitive(ttInt));
	REQUIRE(Value != nullptr);
	asCScriptFunction* Read = Fixture.DefineFunction(
		TEXT("Read"), TEXT("Gameplay"), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {}, Counter);
	REQUIRE(Read != nullptr);
	asSDefinitionParameter Parameter;
	Parameter.Name = "Amount";
	Parameter.Type = Fixture.Set->Primitive(ttInt);
	Parameter.Type.MakeReference(true);
	Parameter.Flags = asTM_INREF;
	asCScriptFunction* Global = Fixture.DefineFunction(
		TEXT("Add"), TEXT("Gameplay"), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), MakeArrayView(&Parameter, 1));
	REQUIRE(Global != nullptr);
	CHECK(Fixture.FinalizeAndFreeze());
	AS_NAMESPACE_QUALIFIER asSSchemaHash Schema;
	CHECK(Counter->TryGetSchemaHash(Schema) == AS_NAMESPACE_QUALIFIER asEFingerprintStatus::Succeeded);
	CHECK_FALSE(Schema.Digest.IsZero());
	CHECK(Counter->GetMethodByIndex(0) == Read);
	CHECK(Read->GetObjectType() == Counter);
	CHECK(Counter->GetEngine() == nullptr);
	CHECK(Read->GetEngine() == nullptr);
	CHECK(Counter->GetTypeId() < 0);
	CHECK(Read->GetId() <= 0);
	CHECK(FString(ANSI_TO_TCHAR(Counter->GetNamespace())) == FString(TEXT("Gameplay")));
}

TEST_CASE("AngelscriptCore.Definitions.VMDetachedMetadata.OrdinaryFunctionKeyCanAgreeWhenReturnTypeDiffers", "[Definitions][VMDetachedMetadata]")
{
	FDetachedDefinitionFixture IntReturn;
	IntReturn.Scope = TEXT("vm-detached.return");
	asCObjectType* LeftOwner = IntReturn.DefineType(TEXT("Owner"), TEXT(""), asOBJ_REF | asOBJ_SCRIPT_OBJECT);
	asCScriptFunction* Left = IntReturn.DefineFunction(
		TEXT("Read"), TEXT(""), asFUNC_SCRIPT, IntReturn.Set->Primitive(ttInt), {}, LeftOwner);
	REQUIRE(Left != nullptr);
	CHECK(IntReturn.FinalizeAndFreeze());

	FDetachedDefinitionFixture Int64Return;
	Int64Return.Scope = TEXT("vm-detached.return");
	asCObjectType* RightOwner = Int64Return.DefineType(TEXT("Owner"), TEXT(""), asOBJ_REF | asOBJ_SCRIPT_OBJECT);
	asCScriptFunction* Right = Int64Return.DefineFunction(
		TEXT("Read"), TEXT(""), asFUNC_SCRIPT, Int64Return.Set->Primitive(ttInt64), {}, RightOwner);
	REQUIRE(Right != nullptr);
	CHECK(Int64Return.FinalizeAndFreeze());
	CHECK(Left->GetStableKey() == Right->GetStableKey());
	AS_NAMESPACE_QUALIFIER asSSchemaHash LeftSchema;
	AS_NAMESPACE_QUALIFIER asSSchemaHash RightSchema;
	TConstArrayView<uint8> LeftWitness;
	TConstArrayView<uint8> RightWitness;
	CHECK(LeftOwner->TryGetSchemaHash(LeftSchema, &LeftWitness) == AS_NAMESPACE_QUALIFIER asEFingerprintStatus::Succeeded);
	CHECK(RightOwner->TryGetSchemaHash(RightSchema, &RightWitness) == AS_NAMESPACE_QUALIFIER asEFingerprintStatus::Succeeded);
	CHECK(CompareSchemaFingerprints(LeftSchema, LeftWitness, RightSchema, RightWitness) == AS_NAMESPACE_QUALIFIER asEFingerprintEquality::Different);
}

TEST_CASE("AngelscriptCore.Definitions.VMDetachedMetadata.ShellFreezeStillRejectsFingerprints", "[Definitions][VMDetachedMetadata]")
{
	auto Set = asCDefinitions::Create();
	asCObjectType* Type = nullptr;
	uint8 Bytes[32] = {};
	Bytes[0] = 9;
	AS_NAMESPACE_QUALIFIER asSStableKey Key;
	CHECK(AS_NAMESPACE_QUALIFIER asSStableKey::TryCreate(MakeArrayView(Bytes), Key));
	CHECK(Set->CreateObjectType(Key, "Shell", "", asOBJ_VALUE | asOBJ_SCRIPT_OBJECT, Type) == asEDefinitionResult::Succeeded);
	CHECK(Set->FinalizeLayouts() == asEDefinitionResult::Succeeded);
	CHECK(Set->Freeze() == asEDefinitionResult::Succeeded);
	AS_NAMESPACE_QUALIFIER asSSchemaHash Schema;
	CHECK(Type->TryGetSchemaHash(Schema) == AS_NAMESPACE_QUALIFIER asEFingerprintStatus::UnauthenticatedDefinition);
}

TEST_CASE("AngelscriptCore.Definitions.VMDetachedMetadata.FunctionLeaseRetainsOwnerAfterFixtureRelease", "[Definitions][VMDetachedMetadata]")
{
	FDetachedDefinitionFixture Fixture;
	asCObjectType* Type = Fixture.DefineType(TEXT("Node"), TEXT("Graph"), asOBJ_REF | asOBJ_SCRIPT_OBJECT);
	asCScriptFunction* Method = Fixture.DefineFunction(
		TEXT("Next"), TEXT("Graph"), asFUNC_SCRIPT, asCDataType::CreateObjectHandle(Type, false), {}, Type);
	CHECK(Fixture.FinalizeAndFreeze());
	CHECK(Method->GetObjectType() == Type);
	CHECK(FString(ANSI_TO_TCHAR(Type->GetNamespace())) == FString(TEXT("Graph")));
	REQUIRE(Fixture.Set.Get() != nullptr);
}

TEST_CASE("AngelscriptCore.Definitions.VMDetachedMetadata.ConcurrentLeaseReleaseFromHeldReference", "[Definitions][VMDetachedMetadata]")
{
	FDetachedDefinitionFixture Fixture;
	asCObjectType* Type = Fixture.DefineType(TEXT("Held"), TEXT(""), asOBJ_REF | asOBJ_SCRIPT_OBJECT);
	CHECK(Fixture.FinalizeAndFreeze());
	std::atomic<int32> Extra{0};
	ParallelFor(8, [&](int32)
	{
		Type->AddRef();
		Extra.fetch_add(1);
		Type->Release();
	});
	CHECK(Extra.load() == 8);
	REQUIRE(Fixture.Set.Get() != nullptr);
	CHECK(FString(ANSI_TO_TCHAR(Type->GetName())) == FString(TEXT("Held")));
}

TEST_CASE("AngelscriptCore.Definitions.VMDetachedMetadata.InvalidSignatureAndFrozenMutationLeaveCountsUnchanged", "[Definitions][VMDetachedMetadata]")
{
	FDetachedDefinitionFixture Fixture;
	asCObjectType* Type = Fixture.DefineType(TEXT("Owner"), TEXT(""), asOBJ_REF | asOBJ_SCRIPT_OBJECT);
	REQUIRE(Type != nullptr);
	const int32 TypeCount = Fixture.Set->GetTypes().Num();
	const int32 FunctionCount = Fixture.Set->GetFunctions().Num();
	asCScriptFunction* Rejected = Fixture.DefineFunction(
		TEXT("Bad"), TEXT(""), asFUNC_SCRIPT, asCDataType(), {}, Type);
	CHECK(Rejected == nullptr);
	CHECK(Fixture.Set->GetTypes().Num() == TypeCount);
	CHECK(Fixture.Set->GetFunctions().Num() == FunctionCount);
	CHECK(Fixture.FinalizeAndFreeze());
	asCObjectProperty* Late = nullptr;
	CHECK(Fixture.Set->AddProperty(*Type, "Late", Fixture.Set->Primitive(ttInt), Late) == asEDefinitionResult::InvalidState);
	CHECK(static_cast<int32>(Type->GetPropertyCount()) == 0);
}

