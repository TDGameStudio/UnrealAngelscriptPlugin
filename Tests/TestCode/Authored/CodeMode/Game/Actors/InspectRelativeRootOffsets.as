/**
 * @version v1
 * @summary Measures relative translation offsets of child USceneComponents from their actor root to detect stray far-flung subcomponents.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * inspect-relative-root-offsets
 */
/**
 * @begin inspect-relative-root-offsets
 * @summary Flags non-root USceneComponents whose GetRelativeLocation magnitude exceeds 2500 cm, which often bloats culling bounds and shadow cascades.
 * @topic CodeMode
 */
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

float64 MaxAllowedOffsetCm = 2500.0;
float64 LargestOffsetCm = 0.0;
FJsonArray OutlierComponents;

for (int32 ActorIndex = 0; ActorIndex < AllActors.Num(); ++ActorIndex)
{
	AActor Actor = AllActors[ActorIndex];
	if (Actor == nullptr)
	{
		continue;
	}

	USceneComponent Root = Actor.GetRootComponent();
	TArray<USceneComponent> SceneComps;
	Actor.GetComponentsByClass(SceneComps);
	for (int32 CompIndex = 0; CompIndex < SceneComps.Num(); ++CompIndex)
	{
		USceneComponent Comp = SceneComps[CompIndex];
		if (Comp == nullptr || Comp == Root)
		{
			continue;
		}

		FVector RelLoc = Comp.GetRelativeLocation();
		float64 OffsetCm = RelLoc.Size();
		if (OffsetCm > LargestOffsetCm)
		{
			LargestOffsetCm = OffsetCm;
		}

		if (OffsetCm > MaxAllowedOffsetCm)
		{
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", Comp.GetName()));
			Item.SetNumberField("relativeDistanceCm", OffsetCm);
			Item.SetNumberField("relX", RelLoc.X);
			Item.SetNumberField("relY", RelLoc.Y);
			Item.SetNumberField("relZ", RelLoc.Z);
			OutlierComponents.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("maxAllowedOffsetCm", MaxAllowedOffsetCm);
Report.SetNumberField("largestOffsetCm", LargestOffsetCm);
Report.SetNumberField("outlierCount", OutlierComponents.Num());
Report.SetArrayField("outliers", OutlierComponents);

UE_LOGFMT(LogAngelscript, Log, "Relative offset audit found {} child components farther than {} cm from parent (max: {} cm).", OutlierComponents.Num(), MaxAllowedOffsetCm, LargestOffsetCm);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
