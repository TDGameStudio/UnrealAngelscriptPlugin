#include "TestHarness.h"
#include "as_callfunc.h"
#include "as_definitions.h"
#include "as_objecttype.h"
#include "as_property.h"
#include "as_scriptengine.h"
#include "as_scriptfunction.h"
#include "as_typeinfo.h"


struct FHostInjectionPair
{
	int32 X = 0;
	int32 Y = 0;
};

int32 HostInjectionPairSum(FHostInjectionPair* Self)
{
	return Self->X + Self->Y;
}

namespace HostInjectionTestHelpers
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

static bool Injected(asERegistrationResult Result)
{
	return Result == asERegistrationResult::Succeeded;
}

static int32 CallSum(const asCScriptFunction& Function, FHostInjectionPair& Pair)
{
	const std::shared_ptr<asSSystemFunctionInterface> Interface = Function.GetProcessInterface();
	if (!Interface || !Interface->func)
	{
		return MIN_int32;
	}
	using FSum = int32(*)(FHostInjectionPair*);
	return reinterpret_cast<FSum>(Interface->func)(&Pair);
}

static int32 CountRegistered(const asCScriptEngine& Engine, const asCDefinitions* Graph)
{
	int32 Count = 0;
	for (const asCDefinitions* Item : Engine.GetRegisteredDefinitions())
	{
		if (Item == Graph)
		{
			++Count;
		}
	}
	return Count;
}

bool BuildHostPair(
	asCDefinitions& Graph,
	asCObjectType*& Type,
	asCScriptFunction*& Sum,
	uint32 TypeKey,
	uint32 FunctionKey)
{
	Type = nullptr;
	Sum = nullptr;
	asCObjectProperty* X = nullptr;
	asCObjectProperty* Y = nullptr;
	asSNativePropertyAddress XAddress;
	XAddress.Offset = static_cast<int>(offsetof(FHostInjectionPair, X));
	asSNativePropertyAddress YAddress;
	YAddress.Offset = static_cast<int>(offsetof(FHostInjectionPair, Y));
	return Success(Graph.CreateObjectType(Key(TypeKey), "Pair", "", asOBJ_VALUE | asOBJ_APP_CLASS, Type))
		&& Success(Graph.SetNativeLayout(*Type, sizeof(FHostInjectionPair), alignof(FHostInjectionPair)))
		&& Success(Graph.DefineNativeProperty(*Type, "X", Graph.Primitive(ttInt), XAddress, X))
		&& Success(Graph.DefineNativeProperty(*Type, "Y", Graph.Primitive(ttInt), YAddress, Y))
		&& Success(Graph.CreateFunction(Key(FunctionKey), "Sum", "", asFUNC_SYSTEM, Sum))
		&& Success(Graph.DefineFunction(*Sum, Graph.Primitive(ttInt), {}, Type))
		&& Success(Graph.BindNativeFunction(*Sum, asFUNCTION(HostInjectionPairSum), asCALL_CDECL_OBJFIRST))
		&& Success(Graph.FinalizeLayouts())
		&& Success(Graph.Freeze());
}



TEST_CASE("AngelscriptCore.Registration.HostInjection.TwoReceivingDirectories", "[Registration][HostInjection]")
{
	FEngineOwner A;
	FEngineOwner B;
	TUniquePtr<asCDefinitions> Producer = asCDefinitions::Create(HostOptions());
	asCObjectType* Type = nullptr;
	asCScriptFunction* Sum = nullptr;
	CHECK(BuildHostPair(*Producer, Type, Sum, 1, 2));
	const int TypeId = Type->GetTypeId();
	const int FunctionId = Sum->GetId();
	asCDefinitionGraphLease Graph = asCDefinitions::AdoptGraph(MoveTemp(Producer));
	CHECK(Injected(A.Ptr->InjectDefinitions(*Graph)));
	CHECK(Injected(B.Ptr->InjectDefinitions(*Graph)));
	CHECK(A.Ptr->FindType("", "Pair") == Type);
	CHECK(B.Ptr->FindType("", "Pair") == Type);
	CHECK(A.Ptr->FindType(Key(1)) == Type);
	CHECK(B.Ptr->FindType(Key(1)) == Type);
	CHECK(A.Ptr->FindFunction(Key(2)) == Sum);
	CHECK(B.Ptr->FindFunction(Key(2)) == Sum);
	CHECK(A.Ptr->GetTypeInfoById(TypeId) == Type);
	CHECK(B.Ptr->GetTypeInfoById(TypeId) == Type);
	CHECK(A.Ptr->GetFunctionById(FunctionId) == Sum);
	CHECK(B.Ptr->GetFunctionById(FunctionId) == Sum);
	CHECK(Type->GetEngine() == nullptr);
	CHECK(Sum->GetEngine() == nullptr);
	CHECK(Type->GetTypeId() == TypeId);
	CHECK(Sum->GetId() == FunctionId);
	FHostInjectionPair Pair{20, 22};
	CHECK(CallSum(*Sum, Pair) == 42);
}

TEST_CASE("AngelscriptCore.Registration.HostInjection.ConflictLeavesPriorState", "[Registration][HostInjection]")
{
	FEngineOwner A;
	FEngineOwner B;
	TUniquePtr<asCDefinitions> Producer = asCDefinitions::Create(HostOptions());
	asCObjectType* Type = nullptr;
	asCScriptFunction* Sum = nullptr;
	CHECK(BuildHostPair(*Producer, Type, Sum, 10, 11));
	asCDefinitionGraphLease Graph = asCDefinitions::AdoptGraph(MoveTemp(Producer));
	CHECK(Injected(A.Ptr->InjectDefinitions(*Graph)));
	CHECK(Injected(B.Ptr->InjectDefinitions(*Graph)));
	const auto ABefore = A.Ptr->GetRegistrationCounts();
	const auto BBefore = B.Ptr->GetRegistrationCounts();
	const int TypeId = Type->GetTypeId();
	const int FunctionId = Sum->GetId();

	TUniquePtr<asCDefinitions> NameClash = asCDefinitions::Create(HostOptions());
	asCObjectType* OtherType = nullptr;
	asCScriptFunction* OtherSum = nullptr;
	CHECK(BuildHostPair(*NameClash, OtherType, OtherSum, 12, 13));
	asCDefinitionGraphLease NameClashLease = asCDefinitions::AdoptGraph(MoveTemp(NameClash));
	CHECK(A.Ptr->InjectDefinitions(*NameClashLease) == asERegistrationResult::NameConflict);

	TUniquePtr<asCDefinitions> Unfrozen = asCDefinitions::Create(HostOptions());
	asCObjectType* Late = nullptr;
	CHECK(Success(Unfrozen->CreateObjectType(Key(14), "Late", "", asOBJ_VALUE | asOBJ_SCRIPT_OBJECT, Late)));
	CHECK(A.Ptr->InjectDefinitions(*Unfrozen) == asERegistrationResult::InvalidState);

	TUniquePtr<asCDefinitions> Script = asCDefinitions::Create();
	asCObjectType* ScriptType = nullptr;
	CHECK(Success(Script->CreateObjectType(Key(15), "Box", "", asOBJ_VALUE | asOBJ_SCRIPT_OBJECT, ScriptType)));
	CHECK(Success(Script->FinalizeLayouts()));
	CHECK(Success(Script->Freeze()));
	CHECK(A.Ptr->InjectDefinitions(*Script) != asERegistrationResult::Succeeded);

	CHECK(A.Ptr->GetRegistrationCounts() == ABefore);
	CHECK(B.Ptr->GetRegistrationCounts() == BBefore);
	CHECK(A.Ptr->FindType("", "Pair") == Type);
	CHECK(B.Ptr->FindType("", "Pair") == Type);
	CHECK(A.Ptr->GetTypeInfoById(TypeId) == Type);
	CHECK(A.Ptr->GetFunctionById(FunctionId) == Sum);
	CHECK(Type->GetTypeId() == TypeId);
	CHECK(Type->GetEngine() == nullptr);
	FHostInjectionPair Pair{20, 22};
	CHECK(CallSum(*Sum, Pair) == 42);
}

TEST_CASE("AngelscriptCore.Registration.HostInjection.DetachAndRetry", "[Registration][HostInjection]")
{
	FEngineOwner A;
	FEngineOwner B;
	TUniquePtr<asCDefinitions> Producer = asCDefinitions::Create(HostOptions());
	asCObjectType* Type = nullptr;
	asCScriptFunction* Sum = nullptr;
	CHECK(BuildHostPair(*Producer, Type, Sum, 20, 21));
	asSDefinitionDestroyCounters Counters;
	Producer->SetDestroyCounters(&Counters);
	asCDefinitionGraphLease Graph = asCDefinitions::AdoptGraph(MoveTemp(Producer));
	CHECK(Injected(A.Ptr->InjectDefinitions(*Graph)));
	CHECK(Injected(B.Ptr->InjectDefinitions(*Graph)));
	CHECK(CountRegistered(*A.Ptr, Graph.Get()) == 1);
	CHECK(CountRegistered(*B.Ptr, Graph.Get()) == 1);
	const auto BBefore = B.Ptr->GetRegistrationCounts();
	Graph = asCDefinitionGraphLease();
	A.Reset();
	CHECK(B.Ptr->FindType("", "Pair") == Type);
	CHECK(B.Ptr->FindFunction(Key(21)) == Sum);
	CHECK(Type->GetEngine() == nullptr);
	FHostInjectionPair Pair{20, 22};
	CHECK(CallSum(*Sum, Pair) == 42);
	CHECK(B.Ptr->InjectDefinitions(*Type->GetDefinitions()) == asERegistrationResult::AlreadyRegistered);
	CHECK(B.Ptr->GetRegistrationCounts() == BBefore);
	CHECK(CountRegistered(*B.Ptr, Type->GetDefinitions()) == 1);
	B.Reset();
	CHECK(Counters.Types.load() == 1);
	CHECK(Counters.Functions.load() == 1);
	CHECK(Counters.Namespaces.load() == 1);
}
}

