/**
 * @summary FPlatformProcess host API observes merged from Bindings leftovers.
 * @topic Unreal, CoreStructs, PlatformAndIO, GameTest
 */

/**
 * @begin user-dir
 * @summary setup failure.
 */
bool ObserveUserDirNominal()
{
	return FPlatformProcess::UserDir().Len() > 0;
}
/** @end */

/**
 * @begin user-settings-dir
 * @summary setup failure.
 */
bool ObserveUserSettingsDirNominal()
{
	return FPlatformProcess::UserSettingsDir().Len() > 0;
}
/** @end */

/**
 * @begin user-temp-dir
 * @summary setup failure.
 */
bool ObserveUserTempDirNominal()
{
	return FPlatformProcess::UserTempDir().Len() > 0;
}
/** @end */

/**
 * @begin application-settings-dir
 * @summary setup failure.
 */
bool ObserveApplicationSettingsDirNominal()
{
	return FPlatformProcess::ApplicationSettingsDir().Len() > 0;
}
/** @end */

/**
 * @begin executable-path
 * @summary setup failure.
 */
bool ObserveExecutablePathNominal()
{
	return FPlatformProcess::ExecutablePath().Len() > 0;
}
/** @end */

/**
 * @begin executable-name
 * @summary setup failure.
 */
bool ObserveExecutableNameNominal()
{
	return FPlatformProcess::ExecutableName().Len() > 0;
}
/** @end */

/**
 * @begin current-working-directory
 * @summary setup failure.
 */
bool ObserveCurrentWorkingDirectoryNominal()
{
	return FPlatformProcess::CurrentWorkingDirectory().Len() > 0;
}
/** @end */

/**
 * @begin launch-url
 * @summary setup failure.
 * @topic Deferred
 */
bool ObserveLaunchURLNominal(bool bAllowLaunch)
{
	if (!bAllowLaunch)
	{
		throw("TS_FPlatformProcess_NamespaceAndGlobalFunctions_01 setup: LaunchURL requires SubprocessOnly host");
	}
	FString EmptyUrl;
	FString EmptyParams;
	FPlatformProcess::LaunchURL(EmptyUrl);
	FPlatformProcess::LaunchURL(EmptyUrl, EmptyParams);
	FString OutError = "Sentinel";
	FPlatformProcess::LaunchURL(EmptyUrl, EmptyParams, OutError);
	return OutError != "Sentinel";
}
/** @end */

/**
 * @begin computer-name
 * @summary setup failure.
 */
bool ObserveComputerNameNominal()
{
	return FPlatformProcess::ComputerName().Len() > 0;
}
/** @end */

/**
 * @begin user-name
 * @summary own OS identity.
 */
bool ObserveUserNameNominal()
{
	FString Empty;
	FString Name = FPlatformProcess::UserName();
	return Name.Len() > 0 && Empty.IsEmpty();
}
/** @end */

/**
 * @begin game-bundle-id
 * @summary own OS identity.
 */
bool ObserveGameBundleIdNominal()
{
	FString Empty;
	FString Id = FPlatformProcess::GameBundleId();
	FString Again = FPlatformProcess::GameBundleId();
	return Id == Again && Empty.IsEmpty();
}
/** @end */

/**
 * @begin can-launch-url
 * @summary borrowed.
 * @topic Deferred
 */
bool ObserveCanLaunchURLNominal()
{
	bool bHttps = FPlatformProcess::CanLaunchURL("https://example.com");
	bool bEmpty = FPlatformProcess::CanLaunchURL("");
	bool bInvalid = FPlatformProcess::CanLaunchURL("not-a-protocol");
	return bHttps && !bEmpty && !bInvalid;
}
/** @end */
