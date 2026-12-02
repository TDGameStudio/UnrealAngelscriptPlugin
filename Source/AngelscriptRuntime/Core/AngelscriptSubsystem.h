#pragma once

#include "CoreMinimal.h"
#include "Tickable.h"
#include "Cache/AngelscriptRuntimeReload.h"
#include "Core/AngelscriptAsyncReloadCoordinator.h"
#include "Core/AngelscriptEngine.h"
#include "Subsystems/EngineSubsystem.h"
#include "AngelscriptSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAngelscriptRuntimeReloadCompleted,
	const FAngelscriptRuntimeReloadResult&, Result);

DECLARE_MULTICAST_DELEGATE_OneParam(FOnAngelscriptSubsystemLifecycle, class UAngelscriptSubsystem&);

UCLASS()
class ANGELSCRIPTRUNTIME_API UAngelscriptSubsystem : public UEngineSubsystem, public FTickableGameObject
{
	GENERATED_BODY()
public:
	UAngelscriptSubsystem();
	virtual ~UAngelscriptSubsystem() override;
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual UWorld* GetTickableGameObjectWorld() const override;
	virtual ETickableTickType GetTickableTickType() const override;
	virtual bool IsAllowedToTick() const override final;
	virtual bool IsTickableInEditor() const override;
	virtual bool IsTickableWhenPaused() const override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	FAngelscriptEngine* GetEngine() const { return Engine.Get(); }
	EAngelscriptSourceReloadResult ReloadSources(EAngelscriptSourceReloadMode Mode = EAngelscriptSourceReloadMode::Compatible);
	/** Queue a two-stage background async reload (or sync fallback when as.HotReload.Async=0). */
	void NotifySourcesChanged(double DebounceSeconds = 0.15);

	UFUNCTION(BlueprintCallable, Category="AngelScript|Runtime Reload")
	EAngelscriptRuntimeReloadRequestStatus RequestRuntimeReload();

	UPROPERTY(BlueprintAssignable, Category="AngelScript|Runtime Reload")
	FAngelscriptRuntimeReloadCompleted OnRuntimeReloadCompleted;

	static UAngelscriptSubsystem* Get();
	static FAngelscriptEngine* GetPrimaryEngine();
	static FOnAngelscriptSubsystemLifecycle& OnSubsystemInitialized();
	static FOnAngelscriptSubsystemLifecycle& OnSubsystemDeinitializing();

private:
	TUniquePtr<FAngelscriptEngine> Engine;
	TUniquePtr<FAngelscriptAsyncReloadCoordinator> AsyncReloadCoordinator;
};
