/**
 * @summary SystemTimers host API observes merged from Bindings leftovers.
 * @topic Unreal, SystemAndUtilities, GameTest
 */

/**
 * @begin set-timer
 * @summary object is borrowed by the world timer manager until cleared.
 * @topic Deferred
 */
UCLASS()
class UTSSystemTimersMutationHost : UObject
{

bool ObserveSetTimerNominal()
{
	UTSSystemTimersMutationHost Host;
	FTimerHandle SingleShot = UKismetSystemLibrary::SetTimer(Host, FName("NoopTimerCallback"), 0.25);
	bool bSingleShotActive = !UKismetSystemLibrary::IsTimerPausedHandle(SingleShot);
	FTimerHandle Looping = UKismetSystemLibrary::SetTimer(Host, FName("NoopTimerCallback"), 0.5, true);
	bool bLoopingActive = !UKismetSystemLibrary::IsTimerPausedHandle(Looping);
	FTimerHandle Repeated = UKismetSystemLibrary::SetTimer(Host, FName("NoopTimerCallback"), 0.5, true);
	bool bRepeatedActive = !UKismetSystemLibrary::IsTimerPausedHandle(Repeated);
	UKismetSystemLibrary::ClearAndInvalidateTimerHandle(SingleShot);
	UKismetSystemLibrary::ClearAndInvalidateTimerHandle(Looping);
	UKismetSystemLibrary::ClearAndInvalidateTimerHandle(Repeated);
	return bSingleShotActive && bLoopingActive && bRepeatedActive;
}
/** @end */

/**
 * @begin clear-and-invalidate-timer-handle
 * @summary object is borrowed by the world timer manager until cleared.
 * @topic Deferred
 */
UCLASS()
class UTSSystemTimersMutationHost : UObject
{

bool ObserveClearAndInvalidateTimerHandleNominal()
{
	UTSSystemTimersMutationHost Host;
	FTimerHandle Handle = UKismetSystemLibrary::SetTimer(Host, FName("NoopTimerCallback"), 0.5, true);
	bool bBeforeClearPaused = UKismetSystemLibrary::IsTimerPausedHandle(Handle);
	UKismetSystemLibrary::ClearAndInvalidateTimerHandle(Handle);
	bool bAfterClearPaused = UKismetSystemLibrary::IsTimerPausedHandle(Handle);
	UKismetSystemLibrary::ClearAndInvalidateTimerHandle(Handle);
	bool bRepeatedClearPaused = UKismetSystemLibrary::IsTimerPausedHandle(Handle);
	FTimerHandle Empty;
	UKismetSystemLibrary::ClearAndInvalidateTimerHandle(Empty);
	return !bBeforeClearPaused && !bAfterClearPaused && !bRepeatedClearPaused;
}
/** @end */

/**
 * @begin pause-timer-handle
 * @summary Verify SystemTimers pause timer handle behavior.
 * @topic Deferred
 */
UCLASS()
class UTSSystemTimersPauseHost : UObject
{

bool ObservePauseTimerHandleNominal()
{
	FTimerHandle Empty;
	UKismetSystemLibrary::PauseTimerHandle(Empty);
	bool bEmptyPaused = UKismetSystemLibrary::IsTimerPausedHandle(Empty);
	UTSSystemTimersPauseHost Host;
	FTimerHandle Handle = UKismetSystemLibrary::SetTimer(Host, FName("NoopTimerCallback"), 0.5, true);
	UKismetSystemLibrary::PauseTimerHandle(Handle);
	bool bPaused = UKismetSystemLibrary::IsTimerPausedHandle(Handle);
	UKismetSystemLibrary::PauseTimerHandle(Handle);
	bool bRepeatedPause = UKismetSystemLibrary::IsTimerPausedHandle(Handle);
	UKismetSystemLibrary::ClearAndInvalidateTimerHandle(Handle);
	return !bEmptyPaused && bPaused && bRepeatedPause;
}
/** @end */

/**
 * @begin un-pause-timer-handle
 * @summary Verify SystemTimers un pause timer handle behavior.
 * @topic Deferred
 */
UCLASS()
class UTSSystemTimersPauseHost : UObject
{

bool ObserveUnPauseTimerHandleNominal()
{
	FTimerHandle Empty;
	UKismetSystemLibrary::UnPauseTimerHandle(Empty);
	bool bEmptyPaused = UKismetSystemLibrary::IsTimerPausedHandle(Empty);
	UTSSystemTimersPauseHost Host;
	FTimerHandle Handle = UKismetSystemLibrary::SetTimer(Host, FName("NoopTimerCallback"), 0.5, true);
	UKismetSystemLibrary::PauseTimerHandle(Handle);
	bool bPaused = UKismetSystemLibrary::IsTimerPausedHandle(Handle);
	UKismetSystemLibrary::UnPauseTimerHandle(Handle);
	bool bUnpaused = UKismetSystemLibrary::IsTimerPausedHandle(Handle);
	UKismetSystemLibrary::UnPauseTimerHandle(Handle);
	bool bRepeatedUnpause = UKismetSystemLibrary::IsTimerPausedHandle(Handle);
	UKismetSystemLibrary::ClearAndInvalidateTimerHandle(Handle);
	return !bEmptyPaused && bPaused && !bUnpaused && !bRepeatedUnpause;
}
/** @end */

/**
 * @begin is-timer-paused-handle
 * @summary Verify SystemTimers is timer paused handle behavior.
 * @topic Deferred
 */
UCLASS()
class UTSSystemTimersQueryHost : UObject
{

bool ObserveIsTimerPausedHandleNominal()
{
	FTimerHandle Empty;
	bool bEmptyPaused = UKismetSystemLibrary::IsTimerPausedHandle(Empty);
	UTSSystemTimersQueryHost Host;
	FTimerHandle Handle = UKismetSystemLibrary::SetTimer(Host, FName("NoopTimerCallback"), 0.5, true);
	bool bAfterSetPaused = UKismetSystemLibrary::IsTimerPausedHandle(Handle);
	UKismetSystemLibrary::PauseTimerHandle(Handle);
	bool bAfterPausePaused = UKismetSystemLibrary::IsTimerPausedHandle(Handle);
	UKismetSystemLibrary::UnPauseTimerHandle(Handle);
	bool bAfterUnPausePaused = UKismetSystemLibrary::IsTimerPausedHandle(Handle);
	UKismetSystemLibrary::ClearAndInvalidateTimerHandle(Handle);
	bool bAfterClearPaused = UKismetSystemLibrary::IsTimerPausedHandle(Handle);
	return !bEmptyPaused && !bAfterSetPaused && bAfterPausePaused && !bAfterUnPausePaused && !bAfterClearPaused;
}
/** @end */
