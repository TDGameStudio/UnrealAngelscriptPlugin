#include "TestHarness.h"
#include "as_definitions.h"
#include "as_objecttype.h"
#include "as_scriptfunction.h"
#include "as_typeinfo.h"

#include <atomic>
#include <thread>
#include <type_traits>
#include <vector>


static_assert(!std::is_constructible_v<asCObjectType, asCDefinitions&, const AS_NAMESPACE_QUALIFIER asSStableKey&>);
static_assert(!std::is_constructible_v<asCScriptFunction, asCDefinitions&, const AS_NAMESPACE_QUALIFIER asSStableKey&, asEFuncType>);
static_assert(!std::is_constructible_v<asCEnumType, asCDefinitions&, const AS_NAMESPACE_QUALIFIER asSStableKey&>);
static_assert(!std::is_constructible_v<asCTypedefType, asCDefinitions&, const AS_NAMESPACE_QUALIFIER asSStableKey&>);

namespace DefinitionSetTestHelpers
{
static AS_NAMESPACE_QUALIFIER asSStableKey Key(uint32 Value)
{
	uint8 Bytes[32] = {};
	for (int Index = 0; Index != 4; ++Index) Bytes[Index] = static_cast<uint8>(Value >> (Index * 8));
	AS_NAMESPACE_QUALIFIER asSStableKey Result;
	check(AS_NAMESPACE_QUALIFIER asSStableKey::TryCreate(MakeArrayView(Bytes), Result));
	return Result;
}

static bool Success(asEDefinitionResult Result) { return Result == asEDefinitionResult::Succeeded; }



TEST_CASE("AngelscriptCore.Definitions.DefinitionSet.ActualTypesAndMethodsNeedNoEngineOrNumericIds", "[Definitions][DefinitionSet]")
{
	TUniquePtr<asCDefinitions> Set = MakeUnique<asCDefinitions>();
	asCObjectType* Type = nullptr;
	asCScriptFunction* Method = nullptr;
	CHECK(Success(Set->CreateObjectType(Key(1), "Counter", "Gameplay", asOBJ_VALUE | asOBJ_SCRIPT_OBJECT, Type)));
	CHECK(Success(Set->CreateFunction(Key(2), "Read", "Gameplay", asFUNC_SCRIPT, Method)));
	CHECK(Success(Set->DefineFunction(*Method, Set->Primitive(ttInt), {}, Type)));
	CHECK(Success(Set->FinalizeLayouts()));
	CHECK(Success(Set->Freeze()));
	CHECK(Type->GetDefinitions() == Set.Get());
	CHECK(Method->GetDefinitions() == Set.Get());
	CHECK(Type->GetMethodByIndex(0) == Method);
	CHECK(Type->GetMethodByName("Read") == Method);
	CHECK(Method->GetObjectType() == Type);
	CHECK(Set->FindType(Key(1)) == Type);
	CHECK(Set->FindFunction(Key(2)) == Method);
	CHECK(Type->GetStableKey() == Key(1));
	CHECK(Method->GetStableKey() == Key(2));
	CHECK(Type->GetEngine() == nullptr);
	CHECK(Method->GetEngine() == nullptr);
	CHECK(Type->GetTypeId() < 0);
	CHECK(Method->GetId() <= 0);
	CHECK(Method->GetTypeId() < 0);
	CHECK(Type->GetConfigGroup() == nullptr);
	CHECK(Method->GetConfigGroup() == nullptr);
}

TEST_CASE("AngelscriptCore.Definitions.DefinitionSet.MethodLeaseRetainsOwnerSignatureAndNamespace", "[Definitions][DefinitionSet]")
{
	auto Set = asCDefinitions::Create();
	asCObjectType* Type = nullptr;
	asCScriptFunction* Method = nullptr;
	CHECK(Success(Set->CreateObjectType(Key(10), "Node", "Graph", asOBJ_REF | asOBJ_SCRIPT_OBJECT, Type)));
	CHECK(Success(Set->CreateFunction(Key(11), "Next", "Graph", asFUNC_SCRIPT, Method)));
	CHECK(Success(Set->DefineFunction(*Method, asCDataType::CreateObjectHandle(Type, false), {}, Type)));
	CHECK(Success(Set->FinalizeLayouts()));
	CHECK(Success(Set->Freeze()));
	CHECK(Method->GetObjectType() == Type);
	CHECK(Method->GetReturnDataType().GetTypeInfo() == Type);
	CHECK(FString(ANSI_TO_TCHAR(Type->GetNamespace())) == FString(TEXT("Graph")));
	CHECK(FString(ANSI_TO_TCHAR(Method->GetDeclaration())).Contains(TEXT("Node::Next")));
	REQUIRE(Set.Get() != nullptr);
}

TEST_CASE("AngelscriptCore.Definitions.DefinitionSet.TypeLeaseRetainsRecursiveMembersUntilFinalRelease", "[Definitions][DefinitionSet]")
{
	auto Set = asCDefinitions::Create();
	asCObjectType* Left = nullptr;
	asCObjectType* Right = nullptr;
	asCObjectProperty* Property = nullptr;
	CHECK(Success(Set->CreateObjectType(Key(20), "Left", "Pair", asOBJ_REF | asOBJ_SCRIPT_OBJECT, Left)));
	CHECK(Success(Set->CreateObjectType(Key(21), "Right", "Pair", asOBJ_REF | asOBJ_SCRIPT_OBJECT, Right)));
	CHECK(Success(Set->AddProperty(*Left, "Other", asCDataType::CreateObjectHandle(Right, false), Property)));
	CHECK(Success(Set->AddProperty(*Right, "Other", asCDataType::CreateObjectHandle(Left, false), Property)));
	CHECK(Success(Set->FinalizeLayouts()));
	CHECK(Success(Set->Freeze()));
	CHECK(Left->properties[0]->type.GetTypeInfo() == Right);
	CHECK(Right->properties[0]->type.GetTypeInfo() == Left);
	REQUIRE(Set.Get() != nullptr);
}

TEST_CASE("AngelscriptCore.Definitions.DefinitionSet.ByValueRecursionFailsWithoutPartialLayouts", "[Definitions][DefinitionSet]")
{
	auto Set = asCDefinitions::Create();
	asCObjectType* Left = nullptr;
	asCObjectType* Right = nullptr;
	asCObjectProperty* First = nullptr;
	asCObjectProperty* Second = nullptr;
	CHECK(Success(Set->CreateObjectType(Key(30), "Left", "", asOBJ_VALUE | asOBJ_SCRIPT_OBJECT, Left)));
	CHECK(Success(Set->CreateObjectType(Key(31), "Right", "", asOBJ_VALUE | asOBJ_SCRIPT_OBJECT, Right)));
	CHECK(Success(Set->AddProperty(*Left, "Value", asCDataType::CreateType(Right, false), First)));
	CHECK(Success(Set->AddProperty(*Right, "Value", asCDataType::CreateType(Left, false), Second)));
	CHECK(Set->FinalizeLayouts() == asEDefinitionResult::RecursiveValueType);
	CHECK(First->byteOffset == -1);
	CHECK(Second->byteOffset == -1);
	CHECK(Set->Freeze() == asEDefinitionResult::IncompleteDefinition);
	CHECK_FALSE(Set->IsFrozen());
}

TEST_CASE("AngelscriptCore.Definitions.DefinitionSet.FreezeRequiresCompleteSignaturesAndFinalizedLayouts", "[Definitions][DefinitionSet]")
{
	auto Set = asCDefinitions::Create();
	asCObjectType* Type = nullptr;
	asCScriptFunction* Function = nullptr;
	CHECK(Success(Set->CreateObjectType(Key(40), "Value", "", asOBJ_VALUE | asOBJ_SCRIPT_OBJECT, Type)));
	CHECK(Success(Set->CreateFunction(Key(41), "Run", "", asFUNC_SCRIPT, Function)));
	CHECK(Set->Freeze() == asEDefinitionResult::IncompleteDefinition);
	CHECK(Success(Set->FinalizeLayouts()));
	CHECK(Set->Freeze() == asEDefinitionResult::IncompleteDefinition);
	CHECK(Success(Set->DefineFunction(*Function, Set->Primitive(ttVoid), {})));
	CHECK(Success(Set->FinalizeLayouts()));
	CHECK(Success(Set->Freeze()));
}

TEST_CASE("AngelscriptCore.Definitions.DefinitionSet.FrozenSetRejectsNewObjectsAndSemanticEdges", "[Definitions][DefinitionSet]")
{
	auto Set = asCDefinitions::Create();
	asCObjectType* Type = nullptr;
	CHECK(Success(Set->CreateObjectType(Key(50), "Frozen", "", asOBJ_VALUE | asOBJ_SCRIPT_OBJECT, Type)));
	CHECK(Success(Set->FinalizeLayouts()));
	CHECK(Success(Set->Freeze()));
	asCObjectProperty* Property = nullptr;
	asCObjectType* NewType = nullptr;
	CHECK(Set->AddProperty(*Type, "Late", Set->Primitive(ttInt), Property) == asEDefinitionResult::InvalidState);
	CHECK(Set->CreateObjectType(Key(51), "Late", "", asOBJ_VALUE, NewType) == asEDefinitionResult::InvalidState);
	CHECK(Property == nullptr);
	CHECK(NewType == nullptr);
	CHECK(static_cast<int32>(Type->GetPropertyCount()) == 0);
	CHECK(Set->GetTypes().Num() == 1);
}

TEST_CASE("AngelscriptCore.Definitions.DefinitionSet.LayoutUsesTargetPointerSizeAndAlignment", "[Definitions][DefinitionSet]")
{
	asSDefinitionOptions Options;
	Options.PointerByteSize = 4;
	auto Set = asCDefinitions::Create(Options);
	asCObjectType* Type = nullptr;
	asCObjectProperty* Tag = nullptr;
	asCObjectProperty* Number = nullptr;
	asCObjectProperty* Next = nullptr;
	CHECK(Success(Set->CreateObjectType(Key(60), "Layout", "", asOBJ_VALUE | asOBJ_SCRIPT_OBJECT, Type)));
	CHECK(Success(Set->AddProperty(*Type, "Tag", Set->Primitive(ttUInt8), Tag)));
	CHECK(Success(Set->AddProperty(*Type, "Number", Set->Primitive(ttInt), Number)));
	asCDataType Reference = asCDataType::CreateType(Type, false);
	Reference.MakeReference(true);
	CHECK(Success(Set->AddProperty(*Type, "Next", Reference, Next)));
	CHECK(Success(Set->FinalizeLayouts()));
	CHECK(Tag->byteOffset == 0);
	CHECK(Number->byteOffset == 4);
	CHECK(Next->byteOffset == 8);
	CHECK(static_cast<int32>(Type->GetSize()) == 12);
	CHECK(Type->alignment == 4);
}

TEST_CASE("AngelscriptCore.Definitions.DefinitionSet.EnumAliasAndFuncdefAreActualOwnedTypes", "[Definitions][DefinitionSet]")
{
	auto Set = asCDefinitions::Create();
	asCEnumType* Enum = nullptr;
	asCTypedefType* Alias = nullptr;
	asCCallableType* CallableType = nullptr;
	asCScriptFunction* Signature = nullptr;
	CHECK(Success(Set->CreateEnumType(Key(70), "Mode", "Api", Enum)));
	CHECK(Success(Set->AddEnumValue(*Enum, "Enabled", 17)));
	CHECK(Success(Set->CreateTypedefType(Key(71), "ModeAlias", "Api", Alias)));
	CHECK(Success(Set->SetAlias(*Alias, asCDataType::CreateType(Enum, false))));
	CHECK(Success(Set->CreateFunction(Key(72), "Callback", "Api", asFUNC_CALLABLE_SIGNATURE, Signature)));
	asSDefinitionParameter Parameter;
	Parameter.Name = "Mode";
	Parameter.Type = asCDataType::CreateType(Alias, false);
	CHECK(Success(Set->DefineFunction(*Signature, Set->Primitive(ttVoid), MakeArrayView(&Parameter, 1))));
	CHECK(Success(Set->CreateCallableType(Key(73), "Callback", "Api", *Signature, CallableType)));
	CHECK(Success(Set->FinalizeLayouts()));
	CHECK(Success(Set->Freeze()));
	int Value = 0;
	CHECK(FString(ANSI_TO_TCHAR(Enum->GetEnumValueByIndex(0, &Value))) == FString(TEXT("Enabled")));
	CHECK(Value == 17);
	CHECK(CallableType->GetCallableSignature() == Signature);
	CHECK(Signature->GetParameterDataType(0)->GetTypeInfo() == Alias);
	CHECK(Alias->aliasForType.GetTypeInfo() == Enum);
	REQUIRE(Set.Get() != nullptr);
}

TEST_CASE("AngelscriptCore.Definitions.DefinitionSet.FrozenDependencyLifetimeAndForeignEdgesAreExplicit", "[Definitions][DefinitionSet]")
{
	auto Dependency = asCDefinitions::Create();
	asCObjectType* External = nullptr;
	CHECK(Success(Dependency->CreateObjectType(Key(80), "External", "Shared", asOBJ_VALUE | asOBJ_SCRIPT_OBJECT, External)));
	auto Set = asCDefinitions::Create();
	CHECK(Set->AddDependency(Dependency.Get()) == asEDefinitionResult::UnfrozenDependency);
	CHECK(Success(Dependency->FinalizeLayouts()));
	CHECK(Success(Dependency->Freeze()));
	asCObjectType* Local = nullptr;
	asCObjectProperty* Property = nullptr;
	CHECK(Success(Set->CreateObjectType(Key(81), "Local", "", asOBJ_VALUE | asOBJ_SCRIPT_OBJECT, Local)));
	CHECK(Set->AddProperty(*Local, "External", asCDataType::CreateType(External, false), Property) == asEDefinitionResult::ForeignOwner);
	CHECK(Success(Set->AddDependency(Dependency.Get())));
	CHECK(Success(Set->AddProperty(*Local, "External", asCDataType::CreateType(External, false), Property)));
	CHECK(Success(Set->FinalizeLayouts()));
	CHECK(Success(Set->Freeze()));
	CHECK(Dependency->AddDependency(Set.Get()) == asEDefinitionResult::InvalidState);
	CHECK(FString(ANSI_TO_TCHAR(Property->type.GetTypeInfo()->GetNamespace())) == FString(TEXT("Shared")));
	REQUIRE(Dependency.Get() != nullptr);
	REQUIRE(Set.Get() != nullptr);
}

TEST_CASE("AngelscriptCore.Definitions.DefinitionSet.ImmutableOptionsDoNotFollowCallerOrOtherSetChanges", "[Definitions][DefinitionSet]")
{
	asSDefinitionOptions Options;
	Options.FloatIsFloat64 = false;
	auto Float32Image = asCDefinitions::Create(Options);
	Options.FloatIsFloat64 = true;
	auto Float64Image = asCDefinitions::Create(Options);
	const asCDataType Float32 = Float32Image->Primitive(ttFloat32);
	const asCDataType Float64 = Float64Image->Primitive(ttFloat64);
	CHECK(FString(ANSI_TO_TCHAR(Float32.Format(nullptr).AddressOf())) == FString(TEXT("float")));
	CHECK(FString(ANSI_TO_TCHAR(Float64.Format(nullptr).AddressOf())) == FString(TEXT("float")));
	CHECK(FString(ANSI_TO_TCHAR(Float64Image->Primitive(ttFloat32).Format(nullptr).AddressOf())) == FString(TEXT("float32")));
	CHECK_FALSE(Float32Image->GetOptions().FloatIsFloat64);
	CHECK(FString(ANSI_TO_TCHAR(Float32.Format(nullptr).AddressOf())) == FString(TEXT("float")));
	CHECK(Float32Image->Primitive(ttFloat).GetTokenType() == ttFloat32);
	CHECK(Float64Image->Primitive(ttFloat).GetTokenType() == ttFloat64);
	CHECK(Float32Image->Primitive(ttFloat).GetSizeInMemoryBytes() == 4);
	CHECK(Float64Image->Primitive(ttDouble).GetSizeInMemoryBytes() == 8);
}

TEST_CASE("AngelscriptCore.Definitions.DefinitionSet.SignatureQueriesRetainTypesNamesFlagsAndDefaults", "[Definitions][DefinitionSet]")
{
	auto Set = asCDefinitions::Create();
	asCScriptFunction* Function = nullptr;
	CHECK(Success(Set->CreateFunction(Key(90), "Read", "Api", asFUNC_SCRIPT, Function)));
	asSDefinitionParameter Parameter;
	Parameter.Name = "Count";
	Parameter.Type = Set->Primitive(ttInt);
	Parameter.Flags = asTM_NONE;
	Parameter.DefaultArgument = "7";
	CHECK(Success(Set->DefineFunction(*Function, Set->Primitive(ttInt), MakeArrayView(&Parameter, 1))));
	Parameter.Name = "ChangedCallerStorage";
	int TypeId = 999;
	const char* Name = nullptr;
	const char* Default = nullptr;
	asDWORD Flags = 999;
	CHECK(Function->GetParam(0, &TypeId, &Flags, &Name, &Default) == asSUCCESS);
	CHECK(TypeId == asTYPEID_INT32);
	CHECK(FString(ANSI_TO_TCHAR(Name)) == FString(TEXT("Count")));
	CHECK(FString(ANSI_TO_TCHAR(Default)) == FString(TEXT("7")));
	CHECK(Flags == asDWORD(asTM_NONE));
	CHECK(Function->GetParameterDataType(0)->GetTokenType() == ttInt);
	CHECK(Function->GetParameterDataType(1) == nullptr);
	CHECK(Function->GetReturnTypeId() == asTYPEID_INT32);
}

TEST_CASE("AngelscriptCore.Definitions.DefinitionSet.DuplicateIdentityAndNameFailuresDoNotPublishObjects", "[Definitions][DefinitionSet]")
{
	auto Set = asCDefinitions::Create();
	asCObjectType* Type = nullptr;
	asCObjectType* Other = nullptr;
	CHECK(Success(Set->CreateObjectType(Key(100), "Name", "Scope", asOBJ_VALUE, Type)));
	CHECK(Set->CreateObjectType(Key(100), "Other", "Scope", asOBJ_VALUE, Other) == asEDefinitionResult::DuplicateIdentity);
	CHECK(Set->CreateObjectType(Key(101), "Name", "Scope", asOBJ_VALUE, Other) == asEDefinitionResult::DuplicateName);
	CHECK(Other == nullptr);
	CHECK(Set->GetTypes().Num() == 1);
	asCScriptFunction* DelegateInstance = nullptr;
	CHECK(Set->CreateFunction(Key(102), "LiveDelegate", "", asFUNC_DELEGATE, DelegateInstance) == asEDefinitionResult::InvalidArgument);
	CHECK(DelegateInstance == nullptr);
}

TEST_CASE("AngelscriptCore.Definitions.DefinitionSet.FactoryAndBehaviourQueriesUseObjectsBeforeRegistration", "[Definitions][DefinitionSet]")
{
	auto Set = asCDefinitions::Create();
	asCObjectType* Type = nullptr;
	asCScriptFunction* Factory = nullptr;
	CHECK(Success(Set->CreateObjectType(Key(110), "Thing", "", asOBJ_REF | asOBJ_SCRIPT_OBJECT, Type)));
	CHECK(Success(Set->CreateFunction(Key(111), "MakeThing", "", asFUNC_SCRIPT, Factory)));
	CHECK(Success(Set->DefineFunction(*Factory, asCDataType::CreateObjectHandle(Type, false), {})));
	CHECK(Success(Set->AddBehaviour(*Type, asBEHAVE_FACTORY, *Factory)));
	CHECK(static_cast<int32>(Type->GetFactoryCount()) == 1);
	CHECK(Type->GetFactoryByIndex(0) == Factory);
	asEBehaviours Behaviour = asBEHAVE_CONSTRUCT;
	CHECK(Type->GetBehaviourByIndex(0, &Behaviour) == Factory);
	CHECK(Behaviour == asBEHAVE_FACTORY);
	CHECK(Factory->GetId() <= 0);
}

TEST_CASE("AngelscriptCore.Definitions.DefinitionSet.InheritanceAndInterfacesRemainLocalDefinitionRelations", "[Definitions][DefinitionSet]")
{
	auto Set = asCDefinitions::Create();
	asCObjectType* Base = nullptr;
	asCObjectType* Derived = nullptr;
	asCObjectType* Interface = nullptr;
	asCObjectProperty* Property = nullptr;
	CHECK(Success(Set->CreateObjectType(Key(120), "Base", "", asOBJ_VALUE | asOBJ_SCRIPT_OBJECT, Base)));
	CHECK(Success(Set->CreateObjectType(Key(121), "Derived", "", asOBJ_VALUE | asOBJ_SCRIPT_OBJECT, Derived)));
	CHECK(Success(Set->CreateObjectType(Key(122), "Interface", "", asOBJ_REF | asOBJ_SCRIPT_OBJECT, Interface)));
	CHECK(Success(Set->SetInterfaceDeclaration(*Interface)));
	CHECK(Success(Set->AddProperty(*Base, "First", Set->Primitive(ttInt), Property)));
	CHECK(Success(Set->SetBaseType(*Derived, *Base)));
	CHECK(Success(Set->AddInterface(*Derived, *Interface)));
	CHECK(Success(Set->AddProperty(*Derived, "Second", Set->Primitive(ttInt), Property)));
	CHECK(Success(Set->FinalizeLayouts()));
	CHECK(Derived->GetBaseType() == Base);
	CHECK(Derived->DerivesFrom(Base));
	CHECK(Derived->Implements(Interface));
	CHECK(Property->byteOffset == 4);
	CHECK(static_cast<int32>(Derived->GetSize()) == 8);
}

TEST_CASE("AngelscriptCore.Definitions.DefinitionSet.AliasCycleIsRejectedWithoutRecursingForever", "[Definitions][DefinitionSet]")
{
	auto Set = asCDefinitions::Create();
	asCTypedefType* Left = nullptr;
	asCTypedefType* Right = nullptr;
	CHECK(Success(Set->CreateTypedefType(Key(130), "Left", "", Left)));
	CHECK(Success(Set->CreateTypedefType(Key(131), "Right", "", Right)));
	CHECK(Success(Set->SetAlias(*Left, asCDataType::CreateType(Right, false))));
	CHECK(Success(Set->SetAlias(*Right, asCDataType::CreateType(Left, false))));
	CHECK(Set->FinalizeLayouts() == asEDefinitionResult::RecursiveValueType);
	CHECK_FALSE(Set->IsFrozen());
}

TEST_CASE("AngelscriptCore.Definitions.DefinitionSet.InvalidNativeLayoutDoesNotBecomeAValidFrozenType", "[Definitions][DefinitionSet]")
{
	auto Set = asCDefinitions::Create();
	asCObjectType* Native = nullptr;
	CHECK(Success(Set->CreateObjectType(Key(140), "Native", "", asOBJ_VALUE | asOBJ_POD, Native)));
	CHECK(Set->SetNativeLayout(*Native, 12, 3) == asEDefinitionResult::InvalidLayout);
	CHECK(Set->FinalizeLayouts() == asEDefinitionResult::IncompleteDefinition);
	CHECK(Success(Set->SetNativeLayout(*Native, 16, 8)));
	CHECK(Success(Set->FinalizeLayouts()));
	CHECK(Success(Set->Freeze()));
	CHECK(static_cast<int32>(Native->GetSize()) == 16);
	CHECK(Native->alignment == 8);
}

TEST_CASE("AngelscriptCore.Definitions.DefinitionSet.ConcurrentFactoriesSerializeOwnershipWithoutAnEngine", "[Definitions][DefinitionSet]")
{
	auto Set = asCDefinitions::Create();
	std::atomic<int> Ready{0};
	std::atomic<bool> Start{false};
	std::atomic<bool> Failed{false};
	std::vector<std::thread> Workers;
	for (uint32 Index = 0; Index < 8; ++Index)
	{
		Workers.emplace_back([&, Index]
		{
			Ready.fetch_add(1);
			while (!Start.load(std::memory_order_acquire)) std::this_thread::yield();
			asCObjectType* Type = nullptr;
			asCString Name;
			Name.Format("Worker%u", Index);
			if (!Success(Set->CreateObjectType(Key(200 + Index), Name.AddressOf(), "Parallel", asOBJ_VALUE | asOBJ_SCRIPT_OBJECT, Type))) Failed.store(true);
		});
	}
	while (Ready.load() != 8) std::this_thread::yield();
	Start.store(true, std::memory_order_release);
	for (std::thread& Worker : Workers) Worker.join();
	CHECK_FALSE(Failed.load());
	CHECK(Set->GetTypes().Num() == 8);
	CHECK(Success(Set->FinalizeLayouts()));
	CHECK(Success(Set->Freeze()));
}

TEST_CASE("AngelscriptCore.Definitions.DefinitionSet.RejectedSignatureDoesNotPublishOwnerOrParameters", "[Definitions][DefinitionSet]")
{
	auto Set = asCDefinitions::Create();
	asCObjectType* Owner = nullptr;
	asCScriptFunction* Function = nullptr;
	CHECK(Success(Set->CreateObjectType(Key(300), "Owner", "", asOBJ_VALUE | asOBJ_SCRIPT_OBJECT, Owner)));
	CHECK(Success(Set->CreateFunction(Key(301), "Method", "", asFUNC_SCRIPT, Function)));
	asSDefinitionParameter Parameters[2];
	Parameters[0].Type = Set->Primitive(ttInt);
	Parameters[0].DefaultArgument = "1";
	Parameters[1].Type = Set->Primitive(ttInt);
	CHECK(Set->DefineFunction(*Function, Set->Primitive(ttInt), MakeArrayView(Parameters), Owner) == asEDefinitionResult::InvalidSignature);
	CHECK(Function->GetObjectType() == nullptr);
	CHECK(static_cast<int32>(Function->GetParamCount()) == 0);
	CHECK(static_cast<int32>(Owner->GetMethodCount()) == 0);
	Parameters[1].DefaultArgument = "2";
	CHECK(Success(Set->DefineFunction(*Function, Set->Primitive(ttInt), MakeArrayView(Parameters), Owner)));
	CHECK(Success(Set->FinalizeLayouts()));
	CHECK(Success(Set->Freeze()));
}

TEST_CASE("AngelscriptCore.Definitions.DefinitionSet.InheritanceCycleIsRejectedBeforeDraftQueries", "[Definitions][DefinitionSet]")
{
	auto Set = asCDefinitions::Create();
	asCObjectType* Left = nullptr;
	asCObjectType* Right = nullptr;
	CHECK(Success(Set->CreateObjectType(Key(310), "Left", "", asOBJ_VALUE | asOBJ_SCRIPT_OBJECT, Left)));
	CHECK(Success(Set->CreateObjectType(Key(311), "Right", "", asOBJ_VALUE | asOBJ_SCRIPT_OBJECT, Right)));
	CHECK(Success(Set->SetBaseType(*Left, *Right)));
	CHECK(Set->SetBaseType(*Right, *Left) == asEDefinitionResult::RecursiveValueType);
	CHECK(Right->GetBaseType() == nullptr);
	CHECK(Left->DerivesFrom(Right));
	CHECK_FALSE(Right->DerivesFrom(Left));
	CHECK(Success(Set->FinalizeLayouts()));
	CHECK(Success(Set->Freeze()));
}

TEST_CASE("AngelscriptCore.Definitions.DefinitionSet.ImportedLayoutAndTargetCompatibilityAreExplicit", "[Definitions][DefinitionSet]")
{
	auto Dependency = asCDefinitions::Create();
	asCObjectType* External = nullptr;
	CHECK(Success(Dependency->CreateObjectType(Key(320), "Native", "", asOBJ_VALUE | asOBJ_POD, External)));
	CHECK(Success(Dependency->SetNativeLayout(*External, 16, 8)));
	CHECK(Success(Dependency->FinalizeLayouts()));
	CHECK(Success(Dependency->Freeze()));
	asSDefinitionOptions OtherOptions;
	OtherOptions.PointerByteSize = sizeof(void*) == 8 ? 4 : 8;
	auto Incompatible = asCDefinitions::Create(OtherOptions);
	CHECK(Incompatible->AddDependency(Dependency.Get()) == asEDefinitionResult::InvalidLayout);
	CHECK(Incompatible->GetDependencies().Num() == 0);
	auto Set = asCDefinitions::Create();
	CHECK(Success(Set->AddDependency(Dependency.Get())));
	asCObjectType* Local = nullptr;
	asCObjectProperty* Property = nullptr;
	CHECK(Success(Set->CreateObjectType(Key(321), "Local", "", asOBJ_VALUE | asOBJ_SCRIPT_OBJECT, Local)));
	CHECK(Success(Set->AddProperty(*Local, "Tag", Set->Primitive(ttUInt8), Property)));
	CHECK(Success(Set->AddProperty(*Local, "Value", asCDataType::CreateType(External, false), Property)));
	CHECK(Success(Set->FinalizeLayouts()));
	CHECK(Property->byteOffset == 8);
	CHECK(static_cast<int32>(Local->GetSize()) == 24);
	CHECK(Success(Set->Freeze()));
}

TEST_CASE("AngelscriptCore.Definitions.DefinitionSet.AdmittedFloatAliasesAndTargetReferencesMatchLayoutQueries", "[Definitions][DefinitionSet]")
{
	asSDefinitionOptions Options;
	Options.FloatIsFloat64 = true;
	Options.PointerByteSize = 4;
	auto Set = asCDefinitions::Create(Options);
	asCObjectType* Type = nullptr;
	asCObjectProperty* Float = nullptr;
	asCObjectProperty* Reference = nullptr;
	CHECK(Success(Set->CreateObjectType(Key(330), "Values", "", asOBJ_VALUE | asOBJ_SCRIPT_OBJECT, Type)));
	CHECK(Success(Set->AddProperty(*Type, "Float", asCDataType::CreatePrimitive(ttFloat, false), Float)));
	asCDataType IntReference = Set->Primitive(ttInt);
	IntReference.MakeReference(true);
	CHECK(Success(Set->AddProperty(*Type, "Reference", IntReference, Reference)));
	CHECK(Success(Set->FinalizeLayouts()));
	CHECK(Float->type.IsFloat64Type());
	CHECK(Float->type.GetSizeInMemoryBytes() == 8);
	CHECK(Reference->byteOffset == 8);
	CHECK(Reference->type.GetAlignment() == 4);
	CHECK(Reference->type.GetSizeOfVariableBytes() == 4);
	CHECK(Reference->type.GetSizeOnStackDWords() == 1);
	CHECK(static_cast<int32>(Type->GetSize()) == 16);
	CHECK(Success(Set->Freeze()));
}

TEST_CASE("AngelscriptCore.Definitions.DefinitionSet.DefaultArrayAndChildFuncdefRetainSemanticEdges", "[Definitions][DefinitionSet]")
{
	asSDefinitionOptions Options;
	Options.ExpandDefaultArrayToTemplate = false;
	auto Set = asCDefinitions::Create(Options);
	asCObjectType* Array = nullptr;
	asCScriptFunction* Signature = nullptr;
	asCCallableType* Child = nullptr;
	CHECK(Success(Set->CreateObjectType(Key(340), "Array", "", asOBJ_REF | asOBJ_SCRIPT_OBJECT, Array)));
	CHECK(Success(Set->AddTemplateArgument(*Array, Set->Primitive(ttInt))));
	CHECK(Success(Set->SetDefaultArrayType(*Array)));
	CHECK(Success(Set->CreateFunction(Key(341), "Visitor", "", asFUNC_CALLABLE_SIGNATURE, Signature)));
	CHECK(Success(Set->DefineFunction(*Signature, Set->Primitive(ttVoid), {})));
	CHECK(Success(Set->CreateCallableType(Key(342), "Visitor", "", *Signature, Child)));
	CHECK(Success(Set->AddChildCallableType(*Array, *Child)));
	CHECK(Success(Set->FinalizeLayouts()));
	CHECK(Success(Set->Freeze()));
	CHECK(Array->GetChildCallableType(0) == Child);
	CHECK(Child->GetParentType() == Array);
	const asCDataType ArrayType = asCDataType::CreateType(Array, false);
	CHECK(ArrayType.IsArrayType());
	CHECK(FString(ANSI_TO_TCHAR(ArrayType.Format(nullptr).AddressOf())) == FString(TEXT("int[]")));
}

TEST_CASE("AngelscriptCore.Definitions.DefinitionSet.ConcurrentExternalReferencesKeepTheFrozenGraphAlive", "[Definitions][DefinitionSet]")
{
	auto Set = asCDefinitions::Create();
	asCObjectType* Type = nullptr;
	asCScriptFunction* Function = nullptr;
	CHECK(Success(Set->CreateObjectType(Key(220), "Shared", "", asOBJ_REF | asOBJ_SCRIPT_OBJECT, Type)));
	CHECK(Success(Set->CreateFunction(Key(221), "Read", "", asFUNC_SCRIPT, Function)));
	CHECK(Success(Set->DefineFunction(*Function, Set->Primitive(ttInt), {}, Type)));
	CHECK(Success(Set->FinalizeLayouts()));
	CHECK(Success(Set->Freeze()));
	std::atomic<bool> Failed{false};
	std::vector<std::thread> Workers;
	for (int Index = 0; Index < 8; ++Index)
	{
		Workers.emplace_back([&]
		{
			for (int Iteration = 0; Iteration < 1000; ++Iteration)
			{
				Type->AddRef();
				Function->AddRef();
				if (Type->GetMethodByIndex(0) != Function || Function->GetObjectType() != Type) Failed.store(true);
				Function->Release();
				Type->Release();
			}
		});
	}
	for (std::thread& Worker : Workers) Worker.join();
	CHECK_FALSE(Failed.load());
	REQUIRE(Set.Get() != nullptr);
	CHECK(Type->GetMethodByIndex(0) == Function);
}
}

