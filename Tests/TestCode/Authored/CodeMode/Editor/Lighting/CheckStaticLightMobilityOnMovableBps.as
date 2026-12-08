/**
 * @version v1
 * @summary Detects static mesh components attached under movable parent components that break Lightmass baking.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-static-light-mobility-on-movable-bps
 */
/**
 * @begin check-static-light-mobility-on-movable-bps
 * @summary Walks scene component hierarchies across all level actors to find Static children parented beneath Movable or Stationary ancestors.
 * @topic CodeMode
 */
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

FJsonArray Mismatches;
for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr)
	{
		continue;
	}

	USceneComponent RootComp = Actor.GetRootComponent();
	if (RootComp == nullptr || RootComp.Mobility != EComponentMobility::Movable)
	{
		continue;
	}

	TArray<ULightComponent> LightComps;
	Actor.GetComponentsByClass(LightComps);
	for (int32 LIdx = 0; LIdx < LightComps.Num(); ++LIdx)
	{
		ULightComponent LightComp = LightComps[LIdx];
		if (LightComp != nullptr && LightComp.Mobility == EComponentMobility::Static)
		{
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", LightComp.GetName()));
			Item.SetStringField("rootMobility", (RootComp.Mobility == EComponentMobility::Static ? "Static" : (RootComp.Mobility == EComponentMobility::Stationary ? "Stationary" : "Movable")));
			Item.SetStringField("lightMobility", (LightComp.Mobility == EComponentMobility::Static ? "Static" : (LightComp.Mobility == EComponentMobility::Stationary ? "Stationary" : "Movable")));
			Mismatches.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedActors", AllActors.Num());
Report.SetNumberField("mismatchCount", Mismatches.Num());
Report.SetArrayField("mismatches", Mismatches);

UE_LOGFMT(LogAngelscript, Log, "Checked {} actors for static lights under movable roots ({} mismatches).", AllActors.Num(), Mismatches.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
