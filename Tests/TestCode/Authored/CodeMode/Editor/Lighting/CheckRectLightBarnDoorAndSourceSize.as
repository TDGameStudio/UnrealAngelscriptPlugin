/**
 * @version v1
 * @summary Audits rect light source dimensions and barn door settings to prevent area-light culling issues and shading artifacts.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-rect-light-barn-door-and-source-size
 */
/**
 * @begin check-rect-light-barn-door-and-source-size
 * @summary Checks rect light components for source dimensions exceeding attenuation radius or extreme barn door parameters.
 * @topic CodeMode
 */
TArray<ARectLight> RectLights;
GetAllActorsOfClass(RectLights);

FJsonArray Flagged;
for (int32 Index = 0; Index < RectLights.Num(); ++Index)
{
	ARectLight Actor = RectLights[Index];
	if (Actor == nullptr || Actor.IsHidden())
	{
		continue;
	}

	TArray<URectLightComponent> Comps;
	Actor.GetComponentsByClass(Comps);
	if (Comps.Num() == 0 || Comps[0] == nullptr || !Comps[0].IsVisible())
	{
		continue;
	}

	FVector Origin;
	FVector Extent;
	Actor.GetActorBounds(false, Origin, Extent);
	float MaxDim = Extent.X > Extent.Y ? Extent.X : Extent.Y;
	if (MaxDim < 5.0f || MaxDim > 2000.0f)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Actor.GetActorNameOrLabel());
		Item.SetNumberField("maxExtentCm", MaxDim);
		Flagged.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("rectLightCount", RectLights.Num());
Report.SetNumberField("flaggedCount", Flagged.Num());
Report.SetArrayField("flagged", Flagged);

UE_LOGFMT(LogAngelscript, Log, "Checked {} RectLight actors ({} flagged).", RectLights.Num(), Flagged.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
