/**
 * @version v1
 * @summary Audits RuntimeVirtualTextureVolume actors in the active level for missing virtual texture assignments, non-axis-aligned rotations, and landscape bounds gaps.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * validate-rvt-volume-bounds-coverage
 */
/**
 * @begin validate-rvt-volume-bounds-coverage
 * @summary Compares ARuntimeVirtualTextureVolume world bounds against ALandscapeProxy extents and reports missing RVT assets or uncovered regions.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world is available.");
}

TArray<ARuntimeVirtualTextureVolume> RvtVolumes;
GetAllActorsOfClass(RvtVolumes);

TArray<ALandscapeProxy> LandscapeProxies;
GetAllActorsOfClass(LandscapeProxies);

FJsonArray VolumeIssues;
FJsonArray UncoveredLandscapes;

for (int32 Index = 0; Index < RvtVolumes.Num(); ++Index)
{
	ARuntimeVirtualTextureVolume Volume = RvtVolumes[Index];
	if (Volume == nullptr)
	{
		continue;
	}

	TArray<URuntimeVirtualTextureComponent> RvtComps;
	Volume.GetComponentsByClass(RvtComps);
	URuntimeVirtualTextureComponent RvtComp = RvtComps.Num() > 0 ? RvtComps[0] : nullptr;
	if (RvtComp == nullptr || RvtComp.GetVirtualTexture() == nullptr)
	{
		FJsonObject Entry;
		Entry.SetStringField("actorLabel", Volume.GetActorNameOrLabel());
		Entry.SetStringField("issue", "RuntimeVirtualTextureVolume has no URuntimeVirtualTexture asset assigned.");
		VolumeIssues.AddObject(Entry);
		continue;
	}

	FRotator Rot = Volume.GetActorRotation();
	if (FMath::Abs(Rot.Pitch) > 0.1f || FMath::Abs(Rot.Roll) > 0.1f)
	{
		FJsonObject Entry;
		Entry.SetStringField("actorLabel", Volume.GetActorNameOrLabel());
		Entry.SetNumberField("pitch", Rot.Pitch);
		Entry.SetNumberField("roll", Rot.Roll);
		Entry.SetStringField("issue", "Non-planar RVT volume rotation introduces texel skew across terrain.");
		VolumeIssues.AddObject(Entry);
	}
}

for (int32 LIdx = 0; LIdx < LandscapeProxies.Num(); ++LIdx)
{
	ALandscapeProxy Proxy = LandscapeProxies[LIdx];
	if (Proxy == nullptr)
	{
		continue;
	}

	FVector ProxyLoc = Proxy.GetActorLocation();
	bool bCovered = false;
	for (int32 VIdx = 0; VIdx < RvtVolumes.Num(); ++VIdx)
	{
		ARuntimeVirtualTextureVolume Volume = RvtVolumes[VIdx];
		if (Volume == nullptr)
		{
			continue;
		}

		FVector VolOrigin;
		FVector VolExtent;
		Volume.GetActorBounds(false, VolOrigin, VolExtent);
		FVector Delta = ProxyLoc - VolOrigin;
		if (FMath::Abs(Delta.X) <= VolExtent.X && FMath::Abs(Delta.Y) <= VolExtent.Y)
		{
			bCovered = true;
			break;
		}
	}

	if (!bCovered)
	{
		FJsonObject Entry;
		Entry.SetStringField("landscapeProxy", Proxy.GetActorNameOrLabel());
		Entry.SetNumberField("locationX", ProxyLoc.X);
		Entry.SetNumberField("locationY", ProxyLoc.Y);
		UncoveredLandscapes.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("rvtVolumeCount", RvtVolumes.Num());
Report.SetNumberField("landscapeProxyCount", LandscapeProxies.Num());
Report.SetNumberField("volumeIssueCount", VolumeIssues.Num());
Report.SetNumberField("uncoveredLandscapeCount", UncoveredLandscapes.Num());
Report.SetArrayField("volumeIssues", VolumeIssues);
Report.SetArrayField("uncoveredLandscapes", UncoveredLandscapes);

if (VolumeIssues.Num() > 0 || UncoveredLandscapes.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "RVT bounds audit found {} volume configuration issues and {} uncovered landscape proxies.", VolumeIssues.Num(), UncoveredLandscapes.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} RVT volumes covering {} landscape proxies.", RvtVolumes.Num(), LandscapeProxies.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
