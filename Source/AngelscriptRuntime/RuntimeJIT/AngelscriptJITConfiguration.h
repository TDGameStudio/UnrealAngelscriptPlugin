#pragma once

#include "CoreMinimal.h"

#include "RuntimeJIT/AngelscriptRuntimeJITBackend.h"
#include "RuntimeJIT/AngelscriptRuntimeJITState.h"

struct FAngelscriptEngineConfig;

enum class EAngelscriptJITExecutionTier : uint8
{
	VM = 0,
	StaticAOT,
	Runtime,
};

struct ANGELSCRIPTRUNTIME_API FAngelscriptJITTierSelection
{
	EAngelscriptJITExecutionTier Tier = EAngelscriptJITExecutionTier::VM;
	bool bConfigurationValid = true;
};

struct ANGELSCRIPTRUNTIME_API FAngelscriptJITCoordinatorConfig
{
	EAngelscriptJITExecutionMode ExecutionMode =
		EAngelscriptJITExecutionMode::Auto;
	FAngelscriptRuntimeJITBackendId RuntimeBackendId;
	EAngelscriptRuntimeJITCompilePolicy RuntimeCompilePolicy =
		EAngelscriptRuntimeJITCompilePolicy::EagerSync;
	uint32 RuntimeHotThreshold = 16;
	FString RuntimeFunctionFilter;
	EAngelscriptRuntimeJITPlatform RuntimePlatform =
		EAngelscriptRuntimeJITPlatform::None;
	EAngelscriptRuntimeJITBuildConfiguration RuntimeConfiguration =
		EAngelscriptRuntimeJITBuildConfiguration::None;
	TArray<IAngelscriptRuntimeJITBackendFactory*> InjectedFactories;
	bool bExecutionModeValid = true;
	bool bRuntimeConfigurationValid = true;
	FString ConfigurationError;
};

namespace FAngelscriptJITConfiguration
{
	ANGELSCRIPTRUNTIME_API bool TryParseExecutionMode(
		FStringView Text,
		EAngelscriptJITExecutionMode& OutMode);

	ANGELSCRIPTRUNTIME_API bool TryParseCompilePolicy(
		FStringView Text,
		EAngelscriptRuntimeJITCompilePolicy& OutPolicy);

	ANGELSCRIPTRUNTIME_API bool IsValidExecutionMode(
		EAngelscriptJITExecutionMode Mode);

	ANGELSCRIPTRUNTIME_API bool IsValidCompilePolicy(
		EAngelscriptRuntimeJITCompilePolicy Policy);

	ANGELSCRIPTRUNTIME_API bool IsValidRuntimePlatform(
		EAngelscriptRuntimeJITPlatform Platform);

	ANGELSCRIPTRUNTIME_API bool IsValidRuntimeConfiguration(
		EAngelscriptRuntimeJITBuildConfiguration Configuration);

	ANGELSCRIPTRUNTIME_API FAngelscriptJITTierSelection SelectTier(
		EAngelscriptJITExecutionMode Mode,
		bool bHasExactStaticAOT,
		bool bHasExactRuntime,
		bool bConfigurationValid = true);

	/** Resolve current target platform and build configuration for this binary */
	ANGELSCRIPTRUNTIME_API EAngelscriptRuntimeJITPlatform GetCurrentPlatform();
	ANGELSCRIPTRUNTIME_API EAngelscriptRuntimeJITBuildConfiguration GetCurrentBuildConfiguration();

	/**
	 * Resolve effective coordinator configuration honoring strict precedence:
	 * Explicit FAngelscriptEngineConfig > CommandLine > CVars > UAngelscriptSettings.
	 */
	ANGELSCRIPTRUNTIME_API FAngelscriptJITCoordinatorConfig ResolveEffectiveConfig(
		const FAngelscriptEngineConfig& EngineConfig);

	/** Query current CVar values (empty / -1 means inherit UAngelscriptSettings) */
	ANGELSCRIPTRUNTIME_API FString GetCVarJITMode();
	ANGELSCRIPTRUNTIME_API FString GetCVarRuntimeBackend();
	ANGELSCRIPTRUNTIME_API FString GetCVarCompilePolicy();
	ANGELSCRIPTRUNTIME_API int32 GetCVarHotThreshold();
	ANGELSCRIPTRUNTIME_API FString GetCVarFunctionFilter();

	/** Monotonic counter incremented whenever any core Runtime JIT CVar changes */
	ANGELSCRIPTRUNTIME_API uint64 GetCVarChangeGeneration();

	/** Register/unregister GameThread live-reconfigure callback for CVar changes */
	ANGELSCRIPTRUNTIME_API FDelegateHandle RegisterCVarChangeListener(FSimpleDelegate Callback);
	ANGELSCRIPTRUNTIME_API void UnregisterCVarChangeListener(FDelegateHandle Handle);
}
