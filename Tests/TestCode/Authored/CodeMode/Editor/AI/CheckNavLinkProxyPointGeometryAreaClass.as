/**
 * @version v1
 * @summary Audits ANavLinkProxy Blueprint CDOs for degenerate zero-length PointLinks, null AreaClass assignments, and tiny SnapRadius defaults.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:NavigationInspect
 *
 * check-nav-link-proxy-point-geometry-area-class
 */
/**
 * @begin check-nav-link-proxy-point-geometry-area-class
 * @summary Inspects PointLinks and SmartLinkComp defaults on all ANavLinkProxy Blueprints under /Game to flag zero-length links, missing AreaClass, and SnapRadius under 15cm.
 * @topic CodeMode
 */
float32 MinLinkLengthCm = 25.0f;
float32 MinSnapRadiusCm = 15.0f;

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray Issues;
int32 ScannedBlueprints = 0;
int32 DegenerateLinkCount = 0;
int32 NullAreaClassCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	if (Assets[Index].AssetClassPath.AssetName != FName("Blueprint"))
	{
		continue;
	}

	UBlueprint BP = Cast<UBlueprint>(Assets[Index].GetAsset());
	if (BP == nullptr || BP.ParentClass == nullptr || !BP.ParentClass.IsChildOf(ANavLinkProxy::StaticClass()))
	{
		continue;
	}

	ScannedBlueprints += 1;
	TArray<float32> LinkLengthsCm;
	TArray<float32> SnapRadiiCm;
	TArray<bool> HasValidAreaClass;
	NavigationAudit::InspectNavLinkProxyBlueprint(BP, LinkLengthsCm, SnapRadiiCm, HasValidAreaClass);

	for (int32 LIdx = 0; LIdx < LinkLengthsCm.Num(); ++LIdx)
	{
		bool bTooShort = LinkLengthsCm[LIdx] < MinLinkLengthCm;
		bool bSmallSnap = SnapRadiiCm[LIdx] < MinSnapRadiusCm;
		bool bMissingArea = !HasValidAreaClass[LIdx];

		if (bTooShort || bSmallSnap || bMissingArea)
		{
			if (bTooShort)
			{
				DegenerateLinkCount += 1;
			}
			if (bMissingArea)
			{
				NullAreaClassCount += 1;
			}

			FJsonObject Item;
			Item.SetStringField("blueprintPath", BP.GetPathName());
			Item.SetNumberField("linkIndex", LIdx);
			Item.SetNumberField("linkLengthCm", LinkLengthsCm[LIdx]);
			Item.SetNumberField("snapRadiusCm", SnapRadiiCm[LIdx]);
			Item.SetBoolField("hasValidAreaClass", HasValidAreaClass[LIdx]);
			Issues.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedNavLinkBlueprints", ScannedBlueprints);
Report.SetNumberField("degenerateLinkCount", DegenerateLinkCount);
Report.SetNumberField("nullAreaClassCount", NullAreaClassCount);
Report.SetArrayField("issues", Issues);

if (Issues.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} NavLinkProxy geometry or AreaClass issues across {} Blueprints.", Issues.Num(), ScannedBlueprints);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} ANavLinkProxy Blueprints have valid point link spans, snap radii, and AreaClass assignments.", ScannedBlueprints);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
