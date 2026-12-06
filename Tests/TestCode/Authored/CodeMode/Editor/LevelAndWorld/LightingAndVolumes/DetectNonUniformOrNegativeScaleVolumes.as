/**
 * @version v1
 * @summary Detects level volumes with negative scale axes or extreme non-uniform scale distortion that invert brush normals.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * detect-non-uniform-or-negative-scale-volumes
 */
/**
 * @begin detect-non-uniform-or-negative-scale-volumes
 * @summary Scans all AVolume actors in the world for negative scale components or axis scale ratios above 50x.
 * @topic CodeMode
 */
const float MaxScaleAxisRatio = 50.0;

TArray<AVolume> AllVolumes;
GetAllActorsOfClass(AllVolumes);

int32 NegativeScaleCount = 0;
int32 ExtremeAspectCount = 0;
FJsonArray FlaggedVolumes;

for (int32 Index = 0; Index < AllVolumes.Num(); ++Index)
{
	AVolume Vol = AllVolumes[Index];
	if (Vol == nullptr)
	{
		continue;
	}

	FVector Scale = Vol.GetActorScale3D();
	bool bNegative = Scale.X < 0.0 || Scale.Y < 0.0 || Scale.Z < 0.0;

	float AbsX = Math::Max(Math::Abs(Scale.X), 0.0001);
	float AbsY = Math::Max(Math::Abs(Scale.Y), 0.0001);
	float AbsZ = Math::Max(Math::Abs(Scale.Z), 0.0001);
	float MaxAxis = Math::Max(AbsX, Math::Max(AbsY, AbsZ));
	float MinAxis = Math::Min(AbsX, Math::Min(AbsY, AbsZ));
	float AxisRatio = MaxAxis / MinAxis;
	bool bExtremeAspect = AxisRatio > MaxScaleAxisRatio;

	if (bNegative)
	{
		NegativeScaleCount += 1;
	}
	if (bExtremeAspect)
	{
		ExtremeAspectCount += 1;
	}

	if (bNegative || bExtremeAspect)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Vol.GetActorNameOrLabel());
		Item.SetStringField("className", Vol.GetClass().GetName());
		Item.SetBoolField("hasNegativeScale", bNegative);
		Item.SetBoolField("extremeAspectRatio", bExtremeAspect);
		Item.SetNumberField("axisRatio", AxisRatio);
		FlaggedVolumes.AddObject(Item);
	}
}

if (NegativeScaleCount > 0)
{
	Warning(f"Detected {NegativeScaleCount} volumes with negative scale and {ExtremeAspectCount} with extreme aspect distortion.");
}
else
{
	Log(f"Audited {AllVolumes.Num()} volumes: zero negative scales, {ExtremeAspectCount} extreme aspect ratios.");
}

FJsonObject Report;
Report.SetNumberField("totalVolumes", AllVolumes.Num());
Report.SetNumberField("negativeScaleCount", NegativeScaleCount);
Report.SetNumberField("extremeAspectCount", ExtremeAspectCount);
Report.SetArrayField("flaggedVolumes", FlaggedVolumes);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
