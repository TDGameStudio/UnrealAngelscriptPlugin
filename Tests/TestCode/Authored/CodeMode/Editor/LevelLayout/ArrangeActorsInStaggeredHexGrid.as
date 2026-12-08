/**
 * @version v1
 * @summary Arranges tagged hex-tile actors into a staggered honeycomb grid with exact equilateral row spacing.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * arrange-actors-in-staggered-hex-grid
 */
/**
 * @begin arrange-actors-in-staggered-hex-grid
 * @summary Positions HexTile actors across columns and offset odd rows using horizontal hex width and sqrt(3)/2 row pitch.
 * @topic CodeMode
 */
TArray<AActor> HexTiles;
GetAllActorsOfClassWithTag(FName("HexTile"), HexTiles);

int32 ColumnsPerRow = 6;
float64 HexWidthCm = 200.0;
float64 RowSpacingCm = HexWidthCm * 0.86602540378;
FVector GridOrigin = HexTiles.Num() > 0 && HexTiles[0] != nullptr ? HexTiles[0].GetActorLocation() : FVector::ZeroVector;

int32 ArrangedCount = 0;
int32 MaxRowUsed = 0;

for (int32 Index = 0; Index < HexTiles.Num(); ++Index)
{
	AActor Tile = HexTiles[Index];
	if (Tile == nullptr)
	{
		continue;
	}

	int32 Row = Index / ColumnsPerRow;
	int32 Col = Index % ColumnsPerRow;
	float64 OddRowOffset = (Row % 2 == 1) ? (HexWidthCm * 0.5) : 0.0;

	FVector TilePos(
		GridOrigin.X + (float64(Col) * HexWidthCm) + OddRowOffset,
		GridOrigin.Y + (float64(Row) * RowSpacingCm),
		GridOrigin.Z
	);

	Tile.Modify();
	{ USceneComponent _Root = Tile.GetRootComponent(); if (_Root != nullptr) { FHitResult _Sweep; _Root.SetWorldLocation(TilePos, false, _Sweep, true); } }
	ArrangedCount += 1;
	if (Row > MaxRowUsed)
	{
		MaxRowUsed = Row;
	}
}

FJsonObject Report;
Report.SetNumberField("tileCount", HexTiles.Num());
Report.SetNumberField("arrangedCount", ArrangedCount);
Report.SetNumberField("columnsPerRow", ColumnsPerRow);
Report.SetNumberField("rowsPopulated", ArrangedCount > 0 ? MaxRowUsed + 1 : 0);
Report.SetNumberField("hexWidthCm", HexWidthCm);

UE_LOGFMT(LogAngelscript, Log, "Arranged {} hex tiles into a staggered honeycomb grid ({} columns per row).", ArrangedCount, ColumnsPerRow);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
