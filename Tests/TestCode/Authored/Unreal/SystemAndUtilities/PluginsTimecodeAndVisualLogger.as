/**
 * @summary Verify UPluginBlueprintLibrary, UTimecodeProvider, UVisualLoggerKismetLibrary, UUniversalObjectLocatorScriptingExtensions, and UFieldNotificationLibrary.
 * @topic Unreal, SystemAndUtilities, GameTest, UnrealApiBind, RuntimeTest
 */

/**
 * @begin plugin-blueprint-library-queries
 * @summary Verify UPluginBlueprintLibrary enabled plugin enumeration and plugin path queries for the Angelscript plugin.
 */
int VerifyGroup()
{
	TArray<FString> EnabledPlugins = UPluginBlueprintLibrary::GetEnabledPluginNames();
	if (EnabledPlugins.Num() > 0)
	{
		FString BaseDir;
		if (!UPluginBlueprintLibrary::GetPluginBaseDir(EnabledPlugins[0], BaseDir) || BaseDir.IsEmpty())
		{
			return 1;
		}
		FString ContentDir;
		UPluginBlueprintLibrary::GetPluginContentDir(EnabledPlugins[0], ContentDir);
		FString MountedPath;
		UPluginBlueprintLibrary::GetPluginMountedAssetPath(EnabledPlugins[0], MountedPath);
	}

	FString MissingDir;
	if (UPluginBlueprintLibrary::GetPluginBaseDir("DefinitelyMissingPlugin_Authored", MissingDir))
	{
		return 4;
	}

	return 0;
}
/** @end */

/**
 * @begin timecode-visual-logger-and-locator
 * @summary Verify UTimecodeProvider state queries, UVisualLoggerKismetLibrary safe logging, and UUniversalObjectLocatorScriptingExtensions empty checks.
 */
int VerifyGroup()
{
	USystemTimeTimecodeProvider Provider = Cast<USystemTimeTimecodeProvider>(
		NewObject(GetTransientPackage(), USystemTimeTimecodeProvider::StaticClass(), NAME_None, true));
	if (Provider == nullptr)
	{
		return 1;
	}

	FTimecode CurrentTC = Provider.GetTimecode();
	FFrameRate Rate = Provider.GetFrameRate();
	ETimecodeProviderSynchronizationState SyncState = Provider.GetSynchronizationState();
	if (Rate.Numerator <= 0 || CurrentTC.Hours < 0)
	{
		return 2;
	}
	if (SyncState == ETimecodeProviderSynchronizationState::Error)
	{
		return 3;
	}

	UVisualLoggerKismetLibrary::EnableRecording(false);
	UVisualLoggerKismetLibrary::RedirectVislog(Provider, Provider);

	FUniversalObjectLocator EmptyLocator;
	if (!UUniversalObjectLocatorScriptingExtensions::IsEmpty(EmptyLocator))
	{
		return 5;
	}

	FFieldNotificationId EmptyFieldId;
	if (EmptyFieldId.FieldName != NAME_None)
	{
		return 6;
	}

	return 0;
}
/** @end */
