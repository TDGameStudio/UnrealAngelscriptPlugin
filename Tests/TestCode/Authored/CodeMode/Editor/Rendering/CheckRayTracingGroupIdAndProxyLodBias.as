/**
 * @version v1
 * @summary Audits RayTracingGroupId assignments and static mesh RayTracingMinLOD bias to ensure modular kits cull cleanly in hardware Ray Tracing.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:FPropertyBridge
 *
 * check-ray-tracing-group-id-and-proxy-lod-bias
 */
/**
 * @begin check-ray-tracing-group-id-and-proxy-lod-bias
 * @summary Inspects UPrimitiveComponent RayTracingGroupId and RayTracingGroupCullingPriority alongside StaticMesh RayTracingMinLOD settings.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world is available.");
}

TArray<AStaticMeshActor> MeshActors;
GetAllActorsOfClass(MeshActors);

TMap<FString, int32> GroupIdCounts;
FJsonArray MissingRtLodBias;
int32 GroupedComponentCount = 0;
int32 UnassignedGroupCount = 0;

for (int32 Index = 0; Index < MeshActors.Num(); ++Index)
{
	AStaticMeshActor Actor = MeshActors[Index];
	if (Actor == nullptr || Actor.IsHidden() || Actor.StaticMeshComponent == nullptr)
	{
		continue;
	}

	UStaticMeshComponent MeshComp = Actor.StaticMeshComponent;
	if (!MeshComp.bVisibleInRayTracing || MeshComp.StaticMesh == nullptr)
	{
		continue;
	}

	FString GroupIdText = CodeMode::Reflection::GetPropertyText(MeshComp, "RayTracingGroupId");
	if (GroupIdText.IsEmpty() || GroupIdText == "-1")
	{
		UnassignedGroupCount += 1;
	}
	else
	{
		GroupedComponentCount += 1;
		if (GroupIdCounts.Contains(GroupIdText))
		{
			GroupIdCounts[GroupIdText] = GroupIdCounts[GroupIdText] + 1;
		}
		else
		{
			GroupIdCounts.Add(GroupIdText, 1);
		}
	}

	FString RtMinLodText = CodeMode::Reflection::GetPropertyText(MeshComp.StaticMesh, "RayTracingMinLOD");
	if (RtMinLodText == "0" && MeshComp.StaticMesh.GetNumLODs() >= 3)
	{
		FJsonObject Entry;
		Entry.SetStringField("actorLabel", Actor.GetActorNameOrLabel());
		Entry.SetStringField("meshPath", MeshComp.StaticMesh.GetPathName());
		Entry.SetNumberField("numLods", MeshComp.StaticMesh.GetNumLODs());
		Entry.SetStringField("rayTracingMinLod", RtMinLodText);
		MissingRtLodBias.AddObject(Entry);
	}
}

FJsonObject GroupHistogram;
for (auto& __Pair : GroupIdCounts)
{
	auto Key = __Pair.Key;
	auto Value = __Pair.Value;
	GroupHistogram.SetNumberField(Key, Value);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("groupedComponentCount", GroupedComponentCount);
Report.SetNumberField("unassignedGroupCount", UnassignedGroupCount);
Report.SetObjectField("rayTracingGroupHistogram", GroupHistogram);
Report.SetNumberField("zeroRtLodBiasCount", MissingRtLodBias.Num());
Report.SetArrayField("missingRtLodBias", MissingRtLodBias);

if (MissingRtLodBias.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} multi-LOD meshes using RayTracingMinLOD=0 in {}.", MissingRtLodBias.Num(), World.GetName());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Audited {} grouped and {} ungrouped Ray Tracing static mesh components.", GroupedComponentCount, UnassignedGroupCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
