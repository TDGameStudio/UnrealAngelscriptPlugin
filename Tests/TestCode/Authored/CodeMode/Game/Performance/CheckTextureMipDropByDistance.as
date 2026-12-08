/**
 * @version v1
 * @summary Aggregate runtime texture streaming mip drops by TextureGroup using flat arrays to spot blurry LOD groups.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 * @topic Cap:TexturePixelInspect
 *
 * check-texture-mip-drop-by-distance
 */
/**
 * @begin check-texture-mip-drop-by-distance
 * @summary Iterates streamed texture residency records and computes per-TextureGroup average dropped mips and maximum mip deficit.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for texture group mip-drop analysis.");
}

auto StreamedTextures = StreamingDebug::GetStreamedTextureResidencyList();

TMap<FString, int32> GroupIndexMap;
TArray<FString> GroupNames;
TArray<int32> GroupTexCounts;
TArray<int32> GroupDroppedCounts;
TArray<int32> GroupTotalDroppedMips;
TArray<int32> GroupMaxDrop;

for (int32 Idx = 0; Idx < StreamedTextures.Num(); ++Idx)
{
	auto Tex = StreamedTextures[Idx];
	int32 Drop = Tex.WantedMips - Tex.ResidentMips;
	if (Drop < 0)
	{
		Drop = 0;
	}

	int32 GroupIdx = -1;
	if (GroupIndexMap.Contains(Tex.TextureGroupName))
	{
		GroupIdx = GroupIndexMap[Tex.TextureGroupName];
	}
	else
	{
		GroupIdx = GroupNames.Num();
		GroupIndexMap.Add(Tex.TextureGroupName, GroupIdx);
		GroupNames.Add(Tex.TextureGroupName);
		GroupTexCounts.Add(0);
		GroupDroppedCounts.Add(0);
		GroupTotalDroppedMips.Add(0);
		GroupMaxDrop.Add(0);
	}

	GroupTexCounts[GroupIdx] = GroupTexCounts[GroupIdx] + 1;
	if (Drop > 0)
	{
		GroupDroppedCounts[GroupIdx] = GroupDroppedCounts[GroupIdx] + 1;
		GroupTotalDroppedMips[GroupIdx] = GroupTotalDroppedMips[GroupIdx] + Drop;
		if (Drop > GroupMaxDrop[GroupIdx])
		{
			GroupMaxDrop[GroupIdx] = Drop;
		}
	}
}

FJsonArray GroupStatsArray;
int32 TotalBlurred = 0;
for (int32 G = 0; G < GroupNames.Num(); ++G)
{
	TotalBlurred += GroupDroppedCounts[G];
	float64 AvgDrop = GroupDroppedCounts[G] > 0
		? float64(GroupTotalDroppedMips[G]) / float64(GroupDroppedCounts[G])
		: 0.0;

	FJsonObject Entry;
	Entry.SetStringField("textureGroup", GroupNames[G]);
	Entry.SetNumberField("textureCount", GroupTexCounts[G]);
	Entry.SetNumberField("droppedMipTextureCount", GroupDroppedCounts[G]);
	Entry.SetNumberField("averageMipDrop", AvgDrop);
	Entry.SetNumberField("maxMipDrop", GroupMaxDrop[G]);
	GroupStatsArray.AddObject(Entry);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("totalStreamedTextures", StreamedTextures.Num());
Report.SetNumberField("totalBlurredTextures", TotalBlurred);
Report.SetArrayField("groupMipDropBreakdown", GroupStatsArray);

UE_LOGFMT(LogAngelscript, Log, "Texture group mip-drop audit: {}/{} streamed textures have dropped mips across {} groups.", TotalBlurred, StreamedTextures.Num(), GroupNames.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
