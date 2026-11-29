#include "TestHarness.h"
#include "as_scriptengine.h"
#include "as_definitions.h"
#include "as_engine_compile_registration.h"
#include "SourceExecution/NativeSourceExecutionTestSupport.h"
#include "frontend/AST/as_type_context.h"
#include <atomic>
#include <thread>
#include <vector>


namespace EngineRegistrationTestHelpers
{
struct FEngineOwner
{
	asCScriptEngine* Ptr = static_cast<asCScriptEngine*>(asCreateScriptEngine());
	~FEngineOwner() { if (Ptr) Ptr->ShutDownAndRelease(); }
	void Reset() { if (Ptr) Ptr->ShutDownAndRelease(); Ptr = nullptr; }
};
struct FDefinition
{
	TSharedRef<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe> Context;
	TUniquePtr<asCDefinitions> Set;
	asCObjectType* Type = nullptr;
	asCScriptFunction* Function = nullptr;
	bool Initialized = false;
	FDefinition(const char* Name, const char* Namespace = "", const char* Scope = "RegistrationTests", bool Freeze = true)
		: Context(MakeShared<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe>()), Set(asCDefinitions::Create())
	{
		auto& Registry = Context->GetIdentityRegistry();
		asSNominalTypeDescriptor Descriptor;
		Descriptor.StableScope = UTF8_TO_TCHAR(Scope);
		Descriptor.Name = UTF8_TO_TCHAR(Name);
		Descriptor.Kind = asETypeDeclKind::Struct;
		FString(UTF8_TO_TCHAR(Namespace)).ParseIntoArray(Descriptor.NamespacePath, TEXT("::"), true);
		asSStableKey TypeKey;
		if (!(Registry.InternNominalType(Descriptor, TypeKey) == asETypeIdentityStatus::Succeeded)) return;
		if (!(Set->SetIdentityContext(Context) == asEDefinitionResult::Succeeded)) return;
		if (!(Set->CreateObjectType(TypeKey, Name, Namespace, asOBJ_VALUE | asOBJ_SCRIPT_OBJECT, Type) == asEDefinitionResult::Succeeded)) return;
		asSFunctionIdentityDescriptor Method;
		Method.StableScope = Descriptor.StableScope;
		Method.NamespacePath = Descriptor.NamespacePath;
		Method.Owner = TypeKey;
		Method.Kind = asEFunctionIdentityKind::Method;
		Method.Name = TEXT("Read");
		if (!(Context->InternPrimitiveTypeUse(asEPrimitiveType::Int32, Method.ReturnType) == asETypeIdentityStatus::Succeeded)) return;
		asSStableKey FunctionKey;
		if (!(Registry.InternFunction(Method, FunctionKey) == asETypeIdentityStatus::Succeeded)) return;
		if (!(Set->CreateFunction(FunctionKey, "Read", Namespace, asFUNC_SCRIPT, Function) == asEDefinitionResult::Succeeded)) return;
		if (!(Set->DefineFunction(*Function, Set->Primitive(ttInt), {}, Type) == asEDefinitionResult::Succeeded)) return;
		if (Freeze)
		{
			if (!(Set->FinalizeLayouts() == asEDefinitionResult::Succeeded)) return;
			if (!(Set->Freeze() == asEDefinitionResult::Succeeded)) return;
		}
		Initialized = true;
	}
};
static bool Success(asEDefinitionResult Result) { return Result == asEDefinitionResult::Succeeded; }
static bool Registered(asERegistrationResult Result) { return Result == asERegistrationResult::Succeeded; }



TEST_CASE("AngelscriptCore.Registration.EngineRegistration.ConstructorCreatesTypedBuiltinsWithoutLegacyRegistration", "[Registration][EngineRegistration]")
{
	FEngineOwner Engine;
	auto* Object = static_cast<asCTypeInfo*>(Engine.Ptr->GetTypeInfoByName("$obj"));
	auto* Function = static_cast<asCTypeInfo*>(Engine.Ptr->GetTypeInfoByName("$func"));
	REQUIRE(Object != nullptr);
	REQUIRE(Function != nullptr);
	REQUIRE(Object->GetDefinitions() != nullptr);
	CHECK(Object->GetDefinitions() == Function->GetDefinitions());
	CHECK(Object->GetDefinitions()->GetState() == asEDefinitionState::Attached);
	CHECK_FALSE(Object->GetStableKey().IsZero());
	CHECK(static_cast<int>(Object->GetMethodCount()) == 0);
	asEBehaviours Behaviour = asBEHAVE_MAX;
	auto* Constructor = static_cast<asCScriptFunction*>(Object->GetBehaviourByIndex(0, &Behaviour));
	REQUIRE(Constructor != nullptr);
	CHECK(Behaviour == asBEHAVE_CONSTRUCT);
	CHECK(Constructor->GetDeclarationKind() == AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind::Constructor);
	CHECK(Engine.Ptr->FindFunction(Constructor->GetStableKey()) == Constructor);
	CHECK(Constructor->objectType == Object);
	CHECK_FALSE(Engine.Ptr->configFailed);
}

TEST_CASE("AngelscriptCore.Registration.EngineRegistration.RegistersOriginalPointersAndKeepsSemanticNamespace", "[Registration][EngineRegistration]")
{
	FDefinition Definition("Counter", "Gameplay");
	CHECK(Definition.Initialized);
	const auto* OriginalNamespace = Definition.Type->nameSpace;
	const auto TypeKey = Definition.Type->GetStableKey();
	FEngineOwner Engine;
	CHECK(Registered(Engine.Ptr->RegisterExternalDefinitions(MoveTemp(Definition.Set))));
	CHECK(Engine.Ptr->FindType("Gameplay", "Counter") == Definition.Type);
	CHECK(Engine.Ptr->GetTypeInfoById(Definition.Type->GetTypeId()) == Definition.Type);
	CHECK(Engine.Ptr->GetFunctionById(Definition.Function->GetId()) == Definition.Function);
	CHECK(Definition.Type->GetEngine() == Engine.Ptr);
	CHECK(Definition.Function->GetEngine() == Engine.Ptr);
	CHECK(Definition.Type->nameSpace == OriginalNamespace);
	CHECK(Definition.Type->GetStableKey() == TypeKey);
	CHECK(Definition.Type->GetTypeId() > asTYPEID_LAST_PRIMITIVE);
	CHECK(Definition.Type->engine == Engine.Ptr);
}

TEST_CASE("AngelscriptCore.Registration.EngineRegistration.NumericQueriesNeverAttachADetachedOrForeignType", "[Registration][EngineRegistration]")
{
	FDefinition Definition("Detached");
	CHECK(Definition.Initialized);
	FEngineOwner Engine;
	FEngineOwner Other;
	const auto Before = Engine.Ptr->GetRegistrationCounts();
	CHECK(Engine.Ptr->GetTypeIdFromDataType(asCDataType::CreateType(Definition.Type, false)) < 0);
	CHECK(Engine.Ptr->GetRegistrationCounts() == Before);
	CHECK(Registered(Engine.Ptr->RegisterExternalDefinitions(MoveTemp(Definition.Set))));
	CHECK(Other.Ptr->GetTypeIdFromDataType(asCDataType::CreateType(Definition.Type, false)) < 0);
}

TEST_CASE("AngelscriptCore.Registration.EngineRegistration.DuplicateAndSecondEngineRegistrationAreExplicit", "[Registration][EngineRegistration]")
{
	FDefinition Definition("Owned");
	CHECK(Definition.Initialized);
	FEngineOwner First;
	FEngineOwner Second;
	CHECK(Registered(First.Ptr->RegisterExternalDefinitions(MoveTemp(Definition.Set))));
	CHECK(First.Ptr->RegisterExternalDefinitions(MoveTemp(Definition.Set)) == asERegistrationResult::InvalidArgument);
	CHECK(Second.Ptr->RegisterExternalDefinitions(MoveTemp(Definition.Set)) == asERegistrationResult::InvalidArgument);
	CHECK(First.Ptr->FindType("", "Owned") == Definition.Type);
	CHECK(Second.Ptr->FindType("", "Owned") == nullptr);
}

TEST_CASE("AngelscriptCore.Registration.EngineRegistration.SameIdentityDoesNotMergeDistinctDefinitions", "[Registration][EngineRegistration]")
{
	FDefinition First("Same");
	CHECK(First.Initialized);
	FDefinition Second("Same");
	CHECK(Second.Initialized);
	FEngineOwner Engine;
	CHECK(Registered(Engine.Ptr->RegisterExternalDefinitions(MoveTemp(First.Set))));
	const auto Before = Engine.Ptr->GetRegistrationCounts();
	CHECK(Second.Type->GetTypeId() < 0);
	CHECK(Engine.Ptr->RegisterExternalDefinitions(MoveTemp(Second.Set)) == asERegistrationResult::IdentityConflict);
	CHECK(Engine.Ptr->GetRegistrationCounts() == Before);
	CHECK(Second.Set.Get() == nullptr);
}

TEST_CASE("AngelscriptCore.Registration.EngineRegistration.SameNameDifferentScopeConflictsButNamespacesDoNot", "[Registration][EngineRegistration]")
{
	FDefinition First("Same", "A", "FirstModule");
	CHECK(First.Initialized);
	FDefinition Conflict("Same", "A", "SecondModule");
	CHECK(Conflict.Initialized);
	FDefinition OtherNamespace("Same", "B", "SecondModule");
	CHECK(OtherNamespace.Initialized);
	FEngineOwner Engine;
	CHECK(Registered(Engine.Ptr->RegisterExternalDefinitions(MoveTemp(First.Set))));
	CHECK(Engine.Ptr->RegisterExternalDefinitions(MoveTemp(Conflict.Set)) == asERegistrationResult::NameConflict);
	CHECK(Registered(Engine.Ptr->RegisterExternalDefinitions(MoveTemp(OtherNamespace.Set))));
	CHECK(Engine.Ptr->FindType("A", "Same") == First.Type);
	CHECK(Engine.Ptr->FindType("B", "Same") == OtherNamespace.Type);
}

TEST_CASE("AngelscriptCore.Registration.EngineRegistration.MissingOrForgedIdentityContextCannotPublish", "[Registration][EngineRegistration]")
{
	FDefinition Definition("Authenticated");
	CHECK(Definition.Initialized);
	auto Forged = asCDefinitions::Create();
	asCObjectType* Type = nullptr;
	CHECK(Success(Forged->CreateObjectType(Definition.Type->GetStableKey(), "DifferentName", "", asOBJ_VALUE | asOBJ_SCRIPT_OBJECT, Type)));
	CHECK(Success(Forged->SetIdentityContext(Definition.Context)));
	CHECK(Success(Forged->FinalizeLayouts()));
	CHECK(Success(Forged->Freeze()));
	FEngineOwner Engine;
	const auto Before = Engine.Ptr->GetRegistrationCounts();
	CHECK(Engine.Ptr->RegisterExternalDefinitions(MoveTemp(Forged)) == asERegistrationResult::InvalidIdentity);
	CHECK(Engine.Ptr->GetRegistrationCounts() == Before);
	CHECK(Forged.Get() == nullptr);
}

TEST_CASE("AngelscriptCore.Registration.EngineRegistration.PostFreezeLayoutCorruptionFailsWithoutPublication", "[Registration][EngineRegistration]")
{
	FDefinition Definition("Corrupted");
	CHECK(Definition.Initialized);
	Definition.Type->size = 123;
	FEngineOwner Engine;
	const auto Before = Engine.Ptr->GetRegistrationCounts();
	CHECK(Engine.Ptr->RegisterExternalDefinitions(MoveTemp(Definition.Set)) == asERegistrationResult::InvalidLayout);
	CHECK(Engine.Ptr->GetRegistrationCounts() == Before);
	CHECK(Definition.Set.Get() == nullptr);
}

TEST_CASE("AngelscriptCore.Registration.EngineRegistration.DependencyFailurePublishesNoneOfTheClosure", "[Registration][EngineRegistration]")
{
	FDefinition Dependency("Dependency");
	CHECK(Dependency.Initialized);
	auto Root = asCDefinitions::Create();
	CHECK(Success(Root->AddDependency(Dependency.Set.Get())));
	CHECK(Success(Root->FinalizeLayouts()));
	CHECK(Success(Root->Freeze()));
	FEngineOwner Engine;
	const auto Before = Engine.Ptr->GetRegistrationCounts();
	CHECK(Engine.Ptr->RegisterExternalDefinitions(MoveTemp(Root)) == asERegistrationResult::InvalidState);
	CHECK(Engine.Ptr->GetRegistrationCounts() == Before);
	CHECK(Dependency.Type->GetEngine() == nullptr);
	CHECK(Dependency.Set->GetState() == asEDefinitionState::Frozen);
}

TEST_CASE("AngelscriptCore.Registration.EngineRegistration.TypeReferenceSurvivesEngineAndCannotBeReattached", "[Registration][EngineRegistration]")
{
	FDefinition Definition("Retained", "RetiredNamespace");
	CHECK(Definition.Initialized);
	FEngineOwner Engine;
	asCObjectType* Type = Definition.Type;
	CHECK(Registered(Engine.Ptr->RegisterExternalDefinitions(MoveTemp(Definition.Set))));
	CHECK(Type->GetEngine() == Engine.Ptr);
	Engine.Reset();
	FEngineOwner Other;
	CHECK(Other.Ptr != nullptr);
}

TEST_CASE("AngelscriptCore.Registration.EngineRegistration.MethodOnlyReferenceRetainsWholeGraphAfterEngineDestruction", "[Registration][EngineRegistration]")
{
	FDefinition Definition("Owner", "Api");
	CHECK(Definition.Initialized);
	FEngineOwner Engine;
	asCScriptFunction* Function = Definition.Function;
	CHECK(Registered(Engine.Ptr->RegisterExternalDefinitions(MoveTemp(Definition.Set))));
	CHECK(Function->GetObjectType() == Definition.Type);
	CHECK(Function->GetEngine() == Engine.Ptr);
	Engine.Reset();
}

TEST_CASE("AngelscriptCore.Registration.EngineRegistration.CompetingEnginesHaveExactlyOneWinner", "[Registration][EngineRegistration]")
{
	FDefinition Definition("Raced");
	CHECK(Definition.Initialized);
	FEngineOwner First;
	FEngineOwner Second;
	CHECK(Registered(First.Ptr->RegisterExternalDefinitions(MoveTemp(Definition.Set))));
	CHECK(Second.Ptr->RegisterExternalDefinitions(MoveTemp(Definition.Set)) == asERegistrationResult::InvalidArgument);
}

TEST_CASE("AngelscriptCore.Registration.EngineRegistration.LegacyMutationAndDeclarationParsingAreExplicitlyDormant", "[Registration][EngineRegistration]")
{
	FDefinition Definition("Frozen");
	CHECK(Definition.Initialized);
	FEngineOwner Engine;
	CHECK(Registered(Engine.Ptr->RegisterExternalDefinitions(MoveTemp(Definition.Set))));
	CHECK(Engine.Ptr->RegisterObjectType("Legacy", 4, asOBJ_VALUE | asOBJ_POD) >= 0);
	REQUIRE(Engine.Ptr->GetTypeInfoByName("Legacy") != nullptr);
	CHECK(Engine.Ptr->RegisterObjectProperty("Frozen", "int Field", 0) == asNOT_SUPPORTED);
	CHECK(Engine.Ptr->RegisterEnum("LegacyEnum") >= 0);
	REQUIRE(Engine.Ptr->GetTypeInfoByName("LegacyEnum") != nullptr);
	CHECK_FALSE([]<class T>() { return requires(T& Value) { Value.RegisterFuncdef("void LegacyCallback()"); }; }.operator()<asCScriptEngine>());
	CHECK(Engine.Ptr->GetTypeInfoByDecl("array<Frozen@>") == nullptr);
	CHECK(Engine.Ptr->GetGlobalFunctionByDecl("void Legacy()") == nullptr);
	asIScriptContext* Created = Engine.Ptr->CreateContext();
	REQUIRE(Created != nullptr);
	Created->Release();
	asIScriptContext* Context = nullptr;
	CHECK(Engine.Ptr->CreateContext(&Context, true) == 0);
	REQUIRE(Context != nullptr);
	Context->Release();
	CHECK([]<class T>(T&) { return requires(T& Value) { Value.GetModule("Dormant"); }; }(*Engine.Ptr));
	CHECK(Engine.Ptr->GetModule("Dormant") == nullptr);
	CHECK(static_cast<int>(Definition.Type->GetPropertyCount()) == 0);
}

TEST_CASE("AngelscriptCore.Registration.EngineRegistration.DependencyClosurePublishesTogetherAndReusesSameEngineDependency", "[Registration][EngineRegistration]")
{
	FDefinition Dependency("SharedDependency");
	CHECK(Dependency.Initialized);
	FDefinition First("FirstRoot", "", "RegistrationTests", false);
	CHECK(First.Initialized);
	FDefinition Second("SecondRoot", "", "RegistrationTests", false);
	CHECK(Second.Initialized);
	CHECK(Success(First.Set->AddDependency(Dependency.Set.Get())));
	CHECK(Success(Second.Set->AddDependency(Dependency.Set.Get())));
	CHECK(Success(First.Set->FinalizeLayouts()));
	CHECK(Success(First.Set->Freeze()));
	CHECK(Success(Second.Set->FinalizeLayouts()));
	CHECK(Success(Second.Set->Freeze()));
	FEngineOwner Engine;
	const auto Before = Engine.Ptr->GetRegistrationCounts();
	CHECK(Registered(Engine.Ptr->RegisterExternalDefinitions(MoveTemp(Dependency.Set))));
	CHECK(Registered(Engine.Ptr->RegisterExternalDefinitions(MoveTemp(First.Set))));
	CHECK(Engine.Ptr->GetRegistrationCounts().Key == Before.Key + 2);
	const int DependencyId = Dependency.Type->GetTypeId();
	CHECK(Registered(Engine.Ptr->RegisterExternalDefinitions(MoveTemp(Second.Set))));
	CHECK(Dependency.Type->GetTypeId() == DependencyId);
	CHECK(Engine.Ptr->GetRegistrationCounts().Key == Before.Key + 3);
}

TEST_CASE("AngelscriptCore.Registration.EngineRegistration.ForeignEngineDependencyRejectsTheUnattachedRoot", "[Registration][EngineRegistration]")
{
	FDefinition Dependency("ForeignDependency");
	CHECK(Dependency.Initialized);
	FDefinition Root("Root", "", "RegistrationTests", false);
	CHECK(Root.Initialized);
	CHECK(Success(Root.Set->AddDependency(Dependency.Set.Get())));
	CHECK(Success(Root.Set->FinalizeLayouts()));
	CHECK(Success(Root.Set->Freeze()));
	FEngineOwner First;
	FEngineOwner Second;
	CHECK(Registered(First.Ptr->RegisterExternalDefinitions(MoveTemp(Dependency.Set))));
	const auto Before = Second.Ptr->GetRegistrationCounts();
	CHECK(Root.Type->GetEngine() == nullptr);
	CHECK(Second.Ptr->RegisterExternalDefinitions(MoveTemp(Root.Set)) == asERegistrationResult::InvalidState);
	CHECK(Second.Ptr->GetRegistrationCounts() == Before);
	CHECK(Root.Set.Get() == nullptr);
}

TEST_CASE("AngelscriptCore.Registration.EngineRegistration.ConcurrentQueriesObserveWholeClosureCounts", "[Registration][EngineRegistration]")
{
	FDefinition Root("ObservedRoot", "", "RegistrationTests", false);
	CHECK(Root.Initialized);
	std::vector<std::unique_ptr<FDefinition>> Dependencies;
	for (int Index = 0; Index < 24; ++Index)
	{
		asCString Name; Name.Format("ObservedDependency%d", Index);
		Dependencies.emplace_back(new FDefinition(Name.AddressOf()));
		CHECK(Dependencies.back()->Initialized);
		CHECK(Success(Root.Set->AddDependency(Dependencies.back()->Set.Get())));
	}
	CHECK(Success(Root.Set->FinalizeLayouts()));
	CHECK(Success(Root.Set->Freeze()));
	FEngineOwner Engine;
	const auto Empty = Engine.Ptr->GetRegistrationCounts();
	for (std::unique_ptr<FDefinition>& Dependency : Dependencies)
	{
		CHECK(Registered(Engine.Ptr->RegisterExternalDefinitions(MoveTemp(Dependency->Set))));
	}
	const auto Before = Engine.Ptr->GetRegistrationCounts();
	CHECK(Before.Key == Empty.Key + 24);
	std::atomic<bool> Start{false}, Finished{false}, InvalidObservation{false};
	std::atomic<int> Reads{0};
	std::thread Reader([&]
	{
		while (!Start.load()) std::this_thread::yield();
		do
		{
			const auto Counts = Engine.Ptr->GetRegistrationCounts();
			const bool Old = Counts == Before;
			const bool New = Counts.Key == Before.Key + 1 && Counts.Value == Before.Value + 1;
			if (!Old && !New) InvalidObservation.store(true);
			Reads.fetch_add(1);
		} while (!Finished.load());
	});
	Start.store(true);
	while (Reads.load() == 0) std::this_thread::yield();
	const auto Result = Engine.Ptr->RegisterExternalDefinitions(MoveTemp(Root.Set));
	Finished.store(true);
	Reader.join();
	CHECK(Registered(Result));
	CHECK_FALSE(InvalidObservation.load());
	CHECK(Reads.load() > 0);
}

TEST_CASE("AngelscriptCore.Registration.EngineRegistration.MalformedSignatureArraysAndReturnTypeFailClosed", "[Registration][EngineRegistration]")
{
	FDefinition Malformed("Malformed");
	CHECK(Malformed.Initialized);
	Malformed.Function->parameterTypes.PushLast(Malformed.Set->Primitive(ttInt));
	FDefinition WrongReturn("WrongReturn");
	CHECK(WrongReturn.Initialized);
	WrongReturn.Function->returnType = WrongReturn.Set->Primitive(ttBool);
	FEngineOwner Engine;
	const auto Before = Engine.Ptr->GetRegistrationCounts();
	CHECK(Engine.Ptr->RegisterExternalDefinitions(MoveTemp(Malformed.Set)) == asERegistrationResult::InvalidIdentity);
	CHECK(Engine.Ptr->RegisterExternalDefinitions(MoveTemp(WrongReturn.Set)) == asERegistrationResult::InvalidIdentity);
	CHECK(Engine.Ptr->GetRegistrationCounts() == Before);
}

TEST_CASE("AngelscriptCore.Registration.EngineRegistration.GenericArityMustMatchActualDefinitionFacts", "[Registration][EngineRegistration]")
{
	FDefinition Definition("Generic", "", "RegistrationTests", false);
	CHECK(Definition.Initialized);
	CHECK(Success(Definition.Set->SetTypeDeclarationFacts(*Definition.Type, AS_NAMESPACE_QUALIFIER asETypeDeclKind::Struct, 1)));
	CHECK(Success(Definition.Set->FinalizeLayouts()));
	CHECK(Success(Definition.Set->Freeze()));
	FEngineOwner Engine;
	CHECK(Engine.Ptr->RegisterExternalDefinitions(MoveTemp(Definition.Set)) == asERegistrationResult::InvalidIdentity);
}

TEST_CASE("AngelscriptCore.Registration.EngineRegistration.EnumAndAliasIdsNeverShadowPrimitiveIds", "[Registration][EngineRegistration]")
{
auto Context = MakeShared<asCTypeContext, ESPMode::ThreadSafe>();
	auto Set = asCDefinitions::Create();
	CHECK(Success(Set->SetIdentityContext(Context)));
	asSNominalTypeDescriptor Descriptor;
	Descriptor.StableScope = TEXT("RegistrationTests");
	Descriptor.Kind = asETypeDeclKind::Enum;
	Descriptor.Name = TEXT("Mode");
	asSStableKey EnumKey, AliasKey;
	CHECK(Context->GetIdentityRegistry().InternNominalType(Descriptor, EnumKey) == asETypeIdentityStatus::Succeeded);
	Descriptor.Kind = asETypeDeclKind::Typedef;
	Descriptor.Name = TEXT("Count");
	CHECK(Context->GetIdentityRegistry().InternNominalType(Descriptor, AliasKey) == asETypeIdentityStatus::Succeeded);
	asCEnumType* Enum = nullptr;
	asCTypedefType* Alias = nullptr;
	CHECK(Success(Set->CreateEnumType(EnumKey, "Mode", "", Enum)));
	CHECK(Success(Set->AddEnumValue(*Enum, "Enabled", 1)));
	CHECK(Success(Set->CreateTypedefType(AliasKey, "Count", "", Alias)));
	CHECK(Success(Set->SetAlias(*Alias, Set->Primitive(ttInt))));
	CHECK(Success(Set->FinalizeLayouts()));
	CHECK(Success(Set->Freeze()));
	FEngineOwner Engine;
	CHECK(Registered(Engine.Ptr->RegisterExternalDefinitions(MoveTemp(Set))));
	CHECK(Enum->GetTypeId() > asTYPEID_FLOAT64);
	CHECK(Engine.Ptr->GetTypeInfoById(Enum->GetTypeId()) == Enum);
	CHECK(Engine.Ptr->GetTypeInfoById(Alias->GetTypeId()) == Alias);
	CHECK(Alias->GetTypedefTypeId() == asTYPEID_INT32);
	for (int Id = asTYPEID_VOID; Id <= asTYPEID_FLOAT64; ++Id)
		CHECK(Engine.Ptr->GetTypeInfoById(Id) == nullptr);
	CHECK(Engine.Ptr->GetDataTypeFromTypeId(asTYPEID_INT32).GetTokenType() == ttInt);
}

TEST_CASE("AngelscriptCore.Registration.EngineRegistration.ImmutableFloatProfileMismatchCannotRegister", "[Registration][EngineRegistration]")
{
asSTypeContextOptions ContextOptions;
	ContextOptions.FloatIsFloat64 = false;
	auto Context = MakeShared<asCTypeContext, ESPMode::ThreadSafe>(ContextOptions);
	asSDefinitionOptions ImageOptions;
	ImageOptions.FloatIsFloat64 = false;
	auto Set = asCDefinitions::Create(ImageOptions);
	CHECK(Success(Set->SetIdentityContext(Context)));
	CHECK(Success(Set->FinalizeLayouts()));
	CHECK(Success(Set->Freeze()));
	FEngineOwner Engine;
	const auto Before = Engine.Ptr->GetRegistrationCounts();
	CHECK(Engine.Ptr->RegisterExternalDefinitions(MoveTemp(Set)) == asERegistrationResult::InvalidLayout);
	CHECK(Engine.Ptr->GetRegistrationCounts() == Before);
	CHECK(Set.Get() == nullptr);
	CHECK(Engine.Ptr->SetEngineProperty(asEP_FLOAT_IS_FLOAT64, 0) == asNOT_SUPPORTED);
}

TEST_CASE("AngelscriptCore.Registration.EngineRegistration.ConcurrentRegistrationInOneEnginePublishesExactlyOnce", "[Registration][EngineRegistration]")
{
	FDefinition Definition("OneEngine");
	CHECK(Definition.Initialized);
	FEngineOwner Engine;
	const auto Before = Engine.Ptr->GetRegistrationCounts();
	std::atomic<bool> Start{false};
	asERegistrationResult Results[2]{};
	std::thread First([&] { while (!Start.load()) {} Results[0] = Engine.Ptr->RegisterExternalDefinitions(MoveTemp(Definition.Set)); });
	std::thread Second([&] { while (!Start.load()) {} Results[1] = Engine.Ptr->RegisterExternalDefinitions(MoveTemp(Definition.Set)); });
	Start.store(true);
	First.join();
	Second.join();
	CHECK(((Registered(Results[0]) && (Results[1] == asERegistrationResult::AlreadyRegistered
		|| Results[1] == asERegistrationResult::InvalidArgument)) ||
		(Registered(Results[1]) && (Results[0] == asERegistrationResult::AlreadyRegistered
		|| Results[0] == asERegistrationResult::InvalidArgument))));
	const auto After = Engine.Ptr->GetRegistrationCounts();
	CHECK(After.Key == Before.Key + 1);
	CHECK(After.Value == Before.Value + 1);
}

TEST_CASE("AngelscriptCore.Registration.EngineRegistration.UnknownParameterModeCannotMasqueradeAsValue", "[Registration][EngineRegistration]")
{
auto Context = MakeShared<asCTypeContext, ESPMode::ThreadSafe>();
	auto Set = asCDefinitions::Create();
	CHECK(Success(Set->SetIdentityContext(Context)));
	asSFunctionIdentityDescriptor Descriptor;
	Descriptor.StableScope = TEXT("RegistrationTests");
	Descriptor.Name = TEXT("Accept");
	Descriptor.Kind = asEFunctionIdentityKind::Global;
	CHECK(Context->InternPrimitiveTypeUse(asEPrimitiveType::Int32, Descriptor.ReturnType) == asETypeIdentityStatus::Succeeded);
	Descriptor.Parameters.Add({Descriptor.ReturnType, asEParameterPassingMode::Value});
	asSStableKey Key;
	CHECK(Context->GetIdentityRegistry().InternFunction(Descriptor, Key) == asETypeIdentityStatus::Succeeded);
	asCScriptFunction* Function = nullptr;
	CHECK(Success(Set->CreateFunction(Key, "Accept", "", asFUNC_SCRIPT, Function)));
	asSDefinitionParameter Parameter;
	Parameter.Name = "Value";
	Parameter.Type = Set->Primitive(ttInt);
	CHECK(Success(Set->DefineFunction(*Function, Set->Primitive(ttInt), MakeArrayView(&Parameter, 1))));
	CHECK(Success(Set->FinalizeLayouts()));
	CHECK(Success(Set->Freeze()));
	Function->inOutFlags[0] = static_cast<asETypeModifiers>(0x80);
	FEngineOwner Engine;
	const auto Before = Engine.Ptr->GetRegistrationCounts();
	CHECK(Engine.Ptr->RegisterExternalDefinitions(MoveTemp(Set)) == asERegistrationResult::InvalidIdentity);
	CHECK(Engine.Ptr->GetRegistrationCounts() == Before);
}

TEST_CASE("AngelscriptCore.Registration.EngineRegistration.RetainedScriptMetadataOutlivesEngineWithoutKeepingPublicRoutes", "[Registration][EngineRegistration]")
{
    asSDefinitionDestroyCounters Counters;
    FDefinition Definition("RetainedMetadata");
    CHECK(Definition.Initialized);
    Definition.Set->SetDestroyCounters(&Counters);
    FEngineOwner Engine;
    CHECK(Registered(Engine.Ptr->RegisterExternalDefinitions(MoveTemp(Definition.Set))));
    auto Lease=Definition.Type->GetDefinitions()->RetainGraph();
    { INFO(TCHAR_TO_UTF8(TEXT("UE type objects must be able to retain registered script metadata."))); CHECK(bool(Lease)); }
    Engine.Reset();
    CHECK(Counters.Types.load() == 0);
    CHECK(Counters.Functions.load() == 0);
    CHECK(Lease->GetState()==asEDefinitionState::Retired);
    CHECK(Definition.Type->GetEngine() == nullptr);
    CHECK(Definition.Function->GetEngine() == nullptr);
    CHECK(FString(UTF8_TO_TCHAR(Definition.Type->GetName())) == FString(TEXT("RetainedMetadata")));
    Lease={};
    CHECK(Counters.Types.load() == 1);
    CHECK(Counters.Functions.load() == 1);
}

TEST_CASE("AngelscriptCore.Registration.EngineRegistration.RetainedScriptMetadataKeepsItsDependencyGraphAlive", "[Registration][EngineRegistration]")
{
    asSDefinitionDestroyCounters BaseCounters,ChildCounters;
    FDefinition Base("RetainedBase");
    FDefinition Child("RetainedChild","","RegistrationTests",false);
    CHECK(Base.Initialized); CHECK(Child.Initialized);
    Base.Set->SetDestroyCounters(&BaseCounters); Child.Set->SetDestroyCounters(&ChildCounters);
    CHECK(Success(Child.Set->AddDependency(Base.Set.Get())));
    CHECK(Success(Child.Set->FinalizeLayouts()));
    CHECK(Success(Child.Set->Freeze()));
    FEngineOwner Engine;
    CHECK(Registered(Engine.Ptr->RegisterExternalDefinitions(MoveTemp(Base.Set))));
    CHECK(Registered(Engine.Ptr->RegisterExternalDefinitions(MoveTemp(Child.Set))));
    auto Lease=Child.Type->GetDefinitions()->RetainGraph();
    { INFO(TCHAR_TO_UTF8(TEXT("A retained script graph must own the metadata it references."))); CHECK(bool(Lease)); }
    Engine.Reset();
    CHECK(BaseCounters.Types.load() == 0);
    CHECK(ChildCounters.Types.load() == 0);
    CHECK(Lease->GetDependencies().Num()==1);
    CHECK(Lease->GetDependencies()[0]->GetState()==asEDefinitionState::Retired);
    CHECK(FString(UTF8_TO_TCHAR(Base.Type->GetName())) == FString(TEXT("RetainedBase")));
    Lease={};
    CHECK(BaseCounters.Types.load() == 1);
    CHECK(ChildCounters.Types.load() == 1);
}

TEST_CASE("AngelscriptCore.Registration.EngineRegistration.RetirementRemovesAllVisibilityAndReleasesEngineLeases", "[Registration][EngineRegistration]")
{
	FDefinition Definition("ExplicitRetirement");
	CHECK(Definition.Initialized);
	FEngineOwner Engine;
	CHECK(Registered(Engine.Ptr->RegisterExternalDefinitions(MoveTemp(Definition.Set))));
	auto RetainedLease = Definition.Type->GetDefinitions()->RetainGraph();
	REQUIRE(bool(RetainedLease));
	const int TypeId = Definition.Type->GetTypeId();
	const int FunctionId = Definition.Function->GetId();
	Engine.Ptr->RetireExternalDefinitions();
	CHECK(Engine.Ptr->GetRegistrationCounts().Key == asUINT(0));
	CHECK(Engine.Ptr->GetRegistrationCounts().Value == asUINT(0));
	CHECK(Engine.Ptr->GetTypeInfoById(TypeId) == nullptr);
	CHECK(Engine.Ptr->GetFunctionById(FunctionId) == nullptr);
	CHECK(Engine.Ptr->FindType("", "ExplicitRetirement") == nullptr);
	CHECK(Definition.Type->GetEngine() == nullptr);
	CHECK(Definition.Function->GetReturnTypeId() == asTYPEID_INT32);
	FDefinition AfterRetirement("AfterRetirement");
	CHECK(AfterRetirement.Initialized);
	CHECK(Engine.Ptr->RegisterExternalDefinitions(MoveTemp(AfterRetirement.Set)) == asERegistrationResult::Retired);
}
}

