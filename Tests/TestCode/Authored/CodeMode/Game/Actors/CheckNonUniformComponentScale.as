/**
 * @version v1
 * @summary Audits USceneComponents for non-uniform, negative, or near-zero relative scale vectors that distort child transforms or physics.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-non-uniform-component-scale
 */
/**
 * @begin check-non-uniform-component-scale
 * @summary Inspects GetRelativeScale3D on every USceneComponent in the world and categorizes non-uniform, inverted, and degenerate scales.
 * @topic CodeMode
 */
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 NonUniformCount = 0;
int32 NegativeScaleCount = 0;
int32 NearZeroCount = 0;
FJsonArray Anomalies;

for (int32 ActorIndex = 0; ActorIndex < AllActors.Num(); ++ActorIndex)
{
	AActor Actor = AllActors[ActorIndex];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<USceneComponent> Comps;
	Actor.GetComponentsByClass(Comps);
	for (int32 CompIndex = 0; CompIndex < Comps.Num(); ++CompIndex)
	{
		USceneComponent Comp = Comps[CompIndex];
		if (Comp == nullptr)
		{
			continue;
		}

		FVector Scale = Comp.GetComponentTransform().GetScale3D();
		bool bNegative = (Scale.X < 0.0 || Scale.Y < 0.0 || Scale.Z < 0.0);
		bool bNearZero = (FMath::Abs(Scale.X) < 0.001 || FMath::Abs(Scale.Y) < 0.001 || FMath::Abs(Scale.Z) < 0.001);
		bool bNonUniform = (FMath::Abs(Scale.X - Scale.Y) > 0.01 || FMath::Abs(Scale.Y - Scale.Z) > 0.01 || FMath::Abs(Scale.X - Scale.Z) > 0.01);

		if (!bNegative && !bNearZero && !bNonUniform)
		{
			continue;
		}

		if (bNegative)
		{
			NegativeScaleCount += 1;
		}
		if (bNearZero)
		{
			NearZeroCount += 1;
		}
		if (bNonUniform)
		{
			NonUniformCount += 1;
		}

		FJsonObject Item;
		Item.SetStringField("actor", Actor.GetActorNameOrLabel());
		Item.SetStringField("component", FString::Format("{}", Comp.GetName()));
		Item.SetNumberField("scaleX", Scale.X);
		Item.SetNumberField("scaleY", Scale.Y);
		Item.SetNumberField("scaleZ", Scale.Z);
		Item.SetBoolField("negative", bNegative);
		Item.SetBoolField("nearZero", bNearZero);
		Item.SetBoolField("nonUniform", bNonUniform);
		Anomalies.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("anomalyCount", Anomalies.Num());
Report.SetNumberField("nonUniformCount", NonUniformCount);
Report.SetNumberField("negativeScaleCount", NegativeScaleCount);
Report.SetNumberField("nearZeroCount", NearZeroCount);
Report.SetArrayField("anomalies", Anomalies);

UE_LOGFMT(LogAngelscript, Log, "Relative scale audit found {} anomalies (nonUniform={}, negative={}, nearZero={}).", Anomalies.Num(), NonUniformCount, NegativeScaleCount, NearZeroCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
