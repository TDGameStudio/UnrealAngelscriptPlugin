/**
 * @version v1
 * @summary Detects deprecated AtmosphericFog actors coexisting with UE5 SkyAtmosphere and recommends migration cleanup.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-atmospheric-fog-legacy-deprecation
 */
/**
 * @begin audit-atmospheric-fog-legacy-deprecation
 * @summary Scans the level for legacy AtmosphericFog actor classes and reports conflicts against modern SkyAtmosphere rigs.
 * @topic CodeMode
 */
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

TArray<ASkyAtmosphere> ModernAtmospheres;
GetAllActorsOfClass(ModernAtmospheres);

FJsonArray LegacyFogActors;
int32 ActiveLegacyCount = 0;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr)
	{
		continue;
	}

	FString ClassName = Actor.GetClass().GetName();
	if (ClassName == "AtmosphericFog" || ClassName.Contains("AtmosphericFog"))
	{
		if (!Actor.IsHidden())
		{
			ActiveLegacyCount += 1;
		}
		FJsonObject Item;
		Item.SetStringField("actor", Actor.GetActorNameOrLabel());
		Item.SetStringField("className", ClassName);
		Item.SetBoolField("hidden", Actor.IsHidden());
		LegacyFogActors.AddObject(Item);
	}
}

bool bCoexistsWithModern = LegacyFogActors.Num() > 0 && ModernAtmospheres.Num() > 0;
if (LegacyFogActors.Num() > 0)
{
	Warning(f"Found {LegacyFogActors.Num()} deprecated AtmosphericFog actors (coexistsWithSkyAtmosphere={bCoexistsWithModern}).");
}
else
{
	Log(f"Zero deprecated AtmosphericFog actors detected ({ModernAtmospheres.Num()} SkyAtmosphere actors active).");
}

FJsonObject Report;
Report.SetNumberField("legacyAtmosphericFogCount", LegacyFogActors.Num());
Report.SetNumberField("activeLegacyCount", ActiveLegacyCount);
Report.SetNumberField("modernSkyAtmosphereCount", ModernAtmospheres.Num());
Report.SetBoolField("coexistsWithSkyAtmosphere", bCoexistsWithModern);
Report.SetArrayField("legacyActors", LegacyFogActors);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
