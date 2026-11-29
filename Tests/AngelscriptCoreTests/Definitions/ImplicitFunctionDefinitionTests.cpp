#include "TestHarness.h"
#include "Misc/ScopeExit.h"
#include "NativeEngineTestSupport.h"
#include "as_objecttype.h"
#include "as_scriptfunction.h"
#include "as_scriptengine.h"
#include "frontend/AST/as_type_context.h"


namespace ImplicitFunctionDefinitionsTestHelpers
{
struct FFixture
{
	TSharedRef<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe> Context = MakeShared<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe>();
	TUniquePtr<asCDefinitions> Set = asCDefinitions::Create();
	AS_NAMESPACE_QUALIFIER asSStableKey Void, Int, EnclosingKey;
	asCScriptFunction* Enclosing = nullptr;
	bool Initialize()
	{
if (Set->SetIdentityContext(Context) != asEDefinitionResult::Succeeded) return false;
		Context->InternPrimitiveTypeUse(asEPrimitiveType::Void, Void);
		Context->InternPrimitiveTypeUse(asEPrimitiveType::Int32, Int);
		asSFunctionIdentityDescriptor Identity;
		Identity.StableScope = TEXT("implicit-definition-test"); Identity.Name = TEXT("Enclosing");
		Identity.Kind = asEFunctionIdentityKind::Global; Identity.ReturnType = Void;
		return Context->GetIdentityRegistry().InternFunction(Identity, EnclosingKey) == asETypeIdentityStatus::Succeeded &&
			Set->CreateFunction(EnclosingKey, "Enclosing", "", asFUNC_SCRIPT, Enclosing) == asEDefinitionResult::Succeeded &&
			Set->DefineFunction(*Enclosing, Set->Primitive(ttVoid), {}) == asEDefinitionResult::Succeeded;
	}
};


TEST_CASE("AngelscriptCore.Definitions.ImplicitFunctionDefinitions.NamedFunctionIdentityRemainsStableAcrossContexts", "[Definitions][ImplicitFunctionDefinitions]")
{
	FFixture First, Second;
	CHECK((First.Initialize() && Second.Initialize()));
	CHECK(First.EnclosingKey == Second.EnclosingKey);
	asSFunctionIdentityDescriptor Observed;
	CHECK(First.Context->GetIdentityRegistry().ResolveFunction(First.EnclosingKey, Observed) == asETypeIdentityStatus::Succeeded);
	CHECK((Observed.Name == TEXT("Enclosing") && Observed.Owner.IsZero()));
}

TEST_CASE("AngelscriptCore.Definitions.ImplicitFunctionDefinitions.RetiredAnonymousKindCannotAcquireAFunctionIdentity", "[Definitions][ImplicitFunctionDefinitions]")
{
	FFixture Fixture; CHECK(Fixture.Initialize());
	asSFunctionIdentityDescriptor Identity;
	Identity.StableScope = TEXT("implicit-definition-test");
	Identity.Kind = static_cast<asEFunctionIdentityKind>(7); Identity.ReturnType = Fixture.Int;
	asSStableKey Rejected;
	CHECK(Fixture.Context->GetIdentityRegistry().InternFunction(Identity, Rejected) == asETypeIdentityStatus::InvalidDescriptor);
	Identity.Name = TEXT("Disguised");
	CHECK(Fixture.Context->GetIdentityRegistry().InternFunction(Identity, Rejected) == asETypeIdentityStatus::InvalidDescriptor);
	CHECK(Rejected.IsZero());
}

TEST_CASE("AngelscriptCore.Definitions.ImplicitFunctionDefinitions.NamedFunctionRegistersWithSamePointerAndRetainsItsDefinition", "[Definitions][ImplicitFunctionDefinitions]")
{
	FFixture Fixture; CHECK(Fixture.Initialize());
	CHECK(Fixture.Set->SetFunctionDeclarationFacts(*Fixture.Enclosing, static_cast<asEFunctionIdentityKind>(7)) == asEDefinitionResult::InvalidArgument);
	CHECK((Fixture.Set->FinalizeLayouts() == asEDefinitionResult::Succeeded && Fixture.Set->Freeze() == asEDefinitionResult::Succeeded));
	CHECK(Fixture.Set->ValidateFrozenDefinitions());
	asCScriptEngine* Engine = static_cast<asCScriptEngine*>(asCreateScriptEngine());
	ON_SCOPE_EXIT { Engine->ShutDownAndRelease(); };
	CHECK(Engine->RegisterExternalDefinitions(MoveTemp(Fixture.Set)) == asERegistrationResult::Succeeded);
	asCScriptFunction* Retained = Fixture.Enclosing;
	CHECK(Engine->FindFunction(Fixture.EnclosingKey) == Retained);
	Fixture.Set.Reset();
	CHECK((Retained->GetStableKey() == Fixture.EnclosingKey && Retained->name == "Enclosing"));
}

TEST_CASE("AngelscriptCore.Definitions.ImplicitFunctionDefinitions.ClassDefaultHasAnOwnerButIsNotAnOrdinaryMethod", "[Definitions][ImplicitFunctionDefinitions]")
{
FFixture Fixture; CHECK(Fixture.Initialize());
	asSNominalTypeDescriptor Record; Record.StableScope = TEXT("implicit-definition-test"); Record.Name = TEXT("Record"); Record.Kind = asETypeDeclKind::Class;
	asSStableKey RecordKey, FunctionKey; asCObjectType* Type = nullptr; asCScriptFunction* Function = nullptr;
	CHECK(Fixture.Context->GetIdentityRegistry().InternNominalType(Record, RecordKey) == asETypeIdentityStatus::Succeeded);
	CHECK(Fixture.Set->CreateObjectType(RecordKey, "Record", "", asOBJ_SCRIPT_OBJECT | asOBJ_REF, Type) == asEDefinitionResult::Succeeded);
	asSFunctionIdentityDescriptor Identity; Identity.StableScope = Record.StableScope; Identity.Owner = RecordKey;
	Identity.Kind = asEFunctionIdentityKind::ClassDefault; Identity.ReturnType = Fixture.Void;
	CHECK(Fixture.Context->GetIdentityRegistry().InternFunction(Identity, FunctionKey) == asETypeIdentityStatus::Succeeded);
	CHECK(Fixture.Set->CreateFunction(FunctionKey, "", "", asFUNC_SCRIPT, Function) == asEDefinitionResult::Succeeded);
	CHECK(Fixture.Set->DefineFunction(*Function, Fixture.Set->Primitive(ttVoid), {}, Type) == asEDefinitionResult::Succeeded);
	CHECK(Fixture.Set->SetFunctionDeclarationFacts(*Function, asEFunctionIdentityKind::ClassDefault, Type) == asEDefinitionResult::Succeeded);
	CHECK(Type->GetMethodCount() == asUINT(0));
	CHECK((Fixture.Set->FinalizeLayouts() == asEDefinitionResult::Succeeded && Fixture.Set->Freeze() == asEDefinitionResult::Succeeded));
	CHECK(Fixture.Set->ValidateFrozenDefinitions());
	Identity.ReturnType = Fixture.Int; asSStableKey Rejected;
	CHECK(Fixture.Context->GetIdentityRegistry().InternFunction(Identity, Rejected) != asETypeIdentityStatus::Succeeded);
}
}

