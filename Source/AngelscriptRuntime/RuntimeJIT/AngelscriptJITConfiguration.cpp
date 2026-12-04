#include "RuntimeJIT/AngelscriptJITConfiguration.h"

#include "Core/AngelscriptEngine.h"
#include "Core/AngelscriptSettings.h"
#include "HAL/IConsoleManager.h"
#include "Logging/LogMacros.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "RuntimeJIT/AngelscriptRuntimeJITBackendRegistry.h"

#include <atomic>

namespace AngelscriptJITConfiguration_Private
{
	static std::atomic<uint64> GCVarChangeGeneration{ 1 };
	static FSimpleMulticastDelegate GCVarChangeDelegate;

	static void OnRuntimeJITCVarChanged(IConsoleVariable*)
	{
		GCVarChangeGeneration.fetch_add(1, std::memory_order_acq_rel);
		if (IsInGameThread())
		{
			GCVarChangeDelegate.Broadcast();
		}
	}

	static TAutoConsoleVariable<FString> CVarJITMode(
		TEXT("as.JIT.Mode"),
		TEXT(""),
		TEXT("Override AngelScript JIT execution mode: auto|vm|aot|runtime (empty = inherit UAngelscriptSettings)."),
		FConsoleVariableDelegate::CreateStatic(&OnRuntimeJITCVarChanged),
		ECVF_Default);

	static TAutoConsoleVariable<FString> CVarRuntimeJITBackend(
		TEXT("as.RuntimeJIT.Backend"),
		TEXT(""),
		TEXT("Override AngelScript Runtime JIT backend: none or any reflection-discovered BackendId/UClass name (empty = inherit UAngelscriptSettings)."),
		FConsoleVariableDelegate::CreateStatic(&OnRuntimeJITCVarChanged),
		ECVF_Default);

	static TAutoConsoleVariable<FString> CVarRuntimeJITCompilePolicy(
		TEXT("as.RuntimeJIT.CompilePolicy"),
		TEXT(""),
		TEXT("Override AngelScript Runtime JIT compile policy: eager-sync|eager-background|lazy-first-call|hot-threshold (empty = inherit UAngelscriptSettings)."),
		FConsoleVariableDelegate::CreateStatic(&OnRuntimeJITCVarChanged),
		ECVF_Default);

	static TAutoConsoleVariable<int32> CVarRuntimeJITHotThreshold(
		TEXT("as.RuntimeJIT.HotThreshold"),
		-1,
		TEXT("Override call-count threshold for HotThreshold compile policy (-1 = inherit UAngelscriptSettings)."),
		FConsoleVariableDelegate::CreateStatic(&OnRuntimeJITCVarChanged),
		ECVF_Default);

	static TAutoConsoleVariable<FString> CVarRuntimeJITFunctionFilter(
		TEXT("as.RuntimeJIT.FunctionFilter"),
		TEXT(""),
		TEXT("Optional substring filter limiting Runtime JIT compilation to matching function declarations (empty = all functions)."),
		FConsoleVariableDelegate::CreateStatic(&OnRuntimeJITCVarChanged),
		ECVF_Default);
}

bool FAngelscriptJITConfiguration::TryParseExecutionMode(
	const FStringView Text,
	EAngelscriptJITExecutionMode& OutMode)
{
	const FString Trimmed = FString(Text).TrimStartAndEnd();
	if (Trimmed.Equals(TEXT("auto"), ESearchCase::IgnoreCase))
	{
		OutMode = EAngelscriptJITExecutionMode::Auto;
		return true;
	}
	if (Trimmed.Equals(TEXT("vm"), ESearchCase::IgnoreCase)
		|| Trimmed.Equals(TEXT("vmonly"), ESearchCase::IgnoreCase))
	{
		OutMode = EAngelscriptJITExecutionMode::VMOnly;
		return true;
	}
	if (Trimmed.Equals(TEXT("aot"), ESearchCase::IgnoreCase)
		|| Trimmed.Equals(TEXT("staticaot"), ESearchCase::IgnoreCase)
		|| Trimmed.Equals(TEXT("staticaotonly"), ESearchCase::IgnoreCase))
	{
		OutMode = EAngelscriptJITExecutionMode::StaticAOTOnly;
		return true;
	}
	if (Trimmed.Equals(TEXT("runtime"), ESearchCase::IgnoreCase)
		|| Trimmed.Equals(TEXT("runtimeonly"), ESearchCase::IgnoreCase))
	{
		OutMode = EAngelscriptJITExecutionMode::RuntimeOnly;
		return true;
	}
	return false;
}

bool FAngelscriptJITConfiguration::TryParseCompilePolicy(
	const FStringView Text,
	EAngelscriptRuntimeJITCompilePolicy& OutPolicy)
{
	const FString Trimmed = FString(Text).TrimStartAndEnd();
	if (Trimmed.Equals(TEXT("eager-sync"), ESearchCase::IgnoreCase)
		|| Trimmed.Equals(TEXT("eagersync"), ESearchCase::IgnoreCase))
	{
		OutPolicy = EAngelscriptRuntimeJITCompilePolicy::EagerSync;
		return true;
	}
	if (Trimmed.Equals(TEXT("eager-background"), ESearchCase::IgnoreCase)
		|| Trimmed.Equals(TEXT("eagerbackground"), ESearchCase::IgnoreCase))
	{
		OutPolicy = EAngelscriptRuntimeJITCompilePolicy::EagerBackground;
		return true;
	}
	if (Trimmed.Equals(TEXT("lazy-first-call"), ESearchCase::IgnoreCase)
		|| Trimmed.Equals(TEXT("lazyfirstcall"), ESearchCase::IgnoreCase))
	{
		OutPolicy = EAngelscriptRuntimeJITCompilePolicy::LazyFirstCall;
		return true;
	}
	if (Trimmed.Equals(TEXT("hot-threshold"), ESearchCase::IgnoreCase)
		|| Trimmed.Equals(TEXT("hotthreshold"), ESearchCase::IgnoreCase))
	{
		OutPolicy = EAngelscriptRuntimeJITCompilePolicy::HotThreshold;
		return true;
	}
	return false;
}

bool FAngelscriptJITConfiguration::IsValidExecutionMode(
	const EAngelscriptJITExecutionMode Mode)
{
	switch (Mode)
	{
	case EAngelscriptJITExecutionMode::Auto:
	case EAngelscriptJITExecutionMode::VMOnly:
	case EAngelscriptJITExecutionMode::StaticAOTOnly:
	case EAngelscriptJITExecutionMode::RuntimeOnly:
		return true;
	default:
		return false;
	}
}

bool FAngelscriptJITConfiguration::IsValidCompilePolicy(
	const EAngelscriptRuntimeJITCompilePolicy Policy)
{
	switch (Policy)
	{
	case EAngelscriptRuntimeJITCompilePolicy::EagerSync:
	case EAngelscriptRuntimeJITCompilePolicy::EagerBackground:
	case EAngelscriptRuntimeJITCompilePolicy::LazyFirstCall:
	case EAngelscriptRuntimeJITCompilePolicy::HotThreshold:
		return true;
	default:
		return false;
	}
}

bool FAngelscriptJITConfiguration::IsValidRuntimePlatform(
	const EAngelscriptRuntimeJITPlatform Platform)
{
	return Platform == EAngelscriptRuntimeJITPlatform::Win64
		|| Platform == EAngelscriptRuntimeJITPlatform::Linux
		|| Platform == EAngelscriptRuntimeJITPlatform::Mac;
}

bool FAngelscriptJITConfiguration::IsValidRuntimeConfiguration(
	const EAngelscriptRuntimeJITBuildConfiguration Configuration)
{
	return Configuration
			== EAngelscriptRuntimeJITBuildConfiguration::EditorDevelopment
		|| Configuration
			== EAngelscriptRuntimeJITBuildConfiguration::GameDevelopment
		|| Configuration
			== EAngelscriptRuntimeJITBuildConfiguration::Shipping;
}

FAngelscriptJITTierSelection FAngelscriptJITConfiguration::SelectTier(
	const EAngelscriptJITExecutionMode Mode,
	const bool bHasExactStaticAOT,
	const bool bHasExactRuntime,
	const bool bConfigurationValid)
{
	FAngelscriptJITTierSelection Result;
	Result.bConfigurationValid = bConfigurationValid;
	if (!bConfigurationValid)
	{
		return Result;
	}

	switch (Mode)
	{
	case EAngelscriptJITExecutionMode::Auto:
		Result.Tier = bHasExactStaticAOT
			? EAngelscriptJITExecutionTier::StaticAOT
			: bHasExactRuntime
				? EAngelscriptJITExecutionTier::Runtime
				: EAngelscriptJITExecutionTier::VM;
		break;
	case EAngelscriptJITExecutionMode::VMOnly:
		Result.Tier = EAngelscriptJITExecutionTier::VM;
		break;
	case EAngelscriptJITExecutionMode::StaticAOTOnly:
		Result.Tier = bHasExactStaticAOT
			? EAngelscriptJITExecutionTier::StaticAOT
			: EAngelscriptJITExecutionTier::VM;
		break;
	case EAngelscriptJITExecutionMode::RuntimeOnly:
		Result.Tier = bHasExactRuntime
			? EAngelscriptJITExecutionTier::Runtime
			: EAngelscriptJITExecutionTier::VM;
		break;
	default:
		Result.bConfigurationValid = false;
		Result.Tier = EAngelscriptJITExecutionTier::VM;
		break;
	}
	return Result;
}

EAngelscriptRuntimeJITPlatform FAngelscriptJITConfiguration::GetCurrentPlatform()
{
#if PLATFORM_WINDOWS
	return EAngelscriptRuntimeJITPlatform::Win64;
#elif PLATFORM_LINUX
	return EAngelscriptRuntimeJITPlatform::Linux;
#elif PLATFORM_MAC
	return EAngelscriptRuntimeJITPlatform::Mac;
#else
	return EAngelscriptRuntimeJITPlatform::None;
#endif
}

EAngelscriptRuntimeJITBuildConfiguration
	FAngelscriptJITConfiguration::GetCurrentBuildConfiguration()
{
#if UE_BUILD_SHIPPING
	return EAngelscriptRuntimeJITBuildConfiguration::Shipping;
#elif WITH_EDITOR
	return EAngelscriptRuntimeJITBuildConfiguration::EditorDevelopment;
#else
	return EAngelscriptRuntimeJITBuildConfiguration::GameDevelopment;
#endif
}

FString FAngelscriptJITConfiguration::GetCVarJITMode()
{
	return AngelscriptJITConfiguration_Private::CVarJITMode.GetValueOnAnyThread();
}

FString FAngelscriptJITConfiguration::GetCVarRuntimeBackend()
{
	return AngelscriptJITConfiguration_Private::CVarRuntimeJITBackend.GetValueOnAnyThread();
}

FString FAngelscriptJITConfiguration::GetCVarCompilePolicy()
{
	return AngelscriptJITConfiguration_Private::CVarRuntimeJITCompilePolicy.GetValueOnAnyThread();
}

int32 FAngelscriptJITConfiguration::GetCVarHotThreshold()
{
	return AngelscriptJITConfiguration_Private::CVarRuntimeJITHotThreshold.GetValueOnAnyThread();
}

FString FAngelscriptJITConfiguration::GetCVarFunctionFilter()
{
	return AngelscriptJITConfiguration_Private::CVarRuntimeJITFunctionFilter.GetValueOnAnyThread();
}

uint64 FAngelscriptJITConfiguration::GetCVarChangeGeneration()
{
	return AngelscriptJITConfiguration_Private::GCVarChangeGeneration.load(std::memory_order_acquire);
}

FDelegateHandle FAngelscriptJITConfiguration::RegisterCVarChangeListener(FSimpleDelegate Callback)
{
	return AngelscriptJITConfiguration_Private::GCVarChangeDelegate.Add(MoveTemp(Callback));
}

void FAngelscriptJITConfiguration::UnregisterCVarChangeListener(const FDelegateHandle Handle)
{
	AngelscriptJITConfiguration_Private::GCVarChangeDelegate.Remove(Handle);
}

FAngelscriptJITCoordinatorConfig FAngelscriptJITConfiguration::ResolveEffectiveConfig(
	const FAngelscriptEngineConfig& EngineConfig)
{
	FAngelscriptJITCoordinatorConfig Out;
	Out.RuntimePlatform = GetCurrentPlatform();
	Out.RuntimeConfiguration = GetCurrentBuildConfiguration();
	Out.InjectedFactories = EngineConfig.InjectedRuntimeJITFactories;
	Out.bExecutionModeValid = EngineConfig.bJITExecutionModeValid;
	Out.bRuntimeConfigurationValid = EngineConfig.bRuntimeJITConfigurationValid;
	Out.ConfigurationError = EngineConfig.JITConfigurationError;

	auto AppendError = [&Out](const FString& Error)
	{
		if (!Out.ConfigurationError.IsEmpty())
		{
			Out.ConfigurationError += TEXT("; ");
		}
		Out.ConfigurationError += Error;
	};

	// 1. Lowest priority: UAngelscriptSettings (if UObject system is initialized)
	if (UObjectInitialized())
	{
		if (const UAngelscriptSettings* const Settings = GetDefault<UAngelscriptSettings>())
		{
			Out.ExecutionMode = Settings->JITExecutionMode;
			Out.RuntimeCompilePolicy = Settings->RuntimeJITCompilePolicy;
			Out.RuntimeHotThreshold = static_cast<uint32>(FMath::Max(1, Settings->RuntimeJITHotThreshold));
			if (Settings->RuntimeJITBackendClass != nullptr)
			{
				if (const UAngelscriptRuntimeJITBackend* const CDO =
					Settings->RuntimeJITBackendClass->GetDefaultObject<UAngelscriptRuntimeJITBackend>())
				{
					if (const FAngelscriptRuntimeJITBackendFactoryMetadata* const Meta = CDO->GetMetadata())
					{
						Out.RuntimeBackendId = Meta->BackendId;
					}
				}
			}
		}
	}

	// 2. Next priority: Core Runtime JIT CVars (empty / -1 = inherit Settings)
	const FString CVarMode = GetCVarJITMode().TrimStartAndEnd();
	if (!CVarMode.IsEmpty())
	{
		EAngelscriptJITExecutionMode ParsedMode = Out.ExecutionMode;
		if (TryParseExecutionMode(CVarMode, ParsedMode))
		{
			Out.ExecutionMode = ParsedMode;
		}
		else
		{
			Out.bExecutionModeValid = false;
			Out.bRuntimeConfigurationValid = false;
			Out.ExecutionMode = EAngelscriptJITExecutionMode::VMOnly;
			AppendError(FString::Printf(TEXT("Unknown as.JIT.Mode '%s'"), *CVarMode));
		}
	}

	const FString CVarBackend = GetCVarRuntimeBackend().TrimStartAndEnd();
	if (!CVarBackend.IsEmpty())
	{
		if (CVarBackend.Equals(TEXT("none"), ESearchCase::IgnoreCase))
		{
			Out.RuntimeBackendId = {};
		}
		else
		{
			FAngelscriptRuntimeJITBackendId ParsedId;
			if (FAngelscriptRuntimeJITBackendRegistry::TryResolveBackendId(
				CVarBackend, ParsedId, Out.InjectedFactories))
			{
				Out.RuntimeBackendId = ParsedId;
			}
			else
			{
				Out.RuntimeBackendId = {};
				Out.bRuntimeConfigurationValid = false;
				const FString Available = FAngelscriptRuntimeJITBackendRegistry::FormatDiscoveredBackendList(
					Out.InjectedFactories);
				UE_LOG(Angelscript, Warning,
					TEXT("[RuntimeJIT] Unknown backend '%s' in as.RuntimeJIT.Backend. Available backends: %s. Falling back to VM."),
					*CVarBackend, *Available);
				AppendError(FString::Printf(
					TEXT("Unknown Runtime JIT backend '%s' (available: %s)"),
					*CVarBackend, *Available));
			}
		}
	}

	const FString CVarPolicy = GetCVarCompilePolicy().TrimStartAndEnd();
	if (!CVarPolicy.IsEmpty())
	{
		EAngelscriptRuntimeJITCompilePolicy ParsedPolicy = Out.RuntimeCompilePolicy;
		if (TryParseCompilePolicy(CVarPolicy, ParsedPolicy))
		{
			Out.RuntimeCompilePolicy = ParsedPolicy;
		}
		else
		{
			Out.bRuntimeConfigurationValid = false;
			AppendError(FString::Printf(TEXT("Unknown as.RuntimeJIT.CompilePolicy '%s'"), *CVarPolicy));
		}
	}

	const int32 CVarThreshold = GetCVarHotThreshold();
	if (CVarThreshold >= 1)
	{
		Out.RuntimeHotThreshold = static_cast<uint32>(CVarThreshold);
	}

	const FString CVarFilter = GetCVarFunctionFilter().TrimStartAndEnd();
	if (!CVarFilter.IsEmpty())
	{
		Out.RuntimeFunctionFilter = CVarFilter;
	}

	// 3. Next priority: Command line overrides
	if (!EngineConfig.bIgnoreProcessCommandLineForJIT)
	{
		const TCHAR* CmdLine = FCommandLine::Get();
		FString CmdMode;
		if (FParse::Value(CmdLine, TEXT("-as-jit-mode="), CmdMode))
		{
			EAngelscriptJITExecutionMode ParsedMode = Out.ExecutionMode;
			if (TryParseExecutionMode(CmdMode, ParsedMode))
			{
				Out.ExecutionMode = ParsedMode;
			}
			else
			{
				Out.bExecutionModeValid = false;
				Out.bRuntimeConfigurationValid = false;
				Out.ExecutionMode = EAngelscriptJITExecutionMode::VMOnly;
				AppendError(FString::Printf(TEXT("Unknown -as-jit-mode '%s'"), *CmdMode));
			}
		}

		FString CmdBackend;
		if (FParse::Value(CmdLine, TEXT("-as-runtime-jit-backend="), CmdBackend))
		{
			if (CmdBackend.Equals(TEXT("none"), ESearchCase::IgnoreCase))
			{
				Out.RuntimeBackendId = {};
			}
			else
			{
				FAngelscriptRuntimeJITBackendId ParsedId;
				if (FAngelscriptRuntimeJITBackendRegistry::TryResolveBackendId(
					CmdBackend, ParsedId, Out.InjectedFactories))
				{
					Out.RuntimeBackendId = ParsedId;
				}
				else
				{
					Out.RuntimeBackendId = {};
					Out.bRuntimeConfigurationValid = false;
					AppendError(FString::Printf(TEXT("Invalid -as-runtime-jit-backend '%s'"), *CmdBackend));
				}
			}
		}

		FString CmdPolicy;
		if (FParse::Value(CmdLine, TEXT("-as-runtime-jit-compile="), CmdPolicy))
		{
			EAngelscriptRuntimeJITCompilePolicy ParsedPolicy = Out.RuntimeCompilePolicy;
			if (TryParseCompilePolicy(CmdPolicy, ParsedPolicy))
			{
				Out.RuntimeCompilePolicy = ParsedPolicy;
			}
			else
			{
				Out.bRuntimeConfigurationValid = false;
				AppendError(FString::Printf(TEXT("Unknown -as-runtime-jit-compile '%s'"), *CmdPolicy));
			}
		}

		int32 CmdThreshold = 0;
		if (FParse::Value(CmdLine, TEXT("-as-runtime-jit-hot-threshold="), CmdThreshold) && CmdThreshold >= 1)
		{
			Out.RuntimeHotThreshold = static_cast<uint32>(CmdThreshold);
		}
	}

	// 4. Highest priority: Explicit programmatic FAngelscriptEngineConfig overrides
	if (EngineConfig.JITExecutionModeOverride.IsSet())
	{
		Out.ExecutionMode = EngineConfig.JITExecutionModeOverride.GetValue();
	}
	else if (EngineConfig.bExplicitJITConfiguration)
	{
		Out.ExecutionMode = EngineConfig.JITExecutionMode;
	}

	if (EngineConfig.RuntimeJITBackendOverride.IsSet())
	{
		Out.RuntimeBackendId = EngineConfig.RuntimeJITBackendOverride.GetValue();
	}
	else if (EngineConfig.RuntimeJITBackend.IsValid())
	{
		Out.RuntimeBackendId = EngineConfig.RuntimeJITBackend;
	}

	if (EngineConfig.RuntimeJITCompilePolicyOverride.IsSet())
	{
		Out.RuntimeCompilePolicy = EngineConfig.RuntimeJITCompilePolicyOverride.GetValue();
	}
	else if (EngineConfig.bExplicitJITConfiguration)
	{
		Out.RuntimeCompilePolicy = EngineConfig.RuntimeJITCompilePolicy;
	}

	if (EngineConfig.RuntimeJITHotThresholdOverride.IsSet())
	{
		Out.RuntimeHotThreshold = FMath::Max<uint32>(1, EngineConfig.RuntimeJITHotThresholdOverride.GetValue());
	}

	if (EngineConfig.RuntimeJITFunctionFilterOverride.IsSet())
	{
		Out.RuntimeFunctionFilter = EngineConfig.RuntimeJITFunctionFilterOverride.GetValue();
	}

	return Out;
}
