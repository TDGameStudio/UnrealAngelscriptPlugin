#include "TestHarness.h"
#include "as_callfunc.h"
#include "as_definitions.h"
#include "as_objecttype.h"
#include "as_property.h"
#include "as_scriptfunction.h"
#include "as_type_id_registry.h"
#include "as_typeinfo.h"


struct FHostPair
{
	int32 X = 0;
	int32 Y = 0;
};

int32 HostPairSum(FHostPair* Self)
{
	return Self->X + Self->Y;
}

namespace HostGraphTestHelpers
{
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

static asSDefinitionOptions HostOptions(asCTypeIdAllocator* Allocator)
{
	asSDefinitionOptions Options;
	Options.Kind = asETypeInfoKind::HostProcess;
	Options.TypeIdAllocator = Allocator;
	return Options;
}

static bool Success(asEDefinitionResult Result)
{
	return Result == asEDefinitionResult::Succeeded;
}

static int32 CallHostPairSum(const asCScriptFunction& Function, FHostPair& Pair)
{
	const std::shared_ptr<asSSystemFunctionInterface> Interface = Function.GetProcessInterface();
	if (!Interface || !Interface->func)
	{
		return MIN_int32;
	}
	using FSum = int32(*)(FHostPair*);
	const FSum Target = reinterpret_cast<FSum>(Interface->func);
	return Target(&Pair);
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
	XAddress.Mode = asENativeAddressMode::Direct;
	XAddress.Offset = static_cast<int>(offsetof(FHostPair, X));
	asSNativePropertyAddress YAddress;
	YAddress.Mode = asENativeAddressMode::Direct;
	YAddress.Offset = static_cast<int>(offsetof(FHostPair, Y));
	return Success(Graph.CreateObjectType(Key(TypeKey), "Pair", "", asOBJ_VALUE | asOBJ_APP_CLASS, Type))
		&& Success(Graph.SetNativeLayout(*Type, sizeof(FHostPair), alignof(FHostPair)))
		&& Success(Graph.DefineNativeProperty(*Type, "X", Graph.Primitive(ttInt), XAddress, X))
		&& Success(Graph.DefineNativeProperty(*Type, "Y", Graph.Primitive(ttInt), YAddress, Y))
		&& Success(Graph.CreateFunction(Key(FunctionKey), "Sum", "", asFUNC_SYSTEM, Sum))
		&& Success(Graph.DefineFunction(*Sum, Graph.Primitive(ttInt), {}, Type))
		&& Success(Graph.BindNativeFunction(*Sum, asFUNCTION(HostPairSum), asCALL_CDECL_OBJFIRST))
		&& Success(Graph.FinalizeLayouts())
		&& Success(Graph.Freeze());
}



TEST_CASE("AngelscriptCore.Definitions.HostGraph.FrozenSharedIdentity", "[Definitions][HostGraph]")
{
	asCTypeIdAllocator Allocator;
	TUniquePtr<asCDefinitions> Graph = asCDefinitions::Create(HostOptions(&Allocator));
	asCObjectType* Type = nullptr;
	asCScriptFunction* Sum = nullptr;
	CHECK(BuildHostPair(*Graph, Type, Sum, 1, 2));
	CHECK(Type->GetTypeInfoKind() == asETypeInfoKind::HostProcess);
	CHECK(Sum->GetTypeInfoKind() == asETypeInfoKind::HostProcess);
	CHECK(Type->GetEngine() == nullptr);
	CHECK(Sum->GetEngine() == nullptr);
	CHECK(Type->GetStableKey() == Key(1));
	CHECK(Sum->GetStableKey() == Key(2));
	const int TypeId = Type->GetTypeId();
	const int FunctionId = Sum->GetId();
	CHECK(TypeId > 0);
	CHECK(FunctionId > 0);
	FHostPair Pair{20, 22};
	CHECK(CallHostPairSum(*Sum, Pair) == 42);
	CHECK(Graph->BindNativeFunction(*Sum, asFUNCTION(HostPairSum), asCALL_CDECL_OBJFIRST)
		== asEDefinitionResult::InvalidState);
	CHECK(Type->GetTypeId() == TypeId);
	CHECK(Sum->GetId() == FunctionId);
	CHECK(CallHostPairSum(*Sum, Pair) == 42);
}

TEST_CASE("AngelscriptCore.Definitions.HostGraph.RetainedRecursiveGraph", "[Definitions][HostGraph]")
{
	asCTypeIdAllocator Allocator;
	TUniquePtr<asCDefinitions> Producer = asCDefinitions::Create(HostOptions(&Allocator));
	asCObjectType* Left = nullptr;
	asCObjectType* Right = nullptr;
	asCScriptFunction* Next = nullptr;
	asCObjectProperty* LeftOther = nullptr;
	asCObjectProperty* RightOther = nullptr;
	CHECK(Success(Producer->CreateObjectType(Key(20), "Left", "Pair", asOBJ_REF | asOBJ_SCRIPT_OBJECT, Left)));
	CHECK(Success(Producer->CreateObjectType(Key(21), "Right", "Pair", asOBJ_REF | asOBJ_SCRIPT_OBJECT, Right)));
	CHECK(Success(Producer->AddProperty(*Left, "Other", asCDataType::CreateObjectHandle(Right, false), LeftOther)));
	CHECK(Success(Producer->AddProperty(*Right, "Other", asCDataType::CreateObjectHandle(Left, false), RightOther)));
	CHECK(Success(Producer->CreateFunction(Key(22), "Next", "Pair", asFUNC_SCRIPT, Next)));
	CHECK(Success(Producer->DefineFunction(*Next, asCDataType::CreateObjectHandle(Right, false), {}, Left)));
	CHECK(Success(Producer->FinalizeLayouts()));
	CHECK(Success(Producer->Freeze()));
	asSDefinitionDestroyCounters Counters;
	Producer->SetDestroyCounters(&Counters);
	asCDefinitionGraphLease First = asCDefinitions::AdoptGraph(MoveTemp(Producer));
	CHECK(!Producer.IsValid());
	CHECK(static_cast<bool>(First));
	asCDefinitionGraphLease Second = First->RetainGraph();
	First = asCDefinitionGraphLease();
	CHECK(Left->GetTypeInfoKind() == asETypeInfoKind::HostProcess);
	CHECK(Next->GetObjectType() == Left);
	CHECK(Next->GetReturnDataType().GetTypeInfo() == Right);
	CHECK(Left->GetMethodByName("Next") == Next);
	CHECK(Left->properties[0]->type.GetTypeInfo() == Right);
	CHECK(Right->properties[0]->type.GetTypeInfo() == Left);
	CHECK(Left->GetTypeId() > 0);
	CHECK(Next->GetId() > 0);
	Second = asCDefinitionGraphLease();
	CHECK(Counters.Types.load() == 2);
	CHECK(Counters.Functions.load() == 1);
	CHECK(Counters.Namespaces.load() == 1);
}

TEST_CASE("AngelscriptCore.Definitions.HostGraph.InvalidFreezeDoesNotPublish", "[Definitions][HostGraph]")
{
	asCTypeIdAllocator Isolated(asTYPEID_LAST_PRIMITIVE + 1, 1, 1);
	const int FirstTypeSequence = Isolated.PeekNextTypeSequence();
	const int FirstFunctionId = Isolated.PeekNextFunctionId();

	{
		TUniquePtr<asCDefinitions> Cycle = asCDefinitions::Create(HostOptions(&Isolated));
		asCObjectType* Left = nullptr;
		asCObjectType* Right = nullptr;
		asCObjectProperty* First = nullptr;
		asCObjectProperty* Second = nullptr;
		CHECK(Success(Cycle->CreateObjectType(Key(30), "Left", "", asOBJ_VALUE | asOBJ_SCRIPT_OBJECT, Left)));
		CHECK(Success(Cycle->CreateObjectType(Key(31), "Right", "", asOBJ_VALUE | asOBJ_SCRIPT_OBJECT, Right)));
		CHECK(Success(Cycle->AddProperty(*Left, "Value", asCDataType::CreateType(Right, false), First)));
		CHECK(Success(Cycle->AddProperty(*Right, "Value", asCDataType::CreateType(Left, false), Second)));
		CHECK(Cycle->FinalizeLayouts() == asEDefinitionResult::RecursiveValueType);
		CHECK(Cycle->Freeze() != asEDefinitionResult::Succeeded);
		CHECK_FALSE(Cycle->IsFrozen());
		CHECK(Left->GetTypeId() < 0);
		CHECK(Right->GetTypeId() < 0);
	}
	CHECK(Isolated.PeekNextTypeSequence() == FirstTypeSequence);
	CHECK(Isolated.PeekNextFunctionId() == FirstFunctionId);

	{
		TUniquePtr<asCDefinitions> Incomplete = asCDefinitions::Create(HostOptions(&Isolated));
		asCObjectType* Type = nullptr;
		CHECK(Success(Incomplete->CreateObjectType(Key(40), "Pair", "", asOBJ_VALUE | asOBJ_APP_CLASS, Type)));
		CHECK(Incomplete->FinalizeLayouts() == asEDefinitionResult::IncompleteDefinition);
		CHECK(Incomplete->Freeze() != asEDefinitionResult::Succeeded);
		CHECK_FALSE(Incomplete->IsFrozen());
		CHECK(Type->GetTypeId() < 0);
	}
	CHECK(Isolated.PeekNextTypeSequence() == FirstTypeSequence);
	CHECK(Isolated.PeekNextFunctionId() == FirstFunctionId);

	asCObjectType* LiveType = nullptr;
	asCScriptFunction* LiveSum = nullptr;
	TUniquePtr<asCDefinitions> Live = asCDefinitions::Create(HostOptions(&Isolated));
	CHECK(BuildHostPair(*Live, LiveType, LiveSum, 50, 51));
	const int LiveTypeId = LiveType->GetTypeId();
	const int LiveFunctionId = LiveSum->GetId();
	CHECK(LiveTypeId > 0);
	CHECK(LiveFunctionId > 0);
	FHostPair Pair{20, 22};
	CHECK(CallHostPairSum(*LiveSum, Pair) == 42);

	TUniquePtr<asCDefinitions> Exhausted = asCDefinitions::Create(HostOptions(&Isolated));
	asCObjectType* LateType = nullptr;
	asCScriptFunction* LateSum = nullptr;
	CHECK(Success(Exhausted->CreateObjectType(Key(60), "Pair", "", asOBJ_VALUE | asOBJ_APP_CLASS, LateType)));
	CHECK(Success(Exhausted->SetNativeLayout(*LateType, sizeof(FHostPair), alignof(FHostPair))));
	asCObjectProperty* X = nullptr;
	asSNativePropertyAddress Address;
	Address.Mode = asENativeAddressMode::Direct;
	Address.Offset = static_cast<int>(offsetof(FHostPair, X));
	CHECK(Success(Exhausted->DefineNativeProperty(*LateType, "X", Exhausted->Primitive(ttInt), Address, X)));
	CHECK(Success(Exhausted->CreateFunction(Key(61), "Sum", "", asFUNC_SYSTEM, LateSum)));
	CHECK(Success(Exhausted->DefineFunction(*LateSum, Exhausted->Primitive(ttInt), {}, LateType)));
	CHECK(Success(Exhausted->BindNativeFunction(*LateSum, asFUNCTION(HostPairSum), asCALL_CDECL_OBJFIRST)));
	CHECK(Success(Exhausted->FinalizeLayouts()));
	CHECK(Exhausted->Freeze() != asEDefinitionResult::Succeeded);
	CHECK_FALSE(Exhausted->IsFrozen());
	CHECK(LateType->GetTypeId() < 0);
	CHECK(LateSum->GetId() <= 0);
	CHECK(LiveType->GetTypeId() == LiveTypeId);
	CHECK(LiveSum->GetId() == LiveFunctionId);
	CHECK(CallHostPairSum(*LiveSum, Pair) == 42);
}
}

