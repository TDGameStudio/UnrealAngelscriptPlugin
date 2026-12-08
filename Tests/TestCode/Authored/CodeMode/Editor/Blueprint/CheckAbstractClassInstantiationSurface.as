/**
 * @version v1
 * @summary Audits abstract UClass definitions to detect orphaned abstract bases with zero concrete subclasses.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * check-abstract-class-instantiation-surface
 */
/**
 * @begin check-abstract-class-instantiation-surface
 * @summary Scans loaded UClasses for abstract bases and verifies whether each has at least one concrete subclass.
 * @topic CodeMode
 */
TArray<UClass> AllClasses;
UClass::GetAllClasses(AllClasses);

TMap<FString, int32> ConcreteChildCounts;
TArray<UClass> AbstractClasses;

for (int32 Index = 0; Index < AllClasses.Num(); ++Index)
{
	UClass Cls = AllClasses[Index];
	if (Cls == nullptr)
	{
		continue;
	}

	FString PathName = Cls.GetPathName();
	bool bIsProjectClass = PathName.StartsWith("/Game/") || PathName.StartsWith("/Script/Angelscript");
	if (!bIsProjectClass)
	{
		continue;
	}

	if (Cls.IsAbstract())
	{
		AbstractClasses.Add(Cls);
	}
	else
	{
		UClass SuperCursor = Cls.GetSuperClass();
		while (SuperCursor != nullptr)
		{
			FString SuperPath = SuperCursor.GetPathName();
			int32 ExistingCount = 0;
			ConcreteChildCounts.Find(SuperPath, ExistingCount);
			ConcreteChildCounts.Add(SuperPath, ExistingCount + 1);
			SuperCursor = SuperCursor.GetSuperClass();
		}
	}
}

FJsonArray OrphanedAbstracts;
FJsonArray HealthyAbstracts;

for (int32 Index = 0; Index < AbstractClasses.Num(); ++Index)
{
	UClass AbsCls = AbstractClasses[Index];
	FString AbsPath = AbsCls.GetPathName();
	int32 ChildCount = 0;
	ConcreteChildCounts.Find(AbsPath, ChildCount);

	FJsonObject Entry;
	Entry.SetStringField("className", AbsCls.GetName().ToString());
	Entry.SetStringField("classPath", AbsPath);
	Entry.SetNumberField("concreteSubclassCount", ChildCount);

	if (ChildCount == 0)
	{
		OrphanedAbstracts.AddObject(Entry);
	}
	else
	{
		HealthyAbstracts.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("totalProjectAbstractClasses", AbstractClasses.Num());
Report.SetNumberField("orphanedAbstractCount", OrphanedAbstracts.Num());
Report.SetArrayField("orphanedAbstracts", OrphanedAbstracts);
Report.SetArrayField("healthyAbstracts", HealthyAbstracts);

if (OrphanedAbstracts.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} abstract project classes with zero concrete subclasses.", OrphanedAbstracts.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} abstract project classes have concrete subclasses.", AbstractClasses.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
