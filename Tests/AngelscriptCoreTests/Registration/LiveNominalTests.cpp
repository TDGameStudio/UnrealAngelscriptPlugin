#include "TestHarness.h"
#include "as_definitions.h"
#include "as_scriptengine.h"
#include "as_scriptfunction.h"
#include "as_typeinfo.h"


namespace LiveNominalTestHelpers
{
struct FEngineOwner
{
	asCScriptEngine* Ptr = static_cast<asCScriptEngine*>(asCreateScriptEngine());
	~FEngineOwner() { if (Ptr) Ptr->ShutDownAndRelease(); }
	void Reset() { if (Ptr) Ptr->ShutDownAndRelease(); Ptr = nullptr; }
};

static AS_NAMESPACE_QUALIFIER asSStableKey Key(uint32 Value)
{
	uint8 Bytes[32] = {};
	for (int Index = 0; Index != 4; ++Index)
	{
		Bytes[Index] = static_cast<uint8>(Value >> (Index * 8));
	}
	AS_NAMESPACE_QUALIFIER asSStableKey Result;
	check(AS_NAMESPACE_QUALIFIER asSStableKey::TryCreate(MakeArrayView(Bytes), Result));
	return Result;
}

static bool RegisterColor(asCScriptEngine& Engine)
{
	return Engine.RegisterEnum("Color") >= 0
		&& Engine.RegisterEnumValue("Color", "Red", 3) >= 0;
}

static bool RegisterIValue(asCScriptEngine& Engine)
{
	return Engine.RegisterInterface("IValue") >= 0
		&& Engine.RegisterInterfaceMethod("IValue", "int Value()") >= 0;
}

static int32 EnumRed(asITypeInfo* Type)
{
	if (!Type) return MIN_int32;
	for (asUINT Index = 0; Index < Type->GetEnumValueCount(); ++Index)
	{
		int Value = MIN_int32;
		const char* Name = Type->GetEnumValueByIndex(Index, &Value);
		if (Name && FCStringAnsi::Strcmp(Name, "Red") == 0) return Value;
	}
	return MIN_int32;
}



TEST_CASE("AngelscriptCore.Registration.LiveNominal.NominalRegistrationQueries", "[Registration][LiveNominal]")
{
	FEngineOwner A;
	CHECK(RegisterIValue(*A.Ptr));
	CHECK(RegisterColor(*A.Ptr));
	CHECK(A.Ptr->RegisterTypedef("Count", "int") >= 0);
	asITypeInfo* Interface = A.Ptr->GetTypeInfoByName("IValue");
	asITypeInfo* Enum = A.Ptr->GetTypeInfoByName("Color");
	asITypeInfo* Alias = A.Ptr->GetTypeInfoByName("Count");
	REQUIRE(Interface != nullptr);
	REQUIRE(Enum != nullptr);
	REQUIRE(Alias != nullptr);
	CHECK(static_cast<asCTypeInfo*>(Interface)->GetTypeInfoKind() == asETypeInfoKind::LiveRegister);
	asIScriptFunction* Value = Interface->GetMethodByName("Value");
	REQUIRE(Value != nullptr);
	CHECK(Value->GetReturnTypeId() == asTYPEID_INT32);
	CHECK(EnumRed(Enum) == 3);
	CHECK(Alias->GetTypedefTypeId() == asTYPEID_INT32);
}

TEST_CASE("AngelscriptCore.Registration.LiveNominal.NamespacesAndConflicts", "[Registration][LiveNominal]")
{
	FEngineOwner A;
	CHECK(A.Ptr->RegisterEnum("Palette") >= 0);
	CHECK(A.Ptr->SetDefaultNamespace("N") >= 0);
	CHECK(RegisterColor(*A.Ptr));
	asITypeInfo* Nested = A.Ptr->GetTypeInfoByName("Color");
	REQUIRE(Nested != nullptr);
	CHECK(EnumRed(Nested) == 3);
	CHECK(A.Ptr->SetDefaultNamespace("") >= 0);
	asITypeInfo* Global = A.Ptr->GetTypeInfoByName("Palette");
	REQUIRE(Global != nullptr);
	CHECK(Global != Nested);
	CHECK(A.Ptr->GetTypeInfoByName("Color") == nullptr);
	TUniquePtr<asCDefinitions> Producer = asCDefinitions::Create([]
	{
		asSDefinitionOptions Options;
		Options.Kind = asETypeInfoKind::HostProcess;
		return Options;
	}());
	asCEnumType* HostColor = nullptr;
	CHECK(Producer->CreateEnumType(Key(90), "Color", "", HostColor) == asEDefinitionResult::Succeeded);
	CHECK(Producer->AddEnumValue(*HostColor, "Red", 3) == asEDefinitionResult::Succeeded);
	CHECK(Producer->FinalizeLayouts() == asEDefinitionResult::Succeeded);
	CHECK(Producer->Freeze() == asEDefinitionResult::Succeeded);
	asCDefinitionGraphLease Graph = asCDefinitions::AdoptGraph(MoveTemp(Producer));
	CHECK(A.Ptr->InjectDefinitions(*Graph) == asERegistrationResult::Succeeded);
	const asUINT Enums = A.Ptr->GetEnumCount();
	CHECK(A.Ptr->RegisterEnum("Color") < 0);
	CHECK(A.Ptr->RegisterEnumValue("Color", "Blue", 4) < 0);
	CHECK(A.Ptr->GetEnumCount() == Enums);
	CHECK(A.Ptr->GetTypeInfoByName("Color") == HostColor);
	CHECK(EnumRed(HostColor) == 3);
}

TEST_CASE("AngelscriptCore.Registration.LiveNominal.PrivateNominalLifetimes", "[Registration][LiveNominal]")
{
	FEngineOwner A;
	FEngineOwner B;
	CHECK((RegisterColor(*A.Ptr) && RegisterIValue(*A.Ptr)));
	CHECK((RegisterColor(*B.Ptr) && RegisterIValue(*B.Ptr)));
	asITypeInfo* ColorA = A.Ptr->GetTypeInfoByName("Color");
	asITypeInfo* ColorB = B.Ptr->GetTypeInfoByName("Color");
	asITypeInfo* InterfaceB = B.Ptr->GetTypeInfoByName("IValue");
	REQUIRE(ColorA != nullptr);
	REQUIRE(ColorB != nullptr);
	CHECK(ColorA != ColorB);
	CHECK(ColorA->GetEngine() == A.Ptr);
	CHECK(ColorB->GetEngine() == B.Ptr);
	const asUINT MethodCount = InterfaceB->GetMethodCount();
	CHECK(B.Ptr->RegisterTypedef("Count", "Missing") < 0);
	CHECK(B.Ptr->RegisterInterfaceMethod("IValue", "Missing Value()") < 0);
	CHECK(InterfaceB->GetMethodCount() == MethodCount);
	A.Reset();
	CHECK(EnumRed(B.Ptr->GetTypeInfoByName("Color")) == 3);
	REQUIRE(B.Ptr->GetTypeInfoByName("IValue")->GetMethodByName("Value") != nullptr);
}
}

