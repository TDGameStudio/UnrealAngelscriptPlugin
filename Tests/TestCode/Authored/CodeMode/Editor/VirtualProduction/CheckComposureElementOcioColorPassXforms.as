/**
 * @version v1
 * @summary Audits Composure ACompositingElement transform passes for missing or inconsistent UCompositingOpenColorIOPass configurations.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:OpenColorIO
 * @topic Cap:VirtualProduction
 *
 * check-composure-element-ocio-color-pass-xforms
 */
/**
 * @begin check-composure-element-ocio-color-pass-xforms
 * @summary Scans level ACompositingElement actors to ensure CG and media plate layers share consistent OCIO color transform passes.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world is available.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

FJsonArray PassDiscrepancies;
int32 InspectedElements = 0;
int32 ElementsWithOcioPass = 0;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr || !VpAudit::IsCompositingElementActor(Actor))
	{
		continue;
	}

	InspectedElements += 1;
	bool bHasOcioPass = VpAudit::HasComposureOcioTransformPass(Actor);
	bool bOcioPassEnabled = VpAudit::IsComposureOcioPassEnabled(Actor);
	FString ConfigPath = VpAudit::GetComposureOcioConfigPath(Actor);

	if (bHasOcioPass)
	{
		ElementsWithOcioPass += 1;
	}

	if (!bHasOcioPass || !bOcioPassEnabled || ConfigPath.IsEmpty())
	{
		FJsonObject Entry;
		Entry.SetStringField("elementLabel", Actor.GetActorNameOrLabel());
		Entry.SetBoolField("hasOcioPass", bHasOcioPass);
		Entry.SetBoolField("ocioPassEnabled", bOcioPassEnabled);
		Entry.SetStringField("ocioConfigPath", ConfigPath);
		PassDiscrepancies.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("inspectedCompositingElements", InspectedElements);
Report.SetNumberField("elementsWithOcioPass", ElementsWithOcioPass);
Report.SetNumberField("discrepancyCount", PassDiscrepancies.Num());
Report.SetArrayField("passDiscrepancies", PassDiscrepancies);

if (PassDiscrepancies.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Composure OCIO audit flagged {} compositing elements with missing or disabled OCIO passes.", PassDiscrepancies.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} Composure elements have enabled OpenColorIO transform passes.", InspectedElements);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
