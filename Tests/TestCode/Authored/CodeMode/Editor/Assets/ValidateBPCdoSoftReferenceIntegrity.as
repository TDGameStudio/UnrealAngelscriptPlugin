/**
 * @version v1
 * @summary Audits Actor Blueprint CDOs using FProperty reflection dumps to verify that serialized /Game/ soft object path properties resolve to existing assets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 *
 * validate-bp-cdo-soft-reference-integrity
 */
/**
 * @begin validate-bp-cdo-soft-reference-integrity
 * @summary Queries Actor Blueprint CDOs via AssetRegistry, reads SoftAssetPath editor property text via Reflection, and validates existence with UEditorAssetSubsystem.
 * @topic CodeMode
 */
UEditorAssetSubsystem AssetSubsys = UEditorAssetSubsystem::Get();
if (AssetSubsys == nullptr)
{
	Throw("UEditorAssetSubsystem is unavailable for Blueprint CDO soft reference auditing.");
}

TArray<UObject> ActorCdos;
IAssetRegistry::GetBlueprintCDOsByParentClass(AActor::StaticClass(), ActorCdos);

int32 CdosChecked = 0;
int32 SoftPropsFound = 0;
FJsonArray BrokenCdoRefs;

for (int32 Index = 0; Index < ActorCdos.Num(); ++Index)
{
	UObject Cdo = ActorCdos[Index];
	if (Cdo == nullptr)
	{
		continue;
	}

	CdosChecked += 1;
	FString SoftPropText;
	if (!CodeMode::Reflection::GetPropertyText(Cdo, FName("DefaultAssetPath"), SoftPropText) || SoftPropText.IsEmpty())
	{
		continue;
	}

	if (!SoftPropText.StartsWith("/Game/"))
	{
		continue;
	}

	SoftPropsFound += 1;
	int32 DotIdx = SoftPropText.Find(".");
	FString PkgPath = DotIdx > 0 ? SoftPropText.Left(DotIdx) : SoftPropText;
	if (!AssetSubsys.DoesAssetExist(PkgPath))
	{
		FJsonObject Broken;
		Broken.SetStringField("cdoPath", Cdo.GetPathName());
		Broken.SetStringField("propertyName", "DefaultAssetPath");
		Broken.SetStringField("brokenSoftPath", SoftPropText);
		BrokenCdoRefs.AddObject(Broken);
	}
}

FJsonObject Report;
Report.SetNumberField("actorCdosChecked", CdosChecked);
Report.SetNumberField("softPropertiesFound", SoftPropsFound);
Report.SetNumberField("brokenReferenceCount", BrokenCdoRefs.Num());
Report.SetArrayField("brokenCdoReferences", BrokenCdoRefs);

if (BrokenCdoRefs.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Actor Blueprint CDO audit detected {} broken DefaultAssetPath soft references.", BrokenCdoRefs.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Audited {} Actor Blueprint CDOs ({} soft paths verified cleanly).", CdosChecked, SoftPropsFound);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
