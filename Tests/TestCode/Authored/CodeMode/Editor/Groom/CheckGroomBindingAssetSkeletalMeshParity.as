/**
 * @version v1
 * @summary Audits UGroomBindingAsset source and target skeletal mesh references for missing links and LOD count parity.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:GroomInspect
 *
 * check-groom-binding-asset-skeletal-mesh-parity
 */
/**
 * @begin check-groom-binding-asset-skeletal-mesh-parity
 * @summary Inspects all project UGroomBindingAsset files to verify non-null Groom, valid source/target USkeletalMesh references, and matching LOD counts.
 * @topic CodeMode
 */
TArray<FAssetData> BindingAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/HairStrandsCore"), FName("GroomBindingAsset")), BindingAssets);

FJsonArray BrokenBindings;
int32 InspectedBindings = 0;

for (int32 Index = 0; Index < BindingAssets.Num(); ++Index)
{
	FString PackageStr = FString::Format("{}", BindingAssets[Index].PackageName);
	if (!PackageStr.StartsWith("/Game/"))
	{
		continue;
	}

	UGroomBindingAsset Binding = Cast<UGroomBindingAsset>(BindingAssets[Index].GetAsset());
	if (Binding == nullptr)
	{
		continue;
	}

	InspectedBindings += 1;
	UGroomAsset Groom = GroomAudit::GetBindingGroomAsset(Binding);
	USkeletalMesh SourceMesh = GroomAudit::GetBindingSourceSkeletalMesh(Binding);
	USkeletalMesh TargetMesh = GroomAudit::GetBindingTargetSkeletalMesh(Binding);
	int32 NumInterpolationPoints = GroomAudit::GetBindingNumInterpolationPoints(Binding);

	FString Issue = "";
	if (Groom == nullptr)
	{
		Issue = "MissingGroomReference";
	}
	else if (TargetMesh == nullptr)
	{
		Issue = "MissingTargetSkeletalMesh";
	}
	else if (SourceMesh != nullptr && SourceMesh.GetLODNum() != TargetMesh.GetLODNum())
	{
		Issue = "SourceTargetLodCountMismatch";
	}
	else if (NumInterpolationPoints <= 0)
	{
		Issue = "InvalidInterpolationPointCount";
	}

	if (!Issue.IsEmpty())
	{
		FJsonObject Entry;
		Entry.SetStringField("bindingPath", Binding.GetPathName());
		Entry.SetStringField("issue", Issue);
		Entry.SetNumberField("interpolationPoints", NumInterpolationPoints);
		Entry.SetBoolField("hasSourceMesh", SourceMesh != nullptr);
		Entry.SetBoolField("hasTargetMesh", TargetMesh != nullptr);
		BrokenBindings.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedBindings", InspectedBindings);
Report.SetNumberField("brokenBindingCount", BrokenBindings.Num());
Report.SetArrayField("brokenBindings", BrokenBindings);

if (BrokenBindings.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Groom binding audit detected {} broken or mismatched UGroomBindingAsset files.", BrokenBindings.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} UGroomBindingAsset files with valid groom and skeletal mesh parity.", InspectedBindings);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
