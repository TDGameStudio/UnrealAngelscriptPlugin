/**
 * @version v1
 * @summary Clamp net update frequency and minimum net update frequency on tagged ambient replicated props based on bounds radius.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * optimize-net-update-frequency-distant-props
 */
/**
 * @begin optimize-net-update-frequency-distant-props
 * @summary Adjust NetUpdateFrequency and MinNetUpdateFrequency on replicated actors tagged AmbientProp according to their root bounds radius.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for ambient prop net frequency tuning.");
}

TArray<AActor> AmbientProps;
GetAllActorsOfClassWithTag(FName("AmbientProp"), AmbientProps);

int32 TunedCount = 0;
FJsonArray Changes;

for (int32 Index = 0; Index < AmbientProps.Num(); ++Index)
{
	AActor Prop = AmbientProps[Index];
	if (Prop == nullptr || Prop.GetRemoteRole() == ENetRole::ROLE_None)
	{
		continue;
	}

	float32 OldFreq = Prop.GetNetUpdateFrequency();
	FVector BoundsOrigin;
	FVector BoundsExtent;
	Prop.GetActorBounds(false, BoundsOrigin, BoundsExtent);
	float32 Radius = float32(BoundsExtent.Size());
	if (Radius <= 0.0f)
	{
		Radius = 100.0f;
	}

	float32 TargetFreq = Radius > 500.0f ? 10.0f : 5.0f;
	if (OldFreq > TargetFreq)
	{
		Prop.SetNetUpdateFrequency(TargetFreq);
		Prop.SetMinNetUpdateFrequency(1.0f);
		TunedCount += 1;

		FJsonObject Item;
		Item.SetStringField("actor", Prop.GetActorNameOrLabel());
		Item.SetNumberField("boundsRadius", Radius);
		Item.SetNumberField("previousHz", OldFreq);
		Item.SetNumberField("newHz", TargetFreq);
		Changes.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("matchedTagActors", AmbientProps.Num());
Report.SetNumberField("tunedCount", TunedCount);
Report.SetArrayField("changes", Changes);

UE_LOGFMT(LogAngelscript, Log, "Tuned NetUpdateFrequency on {} of {} AmbientProp actors.", TunedCount, AmbientProps.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
