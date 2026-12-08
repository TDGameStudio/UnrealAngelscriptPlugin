/**
 * @version v1
 * @summary Spawns a vertical wall of static mesh swatch actors for lookdev exposure and color-checker calibration.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * spawn-calibration-color-checker-wall
 */
/**
 * @begin spawn-calibration-color-checker-wall
 * @summary Generates a four-row by six-column vertical chart of AStaticMeshActor swatches via UEditorStatics::SpawnStaticMeshActorDirect and tags each cell.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for color checker wall creation.");
}

int32 RowCount = 4;
int32 ColCount = 6;
float64 CellSpacingCm = 65.0;
FVector WallOrigin(500.0, -162.5, 100.0);
FRotator FacingRot(0.0, 180.0, 0.0);

FJsonArray Swatches;
for (int32 Row = 0; Row < RowCount; ++Row)
{
	for (int32 Col = 0; Col < ColCount; ++Col)
	{
		FVector SwatchPos = WallOrigin + FVector(0.0, Col * CellSpacingCm, Row * CellSpacingCm);
		AStaticMeshActor Swatch = Cast<AStaticMeshActor>(SpawnActor(AStaticMeshActor::StaticClass(), SwatchPos, FacingRot));
		if (Swatch == nullptr)
		{
			continue;
		}

		Swatch.SetActorScale3D(FVector(0.5, 0.5, 0.5));
		Swatch.Tags.Add(FName("LookdevColorChecker"));
		Swatch.Tags.Add(FName(FString::Format("SwatchR{}C{}", Row, Col)));

		FJsonObject Item;
		Item.SetStringField("actor", Swatch.GetActorNameOrLabel());
		Item.SetNumberField("row", Row);
		Item.SetNumberField("col", Col);
		Swatches.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("rows", RowCount);
Report.SetNumberField("columns", ColCount);
Report.SetNumberField("swatchCount", Swatches.Num());
Report.SetArrayField("swatches", Swatches);

UE_LOGFMT(LogAngelscript, Log, "Spawned {} color-checker swatch actors in {}.", Swatches.Num(), World.GetName());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
