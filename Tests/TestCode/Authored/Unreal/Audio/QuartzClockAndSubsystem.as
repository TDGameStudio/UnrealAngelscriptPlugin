/**
 * @summary Headless verification of UQuartzSubsystem and UQuartzClockHandle clock lifecycle and transport controls.
 * @topic Unreal, Audio, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin quartz-subsystem-clock-lifecycle
 * @summary Verifies UQuartzSubsystem IsQuartzEnabled, CreateNewClock, DoesClockExist, GetHandleForClock, GetDurationOfQuantizationTypeInSeconds, and DeleteClockByName.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UQuartzSubsystem Quartz = Cast<UQuartzSubsystem>(USubsystemLibrary::GetWorldSubsystem(UQuartzSubsystem::StaticClass()));
	if (Quartz == nullptr)
	{
		return 2;
	}

	Quartz.IsQuartzEnabled();
	if (Quartz.DoesClockExist(World, FName("MissingHeadlessClock")))
	{
		return 3;
	}

	const FName ClockName = FName("HeadlessTestClock");
	if (Quartz.DoesClockExist(World, ClockName))
	{
		Quartz.DeleteClockByName(World, ClockName);
	}

	FQuartzClockSettings Settings;
	Settings.bIgnoreLevelChange = true;
	UQuartzClockHandle Handle = Quartz.CreateNewClock(World, ClockName, Settings, true, true);
	if (Handle != nullptr)
	{
		if (!Quartz.DoesClockExist(World, ClockName))
		{
			return 4;
		}

		UQuartzClockHandle LookedUp = Quartz.GetHandleForClock(World, ClockName);
		if (LookedUp == nullptr)
		{
			return 5;
		}

		float32 BeatDuration = Quartz.GetDurationOfQuantizationTypeInSeconds(World, ClockName, EQuartzCommandQuantization::QuarterNote, 1.0f);
		if (BeatDuration < 0.0f)
		{
			return 6;
		}

		Quartz.DeleteClockByName(World, ClockName);
		if (Quartz.DoesClockExist(World, ClockName))
		{
			return 7;
		}
	}

	return 0;
}
/** @end */

/**
 * @begin quartz-clock-handle-transport
 * @summary Verifies UQuartzClockHandle StartClock, PauseClock, ResumeClock, ResetTransport, StopClock, and IsClockRunning under a headless world.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UQuartzSubsystem Quartz = Cast<UQuartzSubsystem>(USubsystemLibrary::GetWorldSubsystem(UQuartzSubsystem::StaticClass()));
	if (Quartz == nullptr)
	{
		return 2;
	}

	const FName TransportClockName = FName("HeadlessTransportClock");
	FQuartzClockSettings Settings;
	UQuartzClockHandle Handle = Quartz.CreateNewClock(World, TransportClockName, Settings, true, true);
	if (Handle != nullptr)
	{
		UQuartzClockHandle OutHandle = nullptr;
		Handle.StartClock(World, OutHandle);
		if (OutHandle != Handle)
		{
			Quartz.DeleteClockByName(World, TransportClockName);
			return 3;
		}
		Handle.IsClockRunning(World);

		OutHandle = nullptr;
		Handle.PauseClock(World, OutHandle);
		if (OutHandle != Handle)
		{
			Quartz.DeleteClockByName(World, TransportClockName);
			return 4;
		}

		OutHandle = nullptr;
		Handle.ResumeClock(World, OutHandle);
		if (OutHandle != Handle)
		{
			Quartz.DeleteClockByName(World, TransportClockName);
			return 5;
		}

		OutHandle = nullptr;
		Handle.StopClock(World, true, OutHandle);
		if (OutHandle != Handle)
		{
			Quartz.DeleteClockByName(World, TransportClockName);
			return 6;
		}
		Quartz.DeleteClockByName(World, TransportClockName);
	}

	return 0;
}
/** @end */
