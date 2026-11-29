#include "CoreMinimal.h"
#include "Engine/TimerHandle.h"

class UObject;

struct FAngelscriptSystemTimersBinds
{
	static FTimerHandle SetTimer(const UObject* Object, const FName& FunctionName, float Time, bool bLooping);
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
 * System timer-handle binding surface.
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | AngelScript usage signature                                                                | Purpose / parameter notes                                                                                            |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | FTimerHandle System::SetTimer(const UObject Object, const FName& FunctionName,             | Schedules a reflected object function on the object world timer manager.                                             |
 * |     float32 Time, bool bLooping = false);                                                  | @param FunctionName Parameterless reflected function invoked by the timer.                                           |
 * |                                                                                            | @param Time Interval in seconds. @param bLooping Repeats at Time intervals when true.                                |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | bool System::IsTimerPausedHandle(FTimerHandle Handle);                                     | Returns whether Handle identifies a paused timer in the current world.                                               |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | void System::PauseTimerHandle(FTimerHandle Handle);                                        | Pauses the timer identified by Handle in the current world.                                                          |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | void System::UnPauseTimerHandle(FTimerHandle Handle);                                      | Resumes the timer identified by Handle in the current world.                                                         |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | void System::ClearAndInvalidateTimerHandle(FTimerHandle& Handle);                          | Clears the current-world timer and invalidates the caller handle.                                                    |
 * |                                                                                            | @param Handle Timer handle mutated to the invalid state.                                                             |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 */

AS_FORCE_LINK const FAngelscriptBind Bind_SystemTimers(
	TEXT("SystemTimers"),
	EAngelscriptBindPhase::ExplicitBindings,
	[](FAngelscriptBinds& Binds)
	{
		if (Binds.IsHostTarget())
		{
			// FTimerHandle layout and lifetime are supplied by UStruct.HostTypeDeclarations/HostBehaviors.
			FAngelscriptBinds::FNamespace Namespace(Binds, "System");
			Binds.BindGlobalFunctionForTarget(
				"FTimerHandle SetTimer(const UObject Object, const FName& FunctionName, float32 Time, bool bLooping = false)",
				&FAngelscriptSystemTimersBinds::SetTimer);
			Binds.BindGlobalFunctionForTarget("bool IsTimerPausedHandle(FTimerHandle Handle)", &FAngelscriptSystemTimersBinds::IsTimerPaused)
				.WorldContext();
			Binds.BindGlobalFunctionForTarget("void PauseTimerHandle(FTimerHandle Handle)", &FAngelscriptSystemTimersBinds::PauseTimer)
				.WorldContext();
			Binds.BindGlobalFunctionForTarget("void UnPauseTimerHandle(FTimerHandle Handle)", &FAngelscriptSystemTimersBinds::UnpauseTimer)
				.WorldContext();
			Binds.BindGlobalFunctionForTarget(
				"void ClearAndInvalidateTimerHandle(FTimerHandle& Handle)",
				&FAngelscriptSystemTimersBinds::ClearAndInvalidateTimer);
			{
				FAngelscriptBinds::FNamespace LibraryNamespace(Binds, "SystemLibrary");
				Binds.BindGlobalFunctionForTarget("bool IsValidTimerHandle(FTimerHandle Handle)", &FAngelscriptSystemTimersBinds::IsValid);
				Binds.BindGlobalFunctionForTarget("bool IsTimerActiveHandle(FTimerHandle Handle)", &FAngelscriptSystemTimersBinds::IsActive)
					.WorldContext();
				Binds.BindGlobalFunctionForTarget("bool TimerExistsHandle(FTimerHandle Handle)", &FAngelscriptSystemTimersBinds::Exists)
					.WorldContext();
				Binds.BindGlobalFunctionForTarget("float32 GetTimerElapsedTimeHandle(FTimerHandle Handle)", &FAngelscriptSystemTimersBinds::GetElapsed)
					.WorldContext();
				Binds.BindGlobalFunctionForTarget("float32 GetTimerRemainingTimeHandle(FTimerHandle Handle)", &FAngelscriptSystemTimersBinds::GetRemaining)
					.WorldContext();
			}
			return;
		}
		FAngelscriptBinds::FNamespace Namespace(Binds, "System");
		Binds.BindGlobalFunctionForTarget(
			"FTimerHandle SetTimer(const UObject Object, const FName& FunctionName, float32 Time, bool bLooping = false)",
			&FAngelscriptSystemTimersBinds::SetTimer);
		Binds.BindGlobalFunctionForTarget("bool IsTimerPausedHandle(FTimerHandle Handle)", &FAngelscriptSystemTimersBinds::IsTimerPaused)
			.WorldContext();
		Binds.BindGlobalFunctionForTarget("void PauseTimerHandle(FTimerHandle Handle)", &FAngelscriptSystemTimersBinds::PauseTimer)
			.WorldContext();
		Binds.BindGlobalFunctionForTarget("void UnPauseTimerHandle(FTimerHandle Handle)", &FAngelscriptSystemTimersBinds::UnpauseTimer)
			.WorldContext();
		Binds.BindGlobalFunctionForTarget("void ClearAndInvalidateTimerHandle(FTimerHandle& Handle)", &FAngelscriptSystemTimersBinds::ClearAndInvalidateTimer)
			.WorldContext();
	});

#include "AngelscriptEngine.h"
#include "Kismet/KismetSystemLibrary.h"

FTimerHandle FAngelscriptSystemTimersBinds::SetTimer(
	const UObject* Object,
	const FName& FunctionName,
	float Time,
	bool bLooping)
{
	return UKismetSystemLibrary::K2_SetTimer(
		const_cast<UObject*>(Object),
		FunctionName.ToString(),
		Time,
		bLooping,
		false,
		0.f,
		0.f);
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
