#include "CoreMinimal.h"
#include "Engine/TimerHandle.h"

class UObject;

struct FAngelscriptSystemTimersBinds
{
	static FTimerHandle SetTimer(
		UObject* Object,
		const FString& FunctionName,
		float Time,
		bool bLooping,
		bool bMaxOncePerFrame,
		float InitialStartDelay,
		float InitialStartDelayVariance);
	static bool IsTimerPaused(FTimerHandle Handle);
	static void PauseTimer(FTimerHandle Handle);
	static void UnpauseTimer(FTimerHandle Handle);
	static void ClearAndInvalidateTimer(FTimerHandle& Handle);
	static bool IsValid(FTimerHandle Handle);
	static bool IsActive(FTimerHandle Handle);
	static bool Exists(FTimerHandle Handle);
	static float GetElapsed(FTimerHandle Handle);
	static float GetRemaining(FTimerHandle Handle);
};

#include "AngelscriptBinds.h"

/**
 * Host-only SharedDefinitions timer-handle binding surface mirroring reflected UKismetSystemLibrary UFunctions.
 * Runtime relies directly on reflected UKismetSystemLibrary::* bindings.
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | AngelScript usage signature                                                                | Purpose / parameter notes                                                                                            |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | FTimerHandle UKismetSystemLibrary::SetTimer(UObject Object, const FString& FunctionName,   | Schedules a reflected object function on the object world timer manager.                                             |
 * |     float32 Time, bool bLooping = false, bool bMaxOncePerFrame = false,                    | @param FunctionName Parameterless reflected function invoked by the timer.                                           |
 * |     float32 InitialStartDelay = 0.f, float32 InitialStartDelayVariance = 0.f);             | @param Time Interval in seconds. @param bLooping Repeats at Time intervals when true.                                |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | bool UKismetSystemLibrary::IsTimerPausedHandle(FTimerHandle Handle);                       | Returns whether Handle identifies a paused timer in the current world.                                               |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | void UKismetSystemLibrary::PauseTimerHandle(FTimerHandle Handle);                          | Pauses the timer identified by Handle in the current world.                                                          |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | void UKismetSystemLibrary::UnPauseTimerHandle(FTimerHandle Handle);                        | Resumes the timer identified by Handle in the current world.                                                         |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | void UKismetSystemLibrary::ClearAndInvalidateTimerHandle(FTimerHandle& Handle);            | Clears the current-world timer and invalidates the caller handle.                                                    |
 * |                                                                                            | @param Handle Timer handle mutated to the invalid state.                                                             |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | bool UKismetSystemLibrary::IsValidTimerHandle(FTimerHandle Handle);                        | Returns whether Handle is valid.                                                                                     |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | bool UKismetSystemLibrary::IsTimerActiveHandle(FTimerHandle Handle);                       | Returns whether Handle identifies an active timer in the current world.                                              |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | bool UKismetSystemLibrary::TimerExistsHandle(FTimerHandle Handle);                         | Returns whether Handle exists in the current world timer manager.                                                    |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | float32 UKismetSystemLibrary::GetTimerElapsedTimeHandle(FTimerHandle Handle);              | Returns elapsed seconds for the timer identified by Handle.                                                          |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | float32 UKismetSystemLibrary::GetTimerRemainingTimeHandle(FTimerHandle Handle);            | Returns remaining seconds for the timer identified by Handle.                                                        |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 */

AS_FORCE_LINK const FAngelscriptBind Bind_SystemTimers(
	TEXT("SystemTimers"),
	EAngelscriptBindPhase::ExplicitBindings,
	[](FAngelscriptBinds& Binds)
	{
		if (!Binds.IsSharedDefinitions())
		{
			return;
		}

		// FTimerHandle layout and lifetime are supplied by UStruct.HostTypeDeclarations/HostBehaviors
		FAngelscriptBinds::FNamespace Namespace(Binds, "UKismetSystemLibrary");
		Binds.BindGlobalFunctionForTarget(
			"FTimerHandle SetTimer(UObject Object, const FString& FunctionName, float32 Time, bool bLooping = false, bool bMaxOncePerFrame = false, float32 InitialStartDelay = 0.f, float32 InitialStartDelayVariance = 0.f)",
			&FAngelscriptSystemTimersBinds::SetTimer);
		Binds.BindGlobalFunctionForTarget("bool IsTimerPausedHandle(FTimerHandle Handle)", &FAngelscriptSystemTimersBinds::IsTimerPaused);
		Binds.BindGlobalFunctionForTarget("void PauseTimerHandle(FTimerHandle Handle)", &FAngelscriptSystemTimersBinds::PauseTimer);
		Binds.BindGlobalFunctionForTarget("void UnPauseTimerHandle(FTimerHandle Handle)", &FAngelscriptSystemTimersBinds::UnpauseTimer);
		Binds.BindGlobalFunctionForTarget(
			"void ClearAndInvalidateTimerHandle(FTimerHandle& Handle)",
			&FAngelscriptSystemTimersBinds::ClearAndInvalidateTimer);
		Binds.BindGlobalFunctionForTarget("bool IsValidTimerHandle(FTimerHandle Handle)", &FAngelscriptSystemTimersBinds::IsValid);
		Binds.BindGlobalFunctionForTarget("bool IsTimerActiveHandle(FTimerHandle Handle)", &FAngelscriptSystemTimersBinds::IsActive);
		Binds.BindGlobalFunctionForTarget("bool TimerExistsHandle(FTimerHandle Handle)", &FAngelscriptSystemTimersBinds::Exists);
		Binds.BindGlobalFunctionForTarget("float32 GetTimerElapsedTimeHandle(FTimerHandle Handle)", &FAngelscriptSystemTimersBinds::GetElapsed);
		Binds.BindGlobalFunctionForTarget("float32 GetTimerRemainingTimeHandle(FTimerHandle Handle)", &FAngelscriptSystemTimersBinds::GetRemaining);
	});

#include "AngelscriptEngine.h"
#include "Kismet/KismetSystemLibrary.h"

FTimerHandle FAngelscriptSystemTimersBinds::SetTimer(
	UObject* Object,
	const FString& FunctionName,
	float Time,
	bool bLooping,
	bool bMaxOncePerFrame,
	float InitialStartDelay,
	float InitialStartDelayVariance)
{
	return UKismetSystemLibrary::K2_SetTimer(
		Object,
		FunctionName,
		Time,
		bLooping,
		bMaxOncePerFrame,
		InitialStartDelay,
		InitialStartDelayVariance);
}

bool FAngelscriptSystemTimersBinds::IsTimerPaused(FTimerHandle Handle)
{
	return UKismetSystemLibrary::K2_IsTimerPausedHandle(FAngelscriptEngine::TryGetCurrentWorldContextObject(), Handle);
}

void FAngelscriptSystemTimersBinds::PauseTimer(FTimerHandle Handle)
{
	UKismetSystemLibrary::K2_PauseTimerHandle(FAngelscriptEngine::TryGetCurrentWorldContextObject(), Handle);
}

void FAngelscriptSystemTimersBinds::UnpauseTimer(FTimerHandle Handle)
{
	UKismetSystemLibrary::K2_UnPauseTimerHandle(FAngelscriptEngine::TryGetCurrentWorldContextObject(), Handle);
}

void FAngelscriptSystemTimersBinds::ClearAndInvalidateTimer(FTimerHandle& Handle)
{
	UKismetSystemLibrary::K2_ClearAndInvalidateTimerHandle(FAngelscriptEngine::TryGetCurrentWorldContextObject(), Handle);
}

bool FAngelscriptSystemTimersBinds::IsValid(FTimerHandle Handle)
{
	return Handle.IsValid();
}

bool FAngelscriptSystemTimersBinds::IsActive(FTimerHandle Handle)
{
	return UKismetSystemLibrary::K2_IsTimerActiveHandle(FAngelscriptEngine::TryGetCurrentWorldContextObject(), Handle);
}

bool FAngelscriptSystemTimersBinds::Exists(FTimerHandle Handle)
{
	return UKismetSystemLibrary::K2_TimerExistsHandle(FAngelscriptEngine::TryGetCurrentWorldContextObject(), Handle);
}

float FAngelscriptSystemTimersBinds::GetElapsed(FTimerHandle Handle)
{
	return UKismetSystemLibrary::K2_GetTimerElapsedTimeHandle(FAngelscriptEngine::TryGetCurrentWorldContextObject(), Handle);
}

float FAngelscriptSystemTimersBinds::GetRemaining(FTimerHandle Handle)
{
	return UKismetSystemLibrary::K2_GetTimerRemainingTimeHandle(FAngelscriptEngine::TryGetCurrentWorldContextObject(), Handle);
}

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_SystemTimers() { return 1; } }
