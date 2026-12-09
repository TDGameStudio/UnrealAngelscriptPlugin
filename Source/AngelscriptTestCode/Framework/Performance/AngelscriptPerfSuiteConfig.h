#pragma once

#include "CoreMinimal.h"
#include "Framework/Catalog/AngelscriptTestCode.h"
#include "HAL/PlatformMisc.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

namespace AngelscriptPerfSuite
{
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

	inline FPerfSuiteConfig LoadPerfSuiteConfig()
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
						const TSharedPtr<FJsonObject>* CaseObj = nullptr;
						if (!Pair.Value.IsValid()
							|| !Pair.Value->TryGetObject(CaseObj)
							|| CaseObj == nullptr
							|| !CaseObj->IsValid())
						{
							continue;
						}
						FPerfCaseOverride Override;
						bool bVal = true;
						if ((*CaseObj)->TryGetBoolField(TEXT("enabled"), bVal))
						{
							Override.bHasEnabled = true;
							Override.bEnabled = bVal;
						}
						int32 IntVal = 0;
						if ((*CaseObj)->TryGetNumberField(TEXT("n"), IntVal) && IntVal > 0)
						{
							Override.bHasLoop = true;
							Override.Loop = IntVal;
						}
						if ((*CaseObj)->TryGetNumberField(TEXT("repeats"), IntVal) && IntVal > 0)
						{
							Override.bHasRepeats = true;
							Override.Repeats = IntVal;
						}
						Config.CaseOverrides.Add(Pair.Key, Override);
					}
				}
			}
		}

		const FString ScaleEnv = FPlatformMisc::GetEnvironmentVariable(TEXT("AS_PERF_SCALE"));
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

	inline int32 ComputeScaledLoop(const int32 DefaultLoop, const double Scale)
	{
		return FMath::Max(1, FMath::RoundToInt(static_cast<double>(DefaultLoop) * Scale));
	}

	inline FString ResolvePerfReportDir(const TCHAR* FallbackRelativeDir = TEXT("AgentTemp/perf-compare"))
	{
		const FString EnvDir = FPlatformMisc::GetEnvironmentVariable(TEXT("AS_PERF_REPORT_DIR"));
		if (!EnvDir.IsEmpty())
		{
			return FPaths::ConvertRelativePathToFull(EnvDir);
		}
		return FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / FallbackRelativeDir);
	}

	inline FString GetPerfBuildConfigurationName()
	{
		const FString EnvConfig = FPlatformMisc::GetEnvironmentVariable(TEXT("AS_PERF_CONFIGURATION"));
		if (!EnvConfig.IsEmpty())
		{
			return EnvConfig;
		}
#if UE_BUILD_SHIPPING
		return TEXT("Shipping");
#elif UE_BUILD_TEST
		return TEXT("Test");
#elif UE_BUILD_DEBUG
		return TEXT("Debug");
#else
		return TEXT("Development");
#endif
	}

	inline FString GetPerfGitSha()
	{
		const FString EnvSha = FPlatformMisc::GetEnvironmentVariable(TEXT("AS_PERF_GIT_SHA"));
		return EnvSha.IsEmpty() ? TEXT("unknown") : EnvSha;
	}

	inline TSharedRef<FJsonObject> BuildPerfMetadataJsonObject(
		const double Scale,
		const int32 Warmup,
		const FString& ConfigPath)
	{
		TSharedRef<FJsonObject> Meta = MakeShared<FJsonObject>();
		Meta->SetStringField(TEXT("configuration"), GetPerfBuildConfigurationName());
		Meta->SetStringField(TEXT("gitSha"), GetPerfGitSha());
		Meta->SetNumberField(TEXT("scale"), Scale);
		Meta->SetNumberField(TEXT("warmup"), Warmup);
		Meta->SetStringField(TEXT("cpu"), FPlatformMisc::GetCPUBrand());
		Meta->SetStringField(TEXT("timestampUtc"), FDateTime::UtcNow().ToIso8601());
		Meta->SetStringField(TEXT("configPath"), ConfigPath);
		return Meta;
	}

	template <typename TWriter>
	inline void WritePerfMetadataJson(
		const TSharedRef<TWriter>& Writer,
		const double Scale,
		const int32 Warmup,
		const FString& ConfigPath)
	{
		Writer->WriteObjectStart(TEXT("metadata"));
		Writer->WriteValue(TEXT("configuration"), GetPerfBuildConfigurationName());
		Writer->WriteValue(TEXT("gitSha"), GetPerfGitSha());
		Writer->WriteValue(TEXT("scale"), Scale);
		Writer->WriteValue(TEXT("warmup"), Warmup);
		Writer->WriteValue(TEXT("cpu"), FPlatformMisc::GetCPUBrand());
		Writer->WriteValue(TEXT("timestampUtc"), FDateTime::UtcNow().ToIso8601());
		Writer->WriteValue(TEXT("configPath"), ConfigPath);
		Writer->WriteObjectEnd();
	}
}
