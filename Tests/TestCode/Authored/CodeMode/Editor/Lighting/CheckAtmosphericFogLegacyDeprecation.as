/**
 * @version v1
 * @summary Detects deprecated AtmosphericFog actors coexisting with UE5 SkyAtmosphere and recommends migration cleanup.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-atmospheric-fog-legacy-deprecation
 */
/**
 * @begin check-atmospheric-fog-legacy-deprecation
 * @summary Scans the level for legacy AtmosphericFog actor classes and reports conflicts against modern SkyAtmosphere rigs.
 * @topic CodeMode
 */
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

TArray<ASkyAtmosphere> ModernAtmospheres;
GetAllActorsOfClass(ModernAtmospheres);

FJsonArray LegacyFogs;
for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr || Actor.GetClass() == nullptr)
	{
		continue;
	}

	FString ClassName = FString::Format("{}", Actor.GetClass().GetName());
	if (ClassName.Contains("AtmosphericFog"))
	{
		FJsonObject Item;
		Item.SetStringField("actor", Actor.GetActorNameOrLabel());
		Item.SetStringField("className", ClassName);
		Item.SetBoolField("hidden", Actor.IsHidden());
		LegacyFogs.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("legacyAtmosphericFogCount", LegacyFogs.Num());
Report.SetNumberField("skyAtmosphereCount", ModernAtmospheres.Num());
Report.SetArrayField("legacyFogs", LegacyFogs);

UE_LOGFMT(LogAngelscript, Log, "Checked atmospheric fog deprecation: {} legacy fogs, {} SkyAtmosphere actors.", LegacyFogs.Num(), ModernAtmospheres.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
