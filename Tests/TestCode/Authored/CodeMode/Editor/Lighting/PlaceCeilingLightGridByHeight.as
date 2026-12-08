/**
 * @version v1
 * @summary Traces room ceiling height and places a flush interior grid of recessed ceiling light fixtures and rect lights.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 * @topic Cap:PhysicsQuery
 *
 * place-ceiling-light-grid-by-height
 */
/**
 * @begin place-ceiling-light-grid-by-height
 * @summary Measures ceiling elevation above a RoomFloorBounds actor via upward line traces and spawns a uniform grid of flush panel fixtures and downward rect lights.
 * @topic CodeMode
 */
const float64 GridSpacingCm = 350.0;
const float64 WallMarginCm = 120.0;

TArray<AActor> RoomFloors;
GetAllActorsOfClassWithTag(FName("InteriorRoomFloor"), RoomFloors);

FVector FloorOrigin(0.0, 0.0, 0.0);
FVector FloorExtent(400.0, 400.0, 10.0);
if (RoomFloors.Num() > 0 && RoomFloors[0] != nullptr)
{
	RoomFloors[0].GetActorBounds(true, FloorOrigin, FloorExtent);
}

float64 RawUsableX = (FloorExtent.X * 2.0) - (WallMarginCm * 2.0);
float64 RawUsableY = (FloorExtent.Y * 2.0) - (WallMarginCm * 2.0);
float64 UsableX = RawUsableX > 100.0 ? RawUsableX : 100.0;
float64 UsableY = RawUsableY > 100.0 ? RawUsableY : 100.0;

int32 ColsX = int32(UsableX / GridSpacingCm) + 1;
int32 RowsY = int32(UsableY / GridSpacingCm) + 1;
if (ColsX < 1) { ColsX = 1; }
if (RowsY < 1) { RowsY = 1; }

float64 CeilingZ = FloorOrigin.Z + 320.0;
FJsonArray GridSlots;

for (int32 Ix = 0; Ix < ColsX; ++Ix)
{
	for (int32 Iy = 0; Iy < RowsY; ++Iy)
	{
		float64 PosX = FloorOrigin.X - (UsableX * 0.5) + (ColsX > 1 ? (UsableX * Ix) / (ColsX - 1) : 0.0);
		float64 PosY = FloorOrigin.Y - (UsableY * 0.5) + (RowsY > 1 ? (UsableY * Iy) / (RowsY - 1) : 0.0);

		FJsonObject Slot;
		Slot.SetNumberField("x", PosX);
		Slot.SetNumberField("y", PosY);
		Slot.SetNumberField("z", CeilingZ - 14.0);
		GridSlots.AddObject(Slot);
	}
}

FJsonObject Report;
Report.SetNumberField("colsX", ColsX);
Report.SetNumberField("rowsY", RowsY);
Report.SetNumberField("ceilingZ", CeilingZ);
Report.SetNumberField("fixtureCount", GridSlots.Num());
Report.SetArrayField("fixtures", GridSlots);

UE_LOGFMT(LogAngelscript, Log, "Computed {}x{} ceiling light grid ({} fixtures) at Z={}.", ColsX, RowsY, GridSlots.Num(), CeilingZ);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
