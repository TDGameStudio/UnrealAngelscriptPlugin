#include "TestHarness.h"
#include "as_definitions.h"
#include "as_property.h"
#include "as_scriptengine.h"
#include "frontend/AST/as_type_context.h"
#include "Misc/ScopeExit.h"
#include <thread>
#include <vector>


namespace GlobalDefinitionsTestHelpers
{
struct FFixture
{
	TSharedRef<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe> Context = MakeShared<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe>();
	TUniquePtr<asCDefinitions> Set = asCDefinitions::Create();
	AS_NAMESPACE_QUALIFIER asSStableKey Key, TypeKey;
	asCGlobalProperty* Global = nullptr;
	asEDefinitionResult Create(const TCHAR* Name = TEXT("Answer"), const TCHAR* Scope = TEXT("N"))
	{
Set->SetIdentityContext(Context);
		auto& Registry = Context->GetIdentityRegistry();
		asSDeclarationIdentityDescriptor Namespace;
		Namespace.StableScope = TEXT("global-tests"); Namespace.Kind = asEDeclarationIdentityKind::Namespace; Namespace.Name = Scope;
		asSStableKey Owner;
		if (Registry.InternDeclaration(Namespace, Owner) != asETypeIdentityStatus::Succeeded) return asEDefinitionResult::InvalidArgument;
		asSDeclarationIdentityDescriptor Declaration;
		Declaration.StableScope = Namespace.StableScope; Declaration.Kind = asEDeclarationIdentityKind::GlobalVariable;
		Declaration.Name = Name; Declaration.Owner = Owner;
		if (Registry.InternDeclaration(Declaration, Key) != asETypeIdentityStatus::Succeeded) return asEDefinitionResult::InvalidArgument;
		asSStableTypeUseDescriptor Type;
		Type.Kind = asETypeUseKind::Primitive; Type.Primitive = asEPrimitiveType::Int32; Type.Qualifiers = asETypeUseQualifiers::Const;
		if (Registry.InternTypeUse(Type, TypeKey) != asETypeIdentityStatus::Succeeded) return asEDefinitionResult::InvalidArgument;
		return Set->CreateGlobalProperty(Key, TypeKey, TCHAR_TO_UTF8(Name), TCHAR_TO_UTF8(Scope), Set->Primitive(ttInt, true), Global);
	}
	bool Freeze() { return Set->FinalizeLayouts() == asEDefinitionResult::Succeeded && Set->Freeze() == asEDefinitionResult::Succeeded; }
};
struct FEngine
{
	asCScriptEngine* Ptr = static_cast<asCScriptEngine*>(asCreateScriptEngine());
	~FEngine() { if (Ptr) Ptr->ShutDownAndRelease(); }
};


TEST_CASE("AngelscriptCore.Definitions.GlobalDefinitions.ScriptIntegralConstantFactsFreezeWithoutRuntimeCells", "[Definitions][GlobalDefinitions]")
{
	FFixture Fixture, Foreign;
	CHECK(Fixture.Create() == asEDefinitionResult::Succeeded);
	CHECK(Foreign.Create() == asEDefinitionResult::Succeeded);
	CHECK(Fixture.Set->SetScriptGlobalConstant(*Fixture.Global, 42) == asEDefinitionResult::Succeeded);
	CHECK_FALSE(Fixture.Global->IsNativeDeclaration());
	CHECK(Fixture.Global->isPureConstant);
	CHECK(Fixture.Global->storage == asQWORD(42));
	CHECK(Fixture.Global->GetAddressOfValue() == nullptr);
	CHECK(Fixture.Global->GetRegisteredAddress() == nullptr);
	CHECK(Foreign.Set->SetScriptGlobalConstant(*Fixture.Global, 99) == asEDefinitionResult::ForeignOwner);
	CHECK(Fixture.Freeze());
	CHECK(Fixture.Set->SetScriptGlobalConstant(*Fixture.Global, 99) == asEDefinitionResult::InvalidState);
	asCGlobalProperty* Global = Fixture.Global;
	Global->AddRef();
	ON_SCOPE_EXIT { Global->Release(); };
	{
		FEngine Engine;
		CHECK(Engine.Ptr->RegisterExternalDefinitions(MoveTemp(Fixture.Set)) == asERegistrationResult::Succeeded);
		CHECK(Engine.Ptr->FindBoundGlobalStorage(Global->GetStableKey()) == nullptr);
	}
	CHECK(Global->isPureConstant);
	CHECK(Global->storage == asQWORD(42));
}

TEST_CASE("AngelscriptCore.Definitions.GlobalDefinitions.DetachedGlobalMetadataDoesNotAllocateExecutableStorage", "[Definitions][GlobalDefinitions]")
{
	FFixture Fixture;
	CHECK(Fixture.Create() == asEDefinitionResult::Succeeded);
	CHECK(Fixture.Freeze());
	CHECK(Fixture.Set->GetGlobalProperties().Num() == 1);
	CHECK(Fixture.Global == Fixture.Set->FindGlobalProperty(Fixture.Key));
	CHECK(Fixture.Global->GetStableKey() == Fixture.Key);
	CHECK(Fixture.Global->type.IsReadOnly());
	CHECK(Fixture.Global->type.GetTokenType() == ttInt);
	CHECK(Fixture.Global->GetAddressOfValue() == nullptr);
	CHECK(Fixture.Global->GetRegisteredAddress() == nullptr);
	CHECK(Fixture.Global->GetInitFunc() == nullptr);
}

TEST_CASE("AngelscriptCore.Definitions.GlobalDefinitions.GlobalOnlyLeaseRetainsImageAfterProducerAndEngineDestruction", "[Definitions][GlobalDefinitions]")
{
	FFixture Fixture;
	CHECK(Fixture.Create() == asEDefinitionResult::Succeeded);
	CHECK(Fixture.Freeze());
	asCGlobalProperty* Global = Fixture.Global;
	{
		FEngine Engine;
		CHECK(Engine.Ptr->RegisterExternalDefinitions(MoveTemp(Fixture.Set)) == asERegistrationResult::Succeeded);
		CHECK(Global == Engine.Ptr->FindGlobalProperty("N", "Answer"));
		CHECK(Global->name == "Answer");
		CHECK(Fixture.Set.Get() == nullptr);
	}
}

TEST_CASE("AngelscriptCore.Definitions.GlobalDefinitions.MutableGlobalAndVoidTypeAreRejectedWithoutPublication", "[Definitions][GlobalDefinitions]")
{
	FFixture Fixture;
	CHECK(Fixture.Create() == asEDefinitionResult::Succeeded);
	auto Set = asCDefinitions::Create(); Set->SetIdentityContext(Fixture.Context);
	asCGlobalProperty* Rejected = nullptr;
	CHECK(Set->CreateGlobalProperty(Fixture.Key, Fixture.TypeKey, "Answer", "N", Set->Primitive(ttInt), Rejected) == asEDefinitionResult::InvalidSignature);
	CHECK(Rejected == nullptr);
	CHECK(Set->CreateGlobalProperty(Fixture.Key, Fixture.TypeKey, "Answer", "N", Set->Primitive(ttVoid, true), Rejected) == asEDefinitionResult::InvalidSignature);
	CHECK(Set->GetGlobalProperties().Num() == 0);
}

TEST_CASE("AngelscriptCore.Definitions.GlobalDefinitions.WrongKeyRoleNameNamespaceAndTypeAreRejected", "[Definitions][GlobalDefinitions]")
{
	FFixture Fixture;
	CHECK(Fixture.Create() == asEDefinitionResult::Succeeded);
	for (int Case = 0; Case < 4; ++Case)
	{
		auto Set = asCDefinitions::Create(); Set->SetIdentityContext(Fixture.Context);
		asCGlobalProperty* Rejected = nullptr;
		const auto Status = Set->CreateGlobalProperty(Case == 0 ? Fixture.TypeKey : Fixture.Key, Fixture.TypeKey,
			Case == 1 ? "Other" : "Answer", Case == 2 ? "Other" : "N", Set->Primitive(Case == 3 ? ttFloat32 : ttInt, true), Rejected);
		CHECK(Status == asEDefinitionResult::InvalidSignature);
		CHECK(Rejected == nullptr);
		CHECK(Set->GetGlobalProperties().Num() == 0);
	}
}

TEST_CASE("AngelscriptCore.Definitions.GlobalDefinitions.FrozenGlobalMutationIsRejectedByRegistration", "[Definitions][GlobalDefinitions]")
{
	FFixture Fixture;
	CHECK(Fixture.Create() == asEDefinitionResult::Succeeded);
	CHECK(Fixture.Freeze());
	Fixture.Global->type = Fixture.Set->Primitive(ttFloat32, true);
	FEngine Engine;
	CHECK(Engine.Ptr->RegisterExternalDefinitions(MoveTemp(Fixture.Set)) == asERegistrationResult::InvalidIdentity);
	CHECK(Engine.Ptr->FindGlobalProperty("N", "Answer") == nullptr);
	CHECK(Fixture.Set.Get() == nullptr);
}

TEST_CASE("AngelscriptCore.Definitions.GlobalDefinitions.DuplicateGlobalRegistrationDoesNotPublishNewImage", "[Definitions][GlobalDefinitions]")
{
	FFixture First, Second;
	CHECK(First.Create() == asEDefinitionResult::Succeeded);
	CHECK(Second.Create() == asEDefinitionResult::Succeeded);
	CHECK((First.Freeze() && Second.Freeze()));
	FEngine Engine;
	CHECK(Engine.Ptr->RegisterExternalDefinitions(MoveTemp(First.Set)) == asERegistrationResult::Succeeded);
	CHECK(Engine.Ptr->RegisterExternalDefinitions(MoveTemp(Second.Set)) == asERegistrationResult::IdentityConflict);
	CHECK(First.Global == Engine.Ptr->FindGlobalProperty("N", "Answer"));
	CHECK(Second.Set.Get() == nullptr);
}

TEST_CASE("AngelscriptCore.Definitions.GlobalDefinitions.GlobalExternalReferencesAreConcurrentWithoutGraphCycles", "[Definitions][GlobalDefinitions]")
{
	FFixture Fixture;
	CHECK(Fixture.Create() == asEDefinitionResult::Succeeded);
	CHECK(Fixture.Freeze());
	std::vector<std::thread> Workers;
	for (int Index = 0; Index < 8; ++Index) Workers.emplace_back([&Fixture]() {
		for (int Iteration = 0; Iteration < 1000; ++Iteration) { Fixture.Global->AddRef(); Fixture.Global->Release(); }
	});
	for (auto& Worker : Workers) Worker.join();
	REQUIRE(Fixture.Set.Get() != nullptr);
	CHECK(Fixture.Global->name == "Answer");
}
}

