/**
 * @version v1
 * @summary Detect stuck ACharacter instances whose movement input acceleration is active while world displacement remains near zero across CodeMode session snapshots.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:CharacterMovement
 *
 * detect-stuck-characters-by-displacement
 */
/**
 * @begin detect-stuck-characters-by-displacement
 * @summary Compares live ACharacter locations against cached session positions to flag characters applying acceleration without making spatial progress.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for stuck-character displacement check.");
}

TArray<ACharacter> Characters;
GetAllActorsOfClass(Characters);

float64 CurrentTime = World.GetTimeSeconds();
float64 PrevTime = 0.0;
bool bHasPrevSnapshot = CodeMode::SessionHas("StuckCharPrevTime");
if (bHasPrevSnapshot)
{
	PrevTime = String::Conv_StringToDouble(CodeMode::SessionGet("StuckCharPrevTime"));
}

float64 ElapsedSeconds = CurrentTime - PrevTime;
float64 MinAccelThreshold = 25.0;
float64 MinDisplacementThreshold = 5.0;

FJsonArray StuckList;
FJsonArray MovingList;
int32 ActiveMoveCount = 0;

for (int32 Index = 0; Index < Characters.Num(); ++Index)
{
	ACharacter Char = Characters[Index];
	if (Char == nullptr || Char.IsHidden())
	{
		continue;
	}

	UCharacterMovementComponent MoveComp = Char.CharacterMovement;
	if (MoveComp == nullptr)
	{
		continue;
	}

	FVector Loc = Char.GetActorLocation();
	FVector Accel = MoveComp.GetCurrentAcceleration();
	float64 AccelMag = Accel.Size();
	FString ActorKey = f"StuckCharPos_{Char.GetName()}";
	FString PosSerialized = f"{Loc.X},{Loc.Y},{Loc.Z}";

	if (bHasPrevSnapshot && ElapsedSeconds > 0.05 && CodeMode::SessionHas(ActorKey))
	{
		TArray<FString> Parts;
		CodeMode::SessionGet(ActorKey).ParseIntoArray(Parts, ",", true);
		if (Parts.Num() == 3)
		{
			FVector PrevLoc(
				String::Conv_StringToDouble(Parts[0]),
				String::Conv_StringToDouble(Parts[1]),
				String::Conv_StringToDouble(Parts[2])
			);
			float64 Displacement = Loc.Distance(PrevLoc);

			if (AccelMag >= MinAccelThreshold)
			{
				ActiveMoveCount += 1;
				FJsonObject Entry;
				Entry.SetStringField("actor", Char.GetActorNameOrLabel());
				Entry.SetNumberField("accelMagnitude", AccelMag);
				Entry.SetNumberField("displacementCm", Displacement);
				Entry.SetNumberField("elapsedSeconds", ElapsedSeconds);
				Entry.SetNumberField("speedCmPerSec", MoveComp.Velocity.Size());

				if (Displacement < MinDisplacementThreshold)
				{
					StuckList.AddObject(Entry);
					Warning(f"Stuck character detected: {Char.GetActorNameOrLabel()} accel={AccelMag} displacement={Displacement}cm.");
				}
				else
				{
					MovingList.AddObject(Entry);
				}
			}
		}
	}

	CodeMode::SessionSet(ActorKey, PosSerialized);
}

CodeMode::SessionSet("StuckCharPrevTime", f"{CurrentTime}");

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetBoolField("hadPreviousSnapshot", bHasPrevSnapshot);
Report.SetNumberField("elapsedSeconds", ElapsedSeconds);
Report.SetNumberField("totalCharacters", Characters.Num());
Report.SetNumberField("activelyAccelerating", ActiveMoveCount);
Report.SetNumberField("stuckCount", StuckList.Num());
Report.SetArrayField("stuckCharacters", StuckList);
Report.SetArrayField("movingCharacters", MovingList);

Log(f"Stuck character scan inspected {Characters.Num()} characters ({StuckList.Num()} stuck).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
