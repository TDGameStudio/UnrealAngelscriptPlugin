#include "BindTestHarness.h"

#include "Core/AngelscriptEngine.h"
#include "Framework/Catalog/AngelscriptTestCode.h"
#include "HAL/PlatformMisc.h"
#include "Misc/Guid.h"
#include "Misc/ScopeExit.h"
#include "UObject/GarbageCollection.h"

#include "StartAngelscriptHeaders.h"
#include "AngelscriptInclude.h"
#include "EndAngelscriptHeaders.h"

#if WITH_ANGELSCRIPT_TESTS
namespace AuthoredUnrealBindApiTests_Private
{
	static FString MakeUniquePackageName(const TCHAR* Prefix)
	{
		return FString::Printf(TEXT("/Script/Angelscript%s_%s"),
			Prefix,
			*FGuid::NewGuid().ToString(EGuidFormats::Digits));
	}

	static asIScriptFunction* FindEntryFunction(FAngelscriptEngine& Runtime, const char* EntryName)
	{
		asIScriptEngine* ScriptEngine = Runtime.GetScriptEngine();
		if (ScriptEngine == nullptr)
		{
			return nullptr;
		}
		const asUINT ModuleCount = ScriptEngine->GetModuleCount();
		for (asUINT Index = 0; Index < ModuleCount; ++Index)
		{
			asIScriptModule* Module = ScriptEngine->GetModuleByIndex(Index);
			if (Module == nullptr)
			{
				continue;
			}
			if (asIScriptFunction* Fn = Module->GetFunctionByName(EntryName))
			{
				return Fn;
			}
		}
		return nullptr;
	}

	static bool CompileAndRunCase(
		const FString& VirtualPath,
		TConstArrayView<uint8> SourceBytes,
		const char* EntryName,
		bool& bOutCompiled,
		bool& bOutFoundEntry,
		int& OutExecStatus,
		int32& OutRetVal,
		FString& OutDiag)
	{
		bOutCompiled = false;
		bOutFoundEntry = false;
		OutExecStatus = -1;
		OutRetVal = -1;
		OutDiag.Reset();

		FAngelscriptEngineStartupRequest Request;
		Request.bHostModulesReady = true;
		Request.bEngineInitialized = true;
		Request.ScriptPackageName = MakeUniquePackageName(TEXT("AuthUnrealBind"));
		Request.bEnableModuleCache = false;

		FAngelscriptInMemorySource MemSource;
		MemSource.VirtualPath = VirtualPath;
		MemSource.SourceBytes.Append(SourceBytes.GetData(), SourceBytes.Num());
		Request.InMemorySources.Add(MoveTemp(MemSource));

		FAngelscriptEngine Runtime;
		Runtime.Start(Request);
		ON_SCOPE_EXIT
		{
			Runtime.Stop();
		};

		bOutCompiled = Runtime.IsReady();
		if (!bOutCompiled)
		{
			OutDiag = Runtime.GetDiagnostic();
			return false;
		}

		if (EntryName == nullptr || *EntryName == '\0')
		{
			bOutFoundEntry = true;
			OutExecStatus = asEXECUTION_FINISHED;
			OutRetVal = 0;
			return true;
		}

		asIScriptFunction* EntryFn = FindEntryFunction(Runtime, EntryName);
		if (EntryFn == nullptr)
		{
			OutDiag = FString::Printf(TEXT("Missing entry function '%s'"), UTF8_TO_TCHAR(EntryName));
			return false;
		}
		bOutFoundEntry = true;

		FAngelscriptEngineScope Scope(Runtime);
		asIScriptEngine* ScriptEngine = Runtime.GetScriptEngine();
		asIScriptContext* Ctx = ScriptEngine ? ScriptEngine->CreateContext() : nullptr;
		if (Ctx == nullptr)
		{
			OutDiag = TEXT("CreateContext returned null");
			return false;
		}
		ON_SCOPE_EXIT { Ctx->Release(); };

		const int Prep = Ctx->Prepare(EntryFn);
		if (Prep < 0)
		{
			OutDiag = FString::Printf(TEXT("Prepare failed: %d"), Prep);
			return false;
		}

		OutExecStatus = Ctx->Execute();
		if (OutExecStatus == asEXECUTION_FINISHED)
		{
			OutRetVal = static_cast<int32>(Ctx->GetReturnDWord());
		}
		else if (OutExecStatus == asEXECUTION_EXCEPTION)
		{
			const char* Exc = Ctx->GetExceptionString();
			OutDiag = Exc ? UTF8_TO_TCHAR(Exc) : TEXT("ScriptException");
		}
		return true;
	}
}

TEST_CASE("AngelscriptBind.AuthoredUnrealApi.Inventory", "[Bindings][AuthoredUnrealApi]")
{
	AngelscriptTest::FAngelscriptTestCode& Catalog = AngelscriptTest::FAngelscriptTestCode::GetInstance();
	if (!Catalog.IsActivated())
	{
		Catalog.ActivateRegistrations();
	}

	TArray<AngelscriptTest::FAngelscriptTestFileMeta> Files;
	REQUIRE(Catalog.FindFiles({ TEXT("Unreal"), TEXT("UnrealApiBind") }, Files).IsSuccess());
	CHECK(Files.Num() > 0);
}

TEST_CASE("AngelscriptBind.AuthoredUnrealApi.ExecutePositiveSuites", "[Bindings][AuthoredUnrealApi]")
{
	using namespace AuthoredUnrealBindApiTests_Private;

	AngelscriptTest::FAngelscriptTestCode& Catalog = AngelscriptTest::FAngelscriptTestCode::GetInstance();
	if (!Catalog.IsActivated())
	{
		Catalog.ActivateRegistrations();
	}

	TArray<AngelscriptTest::FAngelscriptTestFileMeta> Files;
	REQUIRE(Catalog.FindFiles({ TEXT("Unreal"), TEXT("UnrealApiBind"), TEXT("RuntimeTest") }, Files).IsSuccess());
	REQUIRE(Files.Num() > 0);

	ON_SCOPE_EXIT
	{
		CollectGarbage(RF_NoFlags, true);
	};

	const FString FileFilter = FPlatformMisc::GetEnvironmentVariable(TEXT("ANGELSCRIPT_AUTHORED_FILTER"));
	int32 ExecutedPositiveCases = 0;
	for (const AngelscriptTest::FAngelscriptTestFileMeta& FileMeta : Files)
	{
		if (FileMeta.Topics.Contains(TEXT("CompileFail")) || FileMeta.Topics.Contains(TEXT("RuntimeFail")))
		{
			continue;
		}
		if (!FileFilter.IsEmpty() && !FileMeta.Tag.Contains(FileFilter))
		{
			continue;
		}
		TArray<AngelscriptTest::FAngelscriptTestSourceCase> Cases;
		REQUIRE(Catalog.FindCases(FileMeta.Tag, {}, Cases).IsSuccess());

		for (const AngelscriptTest::FAngelscriptTestSourceCase& Case : Cases)
		{
			const TArray<FString>& Topics = Case.GetVersionMeta().Topics;
			if (Topics.Contains(TEXT("CompileFail")) || Topics.Contains(TEXT("RuntimeFail")))
			{
				continue;
			}

			bool bCompiled = false;
			bool bFoundEntry = false;
			int ExecStatus = -1;
			int32 RetVal = -1;
			FString Diag;
			const FString VirtualPath = FString::Printf(TEXT("%s__%s.as"), *FileMeta.Tag, *Case.GetVersionMeta().Tag);
			const AngelscriptTest::FAngelscriptTestSource CaseSource = Case.GetSource();
			CompileAndRunCase(VirtualPath, CaseSource.GetBytes(), "VerifyGroup", bCompiled, bFoundEntry, ExecStatus, RetVal, Diag);

			INFO(TCHAR_TO_UTF8(*FString::Printf(TEXT("File=%s Case=%s Diag=%s"), *FileMeta.Tag, *Case.GetVersionMeta().Tag, *Diag)));
			CHECK(bCompiled);
			CHECK(bFoundEntry);
			CHECK(ExecStatus == asEXECUTION_FINISHED);
			CHECK(RetVal == 0);
			++ExecutedPositiveCases;
		}

		CollectGarbage(RF_NoFlags, true);
	}

	CHECK(ExecutedPositiveCases > 0);
}

TEST_CASE("AngelscriptBind.AuthoredUnrealApi.ExecuteRuntimeFailSuites", "[Bindings][AuthoredUnrealApi]")
{
	using namespace AuthoredUnrealBindApiTests_Private;

	AngelscriptTest::FAngelscriptTestCode& Catalog = AngelscriptTest::FAngelscriptTestCode::GetInstance();
	if (!Catalog.IsActivated())
	{
		Catalog.ActivateRegistrations();
	}

	TArray<AngelscriptTest::FAngelscriptTestFileMeta> Files;
	REQUIRE(Catalog.FindFiles({ TEXT("Unreal"), TEXT("UnrealApiBind"), TEXT("RuntimeTest") }, Files).IsSuccess());

	ON_SCOPE_EXIT
	{
		CollectGarbage(RF_NoFlags, true);
	};

	for (const AngelscriptTest::FAngelscriptTestFileMeta& FileMeta : Files)
	{
		TArray<AngelscriptTest::FAngelscriptTestSourceCase> Cases;
		REQUIRE(Catalog.FindCases(FileMeta.Tag, { TEXT("RuntimeFail") }, Cases).IsSuccess());

		for (const AngelscriptTest::FAngelscriptTestSourceCase& Case : Cases)
		{
			bool bCompiled = false;
			bool bFoundEntry = false;
			int ExecStatus = -1;
			int32 RetVal = -1;
			FString Diag;
			const FString VirtualPath = FString::Printf(TEXT("%s__%s.as"), *FileMeta.Tag, *Case.GetVersionMeta().Tag);
			const AngelscriptTest::FAngelscriptTestSource CaseSource = Case.GetSource();
			CompileAndRunCase(VirtualPath, CaseSource.GetBytes(), "RunFault", bCompiled, bFoundEntry, ExecStatus, RetVal, Diag);

			INFO(TCHAR_TO_UTF8(*FString::Printf(TEXT("File=%s Case=%s Diag=%s"), *FileMeta.Tag, *Case.GetVersionMeta().Tag, *Diag)));
			CHECK(bCompiled);
			CHECK(bFoundEntry);
			CHECK(ExecStatus == asEXECUTION_EXCEPTION);
		}
	}
}
#endif // WITH_ANGELSCRIPT_TESTS
