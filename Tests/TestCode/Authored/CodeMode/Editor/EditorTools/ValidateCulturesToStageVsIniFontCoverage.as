/**
 * @version v1
 * @summary Cross-checks CulturesToStage in DefaultGame.ini against compiled LocRes packs and verifies CJK fallback font coverage for East Asian locales.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:UMGTreeInspect
 *
 * validate-cultures-to-stage-against-ini-and-font-coverage
 */
/**
 * @begin validate-cultures-to-stage-against-ini-and-font-coverage
 * @summary Compares ProjectPackagingSettings CulturesToStage with available LocRes cultures and checks for CJK composite font assets when needed.
 * @topic CodeMode
 */
FString PackagingSection = "/Script/UnrealEd.ProjectPackagingSettings";
TArray<FString> CulturesToStage;
Config::GetArray(PackagingSection, "CulturesToStage", CulturesToStage, "DefaultGame.ini");

TArray<FString> CompiledLocResCultures;
LocalizationAudit::GetAvailableLocResCultures("Game", CompiledLocResCultures);

bool bRequiresCjkFont = false;
FJsonArray MissingLocRes;

for (int32 i = 0; i < CulturesToStage.Num(); ++i)
{
	FString Culture = CulturesToStage[i].TrimStartAndEnd();
	if (Culture.StartsWith("zh") || Culture.StartsWith("ja") || Culture.StartsWith("ko"))
	{
		bRequiresCjkFont = true;
	}
	if (!CompiledLocResCultures.Contains(Culture))
	{
		MissingLocRes.AddString(Culture);
	}
}

TArray<FAssetData> Fonts;
FTopLevelAssetPath FontClass(FName("/Script/Engine"), FName("Font"));
IAssetRegistry::GetAssetsByClass(FontClass, Fonts);

int32 CjkCapableFonts = 0;
for (int32 f = 0; f < Fonts.Num(); ++f)
{
	FString FontPkg = Fonts[f].PackageName.ToString();
	if (FontPkg.StartsWith("/Game/") && (FontPkg.Contains("CJK") || FontPkg.Contains("Noto") || FontPkg.Contains("Fallback")))
	{
		CjkCapableFonts += 1;
	}
}

bool bFontGap = bRequiresCjkFont && (CjkCapableFonts == 0);

FJsonObject Report;
Report.SetBoolField("passed", MissingLocRes.Num() == 0 && !bFontGap);
Report.SetNumberField("stagedCultureCount", CulturesToStage.Num());
Report.SetNumberField("compiledLocResCount", CompiledLocResCultures.Num());
Report.SetBoolField("requiresCjkFont", bRequiresCjkFont);
Report.SetNumberField("cjkCapableFontCount", CjkCapableFonts);
Report.SetArrayField("missingLocResCultures", MissingLocRes);

UE_LOGFMT(LogAngelscript, Log, "Validated {} CulturesToStage: {} missing LocRes, {} CJK fonts.", CulturesToStage.Num(), MissingLocRes.Num(), CjkCapableFonts);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
