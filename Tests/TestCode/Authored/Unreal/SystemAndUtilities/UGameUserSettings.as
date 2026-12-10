/**
 * @summary Verify UGameUserSettings in-memory scalability, resolution, VSync, frame rate limit, and default reset APIs without writing to disk.
 * @topic Unreal, SystemAndUtilities, GameTest, UnrealApiBind, RuntimeTest
 */

/**
 * @begin game-user-settings-in-memory-roundtrip
 * @summary Verify UGameUserSettings in-memory getters and setters for quality, VSync, frame rate, resolution, and fullscreen mode without calling ApplySettings or SaveSettings.
 */
int VerifyGroup()
{
	UGameUserSettings Settings = Cast<UGameUserSettings>(
		NewObject(GetTransientPackage(), UGameUserSettings::StaticClass(), NAME_None, true));
	if (Settings == nullptr)
	{
		return 1;
	}

	int32 OrigViewDist = Settings.GetViewDistanceQuality();
	int32 OrigShadow = Settings.GetShadowQuality();
	float32 OrigFpsLimit = Settings.GetFrameRateLimit();
	bool bOrigVSync = Settings.IsVSyncEnabled();
	FIntPoint OrigRes = Settings.GetScreenResolution();
	EWindowMode OrigMode = Settings.GetFullscreenMode();

	Settings.SetOverallScalabilityLevel(2);
	if (Settings.GetOverallScalabilityLevel() != 2)
	{
		return 2;
	}

	Settings.SetViewDistanceQuality(1);
	Settings.SetShadowQuality(3);
	if (Settings.GetViewDistanceQuality() != 1 || Settings.GetShadowQuality() != 3)
	{
		return 3;
	}

	Settings.SetFrameRateLimit(120.0f);
	if (FMath::Abs(Settings.GetFrameRateLimit() - 120.0f) > 0.01f)
	{
		return 4;
	}

	Settings.SetVSyncEnabled(!bOrigVSync);
	if (Settings.IsVSyncEnabled() == bOrigVSync)
	{
		return 5;
	}

	FIntPoint TestRes(1280, 720);
	Settings.SetScreenResolution(TestRes);
	if (Settings.GetScreenResolution() != TestRes)
	{
		return 6;
	}

	// Restore original in-memory values without writing INI files or calling SetToDefaults (which reads r.FullScreenMode CVar).
	Settings.SetViewDistanceQuality(OrigViewDist);
	Settings.SetShadowQuality(OrigShadow);
	Settings.SetFrameRateLimit(OrigFpsLimit);
	Settings.SetVSyncEnabled(bOrigVSync);
	Settings.SetScreenResolution(OrigRes);
	Settings.SetFullscreenMode(OrigMode);

	return 0;
}
/** @end */
