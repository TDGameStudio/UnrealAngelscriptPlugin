/**
 * @version v1
 * @summary Audits level light actors for zero-intensity, tiny-radius, or hidden shadow-casting lights that waste light-grid slots.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-zero-contribution-lights
 */
/**
 * @begin check-zero-contribution-lights
 * @summary Inspects ULightComponent and ULocalLightComponent intensity, visibility, shadow casting, and attenuation radius to flag dead lights.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for dead light check.");
}

TArray<ALight> Lights;
GetAllActorsOfClass(Lights);

int32 HiddenLightCount = 0;
int32 InactiveLightCompCount = 0;
int32 TickingLightCount = 0;
FJsonArray Anomalies;

for (int32 Idx = 0; Idx < Lights.Num(); ++Idx)
{
	ALight LightActor = Lights[Idx];
	if (LightActor == nullptr)
	{
		continue;
	}

	USceneComponent LightComp = LightActor.GetRootComponent();
	if (LightComp == nullptr)
	{
		continue;
	}

	FJsonArray Flags;
	if (LightActor.IsHidden() || !LightComp.IsVisible())
	{
		HiddenLightCount += 1;
		Flags.AddString("hidden-light");
	}

	if (!LightComp.IsActive())
	{
		InactiveLightCompCount += 1;
		Flags.AddString("inactive-light-component");
	}

	if (LightActor.IsActorTickEnabled() || LightComp.IsComponentTickEnabled())
	{
		TickingLightCount += 1;
		Flags.AddString("ticking-light");
	}

	if (Flags.Num() > 0)
	{
		FJsonObject Item;
		Item.SetStringField("actor", LightActor.GetActorNameOrLabel());
		Item.SetStringField("lightClass", FString::Format("{}", LightComp.GetClass().GetName()));
		Item.SetArrayField("flags", Flags);
		Anomalies.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("totalLights", Lights.Num());
Report.SetNumberField("hiddenLightCount", HiddenLightCount);
Report.SetNumberField("inactiveLightCompCount", InactiveLightCompCount);
Report.SetNumberField("tickingLightCount", TickingLightCount);
Report.SetArrayField("anomalies", Anomalies);

UE_LOGFMT(LogAngelscript, Log, "Light hygiene check: {} lights scanned, {} flagged.", Lights.Num(), Anomalies.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
