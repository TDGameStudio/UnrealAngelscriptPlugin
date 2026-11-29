#include "Core/AngelscriptRuntimeModule.h"
#include "Core/AngelscriptRuntimeBindRegistration.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Core/AngelscriptEngine.h"
#include "Core/AngelscriptSettings.h"
#include "Engine/Engine.h"
#include "Interfaces/IPluginManager.h"
#include "Interfaces/IProjectManager.h"
#include "ModuleDescriptor.h"
#include "PluginDescriptor.h"
#include "ProjectDescriptor.h"
#include "Misc/CoreDelegates.h"

IMPLEMENT_MODULE(FAngelscriptRuntimeModule, AngelscriptRuntime);

namespace
{
	bool RequiredStartupModulesAreLoaded()
	{
		const auto Loaded = [](const TArray<FModuleDescriptor>& Modules)
		{
			for (const FModuleDescriptor& Module : Modules)
			{
				if (Module.LoadingPhase != ELoadingPhase::None && Module.LoadingPhase <= ELoadingPhase::PostDefault
					&& Module.IsLoadedInCurrentConfiguration() && !FModuleManager::Get().IsModuleLoaded(Module.Name)) return false;
			}
			return true;
		};
		if (const FProjectDescriptor* Project = IProjectManager::Get().GetCurrentProject(); Project && !Loaded(Project->Modules)) return false;
		for (const TSharedRef<IPlugin>& Plugin : IPluginManager::Get().GetEnabledPlugins())
		{
			if (!Loaded(Plugin->GetDescriptor().Modules)) return false;
		}
		return FModuleManager::Get().IsModuleLoaded(TEXT("CoreUObject")) && FModuleManager::Get().IsModuleLoaded(TEXT("Engine"));
	}
}

FAngelscriptRuntimeModule::FAngelscriptRuntimeModule() = default;
FAngelscriptRuntimeModule::~FAngelscriptRuntimeModule() = default;

void FAngelscriptRuntimeModule::StartupModule()
{
	RegisterAngelscriptRuntimeBinds();
	Runtime = MakeUnique<FAngelscriptRuntime>();
	FAngelscriptRuntimeStartupRequest Request;
	Request.SourceRoots = GetDefault<UAngelscriptSettings>()->RuntimeSourceRoots;
	Runtime->Start(Request);
	LoadingPhaseHandle = IPluginManager::Get().OnLoadingPhaseComplete().AddLambda(
		[this](ELoadingPhase::Type Phase, bool bSucceeded)
		{
			if (!Runtime) return;
			if (Phase == ELoadingPhase::PostDefault)
			{
				Runtime->NotifyHostModulesLoaded(bSucceeded);
				UE_LOG(Angelscript, Display, TEXT("[RuntimeStartup] PostDefault state=%d sources=%d modules=%d engineInitialized=%d GEngine=%s: %s"),
					int32(Runtime->GetState()), Runtime->GetDiscoveredSourceCount(), Runtime->GetPublishedModuleCount(),
					Runtime->HasEngineInitialization(), GEngine ? TEXT("present") : TEXT("null"), *Runtime->GetDiagnostic());
			}
			if (Phase == ELoadingPhase::PostEngineInit && bSucceeded) Runtime->NotifyEngineInitialized();
		});
	EngineInitHandle = FCoreDelegates::GetOnPostEngineInit().AddRaw(Runtime.Get(), &FAngelscriptRuntime::NotifyEngineInitialized);
	EnginePreExitHandle = FCoreDelegates::OnEnginePreExit.AddRaw(Runtime.Get(), &FAngelscriptRuntime::Stop);

	// Register first, then catch up. The phase ordinal alone is not readiness:
	// verify the actual project/plugin modules before accepting a late start.
	const ELoadingPhase::Type Completed = IPluginManager::Get().GetLastCompletedLoadingPhase();
	if (Completed != ELoadingPhase::None && Completed >= ELoadingPhase::PostDefault)
	{
		Runtime->NotifyHostModulesLoaded(RequiredStartupModulesAreLoaded());
		if (Completed >= ELoadingPhase::PostEngineInit) Runtime->NotifyEngineInitialized();
	}
}

void FAngelscriptRuntimeModule::ShutdownModule()
{
	IPluginManager::Get().OnLoadingPhaseComplete().Remove(LoadingPhaseHandle);
	FCoreDelegates::GetOnPostEngineInit().Remove(EngineInitHandle);
	FCoreDelegates::OnEnginePreExit.Remove(EnginePreExitHandle);
	if (Runtime) Runtime->Stop();
	Runtime.Reset();
}

FAngelscriptRuntime* FAngelscriptRuntimeModule::GetRuntime()
{
	auto* Module = FModuleManager::GetModulePtr<FAngelscriptRuntimeModule>(TEXT("AngelscriptRuntime"));
	return Module ? Module->Runtime.Get() : nullptr;
}
