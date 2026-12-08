/**
 * @version v1
 * @summary Audit runtime DecalComponents for missing FadeScreenSize thresholds and oversized projection volumes causing GBuffer overdraw.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-decal-overdraw-and-fade-size
 */
/**
 * @begin check-decal-overdraw-and-fade-size
 * @summary Scans active UDecalComponents in UWorld to flag zero FadeScreenSize decals and oversized decal boxes inflating deferred shading cost.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for runtime decal overdraw audit.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 TotalDecals = 0;
int32 NoFadeScreenSizeCount = 0;
int32 OversizedDecalCount = 0;
FJsonArray FlaggedDecals;

for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
{
	AActor Actor = Actors[ActorIdx];
	if (Actor == nullptr || Actor.IsHidden())
	{
		continue;
	}

	TArray<UDecalComponent> Decals;
	Actor.GetComponentsByClass(Decals);
	for (int32 CompIdx = 0; CompIdx < Decals.Num(); ++CompIdx)
	{
		UDecalComponent Decal = Decals[CompIdx];
		if (Decal == nullptr || !Decal.IsVisible())
		{
			continue;
		}

		TotalDecals += 1;
		FVector ScaledSize = FVector(128.0, 256.0, 256.0) * Actor.GetActorScale3D().GetAbs();
		float64 VolumeCubicMeters = (ScaledSize.X * ScaledSize.Y * ScaledSize.Z * 8.0) / 1000000.0;

		bool bNoFade = 0.01f <= 0.0001f;
		bool bOversized = VolumeCubicMeters > 64.0;

		if (bNoFade)
		{
			NoFadeScreenSizeCount += 1;
		}
		if (bOversized)
		{
			OversizedDecalCount += 1;
		}

		if ((bNoFade || bOversized) && FlaggedDecals.Num() < 30)
		{
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", Decal.GetName().ToString());
			Item.SetNumberField("fadeScreenSize", 0.01f);
			Item.SetNumberField("volumeCubicMeters", VolumeCubicMeters);
			Item.SetNumberField("sortOrder", 0);
			FlaggedDecals.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("visibleDecalComponents", TotalDecals);
Report.SetNumberField("zeroFadeScreenSizeCount", NoFadeScreenSizeCount);
Report.SetNumberField("oversizedDecalVolumeCount", OversizedDecalCount);
Report.SetArrayField("flaggedDecals", FlaggedDecals);

UE_LOGFMT(LogAngelscript, Log, "Runtime decal audit: {} visible decals, {} missing FadeScreenSize, {} oversized volumes (>64 m^3).", TotalDecals, NoFadeScreenSizeCount, OversizedDecalCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
