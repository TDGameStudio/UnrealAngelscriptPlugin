/**
 * @version v1
 * @summary Audits tagged blocking volumes to detect unintended occlusion of visibility or camera trace channels.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-blocking-volume-visibility-leak
 */
/**
 * @begin check-blocking-volume-visibility-leak
 * @summary Fires visibility and camera line traces through each BlockingVolume actor bounds center to detect unintended trace interception.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for blocking volume trace channel audit.");
}

TArray<AActor> BlockingVolumes;
GetAllActorsOfClassWithTag(FName("BlockingVolume"), BlockingVolumes);

int32 VisibilityBlockingCount = 0;
int32 CameraBlockingCount = 0;
FJsonArray LeakingVolumes;

for (int32 Index = 0; Index < BlockingVolumes.Num(); ++Index)
{
	AActor Volume = BlockingVolumes[Index];
	if (Volume == nullptr)
	{
		continue;
	}

	TArray<UPrimitiveComponent> Prims;
	Volume.GetComponentsByClass(Prims);
	if (Prims.Num() == 0 || Prims[0] == nullptr)
	{
		continue;
	}

	FVector Origin = Prims[0].GetBoundsOrigin();
	FVector Extent = Prims[0].GetBoundsExtent();
	FVector Start = Origin - FVector(Extent.X + 100.0, 0.0, 0.0);
	FVector End = Origin + FVector(Extent.X + 100.0, 0.0, 0.0);

	FCollisionQueryParams Params;
	FHitResult VisHit;
	bool bVisHit = World.LineTraceSingleByChannel(VisHit, Start, End, ECollisionChannel::ECC_Visibility, Params);
	bool bBlocksVis = bVisHit && VisHit.GetActor() == Volume;

	FHitResult CamHit;
	bool bCamHit = World.LineTraceSingleByChannel(CamHit, Start, End, ECollisionChannel::ECC_Camera, Params);
	bool bBlocksCam = bCamHit && CamHit.GetActor() == Volume;

	if (bBlocksVis)
	{
		VisibilityBlockingCount += 1;
	}
	if (bBlocksCam)
	{
		CameraBlockingCount += 1;
	}

	if (bBlocksVis || bBlocksCam)
	{
		FJsonObject Item;
		Item.SetStringField("volume", Volume.GetActorNameOrLabel());
		Item.SetStringField("profile", Prims[0].GetCollisionProfileName().ToString());
		Item.SetBoolField("blocksVisibility", bBlocksVis);
		Item.SetBoolField("blocksCamera", bBlocksCam);
		LeakingVolumes.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("volumesAudited", BlockingVolumes.Num());
Report.SetNumberField("blocksVisibilityCount", VisibilityBlockingCount);
Report.SetNumberField("blocksCameraCount", CameraBlockingCount);
Report.SetArrayField("leakingVolumes", LeakingVolumes);

UE_LOGFMT(LogAngelscript, Log, "Blocking volume trace audit: {} block Visibility, {} block Camera.", VisibilityBlockingCount, CameraBlockingCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
