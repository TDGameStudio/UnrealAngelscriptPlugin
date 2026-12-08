/**
 * @version v1
 * @summary Detects localization namespace and key collisions with conflicting source text across WidgetBlueprints.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:UMGTreeInspect
 * @topic Cap:ClangAutoBind
 *
 * check-duplicate-text-keys-across-namespaces
 */
/**
 * @begin check-duplicate-text-keys-across-namespaces
 * @summary Detects localization namespace and key collisions with conflicting source text across WidgetBlueprints.
 * @topic CodeMode
 */
TArray<FAssetData> WidgetAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), WidgetAssets, true);

TMap<FString, FString> KeyToSourceText;
TMap<FString, FString> KeyToFirstOwner;
FJsonArray Collisions;
int32 IndexedKeys = 0;

for (int32 i = 0; i < WidgetAssets.Num(); ++i)
{
	if (WidgetAssets[i].AssetClassPath.GetAssetName() != FName("WidgetBlueprint"))
	{
		continue;
	}

	TArray<UWidget> Widgets;
	UMGAudit::GetWidgetTree(WidgetAssets[i].GetSoftObjectPath().ToString(), Widgets);

	for (int32 w = 0; w < Widgets.Num(); ++w)
	{
		UTextBlock Txt = Cast<UTextBlock>(Widgets[w]);
		if (Txt == nullptr)
		{
			continue;
		}

		const FText& Value = Txt.GetText();
		FString Key = FTextInspector::GetKey(Value);
		if (Key.IsEmpty())
		{
			continue;
		}

		FString Namespace = FTextInspector::GetNamespace(Value);
		FString CompositeId = FString::Format("{}::{}", Namespace, Key);
		FString SourceStr = FTextInspector::GetSourceString(Value);
		FString Owner = FString::Format("{}:{}", WidgetAssets[i].PackageName, Txt.GetName());
		IndexedKeys++;

		FString ExistingSource;
		if (KeyToSourceText.Find(CompositeId, ExistingSource))
		{
			if (ExistingSource != SourceStr)
			{
				FJsonObject Collision;
				Collision.SetStringField("compositeKey", CompositeId);
				Collision.SetStringField("firstOwner", KeyToFirstOwner[CompositeId]);
				Collision.SetStringField("firstSource", ExistingSource);
				Collision.SetStringField("conflictingOwner", Owner);
				Collision.SetStringField("conflictingSource", SourceStr);
				Collisions.AddObject(Collision);
			}
		}
		else
		{
			KeyToSourceText.Add(CompositeId, SourceStr);
			KeyToFirstOwner.Add(CompositeId, Owner);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("indexedLocalizationKeys", IndexedKeys);
Report.SetNumberField("uniqueKeys", KeyToSourceText.Num());
Report.SetNumberField("collisionCount", Collisions.Num());
Report.SetArrayField("collisions", Collisions);

CodeMode::SetResultJson(Report.SaveToString(false));
UE_LOGFMT(LogAngelscript, Log, "Indexed {} localization keys; detected {} source-text collisions.", IndexedKeys, Collisions.Num());
/** @end */
