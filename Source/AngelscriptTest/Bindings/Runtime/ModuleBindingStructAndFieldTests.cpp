#include "CoreMinimal.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING

#include "Bindings/Fixtures/ModuleBindingTestFixtures.h"
#include "Binds/AngelscriptModuleBindingABI.h"
#include "Core/AngelscriptBinds.h"
#include "Core/AngelscriptEngine.h"
#include "Core/AngelscriptType.h"
#include "Misc/AutomationTest.h"
#include "Misc/Guid.h"
#include "Misc/ScopeExit.h"

#include "StartAngelscriptHeaders.h"
#include "AngelscriptInclude.h"
#include "as_scriptfunction.h"
#include "EndAngelscriptHeaders.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FModuleBindingStructAndFieldTests,
	"Angelscript.UnitTest.Bindings.ModuleBinding.StructsFieldsBitfieldsAndAccessors",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FModuleBindingStructAndFieldTests::RunTest(const FString& Parameters)
{
	(void)Parameters;
	const AngelscriptBindingABI::FModuleBindingTable* TestTable = AngelscriptModuleBindingTestFixtures::GetTestModuleBindingTable();
	Angelscript_RegisterModuleBindingTableForTesting(TestTable);
	ON_SCOPE_EXIT { Angelscript_UnregisterModuleBindingTableForTesting(TestTable); };

	AngelscriptModuleBindingTestFixtures::GScopedCounterLiveInstances.store(0, std::memory_order_relaxed);

	const char* Script = R"(
int VerifyStructsFieldsAndBitfields()
{
	// 1. alignas(16) SIMD pure C++ struct: custom ctor, copy/assign, ==, fields, methods, bitfields, raw UObject*
	FModBindSimdVec4 A(1.0f, 2.0f, 3.0f, 4.0f);
	FModBindSimdVec4 B(A);
	if (!(A == B)) return 1;
	B.ScaleBy(2.0f);
	if (B.X != 2.0f || B.W != 8.0f) return 2;
	float32 Dot = A.ComputeDot(B);
	if (Dot != 60.0f) return 3;

	// Bitfields via Get/Set wrappers
	A.SetbArmed(true);
	A.SetModeBits(5);
	if (!A.GetbArmed() || A.GetModeBits() != 5) return 4;

	// Raw UObject* struct field via Get/Set accessors
	UObject TestObj = GetTransientPackage();
	A.SetOwnerObj(TestObj);
	if (A.GetOwnerObj() != TestObj) return 5;

	// 2. TArray<T> push/resize/copy/destruct on non-trivially destructible pure C++ struct
	{
		TArray<FModBindScopedCounter> Arr;
		for (int32 i = 0; i < 16; ++i)
		{
			Arr.Add(FModBindScopedCounter(i * 10));
		}
		if (Arr.Num() != 16) return 6;
		if (Arr[5].Tag != 50) return 7;
		TArray<FModBindScopedCounter> CopyArr = Arr;
		if (CopyArr.Num() != 16 || CopyArr[15].Tag != 150) return 8;
	}

	// 3. Non-copyable handle struct + const read-only field + Phase 7 finalized field + private accessors
	FModBindUniqueHandle Handle;
	if (Handle.GetId() != 77) return 9;
	if (Handle.ReadOnlyStamp != 42.5) return 10;
	if (Handle.FinalizedBadge != 88) return 11;
	if (Handle.GetSecretCode() != 9001) return 12;
	Handle.ResetSecretCode();
	if (Handle.GetSecretCode() != 0) return 13;

	return 42;
}
)";

	FAngelscriptEngineStartupRequest Request;
	Request.bHostModulesReady = true;
	Request.bEngineInitialized = true;
	Request.ScriptPackageName = FString::Printf(
		TEXT("/Script/AngelscriptModBindStruct_%s"),
		*FGuid::NewGuid().ToString(EGuidFormats::Digits));
	Request.bEnableModuleCache = false;

	FAngelscriptInMemorySource MemSource;
	MemSource.VirtualPath = TEXT("ModuleBindingStructTest.as");
	MemSource.SourceBytes.Append(reinterpret_cast<const uint8*>(Script), FCStringAnsi::Strlen(Script));
	Request.InMemorySources.Add(MoveTemp(MemSource));

	FAngelscriptEngine Runtime;
	Runtime.Start(Request);
	ON_SCOPE_EXIT { Runtime.Stop(); };

	TestTrue(FString::Printf(TEXT("Runtime ready (%s)"), *Runtime.GetDiagnostic()), Runtime.IsReady());
	if (!Runtime.IsReady())
	{
		return false;
	}

	// Verify FModuleBindingStructType metadata (alignment, hash, comparison, debugger scope)
	FAngelscriptEngineScope TypeScope(Runtime);
	TSharedPtr<FAngelscriptType> SimdType = FAngelscriptType::GetByAngelscriptTypeName(TEXT("FModBindSimdVec4"));
	TestTrue(TEXT("FModBindSimdVec4 registered as FAngelscriptType"), SimdType.IsValid());
	if (SimdType.IsValid())
	{
		FAngelscriptTypeUsage Usage(SimdType);
		TestEqual(TEXT("SIMD alignment preserved as 16 bytes"), SimdType->GetValueAlignment(Usage), 16);
		TestTrue(TEXT("SIMD supports equality compare"), SimdType->CanCompare(Usage));
		TestTrue(TEXT("SIMD supports GetTypeHash"), SimdType->CanHashValue(Usage));

		AngelscriptModuleBindingTestFixtures::FModBindSimdVec4 Probe(1.0f, 2.0f, 3.0f, 4.0f);
		FDebuggerScope Scope;
		TestTrue(TEXT("Debugger scope inspects pure C++ struct fields"), SimdType->GetDebuggerScope(Usage, &Probe, Scope));
		TestEqual(TEXT("Debugger scope exposes 4 float fields"), Scope.Values.Num(), 4);
	}

	// Verify StructIsUnrealStruct | StructNoExport exposes GetUnrealStruct() and CanCreateProperty()
	TSharedPtr<FAngelscriptType> NoExportType = FAngelscriptType::GetByAngelscriptTypeName(TEXT("FModBindNoExportProxy"));
	TestTrue(TEXT("FModBindNoExportProxy registered as FModuleBindingStructType"), NoExportType.IsValid());
	if (NoExportType.IsValid())
	{
		FAngelscriptTypeUsage NoExportUsage(NoExportType);
		TestTrue(TEXT("NoExport struct resolves UScriptStruct"), NoExportType->GetUnrealStruct(NoExportUsage) == TBaseStructure<FVector>::Get());
		TestTrue(TEXT("NoExport struct supports CanCreateProperty"), NoExportType->CanCreateProperty(NoExportUsage));
	}

	// Verify EFuncFlags enforcement (FuncProtected, FuncGeneratedAccessor) & Phase 5 UFUNCTION direct-call upgrade
	asIScriptEngine* ScriptEngine = Runtime.GetScriptEngine();
	if (asITypeInfo* HandleTypeInfo = ScriptEngine->GetTypeInfoByName("FModBindUniqueHandle"))
	{
		asIScriptFunction* ProtFn = HandleTypeInfo->GetMethodByName("GetProtectedScore");
		TestNotNull(TEXT("FModBindUniqueHandle::GetProtectedScore exists"), ProtFn);
		if (ProtFn != nullptr)
		{
			TestTrue(TEXT("FuncProtected propagates IsProtected()"), ProtFn->IsProtected());
		}
		// Conflicting Phase 7 field "Id" must be skipped because GetId() exists, while "FinalizedBadge" is bound
		bool bFoundAlias = false;
		bool bFoundConflictingId = false;
		for (asUINT p = 0; p < HandleTypeInfo->GetPropertyCount(); ++p)
		{
			const char* PropName = nullptr;
			HandleTypeInfo->GetProperty(p, &PropName);
			if (PropName != nullptr && FCStringAnsi::Strcmp(PropName, "FinalizedBadge") == 0) bFoundAlias = true;
			if (PropName != nullptr && FCStringAnsi::Strcmp(PropName, "Id") == 0) bFoundConflictingId = true;
		}
		TestTrue(TEXT("Phase 7 non-UPROPERTY field FinalizedBadge bound"), bFoundAlias);
		TestFalse(TEXT("Phase 7 conflicting field Id skipped when GetId() exists"), bFoundConflictingId);
	}
	if (asITypeInfo* SimdTypeInfo = ScriptEngine->GetTypeInfoByName("FModBindSimdVec4"))
	{
		asIScriptFunction* BitfieldGetter = SimdTypeInfo->GetMethodByName("GetbArmed");
		TestNotNull(TEXT("FModBindSimdVec4::GetbArmed exists"), BitfieldGetter);
		if (BitfieldGetter != nullptr)
		{
			TestTrue(TEXT("FuncGeneratedAccessor sets asTRAIT_GENERATED_FUNCTION"),
				static_cast<asCScriptFunction*>(BitfieldGetter)->traits.GetTrait(asTRAIT_GENERATED_FUNCTION));
		}
	}
	if (const FAngelscriptBindState* BindState = Runtime.GetBindState())
	{
		const TMap<FString, FAngelscriptFunctionBinding>* ActorMap = BindState->ClassFunctionBindings.Find(AActor::StaticClass());
		const FAngelscriptFunctionBinding* TickEnabledBinding = ActorMap ? ActorMap->Find(TEXT("IsActorTickEnabled")) : nullptr;
		TestNotNull(TEXT("Phase 4 injected AActor::IsActorTickEnabled into ClassFunctionBindings"), TickEnabledBinding);
		if (TickEnabledBinding != nullptr)
		{
			TestFalse(TEXT("Phase 5 upgraded AActor::IsActorTickEnabled to direct native call"), TickEnabledBinding->bReflectiveFallbackBound);
		}
	}

	asIScriptFunction* EntryFn = nullptr;
	for (asUINT i = 0; i < ScriptEngine->GetModuleCount(); ++i)
	{
		if (asIScriptModule* Mod = ScriptEngine->GetModuleByIndex(i))
		{
			if (asIScriptFunction* Fn = Mod->GetFunctionByName("VerifyStructsFieldsAndBitfields"))
			{
				EntryFn = Fn;
				break;
			}
		}
	}
	TestNotNull(TEXT("Entry function found"), EntryFn);
	if (EntryFn == nullptr)
	{
		return false;
	}

	FAngelscriptEngineScope Scope(Runtime);
	asIScriptContext* Ctx = ScriptEngine->CreateContext();
	ON_SCOPE_EXIT { if (Ctx) Ctx->Release(); };
	TestEqual(TEXT("Prepare"), Ctx->Prepare(EntryFn), 0);
	const int Status = Ctx->Execute();
	if (Status == asEXECUTION_EXCEPTION)
	{
		AddError(FString::Printf(TEXT("Script exception at line %d: %s"),
			Ctx->GetExceptionLineNumber(),
			UTF8_TO_TCHAR(Ctx->GetExceptionString() ? Ctx->GetExceptionString() : "")));
	}
	TestEqual(TEXT("Execute status"), Status, static_cast<int>(asEXECUTION_FINISHED));
	TestEqual(TEXT("Script return code"), static_cast<int32>(Ctx->GetReturnDWord()), 42);
	TestEqual(TEXT("TArray<FModBindScopedCounter> leaked zero live instances"),
		AngelscriptModuleBindingTestFixtures::GScopedCounterLiveInstances.load(std::memory_order_relaxed), 0);
	return true;
}

#endif // WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING
