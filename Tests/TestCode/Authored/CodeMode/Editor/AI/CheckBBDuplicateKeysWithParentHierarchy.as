/**
 * @version v1
 * @summary Detects duplicate Blackboard key names colliding with ancestor UBlackboardData parent entries and type shadowing mismatches.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:BlackboardInspect
 *
 * check-bb-duplicate-keys-with-parent-hierarchy
 */
/**
 * @begin check-bb-duplicate-keys-with-parent-hierarchy
 * @summary Walks UBlackboardData::Parent chains with cycle protection to catch child keys that duplicate or shadow parent key names and types.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray Collisions;
int32 ScannedBlackboards = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	if (Assets[Index].AssetClassPath.AssetName != FName("BlackboardData"))
	{
		continue;
	}

	UBlackboardData BB = Cast<UBlackboardData>(Assets[Index].GetAsset());
	if (BB == nullptr || BB.Parent == nullptr)
	{
		continue;
	}

	ScannedBlackboards += 1;
	TMap<FName, FString> AncestorKeyTypes;
	TMap<FString, bool> VisitedParents;
	UBlackboardData Cursor = BB.Parent;
	while (Cursor != nullptr)
	{
		FString CursorPath = Cursor.GetPathName();
		bool bSeen = false;
		if (VisitedParents.Find(CursorPath, bSeen))
		{
			break;
		}
		VisitedParents.Add(CursorPath, true);

		for (int32 PIdx = 0; PIdx < Cursor.Keys.Num(); ++PIdx)
		{
			FName EntryName = Cursor.Keys[PIdx].EntryName;
			FString KeyTypeName = Cursor.Keys[PIdx].KeyType != nullptr ? Cursor.Keys[PIdx].KeyType.GetClass().GetName() : "Null";
			AncestorKeyTypes.Add(EntryName, KeyTypeName);
		}
		Cursor = Cursor.Parent;
	}

	for (int32 KIdx = 0; KIdx < BB.Keys.Num(); ++KIdx)
	{
		FName ChildKey = BB.Keys[KIdx].EntryName;
		FString ParentType;
		if (AncestorKeyTypes.Find(ChildKey, ParentType))
		{
			FString ChildType = BB.Keys[KIdx].KeyType != nullptr ? BB.Keys[KIdx].KeyType.GetClass().GetName() : "Null";
			FJsonObject Entry;
			Entry.SetStringField("blackboardPath", BB.GetPathName());
			Entry.SetStringField("parentBlackboard", BB.Parent.GetPathName());
			Entry.SetStringField("duplicateKeyName", ChildKey.ToString());
			Entry.SetStringField("childKeyType", ChildType);
			Entry.SetStringField("ancestorKeyType", ParentType);
			Entry.SetBoolField("typeShadowMismatch", ChildType != ParentType);
			Collisions.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedDerivedBlackboards", ScannedBlackboards);
Report.SetNumberField("duplicateKeyCollisionCount", Collisions.Num());
Report.SetArrayField("collisions", Collisions);

if (Collisions.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} duplicate Blackboard keys colliding with parent assets across {} derived Blackboards.", Collisions.Num(), ScannedBlackboards);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Zero parent-child Blackboard key name collisions found across {} derived Blackboards.", ScannedBlackboards);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
