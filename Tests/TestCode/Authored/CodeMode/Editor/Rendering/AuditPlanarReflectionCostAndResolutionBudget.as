/**
 * @version v1
 * @summary Audits PlanarReflection actors for screen percentage, every-frame capture overhead, and active scene pass duplication.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-planar-reflection-cost-and-resolution-budget
 */
/**
 * @begin audit-planar-reflection-cost-and-resolution-budget
 * @summary Inspects every APlanarReflection actor for high ScreenPercentage, bCaptureEveryFrame enabled, and excessive active planar reflection count.
 * @topic CodeMode
 */
TArray<APlanarReflection> PlanarActors;
GetAllActorsOfClass(PlanarActors);

int32 ActiveEveryFrameCount = 0;
int32 HighScreenPctCount = 0;
int32 LargeExtraFOVCount = 0;
FJsonArray PlanarDetails;

for (int32 Index = 0; Index < PlanarActors.Num(); ++Index)
{
	APlanarReflection Actor = PlanarActors[Index];
	if (Actor == nullptr || Actor.IsHidden())
	{
		continue;
	}

	UPlanarReflectionComponent Comp = Actor.PlanarReflectionComponent;
	if (Comp == nullptr)
	{
		continue;
	}

	int32 ScreenPct = Comp.ScreenPercentage;
	bool bEveryFrame = Comp.bCaptureEveryFrame;
	float ExtraFOV = Comp.ExtraFOV;
	float FadeEnd = Comp.DistanceFromPlaneFadeoutEnd;
	float PrefilterRoughness = Comp.PrefilterRoughness;

	FJsonArray Warnings;
	if (bEveryFrame)
	{
		ActiveEveryFrameCount += 1;
		Warnings.AddString("bCaptureEveryFrame is true; doubles full scene geometry render pass every frame.");
	}
	if (ScreenPct > 50)
	{
		HighScreenPctCount += 1;
		Warnings.AddString(f"ScreenPercentage ({ScreenPct}%) exceeds 50% planar reflection budget.");
	}
	if (ExtraFOV > 10.0f)
	{
		LargeExtraFOVCount += 1;
		Warnings.AddString(f"ExtraFOV ({ExtraFOV} deg) widens off-screen culling frustum unnecessarily.");
	}

	FJsonObject Entry;
	Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
	Entry.SetNumberField("screenPercentage", ScreenPct);
	Entry.SetBoolField("captureEveryFrame", bEveryFrame);
	Entry.SetNumberField("extraFOV", ExtraFOV);
	Entry.SetNumberField("fadeoutEndCm", FadeEnd);
	Entry.SetNumberField("prefilterRoughness", PrefilterRoughness);
	Entry.SetArrayField("warnings", Warnings);
	PlanarDetails.AddObject(Entry);
}

if (ActiveEveryFrameCount > 1)
{
	Warning(f"Level has {ActiveEveryFrameCount} active every-frame PlanarReflection actors (budget is at most 1).");
}
else
{
	Log(f"Audited {PlanarActors.Num()} PlanarReflection actors ({ActiveEveryFrameCount} every-frame, {HighScreenPctCount} >50% screen res).");
}

FJsonObject Report;
Report.SetNumberField("planarReflectionCount", PlanarActors.Num());
Report.SetNumberField("activeEveryFrameCount", ActiveEveryFrameCount);
Report.SetNumberField("highScreenPctCount", HighScreenPctCount);
Report.SetNumberField("largeExtraFOVCount", LargeExtraFOVCount);
Report.SetArrayField("planarReflections", PlanarDetails);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
