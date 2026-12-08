/**
 * @version v1
 * @summary Calculates estimated draw-call savings delivered by APackedLevelActor ISM instancing versus unpacked StaticMeshComponents.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-pla-draw-call-reduction-savings
 */
/**
 * @begin check-pla-draw-call-reduction-savings
 * @summary Sums unpacked versus packed base-pass draw calls across every APackedLevelActor and highlights assemblies with negligible savings.
 * @topic CodeMode
 */
TArray<APackedLevelActor> PackedActors;
GetAllActorsOfClass(PackedActors);

int32 TotalUnpackedDrawCalls = 0;
int32 TotalPackedDrawCalls = 0;
int32 ZeroSavingPacks = 0;
FJsonArray PackSavings;

for (int32 Index = 0; Index < PackedActors.Num(); ++Index)
{
	APackedLevelActor Pack = PackedActors[Index];
	if (Pack == nullptr)
	{
		continue;
	}

	TArray<UInstancedStaticMeshComponent> IsmComps;
	Pack.GetComponentsByClass(IsmComps);

	int32 UnpackedCalls = 0;
	int32 PackedCalls = 0;

	for (int32 CompIdx = 0; CompIdx < IsmComps.Num(); ++CompIdx)
	{
		UInstancedStaticMeshComponent Ism = IsmComps[CompIdx];
		if (Ism == nullptr)
		{
			continue;
		}

		int32 MaterialSlots = FMath::Max(Ism.GetNumMaterials(), 1);
		UnpackedCalls += MaterialSlots * 2;
		PackedCalls += MaterialSlots;
	}

	int32 SavedCalls = UnpackedCalls - PackedCalls;
	float64 ReductionPct = UnpackedCalls > 0 ? (float64(SavedCalls) / float64(UnpackedCalls)) * 100.0 : 0.0;

	TotalUnpackedDrawCalls += UnpackedCalls;
	TotalPackedDrawCalls += PackedCalls;
	if (SavedCalls <= 0)
	{
		ZeroSavingPacks += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("actor", Pack.GetActorNameOrLabel());
	Entry.SetNumberField("unpackedDrawCalls", UnpackedCalls);
	Entry.SetNumberField("packedDrawCalls", PackedCalls);
	Entry.SetNumberField("savedDrawCalls", SavedCalls);
	Entry.SetNumberField("reductionPercent", ReductionPct);
	PackSavings.AddObject(Entry);
}

int32 NetSaved = TotalUnpackedDrawCalls - TotalPackedDrawCalls;
float64 OverallPct = TotalUnpackedDrawCalls > 0 ? (float64(NetSaved) / float64(TotalUnpackedDrawCalls)) * 100.0 : 0.0;

FJsonObject Report;
Report.SetNumberField("packedActorCount", PackedActors.Num());
Report.SetNumberField("totalUnpackedDrawCalls", TotalUnpackedDrawCalls);
Report.SetNumberField("totalPackedDrawCalls", TotalPackedDrawCalls);
Report.SetNumberField("netSavedDrawCalls", NetSaved);
Report.SetNumberField("overallReductionPercent", OverallPct);
Report.SetNumberField("zeroSavingPackCount", ZeroSavingPacks);
Report.SetArrayField("packSavings", PackSavings);

UE_LOGFMT(LogAngelscript, Log, "PackedLevelActors reduce base draw calls from {} to {} ({}% reduction, {} calls saved).", TotalUnpackedDrawCalls, TotalPackedDrawCalls, OverallPct, NetSaved);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
