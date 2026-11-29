#include "TestHarness.h"
#include "as_datatype.h"
#include "as_definitions.h"
#include "as_objecttype.h"
#include "as_scriptengine.h"
#include "as_typeinfo.h"


namespace LiveServicesFileHelpers
{
	struct FLiveServicesConstant
	{
		TArray<char> Bytes;
	};

	class FLiveServicesFactory final : public asIStringFactory
	{
	public:
		mutable int32 Acquires = 0;
		mutable int32 Releases = 0;
		TArray<TUniquePtr<FLiveServicesConstant>> Owned;

		const void* GetStringConstant(const char* Data, asUINT Length) override
		{
			++Acquires;
			auto Constant = MakeUnique<FLiveServicesConstant>();
			if (Length && Data) Constant->Bytes.Append(Data, static_cast<int32>(Length));
			const void* Pointer = Constant.Get();
			Owned.Add(MoveTemp(Constant));
			return Pointer;
		}

		int ReleaseStringConstant(const void* Str) override
		{
			++Releases;
			for (int32 Index = 0; Index < Owned.Num(); ++Index)
			{
				if (Owned[Index].Get() == Str)
				{
					Owned.RemoveAt(Index);
					return 0;
				}
			}
			return -1;
		}

		int GetRawStringData(const void* Str, char* Data, asUINT* Length) const override
		{
			const auto* Constant = static_cast<const FLiveServicesConstant*>(Str);
			if (!Constant) return -1;
			if (Length) *Length = static_cast<asUINT>(Constant->Bytes.Num());
			if (Data && Constant->Bytes.Num()) FMemory::Memcpy(Data, Constant->Bytes.GetData(), Constant->Bytes.Num());
			return 0;
		}
	};
}

namespace LiveServicesTestHelpers
{
using namespace LiveServicesFileHelpers;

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

static asSDefinitionOptions HostOptions()
{
	asSDefinitionOptions Options;
	Options.Kind = asETypeInfoKind::HostProcess;
	return Options;
}

static bool FreezeHost(asCDefinitions& Graph)
{
	return Graph.FinalizeLayouts() == asEDefinitionResult::Succeeded
		&& Graph.Freeze() == asEDefinitionResult::Succeeded;
}

static bool BuildHostString(asCDefinitions& Graph, asCObjectType*& Type)
{
	Type = nullptr;
	return Graph.CreateObjectType(Key(40), "String", "", asOBJ_VALUE | asOBJ_APP_CLASS, Type) == asEDefinitionResult::Succeeded
		&& Graph.SetNativeLayout(*Type, 8, 8) == asEDefinitionResult::Succeeded
		&& FreezeHost(Graph);
}

static bool BuildHostArray(asCDefinitions& Graph, asCObjectType*& Type, uint32 TypeKey)
{
	Type = nullptr;
	return Graph.CreateObjectType(Key(TypeKey), "Array", "", asOBJ_TEMPLATE | asOBJ_REF | asOBJ_NOCOUNT, Type) == asEDefinitionResult::Succeeded
		&& Graph.SetTypeDeclarationFacts(*Type, asETypeDeclKind::Class, 1) == asEDefinitionResult::Succeeded
		&& Graph.SetFixedTemplateLayout(*Type, static_cast<asUINT>(sizeof(void*)), static_cast<asUINT>(sizeof(void*))) == asEDefinitionResult::Succeeded
		&& FreezeHost(Graph);
}

static asCObjectType* ResolveIntArray(asCScriptEngine& Engine)
{
	asCDataType Element = asCDataType::CreatePrimitive(ttInt, false);
	if (Element.MakeArray(&Engine, nullptr) != 0) return nullptr;
	return Element.GetTypeInfo() ? static_cast<asCObjectType*>(Element.GetTypeInfo()) : nullptr;
}



TEST_CASE("AngelscriptCore.Registration.LiveServices.StringFactoryRoundTrip", "[Registration][LiveServices]")
{
	FEngineOwner A;
	TUniquePtr<asCDefinitions> Producer = asCDefinitions::Create(HostOptions());
	asCObjectType* StringType = nullptr;
	CHECK(BuildHostString(*Producer, StringType));
	asCDefinitionGraphLease Graph = asCDefinitions::AdoptGraph(MoveTemp(Producer));
	CHECK(A.Ptr->InjectDefinitions(*Graph) == asERegistrationResult::Succeeded);
	FLiveServicesFactory Factory;
	CHECK(A.Ptr->RegisterStringFactory("String", &Factory) == 0);
	asDWORD Flags = 0xFFFFFFFFu;
	const int TypeId = A.Ptr->GetStringFactoryReturnTypeId(&Flags);
	CHECK(TypeId == StringType->GetTypeId());
	const void* Literal = A.Ptr->stringFactory->GetStringConstant("abc", 3);
	REQUIRE(Literal != nullptr);
	asUINT Length = 0;
	CHECK(Factory.GetRawStringData(Literal, nullptr, &Length) == 0);
	CHECK(Length == 3u);
	char Bytes[4] = {};
	CHECK(Factory.GetRawStringData(Literal, Bytes, &Length) == 0);
	CHECK(FCStringAnsi::Strncmp(Bytes, "abc", 3) == 0);
	CHECK(A.Ptr->stringFactory->ReleaseStringConstant(Literal) == 0);
	CHECK(Factory.Acquires == 1);
	CHECK(Factory.Releases == 1);
}

TEST_CASE("AngelscriptCore.Registration.LiveServices.DefaultArraySelection", "[Registration][LiveServices]")
{
	FEngineOwner A;
	FEngineOwner B;
	TUniquePtr<asCDefinitions> ProducerA = asCDefinitions::Create(HostOptions());
	TUniquePtr<asCDefinitions> ProducerB = asCDefinitions::Create(HostOptions());
	asCObjectType* ArrayA = nullptr;
	asCObjectType* ArrayB = nullptr;
	CHECK(BuildHostArray(*ProducerA, ArrayA, 50));
	CHECK(BuildHostArray(*ProducerB, ArrayB, 51));
	asCDefinitionGraphLease GraphA = asCDefinitions::AdoptGraph(MoveTemp(ProducerA));
	asCDefinitionGraphLease GraphB = asCDefinitions::AdoptGraph(MoveTemp(ProducerB));
	CHECK(A.Ptr->InjectDefinitions(*GraphA) == asERegistrationResult::Succeeded);
	CHECK(B.Ptr->InjectDefinitions(*GraphB) == asERegistrationResult::Succeeded);
	CHECK(A.Ptr->RegisterDefaultArrayType("Array") == 0);
	const int Chosen = A.Ptr->GetDefaultArrayTypeId();
	CHECK(Chosen == ArrayA->GetTypeId());
	CHECK(B.Ptr->GetDefaultArrayTypeId() < 0);
	asCObjectType* Resolved = ResolveIntArray(*A.Ptr);
	REQUIRE(Resolved != nullptr);
	CHECK(Resolved->templateBaseType == ArrayA);
	CHECK(ResolveIntArray(*B.Ptr) == nullptr);
	CHECK(A.Ptr->RegisterDefaultArrayType("Missing") < 0);
	CHECK(A.Ptr->RegisterDefaultArrayType("String") < 0);
	CHECK(A.Ptr->GetDefaultArrayTypeId() == Chosen);
}

TEST_CASE("AngelscriptCore.Registration.LiveServices.SharedDefinitionRemainsFrozen", "[Registration][LiveServices]")
{
	FEngineOwner A;
	FEngineOwner B;
	TUniquePtr<asCDefinitions> Producer = asCDefinitions::Create(HostOptions());
	asCObjectType* StringType = nullptr;
	asCObjectType* ArrayType = nullptr;
	CHECK(Producer->CreateObjectType(Key(40), "String", "", asOBJ_VALUE | asOBJ_APP_CLASS, StringType) == asEDefinitionResult::Succeeded);
	CHECK(Producer->SetNativeLayout(*StringType, 8, 8) == asEDefinitionResult::Succeeded);
	CHECK(Producer->CreateObjectType(Key(50), "Array", "", asOBJ_TEMPLATE | asOBJ_REF | asOBJ_NOCOUNT, ArrayType) == asEDefinitionResult::Succeeded);
	CHECK(Producer->SetTypeDeclarationFacts(*ArrayType, asETypeDeclKind::Class, 1) == asEDefinitionResult::Succeeded);
	CHECK(Producer->SetFixedTemplateLayout(*ArrayType, static_cast<asUINT>(sizeof(void*)), static_cast<asUINT>(sizeof(void*))) == asEDefinitionResult::Succeeded);
	CHECK(FreezeHost(*Producer));
	asCDefinitionGraphLease Graph = asCDefinitions::AdoptGraph(MoveTemp(Producer));
	CHECK(A.Ptr->InjectDefinitions(*Graph) == asERegistrationResult::Succeeded);
	CHECK(B.Ptr->InjectDefinitions(*Graph) == asERegistrationResult::Succeeded);
	const asQWORD StringFlags = StringType->GetFlags();
	FLiveServicesFactory Factory;
	CHECK(A.Ptr->RegisterStringFactory("String", &Factory) == 0);
	CHECK(A.Ptr->RegisterDefaultArrayType("Array") == 0);
	CHECK(A.Ptr->stringFactory == &Factory);
	CHECK(B.Ptr->stringFactory == nullptr);
	CHECK(B.Ptr->GetDefaultArrayTypeId() < 0);
	CHECK(StringType->GetEngine() == nullptr);
	CHECK(StringType->GetFlags() == StringFlags);
	CHECK(B.Ptr->GetTypeInfoByName("String") == StringType);
	A.Ptr->RetireExternalDefinitions();
	CHECK(A.Ptr->RegisterStringFactory("String", &Factory) < 0);
	CHECK(A.Ptr->RegisterDefaultArrayType("Array") < 0);
	CHECK(B.Ptr->GetTypeInfoByName("String") == StringType);
	CHECK(StringType->GetEngine() == nullptr);
}
}

