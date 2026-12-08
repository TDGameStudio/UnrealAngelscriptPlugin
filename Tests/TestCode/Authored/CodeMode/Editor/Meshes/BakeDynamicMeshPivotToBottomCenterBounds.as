/**
 * @version v1
 * @summary Bakes each dynamic mesh vertex pivot to the bottom-center of its local bounding box while preserving world placement.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:GeometryScript
 *
 * bake-dynamic-mesh-pivot-to-bottom-center-bounds
 */
/**
 * @begin bake-dynamic-mesh-pivot-to-bottom-center-bounds
 * @summary Translates vertices of tagged BakePivotBottom actors so local origin sits at bottom-center bounds and compensates actor world position.
 * @topic CodeMode
 */
const float64 MinPivotShiftCm = 1.0;

TArray<AActor> TargetActors;
GetAllActorsOfClassWithTag(FName("BakePivotBottom"), TargetActors);

int32 BakedCount = 0;
FJsonArray BakedEntries;

for (int32 Index = 0; Index < TargetActors.Num(); ++Index)
{
	AActor Actor = TargetActors[Index];
	if (Actor == nullptr)
	{
		continue;
	}

	UDynamicMeshComponent DynComp = Actor.GetComponentByClass(UDynamicMeshComponent::StaticClass());
	if (DynComp == nullptr || DynComp.GetDynamicMesh() == nullptr)
	{
		continue;
	}

	UDynamicMesh DynMesh = DynComp.GetDynamicMesh();
	FBox LocalBounds = UGeometryScriptLibrary_MeshQueryFunctions::GetMeshBoundingBox(DynMesh);
	if (!LocalBounds.IsValid())
	{
		continue;
	}

	FVector BoundsCenter = LocalBounds.GetCenter();
	FVector BottomCenterLocal = FVector(BoundsCenter.X, BoundsCenter.Y, LocalBounds.Min.Z);
	float64 ShiftDistance = BottomCenterLocal.Size();

	if (ShiftDistance < MinPivotShiftCm)
	{
		continue;
	}

	Actor.Modify();
	UGeometryScriptLibrary_MeshTransformFunctions::TranslatePivotToLocation(DynMesh, BottomCenterLocal);
	DynComp.NotifyMeshUpdated();

	FVector WorldShift = Actor.GetActorTransform().TransformVector(BottomCenterLocal);
	Actor.SetActorLocation(Actor.GetActorLocation() + WorldShift);

	BakedCount += 1;
	FJsonObject Entry;
	Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
	Entry.SetNumberField("localShiftX", BottomCenterLocal.X);
	Entry.SetNumberField("localShiftY", BottomCenterLocal.Y);
	Entry.SetNumberField("localShiftZ", BottomCenterLocal.Z);
	Entry.SetNumberField("shiftMagnitudeCm", ShiftDistance);
	BakedEntries.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("candidateCount", TargetActors.Num());
Report.SetNumberField("bakedPivotCount", BakedCount);
Report.SetArrayField("bakedActors", BakedEntries);

UE_LOGFMT(LogAngelscript, Log, "Baked bottom-center pivots on {} dynamic mesh actors without shifting world geometry.", BakedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
