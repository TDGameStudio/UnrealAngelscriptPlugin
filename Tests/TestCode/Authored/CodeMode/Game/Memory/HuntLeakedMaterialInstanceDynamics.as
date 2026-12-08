/**
 * @version v1
 * @summary Hunt orphaned UMaterialInstanceDynamic instances in GUObjectArray whose outer is transient or belongs to a destroyed object.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * hunt-leaked-material-instance-dynamics
 */
/**
 * @begin hunt-leaked-material-instance-dynamics
 * @summary Iterates GUObjectArray for UMaterialInstanceDynamic objects, checks outer validity and transient ownership, and reports leaked MIDs.
 * @topic CodeMode
 */
int32 ArrayNum = GUObjectArray::GetObjectArrayNum();
TMap<FString, int32> OrphanedByParent;
FJsonArray OrphanSamples;
int32 TotalMids = 0;
int32 TransientOuterMids = 0;
int32 RootedMids = 0;

for (int32 Idx = 0; Idx < ArrayNum; ++Idx)
{
	UObject Obj = GUObjectArray::IndexToObject(Idx);
	if (Obj == nullptr || GUObjectArray::IsUnreachable(Idx))
	{
		continue;
	}

	UMaterialInstanceDynamic Mid = Cast<UMaterialInstanceDynamic>(Obj);
	if (Mid == nullptr || Mid.HasAnyFlags(EObjectFlags::RF_ClassDefaultObject))
	{
		continue;
	}

	TotalMids += 1;
	UObject OuterObj = Mid.GetOuter();
	bool bTransientOuter = OuterObj != nullptr && OuterObj.IsTransient();
	bool bRooted = Mid.GetIsRooted();

	if (bRooted)
	{
		RootedMids += 1;
	}

	if (bTransientOuter || bRooted)
	{
		if (bTransientOuter)
		{
			TransientOuterMids += 1;
		}

		FString ParentKey = Mid.Parent != nullptr ? Mid.Parent.GetPathName() : "None";
		if (OrphanedByParent.Contains(ParentKey))
		{
			OrphanedByParent[ParentKey] = OrphanedByParent[ParentKey] + 1;
		}
		else
		{
			OrphanedByParent.Add(ParentKey, 1);
		}

		if (OrphanSamples.Num() < 30)
		{
			FJsonObject Sample;
			Sample.SetStringField("name", Mid.GetName());
			Sample.SetStringField("parent", ParentKey);
			Sample.SetBoolField("transientOuter", bTransientOuter);
			Sample.SetBoolField("isRooted", bRooted);
			Sample.SetStringField("outerPath", OuterObj != nullptr ? OuterObj.GetPathName() : "None");
			OrphanSamples.AddObject(Sample);
		}
	}
}

FJsonArray ParentBreakdown;
for (auto& __Pair : OrphanedByParent)
{
	auto Key = __Pair.Key;
	auto Value = __Pair.Value;
	FJsonObject Row;
	Row.SetStringField("parentMaterial", Key);
	Row.SetNumberField("count", Value);
	ParentBreakdown.AddObject(Row);
}

FJsonObject Report;
Report.SetNumberField("totalLiveMIDs", TotalMids);
Report.SetNumberField("transientOuterMIDs", TransientOuterMids);
Report.SetNumberField("rootedMIDs", RootedMids);
Report.SetArrayField("byParentMaterial", ParentBreakdown);
Report.SetArrayField("samples", OrphanSamples);

UE_LOGFMT(LogAngelscript, Log, "GUObjectArray MID hunt: {} total MIDs ({} transient-outer, {} rooted).", TotalMids, TransientOuterMids, RootedMids);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
