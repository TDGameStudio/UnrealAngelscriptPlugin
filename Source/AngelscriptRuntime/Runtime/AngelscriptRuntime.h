#pragma once

#include "CoreMinimal.h"
#include "Templates/UniquePtr.h"
#include "Templates/SharedPointer.h"
#include "Delegates/Delegate.h"

class asIScriptEngine;
struct IAngelscriptSourceProvider;

enum class EAngelscriptRuntimeState : uint8
{
	Stopped,
	WaitingForHost,
	PreparingHost,
	HostReady,
	LoadingSources,
	Preprocessing,
	Compiling,
	Publishing,
	Ready,
	Failed,
	Stopping,
};

/** Result of reloading disk sources while preserving the active Runtime owner. */
enum class EAngelscriptSourceReloadResult : uint8
{
	NotReady,
	NoChanges,
	Applied,
	RequiresStructuralReload,
	Failed,
};

/** Compatible changes preserve layouts; Structural requires the Editor replacement service. */
enum class EAngelscriptSourceReloadMode : uint8
{
	Compatible,
	Structural,
};

struct FAngelscriptRuntimeStartupRequest
{
	// Readiness facts supplied by the UE lifecycle adapter, not enable switches.
	bool bHostModulesReady = false;
	bool bEngineInitialized = false;
	TArray<FString> SourceRoots;
	FString ScriptPackageName = TEXT("/Script/Angelscript");
	/** Optional source authority; the default is the built-in disk provider. */
	TSharedPtr<IAngelscriptSourceProvider> SourceProvider;
};

/** Owns the reconstructed runtime. HostReady does not claim script publication. */
class ANGELSCRIPTRUNTIME_API FAngelscriptRuntime final
{
public:
	FAngelscriptRuntime();
	~FAngelscriptRuntime();
	FAngelscriptRuntime(const FAngelscriptRuntime&) = delete;
	FAngelscriptRuntime& operator=(const FAngelscriptRuntime&) = delete;

	void Start(const FAngelscriptRuntimeStartupRequest& Request = {});
	void NotifyHostModulesLoaded(bool bSucceeded);
	void NotifyEngineInitialized();
	void NotifyEngineShutdown();
	void Tick(float DeltaTime);
	void Stop();
	/** Reload disk sources, optionally using the Editor object/Blueprint replacement transaction. */
	EAngelscriptSourceReloadResult ReloadSources(EAngelscriptSourceReloadMode Mode = EAngelscriptSourceReloadMode::Compatible);
	/** Includes initial source discovery/retry after successful Host preparation. */
	bool CanReloadSources() const;
	/** Accepted source configuration is available before Host/source preparation. */
	FSimpleMulticastDelegate& OnSourceRootsConfigured() { return SourceRootsConfigured; }
	/** Broadcast after the initial generation is usable and its compatibility scope has ended. */
	FSimpleMulticastDelegate& OnInitialGenerationReady() { return InitialGenerationReady; }
	/** Disconnect dependent services before owned execution resources retire. */
	FSimpleMulticastDelegate& OnStopping() { return Stopping; }
	const TArray<FString>& GetSourceRoots() const { return StartupRequest.SourceRoots; }

	EAngelscriptRuntimeState GetState() const { return State; }
	EAngelscriptRuntimeState GetStartupFailureStage() const { return StartupFailureStage; }
	const FString& GetDiagnostic() const { return Diagnostic; }
	asIScriptEngine* GetScriptEngine() const;
	UClass* FindScriptClass(const FString& Name) const;
	int32 GetDiscoveredSourceCount() const { return DiscoveredSourceCount; }
	int32 GetPublishedModuleCount() const { return PublishedModuleCount; }
	bool IsReady() const { return State == EAngelscriptRuntimeState::Ready; }
	bool HasEngineInitialization() const { return bEngineInitialized; }
	bool CanTick() const { return IsReady() && bEngineInitialized; }
	uint32 GetNativeEngineCreateCount() const { return NativeEngineCreateCount; }
	uint32 GetNativeEngineReleaseCount() const { return NativeEngineReleaseCount; }

#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
	void FailHostPreparationForTesting(FString Message) { InjectedHostFailure = MoveTemp(Message); }
	void FailTypePublicationForTesting(FString Message) { InjectedPublicationFailure = MoveTemp(Message); }
#endif

private:
	struct FResources;
	TUniquePtr<FResources> Resources;
	EAngelscriptRuntimeState State = EAngelscriptRuntimeState::Stopped;
	EAngelscriptRuntimeState StartupFailureStage = EAngelscriptRuntimeState::Stopped;
	FString Diagnostic;
	bool bEngineInitialized = false;
	bool bLoadingInitialSources = false;
	uint32 NativeEngineCreateCount = 0;
	uint32 NativeEngineReleaseCount = 0;
#if WITH_DEV_AUTOMATION_TESTS || WITH_ANGELSCRIPT_TESTS
	FString InjectedHostFailure;
	FString InjectedPublicationFailure;
#endif
	FSimpleMulticastDelegate InitialGenerationReady;
	FSimpleMulticastDelegate SourceRootsConfigured;
	FSimpleMulticastDelegate Stopping;
	FAngelscriptRuntimeStartupRequest StartupRequest;
	int32 DiscoveredSourceCount = 0;
	int32 PublishedModuleCount = 0;
	void PrepareHost();
	void LoadInitialSources();
	void FailStartup(FString Message);
};
