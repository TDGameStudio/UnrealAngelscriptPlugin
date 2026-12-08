/**
 * @version v1
 * @summary Audit live UGameInstanceSubsystem instances for hard UObject references pointing to UWorld, ULevel, or AActor instances.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-subsystem-ref-retention
 */
/**
 * @begin check-subsystem-ref-retention
 * @summary Inspects outgoing GC references from every UGameInstanceSubsystem in GUObjectArray to catch cross-map level or actor leaks.
 * @topic CodeMode
 */
int32 ArrayNum = GUObjectArray::GetObjectArrayNum();
int32 SubsystemCount = 0;
int32 Violations = 0;
FJsonArray SubsystemFindings;

for (int32 Idx = 0; Idx < ArrayNum; ++Idx)
{
	UObject Obj = GUObjectArray::IndexToObject(Idx);
	if (Obj == nullptr || GUObjectArray::IsUnreachable(Idx))
	{
		continue;
	}

	UGameInstanceSubsystem Subsys = Cast<UGameInstanceSubsystem>(Obj);
	if (Subsys == nullptr || Subsys.HasAnyFlags(EObjectFlags::RF_ClassDefaultObject))
	{
		continue;
	}

	SubsystemCount += 1;
	TArray<UObject> DirectRefs;
	GCDebug::GetDirectReferencedObjects(Subsys, DirectRefs);

	FJsonArray WorldScopedRefs;
	for (int32 r = 0; r < DirectRefs.Num(); ++r)
	{
		UObject RefObj = DirectRefs[r];
		if (RefObj == nullptr)
		{
			continue;
		}

		bool bIsWorldScoped = (Cast<AActor>(RefObj) != nullptr)
			|| (Cast<ULevel>(RefObj) != nullptr)
			|| (Cast<UWorld>(RefObj) != nullptr)
			|| (Cast<UActorComponent>(RefObj) != nullptr);

		if (bIsWorldScoped)
		{
			Violations += 1;
			FJsonObject RefRow;
			RefRow.SetStringField("targetName", RefObj.GetName());
			RefRow.SetStringField("targetClass", RefObj.GetClass().GetName());
			RefRow.SetStringField("targetPath", RefObj.GetPathName());
			WorldScopedRefs.AddObject(RefRow);
		}
	}

	if (WorldScopedRefs.Num() > 0)
	{
		FJsonObject SubRow;
		SubRow.SetStringField("subsystemClass", Subsys.GetClass().GetName());
		SubRow.SetStringField("subsystemPath", Subsys.GetPathName());
		SubRow.SetNumberField("worldScopedRefCount", WorldScopedRefs.Num());
		SubRow.SetArrayField("worldScopedRefs", WorldScopedRefs);
		SubsystemFindings.AddObject(SubRow);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedSubsystems", SubsystemCount);
Report.SetNumberField("totalWorldScopedHardRefs", Violations);
Report.SetNumberField("offendingSubsystemCount", SubsystemFindings.Num());
Report.SetArrayField("findings", SubsystemFindings);

if (Violations > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "GameInstanceSubsystem retention audit found {} hard world/actor refs across {} subsystems.", Violations, SubsystemFindings.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "GameInstanceSubsystem retention audit clean across {} active subsystems.", SubsystemCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
