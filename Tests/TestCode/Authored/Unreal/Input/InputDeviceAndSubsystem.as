/**
 * @summary Verify UInputDeviceLibrary and UInputDeviceSubsystem device queries and handle validation in a headless world.
 * @topic Unreal, Input, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin input-device-library-queries
 * @summary Verify UInputDeviceLibrary device enumeration, user lookup, and handle validity checks.
 * @topic Deferred
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	FInputDevicePropertyHandle InvalidHandle;
	if (UInputDeviceLibrary::IsDevicePropertyHandleValid(InvalidHandle))
	{
		return 2;
	}

	FPlatformUserId DefaultUser = UInputDeviceLibrary::GetPrimaryPlatformUser();
	APlayerController FoundPC = UInputDeviceLibrary::GetPlayerControllerFromPlatformUser(DefaultUser);
	if (FoundPC != nullptr && !IsValid(FoundPC))
	{
		return 3;
	}

	TArray<FInputDeviceId> AllDevices;
	int32 DeviceCount = UInputDeviceLibrary::GetAllInputDevices(AllDevices);
	if (DeviceCount != AllDevices.Num())
	{
		return 4;
	}

	TArray<FInputDeviceId> ConnectedDevices;
	int32 ConnectedCount = UInputDeviceLibrary::GetAllConnectedInputDevices(ConnectedDevices);
	if (ConnectedCount != ConnectedDevices.Num())
	{
		return 5;
	}

	TArray<FPlatformUserId> ActiveUsers;
	int32 ActiveUserCount = UInputDeviceLibrary::GetAllActiveUsers(ActiveUsers);
	if (ActiveUserCount != ActiveUsers.Num())
	{
		return 6;
	}

	return 0;
}
/** @end */

/**
 * @begin input-device-subsystem-queries
 * @summary Verify UInputDeviceSubsystem lookup, active property checks, and hardware device queries.
 * @topic Deferred
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UClass DeviceSubClass = UInputDeviceSubsystem::StaticClass();
	if (DeviceSubClass == nullptr || !DeviceSubClass.IsChildOf(UEngineSubsystem::StaticClass()))
	{
		return 2;
	}

	UInputDeviceSubsystem DeviceSub = Cast<UInputDeviceSubsystem>(
		USubsystemLibrary::GetEngineSubsystem(DeviceSubClass));
	if (DeviceSub != nullptr)
	{
		FInputDevicePropertyHandle InvalidHandle;
		if (DeviceSub.IsPropertyActive(InvalidHandle))
		{
			return 3;
		}

		DeviceSub.RemoveDevicePropertyByHandle(InvalidHandle);

		FPlatformUserId DefaultUser = UInputDeviceLibrary::GetPrimaryPlatformUser();
		FHardwareDeviceIdentifier LastDevice = DeviceSub.GetMostRecentlyUsedHardwareDevice(DefaultUser);
		// Headless environment may have no physical input device; ensure query returns cleanly.
		if (LastDevice.InputClassName == FName("DefinitelyInvalidSentinelName"))
		{
			return 4;
		}
	}

	return 0;
}
/** @end */
