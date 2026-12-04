#pragma once

#include "CoreMinimal.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Policies/PrettyJsonPrintPolicy.h"
#include "Serialization/JsonWriter.h"

namespace AngelscriptJITReportWriter
{
	struct FCoverageReportData
	{
		FString BackendId;
		FString CorpusProfile;
		int32 TotalFunctions = 0;
		int32 CompiledFunctions = 0;
		int32 FallbackFunctions = 0;
		int32 FailedFunctions = 0;
		int32 ParityCasesExecuted = 0;
		int32 ParityDispatchedViaJIT = 0;
		int32 ParityMismatches = 0;
		int32 ActiveLeasesAfterShutdown = 0;
		TMap<FString, int32> FallbackReasonCounts;
	};

	struct FPerfBenchmarkEntry
	{
		FString Name;
		int32 Iterations = 0;
		double VmMs = 0.0;
		double JitMs = 0.0;
		double Speedup = 0.0;
		double CompileTimeMs = 0.0;
		bool bDispatchedViaJIT = false;
	};

	inline bool WriteCoverageReportJson(
		const FString& OutputPath,
		const FCoverageReportData& Data)
	{
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(OutputPath), true);
		FString Json;
		const TSharedRef<TJsonWriter<TCHAR, TPrettyJsonPrintPolicy<TCHAR>>> Writer =
			TJsonWriterFactory<TCHAR, TPrettyJsonPrintPolicy<TCHAR>>::Create(&Json);
		Writer->WriteObjectStart();
		Writer->WriteValue(TEXT("backendId"), Data.BackendId);
		Writer->WriteValue(TEXT("corpusProfile"), Data.CorpusProfile);
		Writer->WriteValue(TEXT("totalFunctions"), Data.TotalFunctions);
		Writer->WriteValue(TEXT("compiledFunctions"), Data.CompiledFunctions);
		Writer->WriteValue(TEXT("fallbackFunctions"), Data.FallbackFunctions);
		Writer->WriteValue(TEXT("failedFunctions"), Data.FailedFunctions);
		const double HitRate = Data.TotalFunctions > 0
			? static_cast<double>(Data.CompiledFunctions) / static_cast<double>(Data.TotalFunctions)
			: 0.0;
		Writer->WriteValue(TEXT("compileHitRate"), HitRate);
		Writer->WriteValue(TEXT("parityCasesExecuted"), Data.ParityCasesExecuted);
		Writer->WriteValue(TEXT("parityDispatchedViaJIT"), Data.ParityDispatchedViaJIT);
		Writer->WriteValue(TEXT("parityMismatches"), Data.ParityMismatches);
		Writer->WriteValue(TEXT("activeLeasesAfterShutdown"), Data.ActiveLeasesAfterShutdown);
		Writer->WriteObjectStart(TEXT("fallbackReasonCounts"));
		TArray<FString> Keys;
		Data.FallbackReasonCounts.GetKeys(Keys);
		Keys.Sort();
		for (const FString& Key : Keys)
		{
			Writer->WriteValue(Key, Data.FallbackReasonCounts[Key]);
		}
		Writer->WriteObjectEnd();
		Writer->WriteObjectEnd();
		if (!Writer->Close())
		{
			return false;
		}
		return FFileHelper::SaveStringToFile(
			Json, *OutputPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	}

	inline bool WritePerfReportJson(
		const FString& OutputPath,
		const FString& BackendId,
		const FString& OptimizationLevel,
		const TArray<FPerfBenchmarkEntry>& Entries)
	{
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(OutputPath), true);
		FString Json;
		const TSharedRef<TJsonWriter<TCHAR, TPrettyJsonPrintPolicy<TCHAR>>> Writer =
			TJsonWriterFactory<TCHAR, TPrettyJsonPrintPolicy<TCHAR>>::Create(&Json);
		Writer->WriteObjectStart();
		Writer->WriteValue(TEXT("backendId"), BackendId);
		Writer->WriteValue(TEXT("optLevel"), OptimizationLevel);
		Writer->WriteArrayStart(TEXT("benchmarks"));
		for (const FPerfBenchmarkEntry& Entry : Entries)
		{
			Writer->WriteObjectStart();
			Writer->WriteValue(TEXT("name"), Entry.Name);
			Writer->WriteValue(TEXT("iterations"), Entry.Iterations);
			Writer->WriteValue(TEXT("vmMs"), Entry.VmMs);
			Writer->WriteValue(TEXT("jitMs"), Entry.JitMs);
			Writer->WriteValue(TEXT("speedup"), Entry.Speedup);
			Writer->WriteValue(TEXT("compileTimeMs"), Entry.CompileTimeMs);
			Writer->WriteValue(TEXT("dispatchedViaJIT"), Entry.bDispatchedViaJIT);
			Writer->WriteObjectEnd();
		}
		Writer->WriteArrayEnd();
		Writer->WriteObjectEnd();
		if (!Writer->Close())
		{
			return false;
		}
		return FFileHelper::SaveStringToFile(
			Json, *OutputPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	}
}
