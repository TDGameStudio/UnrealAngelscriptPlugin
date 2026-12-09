#include "TestHarness.h"

#include "Core/AngelscriptEngine.h"
#include "Framework/Performance/AngelscriptPerfSuiteConfig.h"
#include "angelscript.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

#include <cstdio>

namespace AngelscriptCompilePerfTests_Private
{
	struct FCompilePerfMetric
	{
		FString Name;
		FString Scenario;
		int32 ModuleCount = 0;
		int32 FunctionCount = 0;
		double ElapsedMs = 0.0;
		int32 Checksum = 0;
		FString Detail;
	};

	static FString ResolveReportDir()
	{
		return AngelscriptPerfSuite::ResolvePerfReportDir(TEXT("AgentTemp/perf-compare"));
	}

	static FString MakeLeafModuleSource(
		const int32 ModuleIndex,
		const int32 FunctionsPerModule,
		const int32 Salt,
		const bool bExtraStructField,
		const TCHAR* CommentSuffix)
	{
		FString Src;
		Src.Reserve(2048);
		if (CommentSuffix != nullptr && CommentSuffix[0] != TEXT('\0'))
		{
			Src += FString::Printf(TEXT("// %s\n"), CommentSuffix);
		}
		Src += FString::Printf(TEXT("struct FCompilePerfData_%d\n{\n\tint32 A = %d;\n\tint32 B = %d;\n"),
			ModuleIndex, ModuleIndex + 1, Salt);
		if (bExtraStructField)
		{
			Src += TEXT("\tint32 Extra = 42;\n");
		}
		Src += TEXT("}\n\n");

		for (int32 FnIdx = 0; FnIdx < FunctionsPerModule; ++FnIdx)
		{
			Src += FString::Printf(
				TEXT("int32 Compute_%d_%d(int32 X)\n{\n\tFCompilePerfData_%d D;\n\treturn (X + D.A + D.B + %d)%s;\n}\n\n"),
				ModuleIndex,
				FnIdx,
				ModuleIndex,
				FnIdx,
				bExtraStructField ? TEXT(" + D.Extra") : TEXT(""));
		}

		Src += FString::Printf(
			TEXT("int32 ModuleEntry_%d(int32 Seed)\n{\n\tint32 Acc = 0;\n"),
			ModuleIndex);
		for (int32 FnIdx = 0; FnIdx < FunctionsPerModule; ++FnIdx)
		{
			Src += FString::Printf(TEXT("\tAcc += Compute_%d_%d(Seed + %d);\n"), ModuleIndex, FnIdx, FnIdx);
		}
		Src += TEXT("\treturn Acc;\n}\n");
		return Src;
	}

	static bool ExecuteInt32Entry(
		FAngelscriptEngine& Engine,
		const char* ModuleName,
		const char* FunctionName,
		const int32 Arg,
		int32& OutValue,
		FString& OutError)
	{
		FAngelscriptEngineScope Scope(Engine);
		asIScriptEngine* const Raw = Engine.GetScriptEngine();
		if (Raw == nullptr)
		{
			OutError = TEXT("Null script engine");
			return false;
		}
		asIScriptModule* const Mod = Raw->GetModule(ModuleName);
		if (Mod == nullptr)
		{
			OutError = FString::Printf(TEXT("Missing module %s"), ANSI_TO_TCHAR(ModuleName));
			return false;
		}
		asIScriptFunction* const Fn = Mod->GetFunctionByName(FunctionName);
		if (Fn == nullptr)
		{
			OutError = FString::Printf(TEXT("Missing function %s::%s"), ANSI_TO_TCHAR(ModuleName), ANSI_TO_TCHAR(FunctionName));
			return false;
		}
		asIScriptContext* const Ctx = Raw->CreateContext();
		if (Ctx == nullptr)
		{
			OutError = TEXT("CreateContext failed");
			return false;
		}
		ON_SCOPE_EXIT { Ctx->Release(); };
		if (Ctx->Prepare(Fn) < 0)
		{
			OutError = TEXT("Prepare failed");
			return false;
		}
		Ctx->SetArgDWord(0, static_cast<asDWORD>(Arg));
		const int Res = Ctx->Execute();
		if (Res != asEXECUTION_FINISHED)
		{
			OutError = FString::Printf(TEXT("Execute returned %d"), Res);
			Ctx->Unprepare();
			return false;
		}
		OutValue = static_cast<int32>(Ctx->GetReturnDWord());
		Ctx->Unprepare();
		return true;
	}

	static int32 ComputeExpectedEntry(
		const int32 ModuleIndex,
		const int32 FunctionsPerModule,
		const int32 Salt,
		const bool bExtraStructField,
		const int32 Seed)
	{
		int32 Acc = 0;
		for (int32 FnIdx = 0; FnIdx < FunctionsPerModule; ++FnIdx)
		{
			Acc += (Seed + FnIdx) + (ModuleIndex + 1) + Salt + FnIdx + (bExtraStructField ? 42 : 0);
		}
		return Acc;
	}

	static bool WriteCompilePerfReports(
		const TArray<FCompilePerfMetric>& Metrics,
		FString& OutJsonPath,
		FString& OutCsvPath)
	{
		const FString ReportDir = ResolveReportDir();
		IFileManager::Get().MakeDirectory(*ReportDir, true);
		OutJsonPath = ReportDir / TEXT("CompilePerfReport.json");
		OutCsvPath = ReportDir / TEXT("CompilePerfReport.csv");

		FString Csv = TEXT("Name,Scenario,ModuleCount,FunctionCount,ElapsedMs,Checksum,Detail\n");
		for (const FCompilePerfMetric& M : Metrics)
		{
			Csv += FString::Printf(
				TEXT("%s,%s,%d,%d,%.4f,%d,%s\n"),
				*M.Name,
				*M.Scenario,
				M.ModuleCount,
				M.FunctionCount,
				M.ElapsedMs,
				M.Checksum,
				*M.Detail);
		}
		if (!FFileHelper::SaveStringToFile(Csv, *OutCsvPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
		{
			return false;
		}

		FString Json;
		const TSharedRef<TJsonWriter<TCHAR, TPrettyJsonPrintPolicy<TCHAR>>> Writer =
			TJsonWriterFactory<TCHAR, TPrettyJsonPrintPolicy<TCHAR>>::Create(&Json);
		Writer->WriteObjectStart();
		AngelscriptPerfSuite::WritePerfMetadataJson(Writer, 1.0, 0, FString());
		Writer->WriteArrayStart(TEXT("metrics"));
		for (const FCompilePerfMetric& M : Metrics)
		{
			Writer->WriteObjectStart();
			Writer->WriteValue(TEXT("name"), M.Name);
			Writer->WriteValue(TEXT("scenario"), M.Scenario);
			Writer->WriteValue(TEXT("moduleCount"), M.ModuleCount);
			Writer->WriteValue(TEXT("functionCount"), M.FunctionCount);
			Writer->WriteValue(TEXT("elapsedMs"), M.ElapsedMs);
			Writer->WriteValue(TEXT("checksum"), M.Checksum);
			Writer->WriteValue(TEXT("detail"), M.Detail);
			Writer->WriteObjectEnd();
		}
		Writer->WriteArrayEnd();
		Writer->WriteObjectEnd();
		if (!Writer->Close())
		{
			return false;
		}
		return FFileHelper::SaveStringToFile(Json, *OutJsonPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	}
}

TEST_CASE("Angelscript.Performance.CompileAndModuleCacheIncrementalReload", "[CompilePerf][Performance]")
{
	using namespace AngelscriptCompilePerfTests_Private;

	constexpr int32 ModuleCount = 64;
	constexpr int32 FunctionsPerModule = 16;
	constexpr int32 TotalFunctions = ModuleCount * (FunctionsPerModule + 1);
	constexpr int32 TargetModuleIdx = 0;
	constexpr int32 Seed = 7;

	const FString RunGuid = FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(12);
	const FString WorkspaceDir = FPaths::ConvertRelativePathToFull(
		FPaths::ProjectSavedDir() / TEXT("AgentTemp/compile-perf-ws") / RunGuid);
	const FString ScriptRoot = WorkspaceDir / TEXT("Script");
	const FString CacheDir = WorkspaceDir / TEXT("Cache");
	IFileManager::Get().MakeDirectory(*ScriptRoot, true);
	IFileManager::Get().MakeDirectory(*CacheDir, true);
	ON_SCOPE_EXIT
	{
		IFileManager::Get().DeleteDirectory(*WorkspaceDir, false, true);
	};

	for (int32 ModIdx = 0; ModIdx < ModuleCount; ++ModIdx)
	{
		const FString FilePath = ScriptRoot / FString::Printf(TEXT("CompilePerfMod_%02d.as"), ModIdx);
		const FString Source = MakeLeafModuleSource(ModIdx, FunctionsPerModule, 10, false, nullptr);
		REQUIRE(FFileHelper::SaveStringToFile(Source, *FilePath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM));
	}

	auto MakeRequest = [&](const FString& PackageSuffix, const bool bEnableCache)
	{
		FAngelscriptEngineStartupRequest Req{ true, true };
		Req.ScriptPackageName = FString::Printf(TEXT("/Script/ASCompilePerf_%s_%s"), *RunGuid, *PackageSuffix);
		Req.SourceRoots = { ScriptRoot };
		Req.bEnableModuleCache = bEnableCache;
		Req.CacheOverlayRootOverride = CacheDir;
		Req.bSynchronousCacheWrite = true;
		return Req;
	};

	auto MakeVMConfig = []()
	{
		FAngelscriptEngineConfig Cfg;
		Cfg.bIgnoreProcessCommandLineForJIT = true;
		Cfg.JITExecutionModeOverride = EAngelscriptJITExecutionMode::VMOnly;
		return Cfg;
	};

	TArray<FCompilePerfMetric> Metrics;
	const int32 ExpectedInitial = ComputeExpectedEntry(TargetModuleIdx, FunctionsPerModule, 10, false, Seed);

	// 1. Cold compile without module cache
	{
		FAngelscriptEngine Engine(MakeVMConfig(), FAngelscriptEngineDependencies{});
		const double T0 = FPlatformTime::Seconds();
		Engine.Start(MakeRequest(TEXT("ColdNoCache"), false));
		const double ElapsedMs = (FPlatformTime::Seconds() - T0) * 1000.0;
		ON_SCOPE_EXIT { Engine.Stop(); };

		INFO(TCHAR_TO_UTF8(*Engine.GetDiagnostic()));
		REQUIRE(Engine.IsReady());

		int32 OutVal = 0;
		FString ExecErr;
		REQUIRE(ExecuteInt32Entry(Engine, "CompilePerfMod_00", "ModuleEntry_0", Seed, OutVal, ExecErr));
		REQUIRE(OutVal == ExpectedInitial);

		Metrics.Add({ TEXT("ColdCompile_NoCache"), TEXT("ColdCompile"), ModuleCount, TotalFunctions, ElapsedMs, OutVal, TEXT("bEnableModuleCache=false") });
	}

	// 2. Cold compile with ModuleCache enabled (populates cache on disk)
	{
		FAngelscriptEngine Engine(MakeVMConfig(), FAngelscriptEngineDependencies{});
		const double T0 = FPlatformTime::Seconds();
		Engine.Start(MakeRequest(TEXT("ColdCacheBuild"), true));
		const double ElapsedMs = (FPlatformTime::Seconds() - T0) * 1000.0;
		ON_SCOPE_EXIT { Engine.Stop(); };

		INFO(TCHAR_TO_UTF8(*Engine.GetDiagnostic()));
		REQUIRE(Engine.IsReady());

		int32 OutVal = 0;
		FString ExecErr;
		REQUIRE(ExecuteInt32Entry(Engine, "CompilePerfMod_00", "ModuleEntry_0", Seed, OutVal, ExecErr));
		REQUIRE(OutVal == ExpectedInitial);

		Metrics.Add({ TEXT("ColdCompile_ModuleCachePopulate"), TEXT("ModuleCache"), ModuleCount, TotalFunctions, ElapsedMs, OutVal, TEXT("First cache build") });
	}

	// 3. Warm start from ModuleCache + incremental hot-reload matrix
	{
		FAngelscriptEngine Engine(MakeVMConfig(), FAngelscriptEngineDependencies{});
		const double T0 = FPlatformTime::Seconds();
		Engine.Start(MakeRequest(TEXT("WarmAndReload"), true));
		const double WarmStartMs = (FPlatformTime::Seconds() - T0) * 1000.0;
		ON_SCOPE_EXIT { Engine.Stop(); };

		INFO(TCHAR_TO_UTF8(*Engine.GetDiagnostic()));
		REQUIRE(Engine.IsReady());

		int32 OutVal = 0;
		FString ExecErr;
		REQUIRE(ExecuteInt32Entry(Engine, "CompilePerfMod_00", "ModuleEntry_0", Seed, OutVal, ExecErr));
		REQUIRE(OutVal == ExpectedInitial);
		Metrics.Add({ TEXT("WarmStart_ModuleCacheHit"), TEXT("ModuleCache"), ModuleCount, TotalFunctions, WarmStartMs, OutVal, TEXT("Warm start from ModuleCache") });

		const FString TargetFile = ScriptRoot / TEXT("CompilePerfMod_00.as");

		// 3a. Comment-only edit (compatible reload)
		FPlatformProcess::Sleep(0.05f);
		REQUIRE(FFileHelper::SaveStringToFile(
			MakeLeafModuleSource(TargetModuleIdx, FunctionsPerModule, 10, false, TEXT("comment-only edit")),
			*TargetFile,
			FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM));

		const double TComment0 = FPlatformTime::Seconds();
		const EAngelscriptSourceReloadResult CommentRes = Engine.ReloadSources(EAngelscriptSourceReloadMode::Compatible);
		const double CommentMs = (FPlatformTime::Seconds() - TComment0) * 1000.0;
		CHECK((CommentRes == EAngelscriptSourceReloadResult::Applied || CommentRes == EAngelscriptSourceReloadResult::NoChanges));
		REQUIRE(ExecuteInt32Entry(Engine, "CompilePerfMod_00", "ModuleEntry_0", Seed, OutVal, ExecErr));
		REQUIRE(OutVal == ExpectedInitial);
		Metrics.Add({ TEXT("IncrementalReload_CommentOnly"), TEXT("HotReload"), ModuleCount, TotalFunctions, CommentMs, OutVal, TEXT("1/64 module comment edit") });

		// 3b. Single-module function body edit (Salt 10 -> 25, compatible reload)
		FPlatformProcess::Sleep(0.05f);
		REQUIRE(FFileHelper::SaveStringToFile(
			MakeLeafModuleSource(TargetModuleIdx, FunctionsPerModule, 25, false, TEXT("body edit")),
			*TargetFile,
			FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM));

		const double TBody0 = FPlatformTime::Seconds();
		const EAngelscriptSourceReloadResult BodyRes = Engine.ReloadSources(EAngelscriptSourceReloadMode::Compatible);
		const double BodyMs = (FPlatformTime::Seconds() - TBody0) * 1000.0;
		CHECK(BodyRes == EAngelscriptSourceReloadResult::Applied);
		REQUIRE(ExecuteInt32Entry(Engine, "CompilePerfMod_00", "ModuleEntry_0", Seed, OutVal, ExecErr));
		const int32 ExpectedAfterBody = ComputeExpectedEntry(TargetModuleIdx, FunctionsPerModule, 25, false, Seed);
		REQUIRE(OutVal == ExpectedAfterBody);
		Metrics.Add({ TEXT("IncrementalReload_BodyEdit"), TEXT("HotReload"), ModuleCount, TotalFunctions, BodyMs, OutVal, TEXT("1/64 module body edit") });

		// 3c. Struct layout edit (add Extra field = 42): Compatible mode detects layout break -> RequiresStructuralReload
		FPlatformProcess::Sleep(0.05f);
		REQUIRE(FFileHelper::SaveStringToFile(
			MakeLeafModuleSource(TargetModuleIdx, FunctionsPerModule, 25, true, TEXT("struct layout edit")),
			*TargetFile,
			FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM));

		const double TDetect0 = FPlatformTime::Seconds();
		const EAngelscriptSourceReloadResult DetectRes = Engine.ReloadSources(EAngelscriptSourceReloadMode::Compatible);
		const double DetectMs = (FPlatformTime::Seconds() - TDetect0) * 1000.0;
		CHECK(DetectRes == EAngelscriptSourceReloadResult::RequiresStructuralReload);
		Metrics.Add({ TEXT("IncrementalReload_LayoutDetect"), TEXT("HotReload"), ModuleCount, TotalFunctions, DetectMs, OutVal, TEXT("1/64 module layout break detected") });
	}

	// 4. ModuleCache partial invalidation after struct layout edit (1/64 modified, 63/64 cache hit)
	{
		FAngelscriptEngine Engine(MakeVMConfig(), FAngelscriptEngineDependencies{});
		const double T0 = FPlatformTime::Seconds();
		Engine.Start(MakeRequest(TEXT("CachePartialInvalidation"), true));
		const double PartialMs = (FPlatformTime::Seconds() - T0) * 1000.0;
		ON_SCOPE_EXIT { Engine.Stop(); };

		INFO(TCHAR_TO_UTF8(*Engine.GetDiagnostic()));
		REQUIRE(Engine.IsReady());

		int32 OutVal = 0;
		FString ExecErr;
		REQUIRE(ExecuteInt32Entry(Engine, "CompilePerfMod_00", "ModuleEntry_0", Seed, OutVal, ExecErr));
		const int32 ExpectedAfterLayout = ComputeExpectedEntry(TargetModuleIdx, FunctionsPerModule, 25, true, Seed);
		REQUIRE(OutVal == ExpectedAfterLayout);
		Metrics.Add({ TEXT("ModuleCache_PartialInvalidation"), TEXT("ModuleCache"), ModuleCount, TotalFunctions, PartialMs, OutVal, TEXT("1/64 struct layout edit, 63/64 reused") });
	}

	FString JsonPath;
	FString CsvPath;
	CHECK(WriteCompilePerfReports(Metrics, JsonPath, CsvPath));

	std::printf("\n================================================================================\n");
	std::printf(" AngelScript Compile & ModuleCache Incremental Reload Performance (%d modules, %d functions)\n", ModuleCount, TotalFunctions);
	std::printf("================================================================================\n");
	std::printf("%-34s %-14s %10s  %s\n", "Metric", "Scenario", "ElapsedMs", "Detail");
	std::printf("---------------------------------- -------------- ----------  ------------------------------\n");
	for (const FCompilePerfMetric& M : Metrics)
	{
		std::printf("%-34s %-14s %10.3f  %s\n",
			TCHAR_TO_UTF8(*M.Name),
			TCHAR_TO_UTF8(*M.Scenario),
			M.ElapsedMs,
			TCHAR_TO_UTF8(*M.Detail));
	}
	std::printf("================================================================================\n");
	std::printf("JSON report: %s\n", TCHAR_TO_UTF8(*JsonPath));
	std::printf("CSV  report: %s\n", TCHAR_TO_UTF8(*CsvPath));
	std::printf("================================================================================\n");
	std::fflush(stdout);
}
