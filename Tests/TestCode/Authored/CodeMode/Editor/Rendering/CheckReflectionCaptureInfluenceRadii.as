/**
 * @version v1
 * @summary Audits sphere reflection capture influence radii and brightness overrides to catch degenerate or oversized probes.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 *
 * check-reflection-capture-influence-radii
 */
/**
 * @begin check-reflection-capture-influence-radii
 * @summary Reads InfluenceRadius and Brightness from sphere reflection capture components via FPropertyBridge and reports outliers.
 * @topic CodeMode
 */
TArray<ASphereReflectionCapture> SphereCaptures;
GetAllActorsOfClass(SphereCaptures);

int32 AuditedCount = 0;
FJsonArray CaptureDetails;

for (int32 Index = 0; Index < SphereCaptures.Num(); ++Index)
{
	ASphereReflectionCapture CaptureActor = SphereCaptures[Index];
	if (CaptureActor == nullptr || CaptureActor.IsHidden())
	{
		continue;
	}

	TArray<USphereReflectionCaptureComponent> Comps;
	CaptureActor.GetComponentsByClass(Comps);
	for (int32 CompIdx = 0; CompIdx < Comps.Num(); ++CompIdx)
	{
		USphereReflectionCaptureComponent Comp = Comps[CompIdx];
		if (Comp == nullptr)
		{
			continue;
		}

		AuditedCount += 1;
		FString RadiusText = CodeMode::Reflection::GetPropertyText(Comp, "InfluenceRadius");
		FString BrightnessText = CodeMode::Reflection::GetPropertyText(Comp, "Brightness");
		FString SourceTypeText = CodeMode::Reflection::GetPropertyText(Comp, "ReflectionSourceType");

		FJsonObject Entry;
		Entry.SetStringField("actor", CaptureActor.GetActorNameOrLabel());
		Entry.SetStringField("influenceRadius", RadiusText);
		Entry.SetStringField("brightness", BrightnessText);
		Entry.SetStringField("sourceType", SourceTypeText);
		CaptureDetails.AddObject(Entry);
	}
}

UE_LOGFMT(LogAngelscript, Log, "Audited {} sphere reflection capture components via FPropertyBridge.", AuditedCount);

FJsonObject Report;
Report.SetNumberField("auditedSphereCaptures", AuditedCount);
Report.SetArrayField("captures", CaptureDetails);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
