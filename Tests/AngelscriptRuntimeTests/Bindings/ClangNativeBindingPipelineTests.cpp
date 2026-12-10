#include "BindTestHarness.h"

#include "../../../Source/AngelscriptTest/Bindings/Fixtures/ModuleBindingTestFixtures.h"
#include "Binds/AngelscriptModuleBindingABI.h"
#include "Core/AngelscriptEngine.h"
#include "Core/AngelscriptType.h"
#include "Misc/Guid.h"
#include "Misc/ScopeExit.h"

#include "StartAngelscriptHeaders.h"
#include "AngelscriptInclude.h"
#include "EndAngelscriptHeaders.h"

#if WITH_ANGELSCRIPT_TESTS && !UE_BUILD_SHIPPING
namespace ModuleBindingPipelineTests_Private
{
	static int32 CompileAndRunScript(
		const char* SourceText,
		const char* EntryName,
		bool bRegisterTestTable,
		FString& OutDiag,
		bool* OutLoadedDuringRun = nullptr)
	{
		OutDiag.Reset();
		if (OutLoadedDuringRun != nullptr)
		{
			*OutLoadedDuringRun = false;
		}
		const AngelscriptBindingABI::FModuleBindingTable* TestTable =
			bRegisterTestTable ? AngelscriptModuleBindingTestFixtures::GetTestModuleBindingTable() : nullptr;
		if (TestTable != nullptr)
		{
			Angelscript_RegisterModuleBindingTableForTesting(TestTable);
		}
		ON_SCOPE_EXIT
		{
			if (TestTable != nullptr)
			{
				Angelscript_UnregisterModuleBindingTableForTesting(TestTable);
			}
		};

		FAngelscriptEngineStartupRequest Request;
		Request.bHostModulesReady = true;
		Request.bEngineInitialized = true;
		Request.ScriptPackageName = FString::Printf(
			TEXT("/Script/AngelscriptModBindTest_%s"),
			*FGuid::NewGuid().ToString(EGuidFormats::Digits));
		Request.bEnableModuleCache = false;

		FAngelscriptInMemorySource MemSource;
		MemSource.VirtualPath = TEXT("ModuleBindingPipelineTest.as");
		const int32 Len = FCStringAnsi::Strlen(SourceText);
		MemSource.SourceBytes.Append(reinterpret_cast<const uint8*>(SourceText), Len);
		Request.InMemorySources.Add(MoveTemp(MemSource));

		FAngelscriptEngine Runtime;
		Runtime.Start(Request);
		ON_SCOPE_EXIT { Runtime.Stop(); };

		if (!Runtime.IsReady())
		{
			OutDiag = Runtime.GetDiagnostic();
			return -1000;
		}
		if (OutLoadedDuringRun != nullptr)
		{
			*OutLoadedDuringRun = GAngelscriptHasLoadedModuleBindings();
		}

		asIScriptEngine* ScriptEngine = Runtime.GetScriptEngine();
		if (ScriptEngine == nullptr)
		{
			OutDiag = TEXT("ScriptEngine is null");
			return -1001;
		}

		asIScriptFunction* EntryFn = nullptr;
		for (asUINT i = 0; i < ScriptEngine->GetModuleCount(); ++i)
		{
			if (asIScriptModule* Mod = ScriptEngine->GetModuleByIndex(i))
			{
				if (asIScriptFunction* Fn = Mod->GetFunctionByName(EntryName))
				{
					EntryFn = Fn;
					break;
				}
			}
		}
		if (EntryFn == nullptr)
		{
			OutDiag = FString::Printf(TEXT("Entry '%s' not found"), UTF8_TO_TCHAR(EntryName));
			return -1002;
		}

		FAngelscriptEngineScope Scope(Runtime);
		asIScriptContext* Ctx = ScriptEngine->CreateContext();
		if (Ctx == nullptr)
		{
			OutDiag = TEXT("CreateContext failed");
			return -1003;
		}
		ON_SCOPE_EXIT { Ctx->Release(); };

		if (Ctx->Prepare(EntryFn) < 0)
		{
			OutDiag = TEXT("Prepare failed");
			return -1004;
		}

		const int Status = Ctx->Execute();
		if (Status != asEXECUTION_FINISHED)
		{
			const char* Exc = Ctx->GetExceptionString();
			OutDiag = Exc ? UTF8_TO_TCHAR(Exc) : FString::Printf(TEXT("ExecStatus=%d"), Status);
			return -1005;
		}
		return static_cast<int32>(Ctx->GetReturnDWord());
	}
}

TEST_CASE("AngelscriptBind.ModuleBinding.SoADirectForwardingABIAndGlobals", "[Bindings][ModuleBinding]")
{
	const char* Script = R"(
int TestModuleBindingABI()
{
	if (FModBindService::AddInts(19, 23) != 42) return 1;

	FVector Offset(2.5, 3.5, 7.0);
	int32 Delta = 10;
	float64 Mixed = FModBindService::MixNumbers(1.5f, 4.0, Offset, Delta);
	if (Mixed != 11.5 || Delta != 17) return 2;

	FString Joined = FModBindService::ConcatStrings("Hello", "SoA");
	if (Joined != "Hello:SoA") return 3;

	FModBindUniqueHandle Handle;
	if (Handle.OverloadedTag(FName("TagA")) != 100) return 4;
	if (Handle.OverloadedTag(15) != 30) return 5;
	if (Handle.GetId() != 77) return 6;
	if (Handle.ReadOnlyStamp != 42.5) return 7;
	if (Handle.GetProtectedScore() != 15) return 8;
	if (Handle.GetSecretCode() != 9001) return 9;
	Handle.ResetSecretCode();
	if (Handle.GetSecretCode() != 0) return 10;

	if (!ModBind_IsReady()) return 11;
	if (GFixtureGlobalCounter != 123456789) return 12;
	if (ModBindConfig::MaxSlots != 64) return 13;
	if (ModBindConfig::GetMaxRetries() != 7) return 14;
	if (ModBindMath::ClampF32(-5.0f, 0.0f, 10.0f) != 0.0f) return 15;

	return 0;
}
)";

	FString Diag;
	bool bLoadedDuringRun = false;
	const int32 Ret = ModuleBindingPipelineTests_Private::CompileAndRunScript(
		Script, "TestModuleBindingABI", true, Diag, &bLoadedDuringRun);
	INFO(TCHAR_TO_UTF8(*Diag));
	CHECK(Ret == 0);
	CHECK(bLoadedDuringRun);
	CHECK_FALSE(GAngelscriptHasLoadedModuleBindings());
}

TEST_CASE("AngelscriptBind.ModuleBinding.PureCppSimdStructAndTArrayLifecycle", "[Bindings][ModuleBinding]")
{
	AngelscriptModuleBindingTestFixtures::GScopedCounterLiveInstances.store(0, std::memory_order_relaxed);

	const char* Script = R"(
int TestStructAndTArray()
{
	FModBindSimdVec4 A(1.0f, 2.0f, 3.0f, 4.0f);
	FModBindSimdVec4 B(A);
	if (!(A == B)) return 1;
	B.ScaleBy(3.0f);
	if (B.X != 3.0f || B.Y != 6.0f || B.Z != 9.0f || B.W != 12.0f) return 2;
	if (A.ComputeDot(B) != 90.0f) return 3;

	A.SetbArmed(true);
	A.SetModeBits(6);
	if (!A.GetbArmed() || A.GetModeBits() != 6) return 4;

	UObject Obj = GetTransientPackage();
	A.SetOwnerObj(Obj);
	if (A.GetOwnerObj() != Obj) return 5;

	{
		TArray<FModBindScopedCounter> Items;
		for (int32 i = 0; i < 20; ++i)
		{
			Items.Add(FModBindScopedCounter(i + 1));
		}
		if (Items.Num() != 20 || Items[19].Tag != 20) return 6;
		TArray<FModBindScopedCounter> CopyItems = Items;
		if (CopyItems.Num() != 20 || CopyItems[0].Tag != 1) return 7;
	}
	return 42;
}
)";

	FString Diag;
	const int32 Ret = ModuleBindingPipelineTests_Private::CompileAndRunScript(Script, "TestStructAndTArray", true, Diag);
	INFO(TCHAR_TO_UTF8(*Diag));
	CHECK(Ret == 42);
	CHECK(AngelscriptModuleBindingTestFixtures::GScopedCounterLiveInstances.load(std::memory_order_relaxed) == 0);
}

TEST_CASE("AngelscriptBind.ModuleBinding.ReflectionFallbackZeroPlaceholders", "[Bindings][ModuleBinding]")
{
	const char* Script = R"(
int TestZeroPlaceholderFallback()
{
	UClass ActorCls = AActor::StaticClass();
	if (ActorCls == nullptr) return 1;
	UObject Obj = GetTransientPackage();
	if (Obj == nullptr) return 2;
	return 42;
}
)";

	FString Diag;
	const int32 Ret = ModuleBindingPipelineTests_Private::CompileAndRunScript(Script, "TestZeroPlaceholderFallback", false, Diag);
	INFO(TCHAR_TO_UTF8(*Diag));
	CHECK(Ret == 42);
}
#endif // WITH_ANGELSCRIPT_TESTS && !UE_BUILD_SHIPPING
