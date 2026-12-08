/**
 * @version v1
 * @summary Audit loaded UClass definitions for rooted CDOs, transient generated classes, and excessive runtime Blueprint class proliferation.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:CoreUObject
 *
 * list-rooted-cdos-and-subclasses
 */
/**
 * @begin list-rooted-cdos-and-subclasses
 * @summary Iterates UClass::GetAllClasses() to count rooted classes, transient classes, and Blueprint-generated classes resident in memory.
 * @topic CodeMode
 */
TArray<UClass> AllClasses;
UClass::GetAllClasses(AllClasses);

int32 RootedClasses = 0;
int32 TransientClasses = 0;
int32 BlueprintGeneratedClasses = 0;
int32 SkelOrReinstClasses = 0;
FJsonArray ReinstSamples;

for (int32 Idx = 0; Idx < AllClasses.Num(); ++Idx)
{
	UClass Cls = AllClasses[Idx];
	if (Cls == nullptr)
	{
		continue;
	}

	if (Cls.GetIsRooted())
	{
		RootedClasses += 1;
	}
	if (Cls.IsTransient())
	{
		TransientClasses += 1;
	}

	FString ClsName = Cls.GetName().ToString();
	if (ClsName.EndsWith("_C"))
	{
		BlueprintGeneratedClasses += 1;
	}

	if (ClsName.StartsWith("REINST_") || ClsName.StartsWith("SKEL_") || ClsName.StartsWith("TRASHCLASS_"))
	{
		SkelOrReinstClasses += 1;
		if (ReinstSamples.Num() < 25)
		{
			FJsonObject Sample;
			Sample.SetStringField("className", ClsName);
			Sample.SetStringField("path", Cls.GetPathName());
			Sample.SetBoolField("isRooted", Cls.GetIsRooted());
			Sample.SetBoolField("isTransient", Cls.IsTransient());
			ReinstSamples.AddObject(Sample);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("totalLoadedClasses", AllClasses.Num());
Report.SetNumberField("rootedClasses", RootedClasses);
Report.SetNumberField("transientClasses", TransientClasses);
Report.SetNumberField("blueprintGeneratedClasses", BlueprintGeneratedClasses);
Report.SetNumberField("reinstOrTrashClasses", SkelOrReinstClasses);
Report.SetArrayField("reinstSamples", ReinstSamples);

if (SkelOrReinstClasses > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Class audit found {} REINST/SKEL/TRASHCLASS entries among {} loaded UClasses.", SkelOrReinstClasses, AllClasses.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Class audit completed across {} UClasses ({} BP generated, {} rooted).", AllClasses.Num(), BlueprintGeneratedClasses, RootedClasses);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
