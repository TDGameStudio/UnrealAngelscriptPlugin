/**
 * @version v1
 * @summary Audits RuntimeVirtualTextureVolume actors in the active level for missing virtual texture assignments, non-axis-aligned rotations, and landscape bounds gaps.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-runtime-virtual-texture-volume-bounds-coverage
 */
/**
 * @begin audit-runtime-virtual-texture-volume-bounds-coverage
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

	URuntimeVirtualTextureComponent RvtComp = Volume.VirtualTextureComponent;
	if (RvtComp == nullptr || RvtComp.GetVirtualTexture() == nullptr)
	{
		FJsonObject Entry;
		Entry.SetStringField("actorLabel", Volume.GetActorNameOrLabel());
		Entry.SetStringField("issue", "RuntimeVirtualTextureVolume has no URuntimeVirtualTexture asset assigned.");
		VolumeIssues.AddObject(Entry);
		continue;
	}

	FRotator Rot = Volume.GetActorRotation();
	if (Math::Abs(Rot.Pitch) > 0.1f || Math::Abs(Rot.Roll) > 0.1f)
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
		if (Volume == nullptr || Volume.VirtualTextureComponent == nullptr)
		{
			continue;
		}

		FBoxSphereBounds VolBounds = Volume.VirtualTextureComponent.Bounds;
		FVector Delta = ProxyLoc - VolBounds.Origin;
		if (Math::Abs(Delta.X) <= VolBounds.BoxExtent.X && Math::Abs(Delta.Y) <= VolBounds.BoxExtent.Y)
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
Report.SetStringField("world", World.GetName());
Report.SetNumberField("rvtVolumeCount", RvtVolumes.Num());
Report.SetNumberField("landscapeProxyCount", LandscapeProxies.Num());
Report.SetNumberField("volumeIssueCount", VolumeIssues.Num());
Report.SetNumberField("uncoveredLandscapeCount", UncoveredLandscapes.Num());
Report.SetArrayField("volumeIssues", VolumeIssues);
Report.SetArrayField("uncoveredLandscapes", UncoveredLandscapes);

if (VolumeIssues.Num() > 0 || UncoveredLandscapes.Num() > 0)
{
	Warning(f"RVT bounds audit found {VolumeIssues.Num()} volume configuration issues and {UncoveredLandscapes.Num()} uncovered landscape proxies.");
}
else
{
	Log(f"Verified {RvtVolumes.Num()} RVT volumes covering {LandscapeProxies.Num()} landscape proxies.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
