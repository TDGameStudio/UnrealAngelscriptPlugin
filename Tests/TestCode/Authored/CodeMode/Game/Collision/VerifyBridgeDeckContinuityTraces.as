/**
 * @version v1
 * @summary Samples a 2D grid of downward traces across bridge spans to detect missing deck collision planks or surface holes.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * verify-bridge-deck-continuity-traces
 */
/**
 * @begin verify-bridge-deck-continuity-traces
 * @summary Probes a 5x3 horizontal grid of downward WorldStatic traces over each BridgeSpan actor to catch deck collision holes.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for bridge deck continuity audit.");
}

TArray<AActor> Bridges;
GetAllActorsOfClassWithTag(FName("BridgeSpan"), Bridges);

const int32 LengthSamples = 5;
const int32 WidthSamples = 3;
int32 TotalGridProbes = 0;
int32 MissingDeckHits = 0;
FJsonArray Holes;

for (int32 Index = 0; Index < Bridges.Num(); ++Index)
{
	AActor Bridge = Bridges[Index];
	if (Bridge == nullptr)
	{
		continue;
	}

	TArray<UPrimitiveComponent> Prims;
	Bridge.GetComponentsByClass(Prims);
	if (Prims.Num() == 0 || Prims[0] == nullptr)
	{
		continue;
	}

	FVector Origin = Prims[0].GetBoundsOrigin();
	FVector Extent = Prims[0].GetBoundsExtent();
	float64 TopZ = Origin.Z + Extent.Z + 80.0;
	float64 BottomZ = Origin.Z - Extent.Z - 40.0;

	for (int32 IX = 0; IX < LengthSamples; ++IX)
	{
		float64 AlphaX = (float64(IX) / float64(LengthSamples - 1)) * 2.0 - 1.0;
		for (int32 IY = 0; IY < WidthSamples; ++IY)
		{
			float64 AlphaY = (float64(IY) / float64(WidthSamples - 1)) * 2.0 - 1.0;
			FVector ProbeXY = Origin + FVector(AlphaX * Extent.X * 0.85, AlphaY * Extent.Y * 0.75, 0.0);

			TotalGridProbes += 1;
			FCollisionQueryParams Params;
			FHitResult Hit;
			bool bHit = World.LineTraceSingleByChannel(
				Hit,
				FVector(ProbeXY.X, ProbeXY.Y, TopZ),
				FVector(ProbeXY.X, ProbeXY.Y, BottomZ),
				ECollisionChannel::ECC_WorldStatic,
				Params
			);

			if (!bHit)
			{
				MissingDeckHits += 1;
				FJsonObject Hole;
				Hole.SetStringField("bridge", Bridge.GetActorNameOrLabel());
				Hole.SetNumberField("gridX", IX);
				Hole.SetNumberField("gridY", IY);
				Hole.SetNumberField("worldX", ProbeXY.X);
				Hole.SetNumberField("worldY", ProbeXY.Y);
				Holes.AddObject(Hole);
			}
		}
	}
}

FJsonObject Report;
Report.SetNumberField("bridgesAudited", Bridges.Num());
Report.SetNumberField("totalGridProbes", TotalGridProbes);
Report.SetNumberField("missingDeckHits", MissingDeckHits);
Report.SetArrayField("holes", Holes);

if (MissingDeckHits > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} missing deck collision probes across {} bridges.", MissingDeckHits, Bridges.Num());
}
UE_LOGFMT(LogAngelscript, Log, "Bridge deck continuity audit ran {} probes; {} missed solid deck geometry.", TotalGridProbes, MissingDeckHits);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
