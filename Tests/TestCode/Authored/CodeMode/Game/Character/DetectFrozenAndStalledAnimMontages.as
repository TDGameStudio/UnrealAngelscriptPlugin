/**
 * @version v1
 * @summary Detect frozen or stalled UAnimMontage playbacks on live characters by comparing montage position and play rate across CodeMode snapshots.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:AnimRuntime
 *
 * detect-frozen-and-stalled-anim-montages
 */
/**
 * @begin detect-frozen-and-stalled-anim-montages
 * @summary Inspects UAnimInstance active montages, checks for zero play rate, and compares Montage_GetPosition against session-cached timestamps.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for frozen montage detection.");
}

TArray<ACharacter> Characters;
GetAllActorsOfClass(Characters);

float64 CurrentTime = World.GetTimeSeconds();
bool bHasPrevTime = CodeMode::SessionHas("MontageAuditPrevTime");
float64 Elapsed = bHasPrevTime ? (CurrentTime - String::Conv_StringToDouble(CodeMode::SessionGet("MontageAuditPrevTime"))) : 0.0;

FJsonArray FrozenMontages;
int32 PlayingMontageCount = 0;

for (int32 Index = 0; Index < Characters.Num(); ++Index)
{
	ACharacter Char = Characters[Index];
	if (Char == nullptr || Char.Mesh == nullptr)
	{
		continue;
	}

	UAnimInstance AnimInst = Char.Mesh.GetAnimInstance();
	if (AnimInst == nullptr || !AnimInst.IsAnyMontagePlaying())
	{
		continue;
	}

	UAnimMontage ActiveMontage = AnimInst.GetCurrentActiveMontage();
	if (ActiveMontage == nullptr)
	{
		continue;
	}

	PlayingMontageCount += 1;
	float64 Position = AnimInst.Montage_GetPosition(ActiveMontage);
	float64 PlayRate = AnimInst.Montage_GetPlayRate(ActiveMontage);
	FString CacheKey = f"MontagePos_{Char.GetName()}_{ActiveMontage.GetName()}";

	bool bZeroRate = Math::Abs(PlayRate) < 0.001;
	bool bStalled = false;
	if (bHasPrevTime && Elapsed > 0.1 && CodeMode::SessionHas(CacheKey))
	{
		float64 PrevPos = String::Conv_StringToDouble(CodeMode::SessionGet(CacheKey));
		if (Math::Abs(Position - PrevPos) < 0.0005)
		{
			bStalled = true;
		}
	}

	CodeMode::SessionSet(CacheKey, f"{Position}");

	if (bZeroRate || bStalled)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Char.GetActorNameOrLabel());
		Item.SetStringField("montage", ActiveMontage.GetName());
		Item.SetNumberField("positionSeconds", Position);
		Item.SetNumberField("playRate", PlayRate);
		Item.SetBoolField("zeroPlayRate", bZeroRate);
		Item.SetBoolField("stalledPosition", bStalled);
		FrozenMontages.AddObject(Item);
		Warning(f"Frozen montage on {Char.GetActorNameOrLabel()}: {ActiveMontage.GetName()} pos={Position} rate={PlayRate}.");
	}
}

CodeMode::SessionSet("MontageAuditPrevTime", f"{CurrentTime}");

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("characterCount", Characters.Num());
Report.SetNumberField("playingMontageCount", PlayingMontageCount);
Report.SetNumberField("frozenCount", FrozenMontages.Num());
Report.SetArrayField("frozenMontages", FrozenMontages);

Log(f"Montage health check: {PlayingMontageCount} playing, {FrozenMontages.Num()} frozen or stalled.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
