/**
 * @version v1
 * @summary SystemTimers host API observes merged from Bindings leftovers.
 * @topic Unreal
 * @topic SystemTimers
 *
 * set-timer
 * clear-and-invalidate-timer-handle
 * pause-timer-handle
 * un-pause-timer-handle
 * is-timer-paused-handle
 */
/**
 * @begin set-timer
 * @summary object is borrowed by the world timer manager until cleared.
 * @topic Unreal
 */
/**
 * @function ObserveSetTimerNominal
 * @summary object is borrowed by the world timer manager until cleared.
 * @covers SystemTimers.set-timer
 * @inputs SystemTimers values exercised by this observe
 * @return true when the observe comparison holds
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
 * @topic Unreal
 */
/**
 * @function ObserveClearAndInvalidateTimerHandleNominal
 * @summary object is borrowed by the world timer manager until cleared.
 * @covers SystemTimers.clear-and-invalidate-timer-handle
 * @inputs SystemTimers values exercised by this observe
 * @return true when the observe comparison holds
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
 * @topic Unreal
 */
/**
 * @function ObservePauseTimerHandleNominal
 * @summary and do not own Handle.
 * @covers SystemTimers.pause-timer-handle
 * @inputs SystemTimers values exercised by this observe
 * @return true when the observe comparison holds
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
 * @topic Unreal
 */
/**
 * @function ObserveUnPauseTimerHandleNominal
 * @summary and do not own Handle.
 * @covers SystemTimers.un-pause-timer-handle
 * @inputs SystemTimers values exercised by this observe
 * @return true when the observe comparison holds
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
 * @topic Unreal
 */
/**
 * @function ObserveIsTimerPausedHandleNominal
 * @summary while the timer is registered.
 * @covers SystemTimers.is-timer-paused-handle
 * @inputs SystemTimers values exercised by this observe
 * @return true when the observe comparison holds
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
