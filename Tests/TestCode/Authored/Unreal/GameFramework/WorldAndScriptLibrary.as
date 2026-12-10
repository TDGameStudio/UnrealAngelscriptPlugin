/**
 * @summary Verify AngelscriptScriptLibrary global initializer introspection, FQualifiedFrameTime::AsSeconds mixin, and UGameMapsSettings queries.
 * @topic Unreal, GameFramework, GameTest, UnrealApiBind, RuntimeTest
 */

/**
 * @begin script-library-global-initializer-introspection
 * @summary Verify UAngelscriptScriptLibrary::GetNameOfGlobalVariableBeingInitialized, namespace, and module queries during and outside global initialization.
 */
namespace ScriptLibraryProbe
{
	const FString CapturedVarName = UAngelscriptScriptLibrary::GetNameOfGlobalVariableBeingInitialized();
	const FString CapturedNamespace = UAngelscriptScriptLibrary::GetNamespaceOfGlobalVariableBeingInitialized();
	const FString CapturedModuleName = UAngelscriptScriptLibrary::GetModuleNameOfGlobalVariableBeingInitialized();
}

int VerifyGroup()
{
	if (ScriptLibraryProbe::CapturedVarName != "CapturedVarName")
	{
		return 1;
	}

	if (ScriptLibraryProbe::CapturedNamespace != "ScriptLibraryProbe")
	{
		return 2;
	}

	if (ScriptLibraryProbe::CapturedModuleName.IsEmpty())
	{
		return 3;
	}

	// Outside global variable initialization, all three queries return empty strings.
	if (!UAngelscriptScriptLibrary::GetNameOfGlobalVariableBeingInitialized().IsEmpty())
	{
		return 4;
	}
	if (!UAngelscriptScriptLibrary::GetNamespaceOfGlobalVariableBeingInitialized().IsEmpty())
	{
		return 5;
	}
	if (!UAngelscriptScriptLibrary::GetModuleNameOfGlobalVariableBeingInitialized().IsEmpty())
	{
		return 6;
	}

	return 0;
}
/** @end */

/**
 * @begin frame-time-as-seconds-and-game-maps-settings
 * @summary Verify FQualifiedFrameTime::AsSeconds conversion and UGameMapsSettings singleton read queries.
 */
int VerifyGroup()
{
	FFrameTime FrameAt60(FFrameNumber(30), 0.0f);
	FFrameRate Rate60;
	Rate60.Numerator = 60;
	Rate60.Denominator = 1;
	FQualifiedFrameTime Qualified;
	Qualified.Time = FrameAt60;
	Qualified.Rate = Rate60;
	float64 Seconds = Qualified.AsSeconds();
	if (FMath::Abs(Seconds - 0.5) > 0.0001)
	{
		return 1;
	}

	FFrameTime SubFrame(FFrameNumber(15), 0.5f);
	FFrameRate Rate30;
	Rate30.Numerator = 30;
	Rate30.Denominator = 1;
	FQualifiedFrameTime QualifiedSub;
	QualifiedSub.Time = SubFrame;
	QualifiedSub.Rate = Rate30;
	if (FMath::Abs(QualifiedSub.AsSeconds() - (15.5 / 30.0)) > 0.0001)
	{
		return 2;
	}

	UGameMapsSettings MapsSettings = UGameMapsSettings::GetGameMapsSettings();
	if (MapsSettings == nullptr)
	{
		return 3;
	}

	bool bSkipSplitscreen = MapsSettings.GetSkipAssigningGamepadToPlayer1();
	MapsSettings.SetSkipAssigningGamepadToPlayer1(bSkipSplitscreen);

	return 0;
}
/** @end */
