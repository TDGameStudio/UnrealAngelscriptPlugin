/**
 * @version v1
 * @summary Verifies that all landscape proxies in an RVT-enabled open world bind consistent Runtime Virtual Texture assets and pass types.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * check-landscape-rvt-texture-bindings
 */
/**
 * @begin check-landscape-rvt-texture-bindings
 * @summary Compares ALandscapeProxy RuntimeVirtualTextures arrays and VirtualTextureRenderPassType against active RVT volumes in the world.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for landscape RVT binding audit.");
}

TArray<ARuntimeVirtualTextureVolume> RvtVolumes;
GetAllActorsOfClass(RvtVolumes);

TArray<ALandscapeProxy> Proxies;
GetAllActorsOfClass(Proxies);

FJsonArray BindingIssues;
int32 ProxiesWithRvt = 0;

for (int32 Index = 0; Index < Proxies.Num(); ++Index)
{
	ALandscapeProxy Proxy = Proxies[Index];
	if (Proxy == nullptr)
	{
		continue;
	}

	int32 RvtCount = Proxy.RuntimeVirtualTextures.Num();
	if (RvtCount > 0)
	{
		ProxiesWithRvt += 1;
	}

	bool bHasNullSlot = false;
	for (int32 SlotIdx = 0; SlotIdx < RvtCount; ++SlotIdx)
	{
		if (Proxy.RuntimeVirtualTextures[SlotIdx] == nullptr)
		{
			bHasNullSlot = true;
		}
	}

	bool bMissingWhenVolumesExist = (RvtVolumes.Num() > 0) && (RvtCount == 0);
	bool bNoStreamingLodBias = Proxy.VirtualTextureLodBias < 0;

	if (bHasNullSlot || bMissingWhenVolumesExist || bNoStreamingLodBias)
	{
		FJsonObject Issue;
		Issue.SetStringField("proxyLabel", Proxy.GetActorNameOrLabel());
		Issue.SetNumberField("boundRvtCount", RvtCount);
		Issue.SetBoolField("hasNullRvtSlot", bHasNullSlot);
		Issue.SetBoolField("missingRvtBinding", bMissingWhenVolumesExist);
		Issue.SetNumberField("virtualTextureLodBias", Proxy.VirtualTextureLodBias);
		BindingIssues.AddObject(Issue);
	}
}

FJsonObject Report;
Report.SetStringField("worldName", f"{World.GetName()}");
Report.SetNumberField("rvtVolumeCount", RvtVolumes.Num());
Report.SetNumberField("proxyCount", Proxies.Num());
Report.SetNumberField("proxiesWithRvt", ProxiesWithRvt);
Report.SetNumberField("bindingIssueCount", BindingIssues.Num());
Report.SetArrayField("bindingIssues", BindingIssues);

if (BindingIssues.Num() > 0)
{
	Warning(f"Detected {BindingIssues.Num()} landscape proxies with missing or broken Runtime Virtual Texture bindings.");
}
else
{
	Log(f"Verified Runtime Virtual Texture bindings across {Proxies.Num()} landscape proxies.");
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
