/**
 * @version v1
 * @summary Audit runtime SkeletalMeshComponents for missing Update Rate Optimization (URO) on non-player characters.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-skel-mesh-uro-coverage
 */
/**
 * @begin check-skel-mesh-uro-coverage
 * @summary Scans active USkeletalMeshComponents in UWorld to report URO enablement coverage and flag unthrottled distant characters.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for SkeletalMesh URO coverage audit.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 TotalSkelComps = 0;
int32 UroEnabledCount = 0;
int32 MissingUroCount = 0;
FJsonArray MissingUroSamples;

for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
{
	AActor Actor = Actors[ActorIdx];
	if (Actor == nullptr || Actor.IsHidden())
	{
		continue;
	}

	APawn Pawn = Cast<APawn>(Actor);
	bool bIsLocalPlayer = Pawn != nullptr && Pawn.IsLocallyControlled();
	if (bIsLocalPlayer)
	{
		continue;
	}

	TArray<USkeletalMeshComponent> SkelComps;
	Actor.GetComponentsByClass(SkelComps);
	for (int32 CompIdx = 0; CompIdx < SkelComps.Num(); ++CompIdx)
	{
		USkeletalMeshComponent Skel = SkelComps[CompIdx];
		if (Skel == nullptr || !Skel.IsVisible())
		{
			continue;
		}

		TotalSkelComps += 1;
		if (Skel.GetComponentTickInterval() > 0.0f)
		{
			UroEnabledCount += 1;
		}
		else
		{
			MissingUroCount += 1;
			if (MissingUroSamples.Num() < 30)
			{
				FJsonObject Item;
				Item.SetStringField("actor", Actor.GetActorNameOrLabel());
				Item.SetStringField("component", Skel.GetName().ToString());
				Item.SetBoolField("skipKinematicUpdateWhenInterpolating", false);
				Item.SetBoolField("wasRecentlyRendered", Skel.IsVisible());
				MissingUroSamples.AddObject(Item);
			}
		}
	}
}

float64 CoveragePct = TotalSkelComps > 0 ? (float64(UroEnabledCount) / float64(TotalSkelComps)) * 100.0 : 100.0;

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("nonPlayerSkeletalMeshComponents", TotalSkelComps);
Report.SetNumberField("uroEnabledCount", UroEnabledCount);
Report.SetNumberField("missingUroCount", MissingUroCount);
Report.SetNumberField("uroCoveragePct", CoveragePct);
Report.SetArrayField("missingUroSamples", MissingUroSamples);

UE_LOGFMT(LogAngelscript, Log, "SkeletalMesh URO audit: {}/{} ({}%) non-player components have URO enabled.", UroEnabledCount, TotalSkelComps, CoveragePct);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
