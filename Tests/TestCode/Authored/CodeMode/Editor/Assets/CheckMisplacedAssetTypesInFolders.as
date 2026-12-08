/**
 * @version v1
 * @summary Enforce folder-to-asset-class placement policies by flagging assets stored in mismatched content trees (e.g., Textures in Blueprints or Maps outside /Game/Maps).
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * check-misplaced-asset-types-in-folders
 */
/**
 * @begin check-misplaced-asset-types-in-folders
 * @summary Scan /Game assets and detect Texture2D, Blueprint, StaticMesh, and World assets stored in disallowed folders.
 * @topic CodeMode
 */
TArray<FAssetData> AllAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), AllAssets, true, true);

FTopLevelAssetPath WorldClass("/Script/Engine.World");
FTopLevelAssetPath TextureClass("/Script/Engine.Texture2D");
FTopLevelAssetPath BlueprintClass("/Script/Engine.Blueprint");
FTopLevelAssetPath StaticMeshClass("/Script/Engine.StaticMesh");

FJsonArray MisplacedAssets;

for (int32 Index = 0; Index < AllAssets.Num(); ++Index)
{
	FAssetData Asset = AllAssets[Index];
	FString PkgPath = FString::Format("{}", Asset.PackagePath);
	if (PkgPath.StartsWith("/Game/Developers"))
	{
		continue;
	}

	FString Reason = "";
	if (Asset.AssetClassPath == WorldClass && !PkgPath.StartsWith("/Game/Maps") && !PkgPath.StartsWith("/Game/Levels"))
	{
		Reason = "World map stored outside /Game/Maps or /Game/Levels";
	}
	else if (Asset.AssetClassPath == TextureClass && PkgPath.StartsWith("/Game/Blueprints"))
	{
		Reason = "Texture2D stored inside /Game/Blueprints";
	}
	else if (Asset.AssetClassPath == BlueprintClass && (PkgPath.StartsWith("/Game/Textures") || PkgPath.StartsWith("/Game/Materials")))
	{
		Reason = "Blueprint stored inside texture or material folder";
	}
	else if (Asset.AssetClassPath == StaticMeshClass && PkgPath.StartsWith("/Game/UI"))
	{
		Reason = "StaticMesh stored inside /Game/UI";
	}

	if (!Reason.IsEmpty())
	{
		FJsonObject Item;
		Item.SetStringField("objectPath", Asset.GetObjectPathString());
		Item.SetStringField("assetClass", Asset.AssetClassPath.ToString());
		Item.SetStringField("reason", Reason);
		MisplacedAssets.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedAssets", AllAssets.Num());
Report.SetNumberField("misplacedCount", MisplacedAssets.Num());
Report.SetArrayField("misplacedAssets", MisplacedAssets);

if (MisplacedAssets.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} assets placed in mismatched content folders.", MisplacedAssets.Num());
}
UE_LOGFMT(LogAngelscript, Log, "Folder placement audit scanned {} assets.", AllAssets.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
