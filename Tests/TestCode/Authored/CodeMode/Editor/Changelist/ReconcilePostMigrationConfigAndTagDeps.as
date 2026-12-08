/**
 * @version v1
 * @summary Reconciles GameplayTag and custom collision profile references inside freshly migrated assets against the receiving project's config definitions.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 * @topic Cap:ClangAutoBind
 *
 * reconcile-post-migration-config-and-tag-deps
 */
/**
 * @begin reconcile-post-migration-config-and-tag-deps
 * @summary Inspects serialized GameplayTag and CollisionProfileName properties on migrated assets and flags entries absent from DefaultGameplayTags.ini or DefaultEngine.ini.
 * @topic CodeMode
 */
FName MigratedFolder = FName("/Game/Weapons/ModularPistol");
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(MigratedFolder, Assets, true);

TSet<FString> RegisteredGameplayTags;
GameplayTagsAudit::GetAllRegisteredTagStrings(RegisteredGameplayTags);

TSet<FString> RegisteredCollisionProfiles;
CollisionAudit::GetAllProjectCollisionProfileNames(RegisteredCollisionProfiles);

int32 InspectedObjects = 0;
FJsonArray MissingTagRefs;
FJsonArray MissingCollisionProfiles;

for (int32 Idx = 0; Idx < Assets.Num(); ++Idx)
{
	UObject Obj = Assets[Idx].GetAsset();
	if (Obj == nullptr)
	{
		continue;
	}
	InspectedObjects += 1;

	TArray<FString> ReferencedTags;
	Reflection::CollectGameplayTagStrings(Obj, ReferencedTags);
	for (int32 TagIdx = 0; TagIdx < ReferencedTags.Num(); ++TagIdx)
	{
		FString TagStr = ReferencedTags[TagIdx];
		if (!TagStr.IsEmpty() && !RegisteredGameplayTags.Contains(TagStr))
		{
			FJsonObject MissTag;
			MissTag.SetStringField("packageName", FString::Format("{}", Assets[Idx].PackageName));
			MissTag.SetStringField("missingGameplayTag", TagStr);
			MissingTagRefs.AddObject(MissTag);
		}
	}

	TArray<FString> ReferencedProfiles;
	Reflection::CollectCollisionProfileNames(Obj, ReferencedProfiles);
	for (int32 ProfIdx = 0; ProfIdx < ReferencedProfiles.Num(); ++ProfIdx)
	{
		FString ProfStr = ReferencedProfiles[ProfIdx];
		if (!ProfStr.IsEmpty() && ProfStr != "Custom" && !RegisteredCollisionProfiles.Contains(ProfStr))
		{
			FJsonObject MissProf;
			MissProf.SetStringField("packageName", FString::Format("{}", Assets[Idx].PackageName));
			MissProf.SetStringField("missingCollisionProfile", ProfStr);
			MissingCollisionProfiles.AddObject(MissProf);
		}
	}
}

bool bConfigAligned = MissingTagRefs.Num() == 0 && MissingCollisionProfiles.Num() == 0;
FJsonObject Report;
Report.SetStringField("migratedFolder", FString::Format("{}", MigratedFolder));
Report.SetBoolField("configAligned", bConfigAligned);
Report.SetNumberField("inspectedObjects", InspectedObjects);
Report.SetNumberField("missingTagCount", MissingTagRefs.Num());
Report.SetNumberField("missingCollisionProfileCount", MissingCollisionProfiles.Num());
Report.SetArrayField("missingGameplayTags", MissingTagRefs);
Report.SetArrayField("missingCollisionProfiles", MissingCollisionProfiles);

if (!bConfigAligned)
{
	UE_LOGFMT(LogAngelscript, Warning, "Post-migration config reconciliation found {} unregistered GameplayTags and {} unknown collision profiles.", MissingTagRefs.Num(), MissingCollisionProfiles.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Post-migration config reconciliation passed across {} migrated assets.", InspectedObjects);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
