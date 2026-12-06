#include "BindTestHarness.h"

#include "Core/AngelscriptEngine.h"
#include "Misc/Guid.h"
#include "Misc/ScopeExit.h"

#include "StartAngelscriptHeaders.h"
#include "AngelscriptInclude.h"
#include "EndAngelscriptHeaders.h"

#if WITH_ANGELSCRIPT_TESTS && !UE_BUILD_SHIPPING
namespace ClangNativeBindingPipelineTests_Private
{
	static int32 CompileAndRunScript(const char* SourceText, const char* EntryName, FString& OutDiag)
	{
		OutDiag.Reset();

		FAngelscriptEngineStartupRequest Request;
		Request.bHostModulesReady = true;
		Request.bEngineInitialized = true;
		Request.ScriptPackageName = FString::Printf(
			TEXT("/Script/AngelscriptClangBindTest_%s"),
			*FGuid::NewGuid().ToString(EGuidFormats::Digits));
		Request.bEnableModuleCache = false;

		FAngelscriptInMemorySource MemSource;
		MemSource.VirtualPath = TEXT("ClangBindPipelineTest.as");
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

TEST_CASE("AngelscriptBind.ClangNativeBindingPipeline.InternalNonUFunctionStructAndService", "[Bindings][ClangBind]")
{
	const char* Script = R"(
int TestClangPilot()
{
	FClangPilotInternalMetrics M = FClangPilotInternalService::MakeMetrics(4, 2.5);
	if (M.Count != 4 || M.Scale != 2.5 || !M.bActive) return 1;

	M.AddSample(6);
	if (M.Count != 10) return 2;

	float64 Weighted = M.ComputeWeighted(5.0);
	if (Weighted != 30.0) return 3;

	FClangPilotInternalMetrics CopyM(M);
	if (CopyM.Count != 10 || CopyM.Scale != 2.5) return 4;

	CopyM.Reset();
	if (CopyM.Count != 0 || CopyM.Scale != 1.0) return 5;

	int32 Checksum = FClangPilotInternalService::ComputeChecksum(10, 5);
	if (Checksum != ((10 * 31) ^ (5 + 17))) return 6;

	float64 Clamped = FClangPilotInternalService::ClampRange(42.0, 0.0, 10.0);
	if (Clamped != 10.0) return 7;

	return 0;
}
)";

	FString Diag;
	const int32 Result = ClangNativeBindingPipelineTests_Private::CompileAndRunScript(Script, "TestClangPilot", Diag);
	INFO(TCHAR_TO_UTF8(*Diag));
	REQUIRE(Result == 0);
}

TEST_CASE("AngelscriptBind.ClangNativeBindingPipeline.EngineEdgeNonUStruct", "[Bindings][ClangBind]")
{
	const char* Script = R"(
int TestEngineEdge()
{
	FEdge Edge;
	Edge.Count = 7;
	if (Edge.Count != 7) return 1;

	FEdge CopyEdge(Edge);
	if (CopyEdge.Count != 7) return 2;

	FEdge Assigned;
	Assigned.Count = 99;
	Assigned = CopyEdge;
	if (Assigned.Count != 7) return 3;

	return 0;
}
)";

	FString Diag;
	const int32 Result = ClangNativeBindingPipelineTests_Private::CompileAndRunScript(Script, "TestEngineEdge", Diag);
	INFO(TCHAR_TO_UTF8(*Diag));
	REQUIRE(Result == 0);
}

TEST_CASE("AngelscriptBind.ClangNativeBindingPipeline.WithEngineNativeApiMacroGuard", "[Bindings][ClangBind]")
{
	// In standalone AngelscriptBindTests (no Engine DLL loaded), WITH_ENGINE_NATIVE_API must evaluate to false
	// so scripts fall back cleanly to the #else branch (matching Installed/non-source-engine builds).
	const char* Script = R"(
int TestWithEngineNativeApiMacro()
{
#if WITH_ENGINE_NATIVE_API
	return 1;
#else
	return 0;
#endif
}
)";

	FString Diag;
	const int32 Result = ClangNativeBindingPipelineTests_Private::CompileAndRunScript(Script, "TestWithEngineNativeApiMacro", Diag);
	INFO(TCHAR_TO_UTF8(*Diag));
	REQUIRE(Result == 0);
}
#endif
