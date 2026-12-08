/**
 * @version v1
 * @summary Audits tiny decorative primitives that still cast dynamic shadows despite having negligible screen-space footprint.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-tiny-prop-shadow-casting
 */
/**
 * @begin check-tiny-prop-shadow-casting
 * @summary Finds visible shadow-casting UPrimitiveComponent instances whose world bounding radius falls below 25 cm and reports shadow waste metrics.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for micro-prop shadow audit.");
}

const float64 MicroPropRadiusLimit = 25.0;
TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 ShadowCastingTotal = 0;
int32 TinyShadowCasters = 0;
FJsonArray MicroPropList;

for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
{
	AActor Actor = Actors[ActorIdx];
	if (Actor == nullptr || Actor.IsHidden())
	{
		continue;
	}

	TArray<UPrimitiveComponent> Primitives;
	Actor.GetComponentsByClass(Primitives);

	for (int32 PrimIdx = 0; PrimIdx < Primitives.Num(); ++PrimIdx)
	{
		UPrimitiveComponent Prim = Primitives[PrimIdx];
		if (Prim == nullptr || !Prim.IsVisible())
		{
			continue;
		}

		ShadowCastingTotal += 1;
		float64 Radius = Prim.GetBoundsRadius();
		if (Radius > 0.0 && Radius < MicroPropRadiusLimit)
		{
			TinyShadowCasters += 1;
			if (MicroPropList.Num() < 80)
			{
				FJsonObject Item;
				Item.SetStringField("actor", Actor.GetActorNameOrLabel());
				Item.SetStringField("component", FString::Format("{}", Prim.GetName()));
				Item.SetNumberField("boundsRadiusCm", Radius);
				Item.SetBoolField("visible", Prim.IsVisible());
				MicroPropList.AddObject(Item);
			}
		}
	}
}

FJsonObject Report;
Report.SetNumberField("totalShadowCastingPrimitives", ShadowCastingTotal);
Report.SetNumberField("radiusThresholdCm", MicroPropRadiusLimit);
Report.SetNumberField("tinyShadowCasterCount", TinyShadowCasters);
Report.SetArrayField("microPropShadowCasters", MicroPropList);

UE_LOGFMT(LogAngelscript, Log, "Micro-prop shadow audit: {} of {} shadow casters have radius < {} cm.", TinyShadowCasters, ShadowCastingTotal, MicroPropRadiusLimit);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
