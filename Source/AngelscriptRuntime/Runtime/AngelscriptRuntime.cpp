#include "Runtime/AngelscriptRuntime.h"

#include "Core/AngelscriptBinds.h"
#include "Core/AngelscriptBindsInternal.h"
#include "StartAngelscriptHeaders.h"
#include "as_definitions.h"
#include "as_scriptengine.h"
#include "EndAngelscriptHeaders.h"

struct FAngelscriptRuntime::FResources
{
	asCScriptEngine* Engine = nullptr;
	~FResources()
	{
		if (Engine) Engine->ShutDownAndRelease();
	}
};

FAngelscriptRuntime::FAngelscriptRuntime() = default;
FAngelscriptRuntime::~FAngelscriptRuntime() { Stop(); }

void FAngelscriptRuntime::Start(const FAngelscriptRuntimeStartupRequest& Request)
{
	check(IsInGameThread());
	if (State != EAngelscriptRuntimeState::Stopped)
	{
		if (Request.bEngineInitialized) NotifyEngineInitialized();
		return;
	}
	Diagnostic.Reset();
	bEngineInitialized = Request.bEngineInitialized;
	State = EAngelscriptRuntimeState::WaitingForHost;
	if (Request.bHostModulesReady) NotifyHostModulesLoaded(true);
}

void FAngelscriptRuntime::NotifyHostModulesLoaded(bool bSucceeded)
{
	check(IsInGameThread());
	if (State != EAngelscriptRuntimeState::WaitingForHost) return;
	if (!bSucceeded)
	{
		Diagnostic = TEXT("Required PostDefault modules did not finish loading successfully.");
		State = EAngelscriptRuntimeState::Failed;
		return;
	}
	PrepareHost();
}

void FAngelscriptRuntime::PrepareHost()
{
	State = EAngelscriptRuntimeState::PreparingHost;
#if WITH_DEV_AUTOMATION_TESTS
	if (!InjectedHostFailure.IsEmpty())
	{
		Diagnostic = InjectedHostFailure;
		State = EAngelscriptRuntimeState::Failed;
		return;
	}
#endif
	if (!FAngelscriptBind::EnsureProcessHostCollection(Diagnostic))
	{
		State = EAngelscriptRuntimeState::Failed;
		return;
	}
	const auto* Host = FAngelscriptBind::GetProcessHostCollection();
	const asCDefinitions* Definitions = Host ? Host->GetHostDefinitions() : nullptr;
	if (!Definitions || Definitions->GetState() != asEDefinitionState::Frozen)
	{
		Diagnostic = TEXT("Runtime startup requires frozen Host definitions.");
		State = EAngelscriptRuntimeState::Failed;
		return;
	}
	auto Candidate = MakeUnique<FResources>();
	Candidate->Engine = static_cast<asCScriptEngine*>(asCreateScriptEngine());
	if (!Candidate->Engine)
	{
		Diagnostic = TEXT("Could not create the Runtime-owned native Engine.");
		State = EAngelscriptRuntimeState::Failed;
		return;
	}
	++NativeEngineCreateCount;
	const asERegistrationResult Registered = Candidate->Engine->InjectDefinitions(*Definitions);
	if (Registered != asERegistrationResult::Succeeded && Registered != asERegistrationResult::AlreadyRegistered)
	{
		Diagnostic = FString::Printf(TEXT("Host definition injection failed: %d"), int32(Registered));
		Candidate.Reset();
		++NativeEngineReleaseCount;
		State = EAngelscriptRuntimeState::Failed;
		return;
	}
	// InjectDefinitions retains the graph's real definition leases. The Engine
	// is owned here; no ambient legacy owner or legacy startup factory is used.
	Resources = MoveTemp(Candidate);
	State = EAngelscriptRuntimeState::HostReady;
	// Script compilation and UE type publication follow in the next slice.
	// Never report Ready or permit Tick merely because Host injection succeeded.
}

void FAngelscriptRuntime::NotifyEngineInitialized()
{
	check(IsInGameThread());
	if (State != EAngelscriptRuntimeState::Stopped && State != EAngelscriptRuntimeState::Stopping
		&& State != EAngelscriptRuntimeState::Failed) bEngineInitialized = true;
}

void FAngelscriptRuntime::NotifyEngineShutdown() { bEngineInitialized = false; }
void FAngelscriptRuntime::Tick(float DeltaTime) { /* No script generation is published in HostReady. */ }

void FAngelscriptRuntime::Stop()
{
	check(IsInGameThread());
	if (State == EAngelscriptRuntimeState::Stopped || State == EAngelscriptRuntimeState::Stopping) return;
	State = EAngelscriptRuntimeState::Stopping;
	bEngineInitialized = false;
	if (Resources)
	{
		Resources.Reset();
		++NativeEngineReleaseCount;
	}
	State = EAngelscriptRuntimeState::Stopped;
}

asIScriptEngine* FAngelscriptRuntime::GetScriptEngine() const
{
	return Resources ? Resources->Engine : nullptr;
}
