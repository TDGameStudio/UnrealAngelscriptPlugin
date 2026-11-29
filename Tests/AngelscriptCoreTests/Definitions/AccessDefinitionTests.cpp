#include "TestHarness.h"
#include "NativeEngineTestSupport.h"
#include "as_datatype.h"
#include "as_objecttype.h"
#include "as_property.h"
#include "as_scriptengine.h"
#include "as_scriptfunction.h"
#include "Async/ParallelFor.h"
#include "Misc/ScopeExit.h"


namespace AccessDefinitionsTestHelpers
{
struct FFixture
{
	TSharedRef<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe> Context = MakeShared<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe>();
	TUniquePtr<asCDefinitions> Set = asCDefinitions::Create();
	asCObjectType* Owner = nullptr;
	asCScriptFunction* Method = nullptr;
	asCObjectProperty* Property = nullptr;
	bool Initialize()
	{
		if (Set->SetIdentityContext(Context) != asEDefinitionResult::Succeeded || !AddType("Owner", "", Owner) || !AddMethod("Read", "", Owner, Method)) return false;
		return Set->AddProperty(*Owner, "Value", Set->Primitive(ttInt), Property) == asEDefinitionResult::Succeeded;
	}
	bool AddType(const char* Name, const char* Namespace, asCObjectType*& Out)
	{
		AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor Descriptor;
		Descriptor.StableScope = TEXT("access-definitions"); Descriptor.Name = UTF8_TO_TCHAR(Name); Descriptor.Kind = AS_NAMESPACE_QUALIFIER asETypeDeclKind::Class;
		if (*Namespace) Descriptor.NamespacePath.Add(UTF8_TO_TCHAR(Namespace));
		AS_NAMESPACE_QUALIFIER asSStableKey Key;
		return Context->GetIdentityRegistry().InternNominalType(Descriptor, Key) == AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded &&
			Set->CreateObjectType(Key, Name, Namespace, asOBJ_REF | asOBJ_SCRIPT_OBJECT, Out) == asEDefinitionResult::Succeeded;
	}
	bool AddMethod(const char* Name, const char* Namespace, asCObjectType* Type, asCScriptFunction*& Out)
	{
		AS_NAMESPACE_QUALIFIER asSFunctionIdentityDescriptor Descriptor;
		Descriptor.StableScope = TEXT("access-definitions"); Descriptor.Name = UTF8_TO_TCHAR(Name);
		Descriptor.Kind = Type ? AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind::Method : AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind::Global;
		if (Type) Descriptor.Owner = Type->GetStableKey();
		if (*Namespace) Descriptor.NamespacePath.Add(UTF8_TO_TCHAR(Namespace));
		Context->InternPrimitiveTypeUse(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Void, Descriptor.ReturnType);
		AS_NAMESPACE_QUALIFIER asSStableKey Key;
		return Context->GetIdentityRegistry().InternFunction(Descriptor, Key) == AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded &&
			Set->CreateFunction(Key, Name, Namespace, asFUNC_SCRIPT, Out) == asEDefinitionResult::Succeeded &&
			Set->DefineFunction(*Out, Set->Primitive(ttVoid), {}, Type) == asEDefinitionResult::Succeeded;
	}
	bool Freeze() { return Set->FinalizeLayouts() == asEDefinitionResult::Succeeded && Set->Freeze() == asEDefinitionResult::Succeeded && Set->ValidateFrozenDefinitions(); }
};
static asSAccessSpecifier Policy(const char* Name = "Trusted")
{
	asSAccessSpecifier Result; Result.name = Name; Result.bIsPrivate = true;
	asSAccessPermission Permission; Permission.accessName = "Friend"; Permission.bReadOnly = true;
	Result.permissions.PushLast(Permission); return Result;
}


TEST_CASE("AngelscriptCore.Definitions.AccessDefinitions.ActualOwnedPolicyBindsPropertiesAndFunctionsWithoutEngineIds", "[Definitions][AccessDefinitions]")
{
	FFixture Fixture; CHECK(Fixture.Initialize());
	auto Authored = Policy(); asSAccessSpecifier* Actual = nullptr;
	CHECK(Fixture.Set->DefineAccessSpecifier(*Fixture.Owner, Authored, Actual) == asEDefinitionResult::Succeeded);
	Authored.permissions[0].accessName = "ChangedCallerInput";
	CHECK(Actual->permissions[0].accessName == "Friend");
	CHECK(Fixture.Owner->GetAccessSpecifier("Trusted") == Actual);
	CHECK(Fixture.Set->SetPropertyAccess(*Fixture.Owner, *Fixture.Property, *Actual) == asEDefinitionResult::Succeeded);
	CHECK(Fixture.Set->SetFunctionAccess(*Fixture.Method, *Actual) == asEDefinitionResult::Succeeded);
	CHECK((Fixture.Property->accessSpecifier == Actual && Fixture.Method->accessSpecifier == Actual));
	CHECK(Fixture.Freeze()); CHECK(Fixture.Method->GetEngine() == nullptr);
	CHECK(Fixture.Set->SetFunctionAccess(*Fixture.Method, *Actual) == asEDefinitionResult::InvalidState);
	CHECK(Fixture.Set->SetPropertyAccess(*Fixture.Owner, *Fixture.Property, *Actual) == asEDefinitionResult::InvalidState);
}

TEST_CASE("AngelscriptCore.Definitions.AccessDefinitions.InvalidAndDuplicatePoliciesCannotPartiallyPublish", "[Definitions][AccessDefinitions]")
{
	FFixture Fixture; CHECK(Fixture.Initialize()); asSAccessSpecifier* Actual = nullptr;
	auto Invalid = Policy(""); CHECK(Fixture.Set->DefineAccessSpecifier(*Fixture.Owner, Invalid, Actual) == asEDefinitionResult::InvalidArgument);
	CHECK(Actual == nullptr); CHECK(Fixture.Owner->accessSpecifiers.GetLength() == asUINT(0));
	Invalid = Policy(); Invalid.bIsProtected = true;
	CHECK(Fixture.Set->DefineAccessSpecifier(*Fixture.Owner, Invalid, Actual) == asEDefinitionResult::InvalidArgument);
	CHECK(Fixture.Set->DefineAccessSpecifier(*Fixture.Owner, Policy(), Actual) == asEDefinitionResult::Succeeded);
	asSAccessSpecifier* Rejected = Actual;
	CHECK(Fixture.Set->DefineAccessSpecifier(*Fixture.Owner, Policy(), Rejected) == asEDefinitionResult::DuplicateName);
	CHECK(Rejected == nullptr); CHECK(Fixture.Owner->accessSpecifiers.GetLength() == asUINT(1));
	CHECK(Fixture.Freeze());
}

TEST_CASE("AngelscriptCore.Definitions.AccessDefinitions.UnownedAndUnrelatedPoliciesCannotBindActualMembers", "[Definitions][AccessDefinitions]")
{
	FFixture Fixture; CHECK(Fixture.Initialize());
	auto Unowned = Policy(); CHECK(Fixture.Set->SetFunctionAccess(*Fixture.Method, Unowned) == asEDefinitionResult::ForeignOwner);
	asCObjectType* Other = nullptr; CHECK(Fixture.AddType("Other", "", Other));
	asSAccessSpecifier* Unrelated = nullptr;
	CHECK(Fixture.Set->DefineAccessSpecifier(*Other, Policy(), Unrelated) == asEDefinitionResult::Succeeded);
	CHECK(Fixture.Set->SetPropertyAccess(*Fixture.Owner, *Fixture.Property, *Unrelated) == asEDefinitionResult::ForeignOwner);
	CHECK(Fixture.Set->SetPropertyAccess(*Other, *Fixture.Property, *Unrelated) == asEDefinitionResult::ForeignOwner);
	CHECK(Fixture.Set->SetFunctionAccess(*Fixture.Method, *Unrelated) == asEDefinitionResult::ForeignOwner);
	CHECK(Fixture.Method->accessSpecifier == nullptr); CHECK(Fixture.Property->accessSpecifier == nullptr);
}

TEST_CASE("AngelscriptCore.Definitions.AccessDefinitions.FrozenPolicyContentsAndMemberRebindingAreAuthenticated", "[Definitions][AccessDefinitions]")
{
	FFixture Fixture; CHECK(Fixture.Initialize()); asSAccessSpecifier* First = nullptr; asSAccessSpecifier* Second = nullptr;
	CHECK(Fixture.Set->DefineAccessSpecifier(*Fixture.Owner, Policy(), First) == asEDefinitionResult::Succeeded);
	CHECK(Fixture.Set->DefineAccessSpecifier(*Fixture.Owner, Policy("Other"), Second) == asEDefinitionResult::Succeeded);
	CHECK(Fixture.Set->SetFunctionAccess(*Fixture.Method, *First) == asEDefinitionResult::Succeeded);
	CHECK(Fixture.Freeze());
	First->permissions[0].bReadOnly = false; CHECK_FALSE(Fixture.Set->ValidateFrozenDefinitions());
	First->permissions[0].bReadOnly = true; CHECK(Fixture.Set->ValidateFrozenDefinitions());
	Fixture.Method->accessSpecifier = Second; CHECK_FALSE(Fixture.Set->ValidateFrozenDefinitions());
	Fixture.Method->accessSpecifier = First; CHECK(Fixture.Set->ValidateFrozenDefinitions());
	Fixture.Property->isPrivate = true; CHECK_FALSE(Fixture.Set->ValidateFrozenDefinitions());
}

TEST_CASE("AngelscriptCore.Definitions.AccessDefinitions.ActualDetachedCallerNamesAndNamespacesDrivePermissionUnion", "[Definitions][AccessDefinitions]")
{
	FFixture Fixture; CHECK(Fixture.Initialize());
	asCObjectType* FriendType = nullptr; asCScriptFunction* Friend = nullptr; asCScriptFunction* NamespaceFriend = nullptr; asCScriptFunction* Stranger = nullptr;
	CHECK((Fixture.AddType("Friend", "", FriendType) && Fixture.AddMethod("Read", "", FriendType, Friend)));
	CHECK((Fixture.AddMethod("GlobalRead", "TrustedNamespace", nullptr, NamespaceFriend) && Fixture.AddMethod("Stranger", "", nullptr, Stranger)));
	auto Authored = Policy(); asSAccessPermission Edit; Edit.accessName = "TrustedNamespace"; Edit.bEditDefaults = true; Authored.permissions.PushLast(Edit);
	asSAccessSpecifier* Actual = nullptr; CHECK(Fixture.Set->DefineAccessSpecifier(*Fixture.Owner, Authored, Actual) == asEDefinitionResult::Succeeded);
	CHECK(Fixture.Freeze());
	struct FCase { asCScriptFunction* Caller; bool Read; bool Write; bool Edit; };
	for (const auto& Case : {FCase{Friend, true, false, false}, FCase{NamespaceFriend, false, false, true}, FCase{Stranger, false, false, false}})
	{
		bool Read = false, Write = false, CanEdit = false; Actual->GetAllowedAccess(false, Case.Caller, Read, Write, CanEdit);
		CHECK(Read == Case.Read); CHECK(Write == Case.Write); CHECK(CanEdit == Case.Edit);
	}
}

TEST_CASE("AngelscriptCore.Definitions.AccessDefinitions.TamperedFrozenPolicyCannotRegisterWithEngine", "[Definitions][AccessDefinitions]")
{
	FFixture Fixture; CHECK(Fixture.Initialize()); asSAccessSpecifier* Actual = nullptr;
	CHECK(Fixture.Set->DefineAccessSpecifier(*Fixture.Owner, Policy(), Actual) == asEDefinitionResult::Succeeded);
	CHECK(Fixture.Set->SetPropertyAccess(*Fixture.Owner, *Fixture.Property, *Actual) == asEDefinitionResult::Succeeded);
	CHECK(Fixture.Freeze());
	asCScriptEngine* Engine = static_cast<asCScriptEngine*>(asCreateScriptEngine());
	ON_SCOPE_EXIT { Engine->ShutDownAndRelease(); };
	Actual->permissions[0].bReadOnly = false;
	CHECK_FALSE(Fixture.Set->ValidateFrozenDefinitions());
	Actual->permissions[0].bReadOnly = true;
	CHECK(Fixture.Set->ValidateFrozenDefinitions());
	CHECK(Engine->RegisterExternalDefinitions(MoveTemp(Fixture.Set)) == asERegistrationResult::Succeeded);
	CHECK(Engine->FindType(Fixture.Owner->GetStableKey()) == Fixture.Owner);
}

TEST_CASE("AngelscriptCore.Definitions.AccessDefinitions.ConcurrentOwnedPolicyCreationHasNoEngineOrSharedNameRace", "[Definitions][AccessDefinitions]")
{
	FFixture Fixture; CHECK(Fixture.Initialize());
	TArray<int32> Results; Results.SetNumZeroed(16);
	ParallelFor(16, [&](int32 Index)
	{
		const FString Name = FString::Printf(TEXT("Policy%d"), Index); auto Value = Policy(TCHAR_TO_UTF8(*Name));
		asSAccessSpecifier* Actual = nullptr;
		Results[Index] = Fixture.Set->DefineAccessSpecifier(*Fixture.Owner, Value, Actual) == asEDefinitionResult::Succeeded && Actual ? 1 : 0;
	});
	for (const int32 Result : Results) CHECK(Result == 1);
	CHECK(Fixture.Owner->accessSpecifiers.GetLength() == asUINT(16)); CHECK(Fixture.Freeze());
}

TEST_CASE("AngelscriptCore.Definitions.AccessDefinitions.FrozenFieldTypeMutationsCannotValidateOrRegister", "[Definitions][AccessDefinitions]")
{
	FFixture Fixture; CHECK(Fixture.Initialize()); CHECK(Fixture.Freeze());
	const asCDataType Original = Fixture.Property->type;
	asCScriptEngine* Engine = static_cast<asCScriptEngine*>(asCreateScriptEngine());
	ON_SCOPE_EXIT { Engine->ShutDownAndRelease(); };
	const auto Before = Engine->GetRegistrationCounts();
	Fixture.Property->type = Fixture.Set->Primitive(ttInt64);
	CHECK_FALSE(Fixture.Set->ValidateFrozenDefinitions());
	CHECK(Engine->GetRegistrationCounts() == Before);
	Fixture.Property->type = Fixture.Set->Primitive(ttFloat32);
	CHECK_FALSE(Fixture.Set->ValidateFrozenDefinitions());
	CHECK(Engine->GetRegistrationCounts() == Before);
	Fixture.Property->type = Original;
	CHECK(Fixture.Set->ValidateFrozenDefinitions());
	CHECK(Engine->RegisterExternalDefinitions(MoveTemp(Fixture.Set)) == asERegistrationResult::Succeeded);
	CHECK(Engine->FindType(Fixture.Owner->GetStableKey()) == Fixture.Owner);
}

TEST_CASE("AngelscriptCore.Definitions.AccessDefinitions.FrozenFieldCannotGainAForeignTypeEdge", "[Definitions][AccessDefinitions]")
{
	FFixture Fixture; CHECK(Fixture.Initialize()); CHECK(Fixture.Freeze());
	auto ForeignContext = MakeShared<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe>();
	auto Foreign = asCDefinitions::Create();
	CHECK(Foreign->SetIdentityContext(ForeignContext) == asEDefinitionResult::Succeeded);
	AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor Descriptor;
	Descriptor.StableScope = TEXT("foreign-field"); Descriptor.Name = TEXT("Other"); Descriptor.Kind = AS_NAMESPACE_QUALIFIER asETypeDeclKind::Class;
	AS_NAMESPACE_QUALIFIER asSStableKey Key; asCObjectType* Other = nullptr;
	CHECK(ForeignContext->GetIdentityRegistry().InternNominalType(Descriptor, Key) == AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded);
	CHECK(Foreign->CreateObjectType(Key, "Other", "", asOBJ_REF | asOBJ_SCRIPT_OBJECT, Other) == asEDefinitionResult::Succeeded);
	CHECK((Foreign->FinalizeLayouts() == asEDefinitionResult::Succeeded && Foreign->Freeze() == asEDefinitionResult::Succeeded));
	const asCDataType Original = Fixture.Property->type;
	Fixture.Property->type = asCDataType::CreateObjectHandle(Other, false);
	CHECK_FALSE(Fixture.Set->ValidateFrozenDefinitions());
	Fixture.Property->type = Original;
	CHECK(Fixture.Set->ValidateFrozenDefinitions());
}

TEST_CASE("AngelscriptCore.Definitions.AccessDefinitions.ExposedMethodObjectTypeMustMatchDeclarationOwner", "[Definitions][AccessDefinitions]")
{
	FFixture Fixture; CHECK(Fixture.Initialize());
	asCObjectType* Other = nullptr; CHECK(Fixture.AddType("Other", "", Other));
	CHECK(Fixture.Freeze());
	asCObjectType* Original = Fixture.Method->objectType;
	asCScriptEngine* Engine = static_cast<asCScriptEngine*>(asCreateScriptEngine());
	ON_SCOPE_EXIT { Engine->ShutDownAndRelease(); };
	const auto Before = Engine->GetRegistrationCounts();
	Fixture.Method->objectType = nullptr;
	CHECK_FALSE(Fixture.Set->ValidateFrozenDefinitions());
	CHECK(Engine->GetRegistrationCounts() == Before);
	Fixture.Method->objectType = Other;
	CHECK_FALSE(Fixture.Set->ValidateFrozenDefinitions());
	auto ForeignContext = MakeShared<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe>();
	auto Foreign = asCDefinitions::Create();
	CHECK(Foreign->SetIdentityContext(ForeignContext) == asEDefinitionResult::Succeeded);
	AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor Descriptor;
	Descriptor.StableScope = TEXT("foreign-owner"); Descriptor.Name = TEXT("Foreign"); Descriptor.Kind = AS_NAMESPACE_QUALIFIER asETypeDeclKind::Class;
	AS_NAMESPACE_QUALIFIER asSStableKey Key; asCObjectType* ForeignType = nullptr;
	CHECK(ForeignContext->GetIdentityRegistry().InternNominalType(Descriptor, Key) == AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded);
	CHECK(Foreign->CreateObjectType(Key, "Foreign", "", asOBJ_REF | asOBJ_SCRIPT_OBJECT, ForeignType) == asEDefinitionResult::Succeeded);
	CHECK((Foreign->FinalizeLayouts() == asEDefinitionResult::Succeeded && Foreign->Freeze() == asEDefinitionResult::Succeeded));
	Fixture.Method->objectType = ForeignType;
	CHECK_FALSE(Fixture.Set->ValidateFrozenDefinitions());
	Fixture.Method->objectType = Original;
	CHECK(Fixture.Set->ValidateFrozenDefinitions());
	CHECK(Engine->GetRegistrationCounts() == Before);
	CHECK(Engine->RegisterExternalDefinitions(MoveTemp(Fixture.Set)) == asERegistrationResult::Succeeded);
}
}

