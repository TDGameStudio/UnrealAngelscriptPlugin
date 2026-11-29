#include "TestHarness.h"
#include "as_callfunc.h"
#include "as_definitions.h"
#include "as_generic.h"
#include "as_objecttype.h"
#include "as_property.h"
#include "as_scriptengine.h"
#include "as_scriptfunction.h"
#include "as_typeinfo.h"

#include <atomic>


namespace LiveObjectsFileHelpers
{
	std::atomic<int32> GLiveObjectsDestructs{0};

	struct FLiveObjectsPair
	{
		int32 X = 0;
		int32 Y = 0;
	};

	void LiveObjectsGenericConstruct(asIScriptGeneric* Generic)
	{
		new (Generic->GetObject()) FLiveObjectsPair();
	}

	void LiveObjectsGenericDestruct(asIScriptGeneric* Generic)
	{
		GLiveObjectsDestructs.fetch_add(1);
		static_cast<FLiveObjectsPair*>(Generic->GetObject())->~FLiveObjectsPair();
	}

	void LiveObjectsGenericSum(asIScriptGeneric* Generic)
	{
		const FLiveObjectsPair* Self = static_cast<const FLiveObjectsPair*>(Generic->GetObject());
		Generic->SetReturnDWord(static_cast<asDWORD>(Self->X + Self->Y));
	}

	int32 HostLivePairSum(FLiveObjectsPair* Self)
	{
		return Self->X + Self->Y;
	}
}

namespace LiveObjectsTestHelpers
{
using namespace LiveObjectsFileHelpers;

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

static bool Success(asEDefinitionResult Result)
{
	return Result == asEDefinitionResult::Succeeded;
}

static int32 ExecuteMethod(asCScriptEngine& Engine, asIScriptFunction* Function, void* Object)
{
	asIScriptContext* Context = Engine.CreateContext();
	if (!Context || !Function) return MIN_int32;
	const int Prepared = Context->Prepare(Function);
	if (Prepared != 0)
	{
		Context->Release();
		return Prepared == asINVALID_ARG ? asINVALID_ARG : MIN_int32;
	}
	if (Object && Context->SetObject(Object) != 0)
	{
		Context->Release();
		return MIN_int32;
	}
	const int32 Status = Context->Execute();
	const int32 Result = Status == asEXECUTION_FINISHED
		? static_cast<int32>(Context->GetReturnDWord())
		: MIN_int32;
	Context->Release();
	return Result;
}

static int32 ExecuteVoidMethod(asCScriptEngine& Engine, asIScriptFunction* Function, void* Object)
{
	asIScriptContext* Context = Engine.CreateContext();
	if (!Context || !Function) return MIN_int32;
	const int Prepared = Context->Prepare(Function);
	if (Prepared != 0)
	{
		Context->Release();
		return Prepared;
	}
	if (Object && Context->SetObject(Object) != 0)
	{
		Context->Release();
		return MIN_int32;
	}
	const int32 Status = Context->Execute();
	Context->Release();
	return Status;
}

static bool RegisterPairSurface(asCScriptEngine& Engine)
{
	if (Engine.RegisterObjectType("Pair", sizeof(FLiveObjectsPair), asOBJ_VALUE | asOBJ_APP_CLASS) < 0)
	{
		return false;
	}
	return Engine.RegisterObjectProperty("Pair", "int X", static_cast<int>(offsetof(FLiveObjectsPair, X))) >= 0
		&& Engine.RegisterObjectProperty("Pair", "int Y", static_cast<int>(offsetof(FLiveObjectsPair, Y))) >= 0
		&& Engine.RegisterObjectBehaviour("Pair", asBEHAVE_CONSTRUCT, "void f()",
			asFUNCTION(LiveObjectsGenericConstruct), asCALL_GENERIC) >= 0
		&& Engine.RegisterObjectBehaviour("Pair", asBEHAVE_DESTRUCT, "void f()",
			asFUNCTION(LiveObjectsGenericDestruct), asCALL_GENERIC) >= 0
		&& Engine.RegisterObjectMethod("Pair", "int Sum() const",
			asFUNCTION(LiveObjectsGenericSum), asCALL_GENERIC) >= 0;
}

bool BuildHostPair(asCDefinitions& Graph, asCObjectType*& Type, asCScriptFunction*& Sum)
{
	Type = nullptr;
	Sum = nullptr;
	asCObjectProperty* X = nullptr;
	asCObjectProperty* Y = nullptr;
	asSNativePropertyAddress XAddress;
	XAddress.Offset = static_cast<int>(offsetof(FLiveObjectsPair, X));
	asSNativePropertyAddress YAddress;
	YAddress.Offset = static_cast<int>(offsetof(FLiveObjectsPair, Y));
	return Success(Graph.CreateObjectType(Key(30), "Pair", "", asOBJ_VALUE | asOBJ_APP_CLASS, Type))
		&& Success(Graph.SetNativeLayout(*Type, sizeof(FLiveObjectsPair), alignof(FLiveObjectsPair)))
		&& Success(Graph.DefineNativeProperty(*Type, "X", Graph.Primitive(ttInt), XAddress, X))
		&& Success(Graph.DefineNativeProperty(*Type, "Y", Graph.Primitive(ttInt), YAddress, Y))
		&& Success(Graph.CreateFunction(Key(31), "Sum", "", asFUNC_SYSTEM, Sum))
		&& Success(Graph.DefineFunction(*Sum, Graph.Primitive(ttInt), {}, Type))
		&& Success(Graph.BindNativeFunction(*Sum, asFUNCTION(HostLivePairSum), asCALL_CDECL_OBJFIRST))
		&& Success(Graph.FinalizeLayouts())
		&& Success(Graph.Freeze());
}



TEST_CASE("AngelscriptCore.Registration.LiveObjects.NativePairRegistration", "[Registration][LiveObjects]")
{
	FEngineOwner A;
	GLiveObjectsDestructs.store(0);
	CHECK(RegisterPairSurface(*A.Ptr));
	asCTypeInfo* Type = static_cast<asCTypeInfo*>(A.Ptr->GetTypeInfoByName("Pair"));
	REQUIRE(Type != nullptr);
	CHECK(Type->GetTypeInfoKind() == asETypeInfoKind::LiveRegister);
	CHECK(Type->GetEngine() == A.Ptr);
	CHECK(Type->GetSize() == static_cast<int>(sizeof(FLiveObjectsPair)));
	CHECK(Type->GetPropertyCount() == 2u);
	int XOffset = -1;
	int YOffset = -1;
	const char* XName = nullptr;
	const char* YName = nullptr;
	CHECK(Type->GetProperty(0, &XName, nullptr, nullptr, nullptr, &XOffset, nullptr, nullptr, nullptr, nullptr) == 0);
	CHECK(Type->GetProperty(1, &YName, nullptr, nullptr, nullptr, &YOffset, nullptr, nullptr, nullptr, nullptr) == 0);
	CHECK(XOffset == static_cast<int>(offsetof(FLiveObjectsPair, X)));
	CHECK(YOffset == static_cast<int>(offsetof(FLiveObjectsPair, Y)));
	asIScriptFunction* Sum = Type->GetMethodByName("Sum");
	asEBehaviours Behaviour = asBEHAVE_MAX;
	asIScriptFunction* Construct = nullptr;
	asIScriptFunction* Destruct = nullptr;
	for (asUINT Index = 0; Index < Type->GetBehaviourCount(); ++Index)
	{
		asEBehaviours Kind = asBEHAVE_MAX;
		asIScriptFunction* Function = Type->GetBehaviourByIndex(Index, &Kind);
		if (Kind == asBEHAVE_CONSTRUCT) Construct = Function;
		if (Kind == asBEHAVE_DESTRUCT) Destruct = Function;
		Behaviour = Kind;
	}
	(void)Behaviour;
	REQUIRE(Sum != nullptr);
	REQUIRE(Construct != nullptr);
	REQUIRE(Destruct != nullptr);
	CHECK(static_cast<asCScriptFunction*>(Sum)->GetTypeInfoKind() == asETypeInfoKind::LiveRegister);
	alignas(FLiveObjectsPair) uint8 Storage[sizeof(FLiveObjectsPair)] = {};
	CHECK(ExecuteVoidMethod(*A.Ptr, Construct, Storage) == int(asEXECUTION_FINISHED));
	auto* Pair = reinterpret_cast<FLiveObjectsPair*>(Storage);
	Pair->X = 20;
	Pair->Y = 22;
	CHECK(ExecuteMethod(*A.Ptr, Sum, Pair) == 42);
	CHECK(ExecuteVoidMethod(*A.Ptr, Destruct, Pair) == int(asEXECUTION_FINISHED));
	CHECK(GLiveObjectsDestructs.load() == 1);
}

TEST_CASE("AngelscriptCore.Registration.LiveObjects.HostProtectionAndReverseConflict", "[Registration][LiveObjects]")
{
	FEngineOwner A;
	FEngineOwner B;
	TUniquePtr<asCDefinitions> Producer = asCDefinitions::Create(HostOptions());
	asCObjectType* HostType = nullptr;
	asCScriptFunction* HostSum = nullptr;
	CHECK(BuildHostPair(*Producer, HostType, HostSum));
	asCDefinitionGraphLease Graph = asCDefinitions::AdoptGraph(MoveTemp(Producer));
	CHECK(A.Ptr->InjectDefinitions(*Graph) == asERegistrationResult::Succeeded);
	CHECK(B.Ptr->InjectDefinitions(*Graph) == asERegistrationResult::Succeeded);
	CHECK(A.Ptr->RegisterObjectType("Pair", sizeof(FLiveObjectsPair), asOBJ_VALUE | asOBJ_APP_CLASS) < 0);
	CHECK(A.Ptr->RegisterObjectProperty("Pair", "int X", 0) < 0);
	CHECK(A.Ptr->RegisterObjectMethod("Pair", "int Sum() const",
		asFUNCTION(LiveObjectsGenericSum), asCALL_GENERIC) < 0);
	CHECK(A.Ptr->RegisterObjectBehaviour("Pair", asBEHAVE_CONSTRUCT, "void f()",
		asFUNCTION(LiveObjectsGenericConstruct), asCALL_GENERIC) < 0);
	CHECK(B.Ptr->GetTypeInfoByName("Pair") == HostType);
	CHECK(HostType->GetEngine() == nullptr);
	FLiveObjectsPair Pair{20, 22};
	const std::shared_ptr<asSSystemFunctionInterface> HostInterface = HostSum->GetProcessInterface();
	CHECK((HostInterface && HostInterface->func));
	using FHostSum = int32(*)(FLiveObjectsPair*);
	CHECK(reinterpret_cast<FHostSum>(HostInterface->func)(&Pair) == 42);
	FEngineOwner LiveFirst;
	CHECK(RegisterPairSurface(*LiveFirst.Ptr));
	asCTypeInfo* LiveType = static_cast<asCTypeInfo*>(LiveFirst.Ptr->GetTypeInfoByName("Pair"));
	REQUIRE(LiveType != nullptr);
	CHECK(LiveType->GetTypeInfoKind() == asETypeInfoKind::LiveRegister);
	CHECK(LiveFirst.Ptr->InjectDefinitions(*Graph) != asERegistrationResult::Succeeded);
	CHECK(LiveFirst.Ptr->GetTypeInfoByName("Pair") == LiveType);
	alignas(FLiveObjectsPair) uint8 Storage[sizeof(FLiveObjectsPair)] = {};
	asIScriptFunction* Construct = nullptr;
	asIScriptFunction* Sum = LiveType->GetMethodByName("Sum");
	for (asUINT Index = 0; Index < LiveType->GetBehaviourCount(); ++Index)
	{
		asEBehaviours Kind = asBEHAVE_MAX;
		asIScriptFunction* Function = LiveType->GetBehaviourByIndex(Index, &Kind);
		if (Kind == asBEHAVE_CONSTRUCT) Construct = Function;
	}
	CHECK(ExecuteVoidMethod(*LiveFirst.Ptr, Construct, Storage) == int(asEXECUTION_FINISHED));
	auto* LivePair = reinterpret_cast<FLiveObjectsPair*>(Storage);
	LivePair->X = 20;
	LivePair->Y = 22;
	CHECK(ExecuteMethod(*LiveFirst.Ptr, Sum, LivePair) == 42);
}

TEST_CASE("AngelscriptCore.Registration.LiveObjects.TwoPrivateOwnersAndInvalidLayout", "[Registration][LiveObjects]")
{
	FEngineOwner A;
	FEngineOwner B;
	CHECK(RegisterPairSurface(*A.Ptr));
	CHECK(RegisterPairSurface(*B.Ptr));
	asCTypeInfo* TypeA = static_cast<asCTypeInfo*>(A.Ptr->GetTypeInfoByName("Pair"));
	asCTypeInfo* TypeB = static_cast<asCTypeInfo*>(B.Ptr->GetTypeInfoByName("Pair"));
	REQUIRE(TypeA != nullptr);
	REQUIRE(TypeB != nullptr);
	CHECK(TypeA != TypeB);
	CHECK(TypeA->GetTypeId() != TypeB->GetTypeId());
	CHECK(TypeA->GetEngine() == A.Ptr);
	CHECK(TypeB->GetEngine() == B.Ptr);
	asIScriptFunction* SumA = TypeA->GetMethodByName("Sum");
	asIScriptFunction* SumB = TypeB->GetMethodByName("Sum");
	CHECK(SumA != SumB);
	const asUINT PropertyCount = TypeA->GetPropertyCount();
	const asUINT MethodCount = TypeA->GetMethodCount();
	CHECK(A.Ptr->RegisterObjectProperty("Pair", "int Z", 10000) < 0);
	CHECK(A.Ptr->RegisterObjectMethod("Pair", "int Nope(Unknown a)",
		asFUNCTION(LiveObjectsGenericSum), asCALL_GENERIC) < 0);
	CHECK(TypeA->GetPropertyCount() == PropertyCount);
	CHECK(TypeA->GetMethodCount() == MethodCount);
	FLiveObjectsPair Pair{20, 22};
	CHECK(ExecuteMethod(*A.Ptr, SumB, &Pair) == int32(asINVALID_ARG));
	CHECK(ExecuteMethod(*B.Ptr, SumB, &Pair) == 42);
}
}

