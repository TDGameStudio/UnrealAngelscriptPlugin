/**
 * @version v1
 * @summary Audits all level actors and scene components for negative scale axes that invert winding order and break physics collision.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * detect-negative-scale-level-actors
 */
/**
 * @begin detect-negative-scale-level-actors
 * @summary Scans actor and scene component scales to classify mirrored, double-negative, and triple-negative scale anomalies into a JSON report.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for negative scale audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

FJsonArray Offenders;
int32 SingleAxisMirroredCount = 0;
int32 DoubleNegativeCount = 0;
int32 TripleNegativeCount = 0;
int32 ComponentNegativeCount = 0;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	FVector ActorScale = Actor.GetActorScale3D();
	int32 NegAxes = 0;
	if (ActorScale.X < 0.0)
	{
		NegAxes += 1;
	}
	if (ActorScale.Y < 0.0)
	{
		NegAxes += 1;
	}
	if (ActorScale.Z < 0.0)
	{
		NegAxes += 1;
	}

	TArray<USceneComponent> SceneComps;
	Actor.GetComponentsByClass(SceneComps);
	int32 BadChildComps = 0;
	for (int32 CompIdx = 0; CompIdx < SceneComps.Num(); ++CompIdx)
	{
		USceneComponent Comp = SceneComps[CompIdx];
		if (Comp == nullptr || Comp == Actor.GetRootComponent())
		{
			continue;
		}

		FVector RelScale = Comp.GetComponentTransform().GetScale3D();
		if (RelScale.X < 0.0 || RelScale.Y < 0.0 || RelScale.Z < 0.0)
		{
			BadChildComps += 1;
			ComponentNegativeCount += 1;
		}
	}

	if (NegAxes == 0 && BadChildComps == 0)
	{
		continue;
	}

	FString Parity = "component-only";
	if (NegAxes == 1)
	{
		SingleAxisMirroredCount += 1;
		Parity = "single-axis-inverted";
	}
	else if (NegAxes == 2)
	{
		DoubleNegativeCount += 1;
		Parity = "double-negative";
	}
	else if (NegAxes == 3)
	{
		TripleNegativeCount += 1;
		Parity = "triple-negative-inverted";
	}

	FJsonObject Entry;
	Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
	Entry.SetStringField("className", FString::Format("{}", Actor.GetClass().GetName()));
	Entry.SetStringField("parity", Parity);
	Entry.SetNumberField("scaleX", ActorScale.X);
	Entry.SetNumberField("scaleY", ActorScale.Y);
	Entry.SetNumberField("scaleZ", ActorScale.Z);
	Entry.SetNumberField("negativeChildComponents", BadChildComps);
	Offenders.AddObject(Entry);
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("scannedActors", AllActors.Num());
Report.SetNumberField("singleAxisMirrored", SingleAxisMirroredCount);
Report.SetNumberField("doubleNegative", DoubleNegativeCount);
Report.SetNumberField("tripleNegative", TripleNegativeCount);
Report.SetNumberField("negativeChildComponentsTotal", ComponentNegativeCount);
Report.SetArrayField("offenders", Offenders);

if (Offenders.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} actors with negative scale anomalies in {}.", Offenders.Num(), World.GetName());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} actors passed negative scale audit.", AllActors.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
