/**
 * @version v1
 * @summary Audit Texture2D assets under /Game/Art for the required T_ prefix and standard PBR channel suffixes (_D, _BC, _N, _ORM, _R, _M, _AO, _E, _MSK).
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * check-texture-prefix-and-channel-suffixes
 */
/**
 * @begin check-texture-prefix-and-channel-suffixes
 * @summary Check Texture2D names under /Game/Art for both T_ prefix compliance and recognized PBR channel suffixes.
 * @topic CodeMode
 */
FARFilter Filter;
Filter.bRecursivePaths = true;
Filter.PackagePaths.Add(FName("/Game/Art"));
Filter.ClassPaths.Add(FTopLevelAssetPath("/Script/Engine.Texture2D"));

TArray<FAssetData> Textures;
IAssetRegistry::GetAssets(Filter, Textures, true);

TArray<FString> ValidSuffixes;
ValidSuffixes.Add("_D");
ValidSuffixes.Add("_BC");
ValidSuffixes.Add("_N");
ValidSuffixes.Add("_ORM");
ValidSuffixes.Add("_R");
ValidSuffixes.Add("_M");
ValidSuffixes.Add("_AO");
ValidSuffixes.Add("_E");
ValidSuffixes.Add("_MSK");
ValidSuffixes.Add("_LUT");

FJsonArray MissingPrefix;
FJsonArray MissingSuffix;
int32 FullyCompliant = 0;

for (int32 Index = 0; Index < Textures.Num(); ++Index)
{
	FAssetData Asset = Textures[Index];
	FString Name = FString::Format("{}", Asset.AssetName);
	bool bHasPrefix = Name.StartsWith("T_");

	bool bHasSuffix = false;
	for (int32 SufIdx = 0; SufIdx < ValidSuffixes.Num(); ++SufIdx)
	{
		if (Name.EndsWith(ValidSuffixes[SufIdx]))
		{
			bHasSuffix = true;
			break;
		}
	}

	if (!bHasPrefix)
	{
		MissingPrefix.AddString(Asset.GetObjectPathString());
	}
	if (!bHasSuffix)
	{
		MissingSuffix.AddString(Asset.GetObjectPathString());
	}
	if (bHasPrefix && bHasSuffix)
	{
		FullyCompliant += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("scannedTextures", Textures.Num());
Report.SetNumberField("fullyCompliant", FullyCompliant);
Report.SetNumberField("missingPrefixCount", MissingPrefix.Num());
Report.SetNumberField("missingSuffixCount", MissingSuffix.Num());
Report.SetArrayField("missingPrefix", MissingPrefix);
Report.SetArrayField("missingSuffix", MissingSuffix);

UE_LOGFMT(LogAngelscript, Log, "Texture naming audit: {}/{} textures follow T_*_<Channel> convention.", FullyCompliant, Textures.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
