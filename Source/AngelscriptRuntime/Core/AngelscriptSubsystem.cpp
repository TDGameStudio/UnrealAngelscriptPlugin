#include "Core/AngelscriptSubsystem.h"
#include "Core/AngelscriptRuntimeModule.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Engine/Engine.h"

UAngelscriptSubsystem::~UAngelscriptSubsystem() = default;
bool UAngelscriptSubsystem::ShouldCreateSubsystem(UObject* Outer) const { return !IsUnreachable() && Super::ShouldCreateSubsystem(Outer); }
void UAngelscriptSubsystem::Initialize(FSubsystemCollectionBase& Collection) { Super::Initialize(Collection); }
void UAngelscriptSubsystem::Deinitialize()
{
	if (auto* Runtime = GetRuntime()) Runtime->NotifyEngineShutdown();
	Super::Deinitialize();
}
UWorld* UAngelscriptSubsystem::GetTickableGameObjectWorld() const { return nullptr; }
ETickableTickType UAngelscriptSubsystem::GetTickableTickType() const { return IsTemplate() ? ETickableTickType::Never : FTickableGameObject::GetTickableTickType(); }
bool UAngelscriptSubsystem::IsAllowedToTick() const
{
	const auto* Runtime = GetRuntime();
	return !IsTemplate() && Runtime && Runtime->CanTick();
}
bool UAngelscriptSubsystem::IsTickableInEditor() const { return true; }
bool UAngelscriptSubsystem::IsTickableWhenPaused() const { return true; }
void UAngelscriptSubsystem::Tick(float DeltaTime)
{
	if (auto* Runtime = GetRuntime(); Runtime && Runtime->CanTick()) Runtime->Tick(DeltaTime);
}
TStatId UAngelscriptSubsystem::GetStatId() const { return GetStatID(); }
FAngelscriptRuntime* UAngelscriptSubsystem::GetRuntime() const { return FAngelscriptRuntimeModule::GetRuntime(); }
EAngelscriptRuntimeReloadRequestStatus UAngelscriptSubsystem::RequestRuntimeReload()
{
	const auto* Runtime = GetRuntime();
	return Runtime && Runtime->GetState() != EAngelscriptRuntimeState::Stopped
		? EAngelscriptRuntimeReloadRequestStatus::Disabled : EAngelscriptRuntimeReloadRequestStatus::ShuttingDown;
}
UAngelscriptSubsystem* UAngelscriptSubsystem::Get() { return GEngine ? GEngine->GetEngineSubsystem<UAngelscriptSubsystem>() : nullptr; }
