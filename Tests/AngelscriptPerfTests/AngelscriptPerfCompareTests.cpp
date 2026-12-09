#include "TestHarness.h"

#include "Core/AngelscriptEngine.h"
#include "Framework/JIT/AngelscriptJITDiffHarness.h"
#include "Framework/JIT/AngelscriptJITTestCatalog.h"
#include "Framework/Performance/AngelscriptPerfBenchTarget.h"
#include "Framework/Performance/AngelscriptPerfSuiteConfig.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "Policies/PrettyJsonPrintPolicy.h"
#include "RuntimeJIT/AngelscriptJITConfiguration.h"
#include "RuntimeJIT/AngelscriptJITDiagnostics.h"
#include "RuntimeJIT/AngelscriptRuntimeJITBackendRegistry.h"
#include "RuntimeJIT/AngelscriptRuntimeJITBindingContext.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

#include "StartAngelscriptHeaders.h"
#include "angelscript.h"
#include "as_scriptfunction.h"
#include "EndAngelscriptHeaders.h"

#include <cstdio>

namespace AngelscriptPerfCompareTests_Private
{
	using EJITArgKind = AngelscriptJITDiffHarness::EJITArgKind;

	struct FPerfCaseOverride
	{
		bool bHasEnabled = false;
		bool bEnabled = true;
		bool bHasLoop = false;
		int32 Loop = 0;
		bool bHasRepeats = false;
		int32 Repeats = 0;
	};

	struct FPerfSuiteConfig
	{
		double Scale = 1.0;
		int32 Warmup = 1;
		FString Filter;
		TSet<FString> AllowedBackends;
		TMap<FString, FPerfCaseOverride> CaseOverrides;
		FString LoadedPath;
	};

	static FPerfSuiteConfig LoadPerfSuiteConfig()
	{
		FPerfSuiteConfig Config;
		FString ConfigPath = FPlatformMisc::GetEnvironmentVariable(TEXT("AS_PERF_CONFIG"));
		if (ConfigPath.IsEmpty())
		{
			ConfigPath = AngelscriptTest::FAngelscriptTestCode::ResolveTestCodeRootDir()
				/ TEXT("Authored/Performance/PerfSuiteConfig.json");
		}

		FString JsonText;
		if (FFileHelper::LoadFileToString(JsonText, *ConfigPath))
		{
			TSharedPtr<FJsonObject> Root;
			TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonText);
			if (FJsonSerializer::Deserialize(Reader, Root) && Root.IsValid())
			{
				Config.LoadedPath = ConfigPath;
				double ParsedScale = 1.0;
				if (Root->TryGetNumberField(TEXT("scale"), ParsedScale) && ParsedScale > 0.0)
				{
					Config.Scale = ParsedScale;
				}
				int32 ParsedWarmup = 1;
				if (Root->TryGetNumberField(TEXT("warmup"), ParsedWarmup) && ParsedWarmup >= 0)
				{
					Config.Warmup = ParsedWarmup;
				}
				FString ParsedFilter;
				if (Root->TryGetStringField(TEXT("filter"), ParsedFilter))
				{
					Config.Filter = ParsedFilter;
				}
				const TArray<TSharedPtr<FJsonValue>>* BackendsArray = nullptr;
				if (Root->TryGetArrayField(TEXT("backends"), BackendsArray) && BackendsArray != nullptr)
				{
					for (const TSharedPtr<FJsonValue>& Val : *BackendsArray)
					{
						FString Id;
						if (Val.IsValid() && Val->TryGetString(Id) && !Id.IsEmpty())
						{
							Config.AllowedBackends.Add(Id);
						}
					}
				}
				const TSharedPtr<FJsonObject>* CasesObj = nullptr;
				if (Root->TryGetObjectField(TEXT("cases"), CasesObj) && CasesObj != nullptr && CasesObj->IsValid())
				{
					for (const TPair<FString, TSharedPtr<FJsonValue>>& Pair : (*CasesObj)->Values)
					{
						const TSharedPtr<FJsonObject>* EntryObj = nullptr;
						if (!Pair.Value.IsValid() || !Pair.Value->TryGetObject(EntryObj) || !EntryObj || !EntryObj->IsValid())
						{
							continue;
						}
						FPerfCaseOverride Ov;
						bool bEn = true;
						if ((*EntryObj)->TryGetBoolField(TEXT("enabled"), bEn))
						{
							Ov.bHasEnabled = true;
							Ov.bEnabled = bEn;
						}
						int32 N = 0;
						if ((*EntryObj)->TryGetNumberField(TEXT("n"), N) && N > 0)
						{
							Ov.bHasLoop = true;
							Ov.Loop = N;
						}
						int32 Rep = 0;
						if ((*EntryObj)->TryGetNumberField(TEXT("repeats"), Rep) && Rep > 0)
						{
							Ov.bHasRepeats = true;
							Ov.Repeats = Rep;
						}
						Config.CaseOverrides.Add(Pair.Key, Ov);
					}
				}
			}
		}

		// Environment variable overrides take precedence over JSON config.
		FString ScaleEnv = FPlatformMisc::GetEnvironmentVariable(TEXT("AS_PERF_SCALE"));
		if (ScaleEnv.IsEmpty())
		{
			ScaleEnv = FPlatformMisc::GetEnvironmentVariable(TEXT("ANGELSCRIPT_PERF_LOOP_SCALE"));
		}
		if (!ScaleEnv.IsEmpty())
		{
			const double Parsed = FCString::Atod(*ScaleEnv);
			if (Parsed > 0.0)
			{
				Config.Scale = Parsed;
			}
		}
		const FString FilterEnv = FPlatformMisc::GetEnvironmentVariable(TEXT("AS_PERF_FILTER"));
		if (!FilterEnv.IsEmpty())
		{
			Config.Filter = FilterEnv;
		}
		return Config;
	}

	struct FPerfCaseSpec
	{
		const TCHAR* Name;
		const TCHAR* Category;
		const char* ModuleName;
		const char* FunctionName;
		EJITArgKind ReturnKind;
		bool bTakesTarget;
		int32 DefaultLoop;
		int32 Repeats;
		asQWORD (*CppRunner)(int32, FAngelscriptPerfTarget&);
	};

	struct FBackendCaseMetrics
	{
		FString BackendId;
		double MedianMs = 0.0;
		double SpeedupVsVM = 0.0;
		double RatioVsCpp = 0.0;
		bool bDispatchedViaJIT = false;
		bool bParityMatched = false;
		asQWORD Checksum = 0;
	};

	struct FPerfCompareRow
	{
		FString Name;
		FString Category;
		int32 Loop = 0;
		int32 Repeats = 0;
		double CppMs = 0.0;
		double VMMs = 0.0;
		asQWORD CppChecksum = 0;
		asQWORD VMChecksum = 0;
		bool bVMParityMatched = false;
		TArray<FBackendCaseMetrics> Backends;
	};

	struct FBackendEngineBundle
	{
		FString BackendId;
		FString DisplayName;
		TUniquePtr<FAngelscriptEngine> Engine;
		double StartupCompileMs = 0.0;
		int32 CompiledFunctions = 0;
		int32 TotalFunctions = 0;
	};

	struct FScriptCallResult
	{
		bool bSucceeded = false;
		bool bDispatchedViaJIT = false;
		asQWORD Value = 0;
		FString Error;
	};

	static asQWORD PackInt32(const int32 Value)
	{
		uint32 Bits = 0;
		FMemory::Memcpy(&Bits, &Value, sizeof(Bits));
		return static_cast<asQWORD>(Bits);
	}

	static asQWORD PackFloat64(const double Value)
	{
		asQWORD Bits = 0;
		FMemory::Memcpy(&Bits, &Value, sizeof(Bits));
		return Bits;
	}

	static double ComputeMedian(TArray<double>& Samples)
	{
		if (Samples.IsEmpty())
		{
			return 0.0;
		}
		Samples.Sort();
		const int32 Mid = Samples.Num() / 2;
		if ((Samples.Num() & 1) == 0)
		{
			return 0.5 * (Samples[Mid - 1] + Samples[Mid]);
		}
		return Samples[Mid];
	}

	static FAngelscriptEngineConfig MakeEngineConfig(
		const EAngelscriptJITExecutionMode Mode,
		const FAngelscriptRuntimeJITBackendId* BackendId)
	{
		FAngelscriptEngineConfig Config;
		Config.bIgnoreProcessCommandLineForJIT = true;
		Config.JITExecutionModeOverride = Mode;
		Config.RuntimeJITCompilePolicyOverride = EAngelscriptRuntimeJITCompilePolicy::EagerSync;
		if (BackendId != nullptr && BackendId->IsValid())
		{
			Config.RuntimeJITBackendOverride = *BackendId;
		}
		return Config;
	}

	static FAngelscriptEngineStartupRequest MakePerfCatalogRequest(const FString& PackageName)
	{
		FAngelscriptEngineStartupRequest Request{ true, true };
		Request.ScriptPackageName = PackageName;
		Request.bEnableModuleCache = false;
		TArray<FString> CaseIds;
		FString Error;
		const bool bLoaded = AngelscriptJITTestCatalog::BuildPerformanceInMemorySources(
			Request.InMemorySources,
			CaseIds,
			Error);
		INFO(TCHAR_TO_UTF8(*Error));
		REQUIRE(bLoaded);
		return Request;
	}

	static FScriptCallResult ExecutePerfScriptOnce(
		asIScriptContext* Context,
		asIScriptFunction* Function,
		const EJITArgKind ReturnKind,
		const int32 Loop,
		const bool bTakesTarget,
		FAngelscriptPerfTarget& Target)
	{
		FScriptCallResult Out;
		if (Context == nullptr || Function == nullptr)
		{
			Out.Error = TEXT("Null context or function");
			return Out;
		}

		const asSJITFunctionBinding Binding = Function->GetJITBinding();
		const FAngelscriptRuntimeJITBindingContext* const RuntimeCtx =
			FAngelscriptRuntimeJITBindingContext::FromBindingUserData(Binding.UserData);
		const uint64 ExecCountBefore = RuntimeCtx != nullptr ? RuntimeCtx->GetExecutionCount() : 0;

		if (Context->Prepare(Function) < 0)
		{
			Out.Error = TEXT("Context Prepare failed");
			return Out;
		}

		Context->SetArgDWord(0, static_cast<asDWORD>(Loop));
		if (bTakesTarget)
		{
			Context->SetArgAddress(1, &Target);
		}

		const int ExecRes = Context->Execute();
		if (RuntimeCtx != nullptr)
		{
			Out.bDispatchedViaJIT = RuntimeCtx->GetExecutionCount() > ExecCountBefore;
		}
		if (ExecRes != asEXECUTION_FINISHED)
		{
			if (ExecRes == asEXECUTION_EXCEPTION)
			{
				const char* ExStr = Context->GetExceptionString();
				Out.Error = FString::Printf(
					TEXT("Script exception: %s"),
					ExStr != nullptr ? ANSI_TO_TCHAR(ExStr) : TEXT("<unknown>"));
			}
			else
			{
				Out.Error = FString::Printf(TEXT("Execute returned %d"), ExecRes);
			}
			Context->Unprepare();
			return Out;
		}

		Out.bSucceeded = true;
		if (ReturnKind == EJITArgKind::Float64)
		{
			Out.Value = PackFloat64(Context->GetReturnDouble());
		}
		else
		{
			Out.Value = static_cast<asQWORD>(Context->GetReturnDWord());
		}
		Context->Unprepare();
		return Out;
	}

	static bool MeasureScriptBenchmark(
		FAngelscriptEngine& Engine,
		const FPerfCaseSpec& Spec,
		const int32 EffectiveLoop,
		double& OutMedianMs,
		asQWORD& OutChecksum,
		bool& bOutDispatchedViaJIT,
		FString& OutError)
	{
		FAngelscriptEngineScope EngineScope(Engine);
		asIScriptFunction* const Function = AngelscriptJITDiffHarness::FindFunction(
			Engine,
			Spec.ModuleName,
			Spec.FunctionName);
		if (Function == nullptr)
		{
			OutError = FString::Printf(
				TEXT("Missing script function %s::%s"),
				ANSI_TO_TCHAR(Spec.ModuleName),
				ANSI_TO_TCHAR(Spec.FunctionName));
			return false;
		}

		asIScriptEngine* const RawEngine = Engine.GetScriptEngine();
		asIScriptContext* const Context = RawEngine != nullptr ? RawEngine->CreateContext() : nullptr;
		if (Context == nullptr)
		{
			OutError = TEXT("CreateContext failed");
			return false;
		}
		ON_SCOPE_EXIT
		{
			Context->Release();
		};

		FAngelscriptPerfTarget Target;

		// Warmup pass validates execution, captures checksum, and verifies Runtime JIT dispatch
		const FScriptCallResult Warmup = ExecutePerfScriptOnce(
			Context,
			Function,
			Spec.ReturnKind,
			EffectiveLoop,
			Spec.bTakesTarget,
			Target);
		if (!Warmup.bSucceeded)
		{
			OutError = Warmup.Error;
			return false;
		}
		OutChecksum = Warmup.Value;
		bOutDispatchedViaJIT = Warmup.bDispatchedViaJIT;

		TArray<double> Samples;
		Samples.Reserve(Spec.Repeats);
		for (int32 RunIdx = 0; RunIdx < Spec.Repeats; ++RunIdx)
		{
			const double StartSec = FPlatformTime::Seconds();
			const FScriptCallResult RunRes = ExecutePerfScriptOnce(
				Context,
				Function,
				Spec.ReturnKind,
				EffectiveLoop,
				Spec.bTakesTarget,
				Target);
			const double ElapsedMs = (FPlatformTime::Seconds() - StartSec) * 1000.0;
			if (!RunRes.bSucceeded)
			{
				OutError = RunRes.Error;
				return false;
			}
			Samples.Add(ElapsedMs);
		}

		OutMedianMs = ComputeMedian(Samples);
		return true;
	}

	static void MeasureCppBenchmark(
		const FPerfCaseSpec& Spec,
		const int32 EffectiveLoop,
		double& OutMedianMs,
		asQWORD& OutChecksum)
	{
		FAngelscriptPerfTarget Target;

		// Warmup call captures reference checksum
		volatile asQWORD Sink = Spec.CppRunner(EffectiveLoop, Target);
		OutChecksum = Sink;

		TArray<double> Samples;
		Samples.Reserve(Spec.Repeats);
		for (int32 RunIdx = 0; RunIdx < Spec.Repeats; ++RunIdx)
		{
			const double StartSec = FPlatformTime::Seconds();
			Sink = Spec.CppRunner(EffectiveLoop, Target);
			const double ElapsedMs = (FPlatformTime::Seconds() - StartSec) * 1000.0;
			Samples.Add(ElapsedMs);
		}
		OutMedianMs = ComputeMedian(Samples);
	}

	static FString ResolveReportDir()
	{
		return AngelscriptPerfSuite::ResolvePerfReportDir(TEXT("AgentTemp/perf-compare"));
	}

	static FString SanitizeColumnPrefix(const FString& BackendId)
	{
		FString Out;
		Out.Reserve(BackendId.Len());
		for (const TCHAR Ch : BackendId)
		{
			if (FChar::IsAlnum(Ch))
			{
				Out.AppendChar(Ch);
			}
			else
			{
				Out.AppendChar(TEXT('_'));
			}
		}
		return Out;
	}

	static bool WritePerfCompareCsv(
		const FString& OutputPath,
		const TArray<FString>& BackendIds,
		const TArray<FPerfCompareRow>& Rows)
	{
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(OutputPath), true);

		FString Csv;
		Csv.Reserve(16384);
		Csv += TEXT("Name,Category,Loop,CppMs,VMMs");
		for (const FString& BackendId : BackendIds)
		{
			const FString Col = SanitizeColumnPrefix(BackendId);
			Csv += FString::Printf(TEXT(",%sMs,%sVsVM,%sVsCpp,%sJIT"), *Col, *Col, *Col, *Col);
		}
		Csv += TEXT("\n");

		for (const FPerfCompareRow& Row : Rows)
		{
			Csv += FString::Printf(
				TEXT("%s,%s,%d,%.6f,%.6f"),
				*Row.Name,
				*Row.Category,
				Row.Loop,
				Row.CppMs,
				Row.VMMs);
			for (const FBackendCaseMetrics& Metrics : Row.Backends)
			{
				Csv += FString::Printf(
					TEXT(",%.6f,%.4f,%.4f,%d"),
					Metrics.MedianMs,
					Metrics.SpeedupVsVM,
					Metrics.RatioVsCpp,
					Metrics.bDispatchedViaJIT ? 1 : 0);
			}
			Csv += TEXT("\n");
		}

		return FFileHelper::SaveStringToFile(
			Csv,
			*OutputPath,
			FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	}

	static bool WritePerfCompareJson(
		const FString& OutputPath,
		const FPerfSuiteConfig& SuiteConfig,
		const TArray<FBackendEngineBundle>& Backends,
		const TArray<FPerfCompareRow>& Rows)
	{
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(OutputPath), true);

		FString Json;
		const TSharedRef<TJsonWriter<TCHAR, TPrettyJsonPrintPolicy<TCHAR>>> Writer =
			TJsonWriterFactory<TCHAR, TPrettyJsonPrintPolicy<TCHAR>>::Create(&Json);

		Writer->WriteObjectStart();
		AngelscriptPerfSuite::WritePerfMetadataJson(
			Writer,
			SuiteConfig.Scale,
			SuiteConfig.Warmup,
			SuiteConfig.LoadedPath);

		Writer->WriteArrayStart(TEXT("backends"));
		for (const FBackendEngineBundle& Bundle : Backends)
		{
			Writer->WriteObjectStart();
			Writer->WriteValue(TEXT("backendId"), Bundle.BackendId);
			Writer->WriteValue(TEXT("displayName"), Bundle.DisplayName);
			Writer->WriteValue(TEXT("startupCompileMs"), Bundle.StartupCompileMs);
			Writer->WriteValue(TEXT("compiledFunctions"), Bundle.CompiledFunctions);
			Writer->WriteValue(TEXT("totalFunctions"), Bundle.TotalFunctions);
			Writer->WriteObjectEnd();
		}
		Writer->WriteArrayEnd();

		Writer->WriteArrayStart(TEXT("benchmarks"));
		for (const FPerfCompareRow& Row : Rows)
		{
			Writer->WriteObjectStart();
			Writer->WriteValue(TEXT("name"), Row.Name);
			Writer->WriteValue(TEXT("category"), Row.Category);
			Writer->WriteValue(TEXT("loop"), Row.Loop);
			Writer->WriteValue(TEXT("repeats"), Row.Repeats);
			Writer->WriteValue(TEXT("cppMs"), Row.CppMs);
			Writer->WriteValue(TEXT("vmMs"), Row.VMMs);
			Writer->WriteValue(TEXT("vmParityMatched"), Row.bVMParityMatched);
			Writer->WriteArrayStart(TEXT("backends"));
			for (const FBackendCaseMetrics& Metrics : Row.Backends)
			{
				Writer->WriteObjectStart();
				Writer->WriteValue(TEXT("backendId"), Metrics.BackendId);
				Writer->WriteValue(TEXT("backendMs"), Metrics.MedianMs);
				Writer->WriteValue(TEXT("speedupVsVM"), Metrics.SpeedupVsVM);
				Writer->WriteValue(TEXT("ratioVsCpp"), Metrics.RatioVsCpp);
				Writer->WriteValue(TEXT("dispatchedViaJIT"), Metrics.bDispatchedViaJIT);
				Writer->WriteValue(TEXT("parityMatched"), Metrics.bParityMatched);
				Writer->WriteObjectEnd();
			}
			Writer->WriteArrayEnd();
			Writer->WriteObjectEnd();
		}
		Writer->WriteArrayEnd();

		Writer->WriteObjectEnd();
		if (!Writer->Close())
		{
			return false;
		}
		return FFileHelper::SaveStringToFile(
			Json,
			*OutputPath,
			FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	}

	static void PrintSummaryTable(
		const TArray<FString>& BackendIds,
		const TArray<FPerfCompareRow>& Rows,
		const FString& JsonPath,
		const FString& CsvPath)
	{
		std::printf("\n================================================================================\n");
		std::printf(" AngelScript Performance Comparison (median ms; VsVM higher=faster, VsCpp lower=closer to C++)\n");
		std::printf("================================================================================\n");
		std::printf("%-26s %-16s %7s %9s %9s", "Benchmark", "Category", "Loop", "C++ (ms)", "VM (ms)");
		for (const FString& BackendId : BackendIds)
		{
			const FTCHARToUTF8 IdUtf8(*BackendId);
			std::printf(" | %15s %7s %7s %3s", IdUtf8.Get(), "VsVM", "VsCpp", "JIT");
		}
		std::printf("\n");

		std::printf("-------------------------- ---------------- ------- --------- ---------");
		for (int32 i = 0; i < BackendIds.Num(); ++i)
		{
			std::printf("-+------------------------------------");
		}
		std::printf("\n");

		for (const FPerfCompareRow& Row : Rows)
		{
			const FTCHARToUTF8 NameUtf8(*Row.Name);
			const FTCHARToUTF8 CatUtf8(*Row.Category);
			std::printf(
				"%-26s %-16s %7d %9.4f %9.4f",
				NameUtf8.Get(),
				CatUtf8.Get(),
				Row.Loop,
				Row.CppMs,
				Row.VMMs);
			for (const FBackendCaseMetrics& Metrics : Row.Backends)
			{
				std::printf(
					" | %12.4f ms %6.2fx %6.2fx %3s",
					Metrics.MedianMs,
					Metrics.SpeedupVsVM,
					Metrics.RatioVsCpp,
					Metrics.bDispatchedViaJIT ? "YES" : "VM");
			}
			std::printf("\n");
		}

		std::printf("================================================================================\n");
		std::printf("JSON report: %s\n", TCHAR_TO_UTF8(*JsonPath));
		std::printf("CSV  report: %s\n", TCHAR_TO_UTF8(*CsvPath));
		std::printf("================================================================================\n");
		std::fflush(stdout);
	}

	static TArray<FPerfCaseSpec> BuildBenchmarkSpecs()
	{
		using namespace AngelscriptPerfBench;
		TArray<FPerfCaseSpec> Specs;

		// 1. Core compute & container benchmarks (merged from JITPerf into Performance)
		Specs.Add({ TEXT("ScalarLoop"), TEXT("CoreCompute"), "Perf_ScalarLoop", "Perf_ScalarLoop", EJITArgKind::Int32, false, 50000, 15,
			[](int32 N, FAngelscriptPerfTarget&) { return PackInt32(Cpp_Perf_ScalarLoop(N)); } });
		Specs.Add({ TEXT("RecursionCall"), TEXT("CoreCompute"), "Perf_RecursionCall", "Perf_Fib", EJITArgKind::Int32, false, 26, 5,
			[](int32 N, FAngelscriptPerfTarget&) { return PackInt32(Cpp_Perf_Fib(N)); } });
		Specs.Add({ TEXT("UnrealMath"), TEXT("CoreCompute"), "Perf_UnrealMath", "Perf_VectorMath", EJITArgKind::Float64, false, 10000, 9,
			[](int32 N, FAngelscriptPerfTarget&) { return PackFloat64(Cpp_Perf_VectorMath(N)); } });
		Specs.Add({ TEXT("Containers"), TEXT("CoreCompute"), "Perf_Containers", "Perf_ArrayAndMap", EJITArgKind::Int32, false, 2000, 9,
			[](int32 N, FAngelscriptPerfTarget&) { return PackInt32(Cpp_Perf_ArrayAndMap(N)); } });
		Specs.Add({ TEXT("StringOps"), TEXT("CoreCompute"), "Perf_StringOps", "Perf_StringOps", EJITArgKind::Int32, false, 5000, 7,
			[](int32 N, FAngelscriptPerfTarget&) { return PackInt32(Cpp_Perf_StringOps(N)); } });

		// 2. ScriptSelfCalls (5 benchmarks)
		Specs.Add({ TEXT("EmptyCall"), TEXT("ScriptSelfCalls"), "Perf_ScriptSelfCalls", "Perf_EmptyCall", EJITArgKind::Int32, false, 50000, 5,
			[](int32 N, FAngelscriptPerfTarget&) { return PackInt32(Cpp_Perf_EmptyCall(N)); } });
		Specs.Add({ TEXT("AddCall"), TEXT("ScriptSelfCalls"), "Perf_ScriptSelfCalls", "Perf_AddCall", EJITArgKind::Int32, false, 50000, 5,
			[](int32 N, FAngelscriptPerfTarget&) { return PackInt32(Cpp_Perf_AddCall(N)); } });
		Specs.Add({ TEXT("SubCall"), TEXT("ScriptSelfCalls"), "Perf_ScriptSelfCalls", "Perf_SubCall", EJITArgKind::Int32, false, 50000, 5,
			[](int32 N, FAngelscriptPerfTarget&) { return PackInt32(Cpp_Perf_SubCall(N)); } });
		Specs.Add({ TEXT("MulCall"), TEXT("ScriptSelfCalls"), "Perf_ScriptSelfCalls", "Perf_MulCall", EJITArgKind::Int32, false, 50000, 5,
			[](int32 N, FAngelscriptPerfTarget&) { return PackInt32(Cpp_Perf_MulCall(N)); } });
		Specs.Add({ TEXT("DivCall"), TEXT("ScriptSelfCalls"), "Perf_ScriptSelfCalls", "Perf_DivCall", EJITArgKind::Int32, false, 50000, 5,
			[](int32 N, FAngelscriptPerfTarget&) { return PackInt32(Cpp_Perf_DivCall(N)); } });

		// 3. CppPropertyAccess (38 benchmarks: 19 paired Set/Get types)
		Specs.Add({ TEXT("SetCppBool"), TEXT("CppProperty"), "Perf_CppPropertyAccess", "Perf_SetCppBool", EJITArgKind::Int32, true, 50000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_SetCppBool(N, T)); } });
		Specs.Add({ TEXT("GetCppBool"), TEXT("CppProperty"), "Perf_CppPropertyAccess", "Perf_GetCppBool", EJITArgKind::Int32, true, 50000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_GetCppBool(N, T)); } });
		Specs.Add({ TEXT("SetCppInt8"), TEXT("CppProperty"), "Perf_CppPropertyAccess", "Perf_SetCppInt8", EJITArgKind::Int32, true, 50000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_SetCppInt8(N, T)); } });
		Specs.Add({ TEXT("GetCppInt8"), TEXT("CppProperty"), "Perf_CppPropertyAccess", "Perf_GetCppInt8", EJITArgKind::Int32, true, 50000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_GetCppInt8(N, T)); } });
		Specs.Add({ TEXT("SetCppInt16"), TEXT("CppProperty"), "Perf_CppPropertyAccess", "Perf_SetCppInt16", EJITArgKind::Int32, true, 50000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_SetCppInt16(N, T)); } });
		Specs.Add({ TEXT("GetCppInt16"), TEXT("CppProperty"), "Perf_CppPropertyAccess", "Perf_GetCppInt16", EJITArgKind::Int32, true, 50000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_GetCppInt16(N, T)); } });
		Specs.Add({ TEXT("SetCppInt32"), TEXT("CppProperty"), "Perf_CppPropertyAccess", "Perf_SetCppInt32", EJITArgKind::Int32, true, 50000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_SetCppInt32(N, T)); } });
		Specs.Add({ TEXT("GetCppInt32"), TEXT("CppProperty"), "Perf_CppPropertyAccess", "Perf_GetCppInt32", EJITArgKind::Int32, true, 50000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_GetCppInt32(N, T)); } });
		Specs.Add({ TEXT("SetCppInt64"), TEXT("CppProperty"), "Perf_CppPropertyAccess", "Perf_SetCppInt64", EJITArgKind::Int32, true, 50000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_SetCppInt64(N, T)); } });
		Specs.Add({ TEXT("GetCppInt64"), TEXT("CppProperty"), "Perf_CppPropertyAccess", "Perf_GetCppInt64", EJITArgKind::Int32, true, 50000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_GetCppInt64(N, T)); } });
		Specs.Add({ TEXT("SetCppUInt8"), TEXT("CppProperty"), "Perf_CppPropertyAccess", "Perf_SetCppUInt8", EJITArgKind::Int32, true, 50000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_SetCppUInt8(N, T)); } });
		Specs.Add({ TEXT("GetCppUInt8"), TEXT("CppProperty"), "Perf_CppPropertyAccess", "Perf_GetCppUInt8", EJITArgKind::Int32, true, 50000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_GetCppUInt8(N, T)); } });
		Specs.Add({ TEXT("SetCppUInt16"), TEXT("CppProperty"), "Perf_CppPropertyAccess", "Perf_SetCppUInt16", EJITArgKind::Int32, true, 50000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_SetCppUInt16(N, T)); } });
		Specs.Add({ TEXT("GetCppUInt16"), TEXT("CppProperty"), "Perf_CppPropertyAccess", "Perf_GetCppUInt16", EJITArgKind::Int32, true, 50000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_GetCppUInt16(N, T)); } });
		Specs.Add({ TEXT("SetCppUInt32"), TEXT("CppProperty"), "Perf_CppPropertyAccess", "Perf_SetCppUInt32", EJITArgKind::Int32, true, 50000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_SetCppUInt32(N, T)); } });
		Specs.Add({ TEXT("GetCppUInt32"), TEXT("CppProperty"), "Perf_CppPropertyAccess", "Perf_GetCppUInt32", EJITArgKind::Int32, true, 50000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_GetCppUInt32(N, T)); } });
		Specs.Add({ TEXT("SetCppUInt64"), TEXT("CppProperty"), "Perf_CppPropertyAccess", "Perf_SetCppUInt64", EJITArgKind::Int32, true, 50000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_SetCppUInt64(N, T)); } });
		Specs.Add({ TEXT("GetCppUInt64"), TEXT("CppProperty"), "Perf_CppPropertyAccess", "Perf_GetCppUInt64", EJITArgKind::Int32, true, 50000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_GetCppUInt64(N, T)); } });
		Specs.Add({ TEXT("SetCppFloat32"), TEXT("CppProperty"), "Perf_CppPropertyAccess", "Perf_SetCppFloat32", EJITArgKind::Int32, true, 50000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_SetCppFloat32(N, T)); } });
		Specs.Add({ TEXT("GetCppFloat32"), TEXT("CppProperty"), "Perf_CppPropertyAccess", "Perf_GetCppFloat32", EJITArgKind::Int32, true, 50000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_GetCppFloat32(N, T)); } });
		Specs.Add({ TEXT("SetCppFloat64"), TEXT("CppProperty"), "Perf_CppPropertyAccess", "Perf_SetCppFloat64", EJITArgKind::Int32, true, 50000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_SetCppFloat64(N, T)); } });
		Specs.Add({ TEXT("GetCppFloat64"), TEXT("CppProperty"), "Perf_CppPropertyAccess", "Perf_GetCppFloat64", EJITArgKind::Int32, true, 50000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_GetCppFloat64(N, T)); } });
		Specs.Add({ TEXT("SetCppName"), TEXT("CppProperty"), "Perf_CppPropertyAccess", "Perf_SetCppName", EJITArgKind::Int32, true, 50000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_SetCppName(N, T)); } });
		Specs.Add({ TEXT("GetCppName"), TEXT("CppProperty"), "Perf_CppPropertyAccess", "Perf_GetCppName", EJITArgKind::Int32, true, 50000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_GetCppName(N, T)); } });
		Specs.Add({ TEXT("SetCppString"), TEXT("CppProperty"), "Perf_CppPropertyAccess", "Perf_SetCppString", EJITArgKind::Int32, true, 10000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_SetCppString(N, T)); } });
		Specs.Add({ TEXT("GetCppString"), TEXT("CppProperty"), "Perf_CppPropertyAccess", "Perf_GetCppString", EJITArgKind::Int32, true, 10000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_GetCppString(N, T)); } });
		Specs.Add({ TEXT("SetCppVector"), TEXT("CppProperty"), "Perf_CppPropertyAccess", "Perf_SetCppVector", EJITArgKind::Int32, true, 50000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_SetCppVector(N, T)); } });
		Specs.Add({ TEXT("GetCppVector"), TEXT("CppProperty"), "Perf_CppPropertyAccess", "Perf_GetCppVector", EJITArgKind::Int32, true, 50000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_GetCppVector(N, T)); } });
		Specs.Add({ TEXT("SetCppArray"), TEXT("CppProperty"), "Perf_CppPropertyAccess", "Perf_SetCppArray", EJITArgKind::Int32, true, 10000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_SetCppArray(N, T)); } });
		Specs.Add({ TEXT("GetCppArray"), TEXT("CppProperty"), "Perf_CppPropertyAccess", "Perf_GetCppArray", EJITArgKind::Int32, true, 10000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_GetCppArray(N, T)); } });
		Specs.Add({ TEXT("SetCppArrayElement"), TEXT("CppProperty"), "Perf_CppPropertyAccess", "Perf_SetCppArrayElement", EJITArgKind::Int32, true, 50000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_SetCppArrayElement(N, T)); } });
		Specs.Add({ TEXT("GetCppArrayElement"), TEXT("CppProperty"), "Perf_CppPropertyAccess", "Perf_GetCppArrayElement", EJITArgKind::Int32, true, 50000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_GetCppArrayElement(N, T)); } });
		Specs.Add({ TEXT("SetCppMap"), TEXT("CppProperty"), "Perf_CppPropertyAccess", "Perf_SetCppMap", EJITArgKind::Int32, true, 10000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_SetCppMap(N, T)); } });
		Specs.Add({ TEXT("GetCppMap"), TEXT("CppProperty"), "Perf_CppPropertyAccess", "Perf_GetCppMap", EJITArgKind::Int32, true, 10000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_GetCppMap(N, T)); } });
		Specs.Add({ TEXT("SetCppMapElement"), TEXT("CppProperty"), "Perf_CppPropertyAccess", "Perf_SetCppMapElement", EJITArgKind::Int32, true, 50000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_SetCppMapElement(N, T)); } });
		Specs.Add({ TEXT("GetCppMapElement"), TEXT("CppProperty"), "Perf_CppPropertyAccess", "Perf_GetCppMapElement", EJITArgKind::Int32, true, 50000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_GetCppMapElement(N, T)); } });
		Specs.Add({ TEXT("SetCppSet"), TEXT("CppProperty"), "Perf_CppPropertyAccess", "Perf_SetCppSet", EJITArgKind::Int32, true, 10000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_SetCppSet(N, T)); } });
		Specs.Add({ TEXT("GetCppSet"), TEXT("CppProperty"), "Perf_CppPropertyAccess", "Perf_GetCppSet", EJITArgKind::Int32, true, 10000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_GetCppSet(N, T)); } });
		Specs.Add({ TEXT("SetCppText"), TEXT("CppProperty"), "Perf_CppPropertyAccess", "Perf_SetCppText", EJITArgKind::Int32, true, 10000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_SetCppText(N, T)); } });
		Specs.Add({ TEXT("GetCppText"), TEXT("CppProperty"), "Perf_CppPropertyAccess", "Perf_GetCppText", EJITArgKind::Int32, true, 10000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_GetCppText(N, T)); } });
		Specs.Add({ TEXT("SetCppEnum"), TEXT("CppProperty"), "Perf_CppPropertyAccess", "Perf_SetCppEnum", EJITArgKind::Int32, true, 50000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_SetCppEnum(N, T)); } });
		Specs.Add({ TEXT("GetCppEnum"), TEXT("CppProperty"), "Perf_CppPropertyAccess", "Perf_GetCppEnum", EJITArgKind::Int32, true, 50000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_GetCppEnum(N, T)); } });
		Specs.Add({ TEXT("SetCppEnumClass"), TEXT("CppProperty"), "Perf_CppPropertyAccess", "Perf_SetCppEnumClass", EJITArgKind::Int32, true, 50000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_SetCppEnumClass(N, T)); } });
		Specs.Add({ TEXT("GetCppEnumClass"), TEXT("CppProperty"), "Perf_CppPropertyAccess", "Perf_GetCppEnumClass", EJITArgKind::Int32, true, 50000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_GetCppEnumClass(N, T)); } });
		Specs.Add({ TEXT("SetCppObject"), TEXT("CppProperty"), "Perf_CppPropertyAccess", "Perf_SetCppObject", EJITArgKind::Int32, true, 50000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_SetCppObject(N, T)); } });
		Specs.Add({ TEXT("GetCppObject"), TEXT("CppProperty"), "Perf_CppPropertyAccess", "Perf_GetCppObject", EJITArgKind::Int32, true, 50000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_GetCppObject(N, T)); } });
		Specs.Add({ TEXT("SetCppClass"), TEXT("CppProperty"), "Perf_CppPropertyAccess", "Perf_SetCppClass", EJITArgKind::Int32, true, 50000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_SetCppClass(N, T)); } });
		Specs.Add({ TEXT("GetCppClass"), TEXT("CppProperty"), "Perf_CppPropertyAccess", "Perf_GetCppClass", EJITArgKind::Int32, true, 50000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_GetCppClass(N, T)); } });
		Specs.Add({ TEXT("SetCppSubclass"), TEXT("CppProperty"), "Perf_CppPropertyAccess", "Perf_SetCppSubclass", EJITArgKind::Int32, true, 50000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_SetCppSubclass(N, T)); } });
		Specs.Add({ TEXT("GetCppSubclass"), TEXT("CppProperty"), "Perf_CppPropertyAccess", "Perf_GetCppSubclass", EJITArgKind::Int32, true, 50000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_GetCppSubclass(N, T)); } });

		// 4. CppFunctionCalls (15 benchmarks)
		Specs.Add({ TEXT("StaticCppCall"), TEXT("CppFunction"), "Perf_CppFunctionCalls", "Perf_StaticCppCall", EJITArgKind::Int32, true, 25000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_StaticCppCall(N, T)); } });
		Specs.Add({ TEXT("MemberCppCall"), TEXT("CppFunction"), "Perf_CppFunctionCalls", "Perf_MemberCppCall", EJITArgKind::Int32, true, 25000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_MemberCppCall(N, T)); } });
		Specs.Add({ TEXT("SetGetInt32Fn"), TEXT("CppFunction"), "Perf_CppFunctionCalls", "Perf_SetGetInt32Fn", EJITArgKind::Int32, true, 25000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_SetGetInt32Fn(N, T)); } });
		Specs.Add({ TEXT("SetGetFloat64Fn"), TEXT("CppFunction"), "Perf_CppFunctionCalls", "Perf_SetGetFloat64Fn", EJITArgKind::Int32, true, 25000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_SetGetFloat64Fn(N, T)); } });
		Specs.Add({ TEXT("SetGetVectorFn"), TEXT("CppFunction"), "Perf_CppFunctionCalls", "Perf_SetGetVectorFn", EJITArgKind::Int32, true, 25000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_SetGetVectorFn(N, T)); } });
		Specs.Add({ TEXT("SetGetNameFn"), TEXT("CppFunction"), "Perf_CppFunctionCalls", "Perf_SetGetNameFn", EJITArgKind::Int32, true, 25000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_SetGetNameFn(N, T)); } });
		Specs.Add({ TEXT("SetGetStringFn"), TEXT("CppFunction"), "Perf_CppFunctionCalls", "Perf_SetGetStringFn", EJITArgKind::Int32, true, 5000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_SetGetStringFn(N, T)); } });
		Specs.Add({ TEXT("SetGetArrayFn"), TEXT("CppFunction"), "Perf_CppFunctionCalls", "Perf_SetGetArrayFn", EJITArgKind::Int32, true, 5000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_SetGetArrayFn(N, T)); } });
		Specs.Add({ TEXT("SetGetMapFn"), TEXT("CppFunction"), "Perf_CppFunctionCalls", "Perf_SetGetMapFn", EJITArgKind::Int32, true, 5000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_SetGetMapFn(N, T)); } });
		Specs.Add({ TEXT("SetGetTextFn"), TEXT("CppFunction"), "Perf_CppFunctionCalls", "Perf_SetGetTextFn", EJITArgKind::Int32, true, 5000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_SetGetTextFn(N, T)); } });
		Specs.Add({ TEXT("SetGetEnumFn"), TEXT("CppFunction"), "Perf_CppFunctionCalls", "Perf_SetGetEnumFn", EJITArgKind::Int32, true, 25000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_SetGetEnumFn(N, T)); } });
		Specs.Add({ TEXT("SetGetObjectFn"), TEXT("CppFunction"), "Perf_CppFunctionCalls", "Perf_SetGetObjectFn", EJITArgKind::Int32, true, 25000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_SetGetObjectFn(N, T)); } });
		Specs.Add({ TEXT("SetGetClassFn"), TEXT("CppFunction"), "Perf_CppFunctionCalls", "Perf_SetGetClassFn", EJITArgKind::Int32, true, 25000, 5,
			[](int32 N, FAngelscriptPerfTarget& T) { return PackInt32(Cpp_Perf_SetGetClassFn(N, T)); } });
		Specs.Add({ TEXT("DelegateBroadcast"), TEXT("CppFunction"), "Perf_CppFunctionCalls", "Perf_DelegateBroadcast", EJITArgKind::Int32, false, 5000, 5,
			[](int32 N, FAngelscriptPerfTarget&) { return PackInt32(Cpp_Perf_DelegateBroadcast(N)); } });
		Specs.Add({ TEXT("UFunctionProcessEvent"), TEXT("CppFunction"), "Perf_CppFunctionCalls", "Perf_UFunctionProcessEvent", EJITArgKind::Int32, false, 5000, 5,
			[](int32 N, FAngelscriptPerfTarget&) { return PackInt32(Cpp_Perf_UFunctionProcessEvent(N)); } });

		// 5. ScriptObjectAndCalls (10 benchmarks: script OOP, globals, virtual/interface, SRET, assign, churn, switch, int64/math)
		Specs.Add({ TEXT("ScriptClassProp"), TEXT("ScriptOOP"), "Perf_ScriptObjectAndCalls", "Perf_ScriptClassProp", EJITArgKind::Int32, false, 50000, 5,
			[](int32 N, FAngelscriptPerfTarget&) { return PackInt32(Cpp_Perf_ScriptClassProp(N)); } });
		Specs.Add({ TEXT("ScriptThisProp"), TEXT("ScriptOOP"), "Perf_ScriptObjectAndCalls", "Perf_ScriptThisProp", EJITArgKind::Int32, false, 50000, 5,
			[](int32 N, FAngelscriptPerfTarget&) { return PackInt32(Cpp_Perf_ScriptThisProp(N)); } });
		Specs.Add({ TEXT("ScriptGlobalVar"), TEXT("ScriptOOP"), "Perf_ScriptObjectAndCalls", "Perf_ScriptGlobalVar", EJITArgKind::Int32, false, 50000, 5,
			[](int32 N, FAngelscriptPerfTarget&) { return PackInt32(Cpp_Perf_ScriptGlobalVar(N)); } });
		Specs.Add({ TEXT("ScriptMethodCall"), TEXT("ScriptOOP"), "Perf_ScriptObjectAndCalls", "Perf_ScriptMethodCall", EJITArgKind::Int32, false, 5000, 5,
			[](int32 N, FAngelscriptPerfTarget&) { return PackInt32(Cpp_Perf_ScriptMethodCall(N)); } });
		Specs.Add({ TEXT("ScriptInterfaceCall"), TEXT("ScriptOOP"), "Perf_ScriptObjectAndCalls", "Perf_ScriptInterfaceCall", EJITArgKind::Int32, false, 5000, 5,
			[](int32 N, FAngelscriptPerfTarget&) { return PackInt32(Cpp_Perf_ScriptInterfaceCall(N)); } });
		Specs.Add({ TEXT("ScriptReturnByValue"), TEXT("ScriptOOP"), "Perf_ScriptObjectAndCalls", "Perf_ScriptReturnByValue", EJITArgKind::Int32, false, 10000, 5,
			[](int32 N, FAngelscriptPerfTarget&) { return PackInt32(Cpp_Perf_ScriptReturnByValue(N)); } });
		Specs.Add({ TEXT("ScriptObjectAssign"), TEXT("ScriptOOP"), "Perf_ScriptObjectAndCalls", "Perf_ScriptObjectAssign", EJITArgKind::Int32, false, 50000, 5,
			[](int32 N, FAngelscriptPerfTarget&) { return PackInt32(Cpp_Perf_ScriptObjectAssign(N)); } });
		Specs.Add({ TEXT("ScriptAllocChurn"), TEXT("ScriptOOP"), "Perf_ScriptObjectAndCalls", "Perf_ScriptAllocChurn", EJITArgKind::Int32, false, 5000, 5,
			[](int32 N, FAngelscriptPerfTarget&) { return PackInt32(Cpp_Perf_ScriptAllocChurn(N)); } });
		Specs.Add({ TEXT("DenseSwitch"), TEXT("ControlFlow"), "Perf_ScriptObjectAndCalls", "Perf_DenseSwitch", EJITArgKind::Int32, false, 50000, 5,
			[](int32 N, FAngelscriptPerfTarget&) { return PackInt32(Cpp_Perf_DenseSwitch(N)); } });
		Specs.Add({ TEXT("Int64AndMath"), TEXT("ControlFlow"), "Perf_ScriptObjectAndCalls", "Perf_Int64AndMath", EJITArgKind::Int32, false, 50000, 5,
			[](int32 N, FAngelscriptPerfTarget&) { return PackInt32(Cpp_Perf_Int64AndMath(N)); } });

		// 6. UnrealGameplayHotspots (5 benchmarks)
		Specs.Add({ TEXT("ArrayForeachAndSort"), TEXT("GameplayHotspots"), "Perf_UnrealGameplayHotspots", "Perf_ArrayForeachAndSort", EJITArgKind::Int32, false, 500, 5,
			[](int32 N, FAngelscriptPerfTarget&) { return PackInt32(Cpp_Perf_ArrayForeachAndSort(N)); } });
		Specs.Add({ TEXT("MapLargeLookup"), TEXT("GameplayHotspots"), "Perf_UnrealGameplayHotspots", "Perf_MapLargeLookup", EJITArgKind::Int32, false, 20000, 5,
			[](int32 N, FAngelscriptPerfTarget&) { return PackInt32(Cpp_Perf_MapLargeLookup(N)); } });
		Specs.Add({ TEXT("TransformQuatChain"), TEXT("GameplayHotspots"), "Perf_UnrealGameplayHotspots", "Perf_TransformQuatChain", EJITArgKind::Int32, false, 20000, 5,
			[](int32 N, FAngelscriptPerfTarget&) { return PackInt32(Cpp_Perf_TransformQuatChain(N)); } });
		Specs.Add({ TEXT("FormatString"), TEXT("GameplayHotspots"), "Perf_UnrealGameplayHotspots", "Perf_FormatString", EJITArgKind::Int32, false, 5000, 5,
			[](int32 N, FAngelscriptPerfTarget&) { return PackInt32(Cpp_Perf_FormatString(N)); } });
		Specs.Add({ TEXT("WeakObjectPtrResolve"), TEXT("GameplayHotspots"), "Perf_UnrealGameplayHotspots", "Perf_WeakObjectPtrResolve", EJITArgKind::Int32, false, 50000, 5,
			[](int32 N, FAngelscriptPerfTarget&) { return PackInt32(Cpp_Perf_WeakObjectPtrResolve(N)); } });

		// 7. Delegates (16 benchmarks: Single-cast, Multicast, Parameter Marshaling & Payload)
		Specs.Add({ TEXT("SingleDelegate_Execute"), TEXT("Delegates"), "Perf_DelegatesSingleCast", "Perf_SingleDelegate_Execute", EJITArgKind::Int32, false, 5000, 5,
			[](int32 N, FAngelscriptPerfTarget&) { return PackInt32(Cpp_Perf_SingleDelegate_Execute(N)); } });
		Specs.Add({ TEXT("SingleDelegate_ExecuteIfBound"), TEXT("Delegates"), "Perf_DelegatesSingleCast", "Perf_SingleDelegate_ExecuteIfBound", EJITArgKind::Int32, false, 5000, 5,
			[](int32 N, FAngelscriptPerfTarget&) { return PackInt32(Cpp_Perf_SingleDelegate_ExecuteIfBound(N)); } });
		Specs.Add({ TEXT("SingleDelegate_UnboundIfBound"), TEXT("Delegates"), "Perf_DelegatesSingleCast", "Perf_SingleDelegate_UnboundIfBound", EJITArgKind::Int32, false, 20000, 5,
			[](int32 N, FAngelscriptPerfTarget&) { return PackInt32(Cpp_Perf_SingleDelegate_UnboundIfBound(N)); } });
		Specs.Add({ TEXT("SingleDelegate_RetVal"), TEXT("Delegates"), "Perf_DelegatesSingleCast", "Perf_SingleDelegate_RetVal", EJITArgKind::Int32, false, 5000, 5,
			[](int32 N, FAngelscriptPerfTarget&) { return PackInt32(Cpp_Perf_SingleDelegate_RetVal(N)); } });
		Specs.Add({ TEXT("SingleDelegate_BindUnbindChurn"), TEXT("Delegates"), "Perf_DelegatesSingleCast", "Perf_SingleDelegate_BindUnbindChurn", EJITArgKind::Int32, false, 5000, 5,
			[](int32 N, FAngelscriptPerfTarget&) { return PackInt32(Cpp_Perf_SingleDelegate_BindUnbindChurn(N)); } });
		Specs.Add({ TEXT("MultiDelegate_Broadcast0"), TEXT("Delegates"), "Perf_DelegatesMulticast", "Perf_MultiDelegate_Broadcast0", EJITArgKind::Int32, false, 20000, 5,
			[](int32 N, FAngelscriptPerfTarget&) { return PackInt32(Cpp_Perf_MultiDelegate_Broadcast0(N)); } });
		Specs.Add({ TEXT("MultiDelegate_Broadcast1"), TEXT("Delegates"), "Perf_DelegatesMulticast", "Perf_MultiDelegate_Broadcast1", EJITArgKind::Int32, false, 5000, 5,
			[](int32 N, FAngelscriptPerfTarget&) { return PackInt32(Cpp_Perf_MultiDelegate_Broadcast1(N)); } });
		Specs.Add({ TEXT("MultiDelegate_Broadcast4"), TEXT("Delegates"), "Perf_DelegatesMulticast", "Perf_MultiDelegate_Broadcast4", EJITArgKind::Int32, false, 5000, 5,
			[](int32 N, FAngelscriptPerfTarget&) { return PackInt32(Cpp_Perf_MultiDelegate_Broadcast4(N)); } });
		Specs.Add({ TEXT("MultiDelegate_Broadcast16"), TEXT("Delegates"), "Perf_DelegatesMulticast", "Perf_MultiDelegate_Broadcast16", EJITArgKind::Int32, false, 1000, 5,
			[](int32 N, FAngelscriptPerfTarget&) { return PackInt32(Cpp_Perf_MultiDelegate_Broadcast16(N)); } });
		Specs.Add({ TEXT("MultiDelegate_AddRemoveChurn"), TEXT("Delegates"), "Perf_DelegatesMulticast", "Perf_MultiDelegate_AddRemoveChurn", EJITArgKind::Int32, false, 5000, 5,
			[](int32 N, FAngelscriptPerfTarget&) { return PackInt32(Cpp_Perf_MultiDelegate_AddRemoveChurn(N)); } });
		Specs.Add({ TEXT("Delegate_Params_NoParam"), TEXT("Delegates"), "Perf_DelegatesMarshalingAndInterop", "Perf_Delegate_Params_NoParam", EJITArgKind::Int32, false, 5000, 5,
			[](int32 N, FAngelscriptPerfTarget&) { return PackInt32(Cpp_Perf_Delegate_Params_NoParam(N)); } });
		Specs.Add({ TEXT("Delegate_Params_MultiPrim"), TEXT("Delegates"), "Perf_DelegatesMarshalingAndInterop", "Perf_Delegate_Params_MultiPrim", EJITArgKind::Int32, false, 5000, 5,
			[](int32 N, FAngelscriptPerfTarget&) { return PackInt32(Cpp_Perf_Delegate_Params_MultiPrim(N)); } });
		Specs.Add({ TEXT("Delegate_Params_String"), TEXT("Delegates"), "Perf_DelegatesMarshalingAndInterop", "Perf_Delegate_Params_String", EJITArgKind::Int32, false, 2000, 5,
			[](int32 N, FAngelscriptPerfTarget&) { return PackInt32(Cpp_Perf_Delegate_Params_String(N)); } });
		Specs.Add({ TEXT("Delegate_Params_Vector"), TEXT("Delegates"), "Perf_DelegatesMarshalingAndInterop", "Perf_Delegate_Params_Vector", EJITArgKind::Int32, false, 5000, 5,
			[](int32 N, FAngelscriptPerfTarget&) { return PackInt32(Cpp_Perf_Delegate_Params_Vector(N)); } });
		Specs.Add({ TEXT("Delegate_Params_StructAndOutRef"), TEXT("Delegates"), "Perf_DelegatesMarshalingAndInterop", "Perf_Delegate_Params_StructAndOutRef", EJITArgKind::Int32, false, 2000, 5,
			[](int32 N, FAngelscriptPerfTarget&) { return PackInt32(Cpp_Perf_Delegate_Params_StructAndOutRef(N)); } });
		Specs.Add({ TEXT("Delegate_WithPayload"), TEXT("Delegates"), "Perf_DelegatesMarshalingAndInterop", "Perf_Delegate_WithPayload", EJITArgKind::Int32, false, 5000, 5,
			[](int32 N, FAngelscriptPerfTarget&) { return PackInt32(Cpp_Perf_Delegate_WithPayload(N)); } });

		return Specs;
	}
}

TEST_CASE("Angelscript.Performance.CppVsVMVsRuntimeJITBackends", "[Performance][Benchmark]")
{
	using namespace AngelscriptPerfCompareTests_Private;
	using namespace AngelscriptJITDiffHarness;

	const FPerfSuiteConfig SuiteConfig = LoadPerfSuiteConfig();

	// Discover all available Runtime JIT backends purely through reflection registry
	const TArray<FAngelscriptRuntimeJITDiscoveredBackend> AllDiscovered =
		FAngelscriptRuntimeJITBackendRegistry::DiscoverAll();
	TArray<FAngelscriptRuntimeJITDiscoveredBackend> AvailableBackends;
	for (const FAngelscriptRuntimeJITDiscoveredBackend& Entry : AllDiscovered)
	{
		if (Entry.bAvailable && Entry.bMetadataValid && Entry.Metadata.BackendId.IsValid())
		{
			if (SuiteConfig.AllowedBackends.IsEmpty()
				|| SuiteConfig.AllowedBackends.Contains(Entry.Metadata.BackendId.ToString()))
			{
				AvailableBackends.Add(Entry);
			}
		}
	}

	// Start VM baseline engine
	TUniquePtr<FAngelscriptEngine> VMEngine = MakeUnique<FAngelscriptEngine>(
		MakeEngineConfig(EAngelscriptJITExecutionMode::VMOnly, nullptr),
		FAngelscriptEngineDependencies{});
	ON_SCOPE_EXIT
	{
		VMEngine->Shutdown();
	};
	VMEngine->Start(MakePerfCatalogRequest(TEXT("/Script/ASPerfCompare_VM")));
	INFO(TCHAR_TO_UTF8(*VMEngine->GetDiagnostic()));
	REQUIRE(VMEngine->IsReady());

	// Start one engine per discovered Runtime JIT backend
	TArray<FBackendEngineBundle> BackendBundles;
	TArray<FString> BackendIds;
	for (const FAngelscriptRuntimeJITDiscoveredBackend& Discovered : AvailableBackends)
	{
		FBackendEngineBundle Bundle;
		Bundle.BackendId = Discovered.Metadata.BackendId.ToString();
		Bundle.DisplayName = Discovered.Metadata.DisplayName;
		Bundle.Engine = MakeUnique<FAngelscriptEngine>(
			MakeEngineConfig(EAngelscriptJITExecutionMode::RuntimeOnly, &Discovered.Metadata.BackendId),
			FAngelscriptEngineDependencies{});

		const FString PackageName = FString::Printf(
			TEXT("/Script/ASPerfCompare_%s"),
			*SanitizeColumnPrefix(Bundle.BackendId));
		const double StartSec = FPlatformTime::Seconds();
		Bundle.Engine->Start(MakePerfCatalogRequest(PackageName));
		Bundle.StartupCompileMs = (FPlatformTime::Seconds() - StartSec) * 1000.0;

		INFO("Backend " << TCHAR_TO_UTF8(*Bundle.BackendId) << " diagnostic: " << TCHAR_TO_UTF8(*Bundle.Engine->GetDiagnostic()));
		REQUIRE(Bundle.Engine->IsReady());

		const FAngelscriptJITDiagnosticSnapshot Diag =
			FAngelscriptJITDiagnostics::CaptureSnapshot(Bundle.Engine.Get());
		Bundle.TotalFunctions = Diag.Functions.Num();
		for (const FAngelscriptJITFunctionDiagnosticRecord& Rec : Diag.Functions)
		{
			if (Rec.ActualTier == EAngelscriptJITExecutionTier::Runtime)
			{
				++Bundle.CompiledFunctions;
			}
		}

		BackendIds.Add(Bundle.BackendId);
		BackendBundles.Add(MoveTemp(Bundle));
	}
	ON_SCOPE_EXIT
	{
		for (FBackendEngineBundle& Bundle : BackendBundles)
		{
			if (Bundle.Engine.IsValid())
			{
				Bundle.Engine->Shutdown();
			}
		}
	};

	const double LoopScale = SuiteConfig.Scale;

	const TArray<FPerfCaseSpec> AllSpecs = BuildBenchmarkSpecs();
	TArray<FPerfCaseSpec> Specs;
	Specs.Reserve(AllSpecs.Num());
	for (FPerfCaseSpec Spec : AllSpecs)
	{
		if (const FPerfCaseOverride* Ov = SuiteConfig.CaseOverrides.Find(FString(Spec.Name)))
		{
			if (Ov->bHasEnabled && !Ov->bEnabled)
			{
				continue;
			}
			if (Ov->bHasLoop)
			{
				Spec.DefaultLoop = Ov->Loop;
			}
			if (Ov->bHasRepeats)
			{
				Spec.Repeats = Ov->Repeats;
			}
		}
		if (!SuiteConfig.Filter.IsEmpty())
		{
			const FString NameStr(Spec.Name);
			const FString CatStr(Spec.Category);
			if (!NameStr.Contains(SuiteConfig.Filter, ESearchCase::IgnoreCase)
				&& !CatStr.Contains(SuiteConfig.Filter, ESearchCase::IgnoreCase))
			{
				continue;
			}
		}
		Specs.Add(Spec);
	}
	REQUIRE(Specs.Num() > 0);

	TArray<FPerfCompareRow> Rows;
	Rows.Reserve(Specs.Num());
	int32 ParityMismatches = 0;

	for (const FPerfCaseSpec& Spec : Specs)
	{
		int32 EffectiveLoop = Spec.DefaultLoop;
		// Do not scale recursive Fibonacci depth multiplicatively
		if (!FString(Spec.Name).Equals(TEXT("RecursionCall"), ESearchCase::IgnoreCase))
		{
			EffectiveLoop = FMath::Max(1, static_cast<int32>(static_cast<double>(Spec.DefaultLoop) * LoopScale));
		}

		FPerfCompareRow Row;
		Row.Name = Spec.Name;
		Row.Category = Spec.Category;
		Row.Loop = EffectiveLoop;
		Row.Repeats = Spec.Repeats;

		// 1. Native C++ reference
		MeasureCppBenchmark(Spec, EffectiveLoop, Row.CppMs, Row.CppChecksum);

		// 2. AngelScript VM
		bool bVMDispatchedViaJIT = false;
		FString VMError;
		const bool bVMOk = MeasureScriptBenchmark(
			*VMEngine,
			Spec,
			EffectiveLoop,
			Row.VMMs,
			Row.VMChecksum,
			bVMDispatchedViaJIT,
			VMError);
		INFO("VM failed on " << TCHAR_TO_UTF8(*Row.Name) << ": " << TCHAR_TO_UTF8(*VMError));
		REQUIRE(bVMOk);
		CHECK(!bVMDispatchedViaJIT);

		Row.bVMParityMatched = ValuesEqual(Spec.ReturnKind, Row.CppChecksum, Row.VMChecksum);
		if (!Row.bVMParityMatched)
		{
			++ParityMismatches;
		}
		{
			INFO("VM parity on " << TCHAR_TO_UTF8(*Row.Name)
				<< ": Cpp=" << static_cast<int32>(Row.CppChecksum) << " (" << Row.CppChecksum << ")"
				<< " VM=" << static_cast<int32>(Row.VMChecksum) << " (" << Row.VMChecksum << ")");
			CHECK(Row.bVMParityMatched);
		}

		// 3. Every discovered available Runtime JIT backend
		for (FBackendEngineBundle& Bundle : BackendBundles)
		{
			FBackendCaseMetrics Metrics;
			Metrics.BackendId = Bundle.BackendId;

			FString BackendError;
			const bool bOk = MeasureScriptBenchmark(
				*Bundle.Engine,
				Spec,
				EffectiveLoop,
				Metrics.MedianMs,
				Metrics.Checksum,
				Metrics.bDispatchedViaJIT,
				BackendError);
			INFO("Backend " << TCHAR_TO_UTF8(*Bundle.BackendId)
				<< " failed on " << TCHAR_TO_UTF8(*Row.Name)
				<< ": " << TCHAR_TO_UTF8(*BackendError));
			REQUIRE(bOk);

			Metrics.bParityMatched = ValuesEqual(Spec.ReturnKind, Row.CppChecksum, Metrics.Checksum);
			if (!Metrics.bParityMatched)
			{
				++ParityMismatches;
			}
			{
				INFO("Backend " << TCHAR_TO_UTF8(*Bundle.BackendId)
					<< " parity on " << TCHAR_TO_UTF8(*Row.Name)
					<< ": Cpp=" << static_cast<int32>(Row.CppChecksum)
					<< " Backend=" << static_cast<int32>(Metrics.Checksum));
				CHECK(Metrics.bParityMatched);
			}

			Metrics.SpeedupVsVM = Metrics.MedianMs > 0.0 ? (Row.VMMs / Metrics.MedianMs) : 0.0;
			Metrics.RatioVsCpp = Row.CppMs > 0.0 ? (Metrics.MedianMs / Row.CppMs) : 0.0;
			Row.Backends.Add(MoveTemp(Metrics));
		}

		Rows.Add(MoveTemp(Row));
	}

	const FString ReportDir = ResolveReportDir();
	const FString JsonPath = ReportDir / TEXT("PerfCompareReport.json");
	const FString CsvPath = ReportDir / TEXT("PerfCompareReport.csv");

	CHECK(WritePerfCompareJson(JsonPath, SuiteConfig, BackendBundles, Rows));
	CHECK(WritePerfCompareCsv(CsvPath, BackendIds, Rows));

	PrintSummaryTable(BackendIds, Rows, JsonPath, CsvPath);

	CHECK(ParityMismatches == 0);
}
