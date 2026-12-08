/**
 * @version v1
 * @summary Audits WaterBody collision profiles, overlap event generation, and WaterBodyCollisionComponent readiness for swimming and boats.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 * @topic Cap:WaterSystem
 *
 * check-water-body-collision-profiles
 */
/**
 * @begin check-water-body-collision-profiles
 * @summary Inspects WaterBody actors for disabled collision, missing GenerateOverlapEvents, or non-WaterBodyCollision profiles that break swimming detection.
 * @topic CodeMode
 */
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 WaterBodyCount = 0;
int32 DisabledCollisionCount = 0;
int32 MissingOverlapEventsCount = 0;
int32 UnexpectedProfileCount = 0;
FJsonArray CollisionIssues;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr || !Actor.GetClass().GetName().Contains("WaterBody"))
	{
		continue;
	}
	if (Actor.GetClass().GetName().Contains("Island") || Actor.GetClass().GetName().Contains("Exclusion"))
	{
		continue;
	}

	WaterBodyCount += 1;
	bool bCollisionEnabled = Reflection::GetEditorPropertyBool(Actor, "WaterBodyComponent.bGenerateOverlapEvents");
	FString CollisionProfile = CodeMode::Reflection::GetPropertyText(Actor, "WaterBodyComponent.CollisionProfileName");
	FString CollisionEnabledMode = CodeMode::Reflection::GetPropertyText(Actor, "WaterBodyComponent.BodyInstance.CollisionEnabled");

	FJsonArray Warnings;
	if (CollisionEnabledMode == "NoCollision")
	{
		DisabledCollisionCount += 1;
		Warnings.AddString("CollisionEnabled is NoCollision; pawns cannot detect water entry.");
	}
	if (!bCollisionEnabled)
	{
		MissingOverlapEventsCount += 1;
		Warnings.AddString("bGenerateOverlapEvents is false; swimming and buoyancy overlap triggers will not fire.");
	}
	if (CollisionProfile != "WaterBodyCollision" && !CollisionProfile.Contains("Water"))
	{
		UnexpectedProfileCount += 1;
		Warnings.AddString(FString::Format("Unexpected collision profile '{}' (expected WaterBodyCollision).", CollisionProfile));
	}

	if (Warnings.Num() > 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
		Entry.SetStringField("collisionProfile", CollisionProfile);
		Entry.SetStringField("collisionMode", CollisionEnabledMode);
		Entry.SetArrayField("warnings", Warnings);
		CollisionIssues.AddObject(Entry);
	}
}

UE_LOGFMT(LogAngelscript, Log, "Audited {} WaterBody collision setups: {} disabled, {} missing overlaps.", WaterBodyCount, DisabledCollisionCount, MissingOverlapEventsCount);

FJsonObject Report;
Report.SetNumberField("waterBodyCount", WaterBodyCount);
Report.SetNumberField("disabledCollisionCount", DisabledCollisionCount);
Report.SetNumberField("missingOverlapEventsCount", MissingOverlapEventsCount);
Report.SetNumberField("unexpectedProfileCount", UnexpectedProfileCount);
Report.SetArrayField("issues", CollisionIssues);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
