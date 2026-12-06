/**
 * @version v1
 * @summary Detects redundant scalar overrides on material instances that match their parent defaults and clears them to restore inheritance.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MaterialEditing
 *
 * clear-stale-material-instance-overrides
 */
/**
 * @begin clear-stale-material-instance-overrides
 * @summary Compares scalar parameter values on UMaterialInstanceConstant assets against their parent defaults and clears near-identical overrides.
 * @topic CodeMode
 */
TArray<FName> CandidateScalars;
CandidateScalars.Add(n"Metallic");
CandidateScalars.Add(n"Specular");
CandidateScalars.Add(n"RoughnessMin");
CandidateScalars.Add(n"RoughnessMax");

TArray<FAssetData> Assets;
AssetRegistry::GetAssetsByPath(n"/Game/Materials/Instances", Assets, true);

FJsonArray CleanedEntries;
int32 AuditedCount = 0;
int32 RedundantMatches = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UMaterialInstanceConstant Instance = Cast<UMaterialInstanceConstant>(Assets[Index].GetAsset());
	if (Instance == nullptr || Instance.Parent == nullptr)
	{
		continue;
	}

	AuditedCount += 1;
	UMaterialInstanceConstant ParentMic = Cast<UMaterialInstanceConstant>(Instance.Parent);
	if (ParentMic == nullptr)
	{
		continue;
	}

	int32 MatchedOnInstance = 0;
	for (int32 ParamIdx = 0; ParamIdx < CandidateScalars.Num(); ++ParamIdx)
	{
		FName ParamName = CandidateScalars[ParamIdx];
		float32 ChildVal = UMaterialEditingLibrary::GetMaterialInstanceScalarParameterValue(Instance, ParamName);
		float32 ParentVal = UMaterialEditingLibrary::GetMaterialInstanceScalarParameterValue(ParentMic, ParamName);
		if (Math::Abs(ChildVal - ParentVal) <= 0.0001f)
		{
			MatchedOnInstance += 1;
		}
	}

	if (MatchedOnInstance == CandidateScalars.Num())
	{
		Instance.Modify();
		UMaterialEditingLibrary::ClearAllMaterialInstanceParameters(Instance);
		UMaterialEditingLibrary::UpdateMaterialInstance(Instance);
		RedundantMatches += 1;

		FJsonObject Entry;
		Entry.SetStringField("instancePath", Instance.GetPathName());
		Entry.SetStringField("parentPath", ParentMic.GetPathName());
		Entry.SetNumberField("matchedParameters", MatchedOnInstance);
		CleanedEntries.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedInstances", AuditedCount);
Report.SetNumberField("cleanedInstances", RedundantMatches);
Report.SetArrayField("cleaned", CleanedEntries);

Log(f"Cleared redundant parameter overrides on {RedundantMatches} of {AuditedCount} material instances.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
