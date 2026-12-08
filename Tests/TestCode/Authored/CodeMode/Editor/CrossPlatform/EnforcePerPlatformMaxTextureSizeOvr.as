/**
 * @version v1
 * @summary Audits high-resolution 2K and 4K Texture2D assets for missing PerPlatform MaxTextureSize downscale overrides on Mobile and Switch targets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:FPropertyBridge
 *
 * enforce-per-platform-max-texture-size-overrides
 */
/**
 * @begin enforce-per-platform-max-texture-size-overrides
 * @summary Inspects MaxTextureSize per-platform overrides on Texture2D assets >= 2048px under /Game/Art and reports assets exceeding 1024px on Mobile or Switch.
 * @topic CodeMode
 */
TArray<FAssetData> ArtTextures;
IAssetRegistry::GetAssetsByPath(FName("/Game/Art"), ArtTextures, true);

const int32 MobileMaxCap = 1024;
const int32 SwitchMaxCap = 1024;
int32 HighResTexturesFound = 0;
int32 MissingMobileCapCount = 0;
int32 MissingSwitchCapCount = 0;
FJsonArray NonCompliantTextures;

for (int32 Index = 0; Index < ArtTextures.Num(); ++Index)
{
	FAssetData Asset = ArtTextures[Index];
	if (Asset.AssetClassPath.AssetName != FName("Texture2D"))
	{
		continue;
	}

	UTexture2D Tex = Cast<UTexture2D>(Asset.GetAsset());
	if (Tex == nullptr)
	{
		continue;
	}

	int32 SourceMaxDim = FMath::Max(Tex.Blueprint_GetSizeX(), Tex.Blueprint_GetSizeY());
	if (SourceMaxDim < 2048)
	{
		continue;
	}

	HighResTexturesFound += 1;
	int32 MobileLimit = PlatformOverrideAudit::GetPerPlatformInt(Tex, "MaxTextureSize", "Mobile");
	int32 SwitchLimit = PlatformOverrideAudit::GetPerPlatformInt(Tex, "MaxTextureSize", "Switch");

	bool bBadMobile = MobileLimit == 0 || MobileLimit > MobileMaxCap;
	bool bBadSwitch = SwitchLimit == 0 || SwitchLimit > SwitchMaxCap;

	if (bBadMobile)
	{
		MissingMobileCapCount += 1;
	}
	if (bBadSwitch)
	{
		MissingSwitchCapCount += 1;
	}

	if (bBadMobile || bBadSwitch)
	{
		FJsonObject Item;
		Item.SetStringField("packageName", FString::Format("{}", Asset.PackageName));
		Item.SetNumberField("sourceMaxDim", SourceMaxDim);
		Item.SetNumberField("mobileMaxTextureSize", MobileLimit);
		Item.SetNumberField("switchMaxTextureSize", SwitchLimit);
		Item.SetBoolField("needsMobileOverride", bBadMobile);
		Item.SetBoolField("needsSwitchOverride", bBadSwitch);
		NonCompliantTextures.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("highResTexturesFound", HighResTexturesFound);
Report.SetNumberField("missingMobileCapCount", MissingMobileCapCount);
Report.SetNumberField("missingSwitchCapCount", MissingSwitchCapCount);
Report.SetNumberField("mobileCapLimit", MobileMaxCap);
Report.SetNumberField("switchCapLimit", SwitchMaxCap);
Report.SetArrayField("nonCompliantTextures", NonCompliantTextures);

if (NonCompliantTextures.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Per-platform MaxTextureSize audit flagged {} of {} high-res textures ({} Mobile, {} Switch).", NonCompliantTextures.Num(), HighResTexturesFound, MissingMobileCapCount, MissingSwitchCapCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} high-resolution textures have compliant Mobile and Switch MaxTextureSize overrides.", HighResTexturesFound);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
