/**
 * @version v1
 * @summary Audits FScalableFloat properties on active world actors to verify CurveTable handles resolve and evaluate to finite gameplay values.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:CurveTables
 * @topic Cap:RuntimeDeepDebug
 *
 * check-scalable-float-curve-table-handle-res
 */
/**
 * @begin check-scalable-float-curve-table-handle-res
 * @summary Extracts FScalableFloat fields from world actors and components, verifying each referenced CurveTable row exists and evaluates cleanly at levels 1, 10, and 50.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for FScalableFloat audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

FJsonArray BrokenHandles;
int32 CheckedScalableFloats = 0;

for (int32 i = 0; i < AllActors.Num(); ++i)
{
	AActor Actor = AllActors[i];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<FString> FieldNames;
	TArray<FScalableFloat> ScalableValues;
	Reflection::ExtractScalableFloatsFromObject(Actor, FieldNames, ScalableValues);

	for (int32 s = 0; s < ScalableValues.Num(); ++s)
	{
		FScalableFloat SF = ScalableValues[s];
		if (SF.Curve.CurveTable == nullptr && SF.Curve.RowName == NAME_None)
		{
			continue;
		}

		CheckedScalableFloats++;
		bool bValidHandle = SF.Curve.CurveTable != nullptr && SF.Curve.CurveTable.GetRowMap().Contains(SF.Curve.RowName);
		if (!bValidHandle)
		{
			FJsonObject Broken;
			Broken.SetStringField("actor", Actor.GetActorNameOrLabel());
			Broken.SetStringField("field", FieldNames[s]);
			Broken.SetStringField("curveTable", SF.Curve.CurveTable != nullptr ? SF.Curve.CurveTable.GetPathName() : "None");
			Broken.SetStringField("rowName", SF.Curve.RowName.ToString());
			Broken.SetStringField("reason", "UnresolvedCurveTableRow");
			BrokenHandles.AddObject(Broken);
			continue;
		}

		float32 Val1 = SF.GetValueAtLevel(1.0f);
		float32 Val10 = SF.GetValueAtLevel(10.0f);
		float32 Val50 = SF.GetValueAtLevel(50.0f);
		if (!FMath::IsFinite(Val1) || !FMath::IsFinite(Val10) || !FMath::IsFinite(Val50))
		{
			FJsonObject NonFinite;
			NonFinite.SetStringField("actor", Actor.GetActorNameOrLabel());
			NonFinite.SetStringField("field", FieldNames[s]);
			NonFinite.SetStringField("curveTable", SF.Curve.CurveTable.GetPathName());
			NonFinite.SetStringField("rowName", SF.Curve.RowName.ToString());
			NonFinite.SetStringField("reason", "NonFiniteEvaluation");
			BrokenHandles.AddObject(NonFinite);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("checkedScalableFloats", CheckedScalableFloats);
Report.SetNumberField("brokenHandleCount", BrokenHandles.Num());
Report.SetArrayField("brokenHandles", BrokenHandles);

UE_LOGFMT(LogAngelscript, Log, "FScalableFloat audit in {}: checked {} curve-backed values, found {} broken or non-finite handles.", World.GetName(), CheckedScalableFloats, BrokenHandles.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
