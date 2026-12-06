/**
 * @version v1
 * @summary Estimates intervening wall thickness between sound emitters and listener probes using bidirectional line traces.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * inspect-audio-occlusion-wall-thickness
 */
/**
 * @begin inspect-audio-occlusion-wall-thickness
 * @summary Casts forward and reverse WorldStatic line traces between SoundEmitter and ListenerProbe actors to compute acoustic wall thickness.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for audio occlusion thickness audit.");
}

TArray<AActor> Emitters;
GetAllActorsOfClassWithTag(n"SoundEmitter", Emitters);

TArray<AActor> Listeners;
GetAllActorsOfClassWithTag(n"ListenerProbe", Listeners);

const float64 MaxAcousticRangeCm = 4000.0;
int32 DirectPaths = 0;
int32 OccludedPaths = 0;
FJsonArray OcclusionEntries;

for (int32 EIdx = 0; EIdx < Emitters.Num(); ++EIdx)
{
	AActor Emitter = Emitters[EIdx];
	if (Emitter == nullptr)
	{
		continue;
	}

	FVector EmitLoc = Emitter.GetActorLocation();
	for (int32 LIdx = 0; LIdx < Listeners.Num(); ++LIdx)
	{
		AActor Listener = Listeners[LIdx];
		if (Listener == nullptr)
		{
			continue;
		}

		FVector ListenLoc = Listener.GetActorLocation();
		float64 TotalDist = (ListenLoc - EmitLoc).Size();
		if (TotalDist > MaxAcousticRangeCm || TotalDist < 1.0)
		{
			continue;
		}

		FCollisionQueryParams Params;
		Params.AddIgnoredActor(Emitter);
		Params.AddIgnoredActor(Listener);

		FHitResult ForwardHit;
		bool bFwd = System::LineTraceSingleByChannel(ForwardHit, EmitLoc, ListenLoc, ECollisionChannel::ECC_WorldStatic, Params);
		if (!bFwd)
		{
			DirectPaths += 1;
			continue;
		}

		FHitResult ReverseHit;
		bool bRev = System::LineTraceSingleByChannel(ReverseHit, ListenLoc, EmitLoc, ECollisionChannel::ECC_WorldStatic, Params);
		float64 WallThickness = bRev ? (ReverseHit.ImpactPoint - ForwardHit.ImpactPoint).Size() : 0.0;

		OccludedPaths += 1;
		FJsonObject Entry;
		Entry.SetStringField("emitter", Emitter.GetActorNameOrLabel());
		Entry.SetStringField("listener", Listener.GetActorNameOrLabel());
		Entry.SetNumberField("distanceCm", TotalDist);
		Entry.SetNumberField("estimatedThicknessCm", WallThickness);
		OcclusionEntries.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("emitters", Emitters.Num());
Report.SetNumberField("listeners", Listeners.Num());
Report.SetNumberField("directPaths", DirectPaths);
Report.SetNumberField("occludedPaths", OccludedPaths);
Report.SetArrayField("occlusions", OcclusionEntries);

Log(f"Audio occlusion wall-thickness audit: {DirectPaths} direct paths, {OccludedPaths} occluded paths measured.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
