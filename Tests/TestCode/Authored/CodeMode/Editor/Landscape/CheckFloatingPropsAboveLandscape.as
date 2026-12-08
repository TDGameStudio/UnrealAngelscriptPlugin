/**
 * @version v1
 * @summary Samples landscape terrain height beneath placed static mesh props to detect floating or deeply buried level dressing assets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-floating-props-above-landscape
 */
/**
 * @begin check-floating-props-above-landscape
 * @summary Queries ALandscapeProxy::GetHeightAtLocation beneath each visible AStaticMeshActor bounding bottom and flags actors floating above 15cm or buried below 80cm.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for landscape floating prop audit.");
}

TArray<ALandscapeProxy> Landscapes;
GetAllActorsOfClass(Landscapes);
if (Landscapes.Num() == 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "No ALandscapeProxy actors found in the current world.");
}

TArray<AStaticMeshActor> MeshActors;
GetAllActorsOfClass(MeshActors);

const float64 FloatingThresholdCm = 15.0;
const float64 BuriedThresholdCm = -80.0;
FJsonArray FloatingProps;
FJsonArray BuriedProps;
int32 SampledCount = 0;

for (int32 Index = 0; Index < MeshActors.Num(); ++Index)
{
	AStaticMeshActor MeshActor = MeshActors[Index];
	if (MeshActor == nullptr || MeshActor.IsHidden() || MeshActor.ActorHasTag(FName("AllowFloating")))
	{
		continue;
	}

	UStaticMeshComponent MeshComp = MeshActor.GetStaticMeshComponent();
	if (MeshComp == nullptr)
	{
		continue;
	}

	FVector BoundsOrigin;
	FVector BoundsExtent;
	MeshActor.GetActorBounds(false, BoundsOrigin, BoundsExtent);
	float64 BottomZ = BoundsOrigin.Z - BoundsExtent.Z;

	FHitResult GroundHit;
	FCollisionQueryParams TraceParams;
	TraceParams.AddIgnoredActor(MeshActor);
	FVector TraceStart = FVector(BoundsOrigin.X, BoundsOrigin.Y, BoundsOrigin.Z + BoundsExtent.Z + 500.0);
	FVector TraceEnd = FVector(BoundsOrigin.X, BoundsOrigin.Y, BottomZ - 5000.0);
	bool bSampled = World.LineTraceSingleByChannel(GroundHit, TraceStart, TraceEnd, ECollisionChannel::ECC_Visibility, TraceParams);
	float64 GroundZ = bSampled ? GroundHit.ImpactPoint.Z : 0.0;

	if (!bSampled)
	{
		continue;
	}

	SampledCount += 1;
	float64 DeltaZ = BottomZ - GroundZ;

	if (DeltaZ > FloatingThresholdCm)
	{
		FJsonObject Item;
		Item.SetStringField("label", MeshActor.GetActorNameOrLabel());
		Item.SetNumberField("heightAboveTerrainCm", DeltaZ);
		FloatingProps.AddObject(Item);
	}
	else if (DeltaZ < BuriedThresholdCm)
	{
		FJsonObject Item;
		Item.SetStringField("label", MeshActor.GetActorNameOrLabel());
		Item.SetNumberField("depthBelowTerrainCm", -DeltaZ);
		BuriedProps.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("landscapeProxyCount", Landscapes.Num());
Report.SetNumberField("sampledStaticMeshCount", SampledCount);
Report.SetNumberField("floatingPropCount", FloatingProps.Num());
Report.SetNumberField("buriedPropCount", BuriedProps.Num());
Report.SetArrayField("floatingProps", FloatingProps);
Report.SetArrayField("buriedProps", BuriedProps);

UE_LOGFMT(LogAngelscript, Log, "Sampled {} mesh actors against {} landscape proxies: {} floating, {} deeply buried.", SampledCount, Landscapes.Num(), FloatingProps.Num(), BuriedProps.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
