#include "BindTestHarness.h"

#include "Core/AngelscriptEngine.h"
#include "Framework/Catalog/AngelscriptTestCode.h"
#include "Misc/Guid.h"
#include "Misc/ScopeExit.h"
#include "UObject/GarbageCollection.h"

#include "StartAngelscriptHeaders.h"
#include "AngelscriptInclude.h"
#include "EndAngelscriptHeaders.h"

#if WITH_ANGELSCRIPT_TESTS
namespace GeneratedUnrealAndContainerTests_Private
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

	static bool CompileAndOptionalRun(
		TConstArrayView<uint8> SourceBytes,
		const char* EntryName,
		bool& bOutCompiled,
		int& OutExecStatus,
		int32& OutRetVal,
		FString& OutDiag)
	{
		bOutCompiled = false;
		OutExecStatus = -1;
		OutRetVal = -1;
		OutDiag.Reset();

		FAngelscriptEngineStartupRequest Request;
		Request.bHostModulesReady = true;
		Request.bEngineInitialized = true;
		Request.ScriptPackageName = MakeUniquePackageName(TEXT("GenUE"));
		Request.bEnableModuleCache = false;

		FAngelscriptInMemorySource MemSource;
		MemSource.VirtualPath = TEXT("GenUECase.as");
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
			OutExecStatus = asEXECUTION_FINISHED;
			OutRetVal = 0;
			return true;
		}

		asIScriptFunction* EntryFn = FindEntryFunction(Runtime, EntryName);
		if (EntryFn == nullptr)
		{
			// Some GeneratedUE positive suites are pure reflection/declaration fixtures without VerifyGroup().
			OutExecStatus = asEXECUTION_FINISHED;
			OutRetVal = 0;
			return true;
		}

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

TEST_CASE("AngelscriptBind.GeneratedUE.Inventory", "[Bindings][GeneratedUE]")
{
	AngelscriptTest::FAngelscriptTestCode& Catalog = AngelscriptTest::FAngelscriptTestCode::GetInstance();
	if (!Catalog.IsActivated())
	{
		Catalog.ActivateRegistrations();
	}

	TArray<AngelscriptTest::FAngelscriptTestFileMeta> Files;
	REQUIRE(Catalog.FindFiles({ TEXT("Generated"), TEXT("GeneratedUE") }, Files).IsSuccess());
	CHECK(Files.Num() >= 53);
}

TEST_CASE("AngelscriptBind.GeneratedUE.PositiveGroups", "[Bindings][GeneratedUE]")
{
	using namespace GeneratedUnrealAndContainerTests_Private;

	AngelscriptTest::FAngelscriptTestCode& Catalog = AngelscriptTest::FAngelscriptTestCode::GetInstance();
	if (!Catalog.IsActivated())
	{
		Catalog.ActivateRegistrations();
	}

	TArray<AngelscriptTest::FAngelscriptTestFileMeta> Files;
	REQUIRE(Catalog.FindFiles({ TEXT("Generated"), TEXT("GeneratedUE"), TEXT("GeneratedPositive") }, Files).IsSuccess());
	REQUIRE(Files.Num() >= 25);

	int32 TotalGroupsExecuted = 0;
	ON_SCOPE_EXIT { CollectGarbage(RF_NoFlags, true); };
	for (const AngelscriptTest::FAngelscriptTestFileMeta& FileMeta : Files)
	{
		TArray<AngelscriptTest::FAngelscriptTestSourceCase> Cases;
		REQUIRE(Catalog.FindCases(FileMeta.Tag, { TEXT("GeneratedPositive") }, Cases).IsSuccess());
		for (const AngelscriptTest::FAngelscriptTestSourceCase& Case : Cases)
		{
			const AngelscriptTest::FAngelscriptTestSource Source = Case.GetSource();
			bool bCompiled = false;
			int ExecStatus = -1;
			int32 RetVal = -1;
			FString Diag;
			CompileAndOptionalRun(Source.GetBytes(), "VerifyGroup", bCompiled, ExecStatus, RetVal, Diag);
			INFO("File=" << TCHAR_TO_UTF8(*FileMeta.Tag)
				<< " Group=" << TCHAR_TO_UTF8(*Case.GetVersionMeta().Tag)
				<< " Diag=" << TCHAR_TO_UTF8(*Diag.Left(300)));
			CHECK(bCompiled);
			if (bCompiled)
			{
				CHECK(ExecStatus == asEXECUTION_FINISHED);
				CHECK(RetVal == 0);
			}
			++TotalGroupsExecuted;
		}
	}
	CHECK(TotalGroupsExecuted >= 25);
}

TEST_CASE("AngelscriptBind.GeneratedUE.CompileFailCases", "[Bindings][GeneratedUE]")
{
	using namespace GeneratedUnrealAndContainerTests_Private;

	AngelscriptTest::FAngelscriptTestCode& Catalog = AngelscriptTest::FAngelscriptTestCode::GetInstance();
	if (!Catalog.IsActivated())
	{
		Catalog.ActivateRegistrations();
	}

	TArray<AngelscriptTest::FAngelscriptTestFileMeta> Files;
	REQUIRE(Catalog.FindFiles({ TEXT("Generated"), TEXT("GeneratedUE"), TEXT("GeneratedCompileFail") }, Files).IsSuccess());
	REQUIRE(Files.Num() >= 10);

	int32 TotalCompileFailChecked = 0;
	ON_SCOPE_EXIT { CollectGarbage(RF_NoFlags, true); };
	for (const AngelscriptTest::FAngelscriptTestFileMeta& FileMeta : Files)
	{
		TArray<AngelscriptTest::FAngelscriptTestSourceCase> Cases;
		REQUIRE(Catalog.FindCases(FileMeta.Tag, { TEXT("GeneratedCompileFail") }, Cases).IsSuccess());
		for (const AngelscriptTest::FAngelscriptTestSourceCase& Case : Cases)
		{
			const AngelscriptTest::FAngelscriptTestSource Source = Case.GetSource();
			bool bCompiled = false;
			int ExecStatus = -1;
			int32 RetVal = -1;
			FString Diag;
			CompileAndOptionalRun(Source.GetBytes(), nullptr, bCompiled, ExecStatus, RetVal, Diag);
			INFO("Expected UE compile failure for File=" << TCHAR_TO_UTF8(*FileMeta.Tag)
				<< " Case=" << TCHAR_TO_UTF8(*Case.GetVersionMeta().Tag));
			CHECK_FALSE(bCompiled);
			++TotalCompileFailChecked;
		}
	}
	CHECK(TotalCompileFailChecked >= 20);
}

TEST_CASE("AngelscriptBind.GeneratedUE.RuntimeFailCases", "[Bindings][GeneratedUE]")
{
	using namespace GeneratedUnrealAndContainerTests_Private;

	AngelscriptTest::FAngelscriptTestCode& Catalog = AngelscriptTest::FAngelscriptTestCode::GetInstance();
	if (!Catalog.IsActivated())
	{
		Catalog.ActivateRegistrations();
	}

	TArray<AngelscriptTest::FAngelscriptTestFileMeta> Files;
	REQUIRE(Catalog.FindFiles({ TEXT("Generated"), TEXT("GeneratedUE"), TEXT("GeneratedRuntimeFail") }, Files).IsSuccess());
	REQUIRE(Files.Num() >= 3);

	int32 TotalRuntimeFailChecked = 0;
	ON_SCOPE_EXIT { CollectGarbage(RF_NoFlags, true); };
	for (const AngelscriptTest::FAngelscriptTestFileMeta& FileMeta : Files)
	{
		TArray<AngelscriptTest::FAngelscriptTestSourceCase> Cases;
		REQUIRE(Catalog.FindCases(FileMeta.Tag, { TEXT("GeneratedRuntimeFail") }, Cases).IsSuccess());
		for (const AngelscriptTest::FAngelscriptTestSourceCase& Case : Cases)
		{
			const AngelscriptTest::FAngelscriptTestSource Source = Case.GetSource();
			bool bCompiled = false;
			int ExecStatus = -1;
			int32 RetVal = -1;
			FString Diag;
			CompileAndOptionalRun(Source.GetBytes(), "RunFault", bCompiled, ExecStatus, RetVal, Diag);
			INFO("Expected UE runtime exception for File=" << TCHAR_TO_UTF8(*FileMeta.Tag)
				<< " Case=" << TCHAR_TO_UTF8(*Case.GetVersionMeta().Tag)
				<< " Diag=" << TCHAR_TO_UTF8(*Diag.Left(300)));
			CHECK(bCompiled);
			if (bCompiled)
			{
				CHECK(ExecStatus == asEXECUTION_EXCEPTION);
			}
			++TotalRuntimeFailChecked;
		}
	}
	CHECK(TotalRuntimeFailChecked >= 3);
}
#endif
