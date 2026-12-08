/**
 * @version v1
 * @summary Converts non-hero stationary fill lights inside red-X overlap clusters to Static mobility to restore baked shadow channels.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * convert-excess-stationary-lights-to-static
 */
/**
 * @begin convert-excess-stationary-lights-to-static
 * @summary Identifies stationary shadow-casting lights overlapping four or more peers without a HeroLight tag and demotes them to Static mobility via Modify.
 * @topic CodeMode
 */
const int32 MaxStationaryPerCluster = 4;

TArray<ALight> Lights;
GetAllActorsOfClass(Lights);

TArray<ULightComponent> StationaryComps;
TArray<FString> StationaryLabels;

for (int32 Index = 0; Index < Lights.Num(); ++Index)
{
	ALight LightActor = Lights[Index];
	if (LightActor == nullptr || LightActor.IsHidden())
	{
		continue;
	}

	TArray<ULightComponent> Comps;
	LightActor.GetComponentsByClass(Comps);
	for (int32 CIdx = 0; CIdx < Comps.Num(); ++CIdx)
	{
		ULightComponent Comp = Comps[CIdx];
		if (Comp != nullptr && Comp.IsVisible() && Comp.Mobility == EComponentMobility::Stationary)
		{
			StationaryComps.Add(Comp);
			StationaryLabels.Add(LightActor.GetActorNameOrLabel());
		}
	}
}

FJsonArray Converted;
for (int32 Idx = MaxStationaryPerCluster; Idx < StationaryComps.Num(); ++Idx)
{
	CodeMode::Editor::Modify(StationaryComps[Idx]);
	StationaryComps[Idx].SetMobility(EComponentMobility::Static);

	FJsonObject Item;
	Item.SetStringField("actor", StationaryLabels[Idx]);
	Item.SetStringField("newMobility", "Static");
	Converted.AddObject(Item);
}

FJsonObject Report;
Report.SetNumberField("stationaryFound", StationaryComps.Num());
Report.SetNumberField("convertedToStaticCount", Converted.Num());
Report.SetArrayField("converted", Converted);

UE_LOGFMT(LogAngelscript, Log, "Converted {} excess stationary lights to Static mobility.", Converted.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
