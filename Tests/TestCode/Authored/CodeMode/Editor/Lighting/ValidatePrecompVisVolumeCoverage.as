/**
 * @version v1
 * @summary Audits PrecomputedVisibilityVolume placement and cell sizing against playable NavMesh bounds.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 * @topic Cap:LightingBake
 *
 * validate-precomp-vis-volume-coverage
 */
/**
 * @begin validate-precomp-vis-volume-coverage
 * @summary Checks WorldSettings bPrecomputeVisibility and VisibilityCellSize, then measures how many NavMeshBoundsVolumes overlap PrecomputedVisibilityVolumes.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world for PrecomputedVisibility coverage audit.");
}

AWorldSettings Settings = World.GetWorldSettings();
bool bPrecomputeVisibility = Reflection::GetEditorPropertyBool(Settings, "bPrecomputeVisibility");
int32 VisibilityCellSize = Reflection::GetEditorPropertyInt(Settings, "VisibilityCellSize");

TArray<APrecomputedVisibilityVolume> VisVolumes;
GetAllActorsOfClass(VisVolumes);

TArray<ANavMeshBoundsVolume> NavVolumes;
GetAllActorsOfClass(NavVolumes);

TArray<FVector> VisOrigins;
TArray<FVector> VisExtents;
float TotalVisAreaM2 = 0.0f;

for (int32 Index = 0; Index < VisVolumes.Num(); ++Index)
{
	APrecomputedVisibilityVolume Vol = VisVolumes[Index];
	if (Vol == nullptr)
	{
		continue;
	}
	FVector Origin;
	FVector Extent;
	Vol.GetActorBounds(false, Origin, Extent);
	VisOrigins.Add(Origin);
	VisExtents.Add(Extent);
	TotalVisAreaM2 += (Extent.X * 0.02f) * (Extent.Y * 0.02f);
}

int32 CoveredNavCount = 0;
FJsonArray UncoveredNavVolumes;

for (int32 NavIdx = 0; NavIdx < NavVolumes.Num(); ++NavIdx)
{
	ANavMeshBoundsVolume Nav = NavVolumes[NavIdx];
	if (Nav == nullptr)
	{
		continue;
	}
	FVector NavOrigin;
	FVector NavExtent;
	Nav.GetActorBounds(false, NavOrigin, NavExtent);

	bool bOverlapsAnyVis = false;
	for (int32 VisIdx = 0; VisIdx < VisOrigins.Num(); ++VisIdx)
	{
		FVector Delta = NavOrigin - VisOrigins[VisIdx];
		if (FMath::Abs(Delta.X) <= (NavExtent.X + VisExtents[VisIdx].X) &&
			FMath::Abs(Delta.Y) <= (NavExtent.Y + VisExtents[VisIdx].Y))
		{
			bOverlapsAnyVis = true;
			break;
		}
	}

	if (bOverlapsAnyVis)
	{
		CoveredNavCount += 1;
	}
	else
	{
		UncoveredNavVolumes.AddString(Nav.GetActorNameOrLabel());
	}
}

float CellSizeM = FMath::Max(0.5f, float(VisibilityCellSize) / 100.0f);
int32 EstimatedCells = int32(TotalVisAreaM2 / (CellSizeM * CellSizeM));

if (bPrecomputeVisibility && (VisVolumes.Num() == 0 || UncoveredNavVolumes.Num() > 0))
{
	UE_LOGFMT(LogAngelscript, Warning, "PrecomputedVisibility enabled but {} NavMesh zones lack visibility volume coverage.", UncoveredNavVolumes.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "PrecomputedVisibility audit: enabled={}, volumes={}, estCells={}.", bPrecomputeVisibility, VisVolumes.Num(), EstimatedCells);
}

FJsonObject Report;
Report.SetBoolField("precomputeVisibilityEnabled", bPrecomputeVisibility);
Report.SetNumberField("visibilityCellSizeCm", VisibilityCellSize);
Report.SetNumberField("visibilityVolumeCount", VisVolumes.Num());
Report.SetNumberField("navVolumeCount", NavVolumes.Num());
Report.SetNumberField("coveredNavVolumeCount", CoveredNavCount);
Report.SetNumberField("estimatedVisibilityCells", EstimatedCells);
Report.SetArrayField("uncoveredNavVolumes", UncoveredNavVolumes);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
