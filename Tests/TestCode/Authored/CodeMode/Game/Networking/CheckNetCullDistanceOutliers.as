/**
 * @version v1
 * @summary Audit replicated actor net cull distances to identify pop-in risks and overly large relevance radii.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-net-cull-distance-outliers
 */
/**
 * @begin check-net-cull-distance-outliers
 * @summary Bucket replicated actors by net cull radius and flag actors with extreme short or long cull distances.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for net cull distance audit.");
}

const float32 MinSafeCullCm = 1000.0f;
const float32 MaxNormalCullCm = 50000.0f;

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 CloseBucket = 0;
int32 MediumBucket = 0;
int32 FarBucket = 0;
int32 AlwaysRelevantSkipped = 0;
FJsonArray ShortOutliers;
FJsonArray LongOutliers;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr || Actor.GetRemoteRole() == ENetRole::ROLE_None)
	{
		continue;
	}

	float32 CullDistSq = Actor.GetNetCullDistanceSquared();
	if (CullDistSq <= 0.0f)
	{
		AlwaysRelevantSkipped += 1;
		continue;
	}
	float32 CullDistCm = FMath::Sqrt(CullDistSq);

	if (CullDistCm < 5000.0f)
	{
		CloseBucket += 1;
	}
	else if (CullDistCm <= 25000.0f)
	{
		MediumBucket += 1;
	}
	else
	{
		FarBucket += 1;
	}

	if (CullDistCm > 0.0f && CullDistCm < MinSafeCullCm)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Actor.GetActorNameOrLabel());
		Item.SetStringField("class", Actor.GetClass().GetName().ToString());
		Item.SetNumberField("cullDistanceMeters", CullDistCm / 100.0f);
		ShortOutliers.AddObject(Item);
	}
	else if (CullDistCm > MaxNormalCullCm)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Actor.GetActorNameOrLabel());
		Item.SetStringField("class", Actor.GetClass().GetName().ToString());
		Item.SetNumberField("cullDistanceMeters", CullDistCm / 100.0f);
		LongOutliers.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("closeTierCount", CloseBucket);
Report.SetNumberField("mediumTierCount", MediumBucket);
Report.SetNumberField("farTierCount", FarBucket);
Report.SetNumberField("alwaysRelevantSkipped", AlwaysRelevantSkipped);
Report.SetArrayField("shortCullOutliers", ShortOutliers);
Report.SetArrayField("longCullOutliers", LongOutliers);

UE_LOGFMT(LogAngelscript, Log, "Net cull audit complete: Close={}, Medium={}, Far={}, ShortOutliers={}, LongOutliers={}.", CloseBucket, MediumBucket, FarBucket, ShortOutliers.Num(), LongOutliers.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
