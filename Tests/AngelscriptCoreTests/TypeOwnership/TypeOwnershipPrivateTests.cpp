#include "TestHarness.h"
#include "TypeOwnershipTestSupport.h"
#include "as_builder.h"
#include "as_objecttype.h"
#include "as_scriptengine.h"
#include "frontend/AST/as_type_context.h"


namespace PrivateTestHelpers
{
struct FArrayHost
{
	TSharedRef<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe> Context =
		MakeShared<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe>();
	TUniquePtr<asCDefinitions> Set = MakeUnique<asCDefinitions>();
	asCObjectType* Template = nullptr;

	bool Initialize()
	{
		if (Set->SetIdentityContext(Context) != asEDefinitionResult::Succeeded) return false;
		asSNominalTypeDescriptor Descriptor;
		Descriptor.StableScope = TEXT("type-ownership-private-host");
		Descriptor.Kind = asETypeDeclKind::Struct;
		Descriptor.Name = TEXT("array");
		Descriptor.GenericArity = 1;
		asSStableKey Key;
		if (Context->GetIdentityRegistry().InternNominalType(Descriptor, Key) != asETypeIdentityStatus::Succeeded)
		{
			return false;
		}
		if (Set->CreateObjectType(Key, "array", "", asOBJ_VALUE | asOBJ_TEMPLATE, Template) != asEDefinitionResult::Succeeded)
		{
			return false;
		}
		if (Set->SetTypeDeclarationFacts(*Template, asETypeDeclKind::Struct, 1) != asEDefinitionResult::Succeeded)
		{
			return false;
		}
		return Set->SetFixedTemplateLayout(*Template, 16, 8) == asEDefinitionResult::Succeeded
			&& Set->FinalizeLayouts() == asEDefinitionResult::Succeeded
			&& Set->Freeze() == asEDefinitionResult::Succeeded;
	}
};

static asCObjectType* FindType(asCDefinitions& Definitions, const char* Name)
{
	return TypeOwnershipTest::FindSetType(Definitions, Name);
}



TEST_CASE("AngelscriptCore.TypeOwnership.Private.ScriptThingIsolation", "[TypeOwnership][Private]")
{
	using namespace TypeOwnershipTest;
	TSharedRef<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe> ContextA =
		MakeShared<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe>();
	TSharedRef<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe> ContextB =
		MakeShared<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe>();
	FSourceExecutionInput InputA(TEXT("class ScriptThing { int Value; }"), ContextA, nullptr);
	FSourceExecutionInput InputB(TEXT("class ScriptThing { int Value; }"), ContextB, nullptr);
	TUniquePtr<asCBuilder> BuilderA;
	TUniquePtr<asCBuilder> BuilderB;
	asCObjectType* TypeA = nullptr;
	asCObjectType* TypeB = nullptr;
	CHECK(CompileScriptThing(TEXT("type-ownership-private-a"), InputA, BuilderA, TypeA));
	CHECK(CompileScriptThing(TEXT("type-ownership-private-b"), InputB, BuilderB, TypeB));
	CHECK(TypeA != TypeB);
	CHECK_FALSE(TypeA->GetStableKey() == TypeB->GetStableKey());
	FNativeEngineOwner EngineA;
	FNativeEngineOwner EngineB;
	CHECK(RegisterCompiledDefinitions(*EngineA.Ptr, *BuilderA) == asERegistrationResult::Succeeded);
	CHECK(RegisterCompiledDefinitions(*EngineB.Ptr, *BuilderB) == asERegistrationResult::Succeeded);
	CHECK(TypeA->GetEngine() == EngineA.Ptr);
	CHECK(TypeB->GetEngine() == EngineB.Ptr);
	CHECK(TypeA->GetTypeId() != TypeB->GetTypeId());
	CHECK(EngineA.Ptr->FindType("", "ScriptThing") == TypeA);
	CHECK(EngineB.Ptr->FindType("", "ScriptThing") == TypeB);
	CHECK(EngineA.Ptr->GetTypeInfoById(TypeA->GetTypeId()) == TypeA);
	CHECK(EngineB.Ptr->GetTypeInfoById(TypeA->GetTypeId()) == nullptr);
	CHECK(EngineA.Ptr->GetTypeInfoById(TypeB->GetTypeId()) == nullptr);
	CHECK(RegisterCompiledDefinitions(*EngineB.Ptr, *BuilderA) == asERegistrationResult::InvalidArgument);
}

TEST_CASE("AngelscriptCore.TypeOwnership.Private.SpecializationStaysWithEngine", "[TypeOwnership][Private]")
{
	FArrayHost HostA;
	FArrayHost HostB;
	CHECK(HostA.Initialize());
	CHECK(HostB.Initialize());
	FSourceExecutionInput InputA(TEXT("class ScriptThing { int[] Values; }"), HostA.Context, HostA.Set.Get());
	FSourceExecutionInput InputB(TEXT("class ScriptThing { int[] Values; }"), HostB.Context, HostB.Set.Get());
	InputA.Options.StableScope = TEXT("type-ownership-private-spec-a");
	InputB.Options.StableScope = TEXT("type-ownership-private-spec-b");
	TUniquePtr<asCBuilder> BuilderA = MakeUnique<asCBuilder>(InputA.Sources, InputA.Options);
	TUniquePtr<asCBuilder> BuilderB = MakeUnique<asCBuilder>(InputB.Sources, InputB.Options);
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(*BuilderA)))); CHECK(BuilderA->RunThrough()); }
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(*BuilderB)))); CHECK(BuilderB->RunThrough()); }
	asCObjectType* ThingA = FindType(*BuilderA->GetDefinitions(), "ScriptThing");
	asCObjectType* ThingB = FindType(*BuilderB->GetDefinitions(), "ScriptThing");
	REQUIRE(ThingA != nullptr);
	REQUIRE(ThingB != nullptr);
	asCObjectType* SpecA = static_cast<asCObjectType*>(ThingA->properties[0]->type.GetTypeInfo());
	asCObjectType* SpecB = static_cast<asCObjectType*>(ThingB->properties[0]->type.GetTypeInfo());
	REQUIRE(SpecA != nullptr);
	REQUIRE(SpecB != nullptr);
	REQUIRE(SpecA->GetTemplateDefinition() != nullptr);
	CHECK(SpecA != SpecB);
	FNativeEngineOwner EngineA;
	FNativeEngineOwner EngineB;
	CHECK(EngineA.Ptr->RegisterExternalDefinitions(MoveTemp(HostA.Set)) == asERegistrationResult::Succeeded);
	CHECK(RegisterCompiledDefinitions(*EngineA.Ptr, *BuilderA) == asERegistrationResult::Succeeded);
	CHECK(EngineB.Ptr->RegisterExternalDefinitions(MoveTemp(HostB.Set)) == asERegistrationResult::Succeeded);
	CHECK(RegisterCompiledDefinitions(*EngineB.Ptr, *BuilderB) == asERegistrationResult::Succeeded);
	CHECK(SpecA->GetEngine() == EngineA.Ptr);
	CHECK(SpecB->GetEngine() == EngineB.Ptr);
	CHECK(EngineA.Ptr->FindType(SpecA->GetStableKey()) == SpecA);
	CHECK(EngineB.Ptr->FindType(SpecB->GetStableKey()) == SpecB);
	CHECK(EngineA.Ptr->FindType(SpecB->GetStableKey()) != SpecB);
	CHECK(EngineB.Ptr->FindType(SpecA->GetStableKey()) != SpecA);
	CHECK(EngineB.Ptr->GetTypeInfoById(SpecA->GetTypeId()) == nullptr);
	CHECK(EngineA.Ptr->GetTypeInfoById(SpecB->GetTypeId()) == nullptr);
}
}

