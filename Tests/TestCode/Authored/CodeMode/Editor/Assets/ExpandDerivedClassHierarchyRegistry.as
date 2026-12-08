/**
 * @version v1
 * @summary Expand native and Blueprint subclasses of UActorComponent via IAssetRegistry::GetDerivedClassNames while excluding USceneComponent branches.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * expand-derived-class-hierarchy-registry
 */
/**
 * @begin expand-derived-class-hierarchy-registry
 * @summary Query non-scene UActorComponent subclasses using GetDerivedClassNames with an exclusion set and separate native vs Blueprint classes.
 * @topic CodeMode
 */
TArray<FTopLevelAssetPath> BaseClasses;
BaseClasses.Add(FTopLevelAssetPath(UActorComponent::StaticClass()));

TSet<FTopLevelAssetPath> ExcludedClasses;
ExcludedClasses.Add(FTopLevelAssetPath(USceneComponent::StaticClass()));

TSet<FTopLevelAssetPath> DerivedClasses;
IAssetRegistry::GetDerivedClassNames(BaseClasses, ExcludedClasses, DerivedClasses);

FJsonArray NativeComponents;
FJsonArray BlueprintComponents;

for (FTopLevelAssetPath ClassPath : DerivedClasses)
{
	FString PathStr = ClassPath.ToString();
	if (PathStr.StartsWith("/Script/"))
	{
		NativeComponents.AddString(PathStr);
	}
	else if (PathStr.StartsWith("/Game/"))
	{
		BlueprintComponents.AddString(PathStr);
	}
}

FJsonObject Report;
Report.SetStringField("baseClass", "/Script/Engine.ActorComponent");
Report.SetStringField("excludedBranch", "/Script/Engine.SceneComponent");
Report.SetNumberField("totalDerivedCount", DerivedClasses.Num());
Report.SetNumberField("nativeComponentCount", NativeComponents.Num());
Report.SetNumberField("blueprintComponentCount", BlueprintComponents.Num());
Report.SetArrayField("blueprintComponents", BlueprintComponents);

UE_LOGFMT(LogAngelscript, Log, "Derived hierarchy query found {} native and {} Blueprint logic components.", NativeComponents.Num(), BlueprintComponents.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
