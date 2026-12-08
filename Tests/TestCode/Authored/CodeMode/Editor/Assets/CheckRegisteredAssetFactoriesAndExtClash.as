/**
 * @version v1
 * @summary Audits all registered UFactory subclasses to detect ambiguous file-extension ownership conflicts and colliding import priorities.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ImportPipeline
 *
 * check-registered-asset-factories-and-ext-clash
 */
/**
 * @begin check-registered-asset-factories-and-ext-clash
 * @summary Iterates UFactory CDOs, collects supported file extensions and ImportPriority values, and flags extensions claimed by multiple factories at identical priority.
 * @topic CodeMode
 */
TArray<UClass> FactoryClasses;
UClass::GetAllSubclassesOf(UFactory::StaticClass(), FactoryClasses);

TMap<FString, FString> FirstOwnerByExt;
TMap<FString, int32> FirstPriorityByExt;
TMap<FString, int32> OwnerCountByExt;
FJsonArray PriorityCollisions;
int32 ActiveImportFactories = 0;

for (int32 i = 0; i < FactoryClasses.Num(); ++i)
{
	UClass Cls = FactoryClasses[i];
	if (Cls == nullptr || Cls.HasAnyClassFlags(CLASS_Abstract | CLASS_Deprecated))
	{
		continue;
	}

	UFactory FactoryCDO = cast<UFactory>(Cls.GetDefaultObject());
	if (FactoryCDO == nullptr || !FactoryCDO.bEditorImport)
	{
		continue;
	}
	ActiveImportFactories += 1;

	TArray<FString> Extensions;
	FactoryAudit::GetFactoryExtensions(FactoryCDO, Extensions);
	int32 Priority = FactoryCDO.ImportPriority;
	FString FactoryName = Cls.GetName();

	for (int32 e = 0; e < Extensions.Num(); ++e)
	{
		FString Ext = Extensions[e].ToLower();
		int32 PrevCount = 0;
		if (OwnerCountByExt.Find(Ext, PrevCount))
		{
			OwnerCountByExt[Ext] = PrevCount + 1;
			int32 ExistingPriority = FirstPriorityByExt[Ext];
			FString ExistingOwner = FirstOwnerByExt[Ext];

			if (ExistingPriority == Priority)
			{
				FJsonObject Collision;
				Collision.SetStringField("extension", Ext);
				Collision.SetStringField("factoryA", ExistingOwner);
				Collision.SetStringField("factoryB", FactoryName);
				Collision.SetNumberField("sharedPriority", Priority);
				PriorityCollisions.AddObject(Collision);
			}
		}
		else
		{
			OwnerCountByExt.Add(Ext, 1);
			FirstOwnerByExt.Add(Ext, FactoryName);
			FirstPriorityByExt.Add(Ext, Priority);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("totalFactoryClasses", FactoryClasses.Num());
Report.SetNumberField("activeEditorImportFactories", ActiveImportFactories);
Report.SetNumberField("distinctExtensions", OwnerCountByExt.Num());
Report.SetNumberField("priorityCollisionCount", PriorityCollisions.Num());
Report.SetArrayField("priorityCollisions", PriorityCollisions);

if (PriorityCollisions.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Factory registry audit detected {} equal-priority file extension collisions across {} import factories.", PriorityCollisions.Num(), ActiveImportFactories);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} editor import factories have unambiguous priority resolution across {} extensions.", ActiveImportFactories, OwnerCountByExt.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
