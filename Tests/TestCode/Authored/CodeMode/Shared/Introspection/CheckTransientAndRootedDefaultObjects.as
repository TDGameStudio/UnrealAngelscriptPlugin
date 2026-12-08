/**
 * @version v1
 * @summary Audits Class Default Objects across all registered UClasses for unexpected transient flags, rooted lifetimes, or missing outer chains.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EngineIntrospection
 *
 * check-transient-and-rooted-default-objects
 */
/**
 * @begin check-transient-and-rooted-default-objects
 * @summary Iterates UClass::GetAllClasses to inspect each CDO via IsTransient, GetIsRooted, and GetOuter for reflection lifecycle hygiene.
 * @topic CodeMode
 */
TArray<UClass> AllClasses;
UClass::GetAllClasses(AllClasses);

int32 ValidCdoCount = 0;
int32 NullCdoCount = 0;
int32 TransientCdoCount = 0;
int32 RootedCdoCount = 0;
int32 OrphanedOuterCount = 0;
FJsonArray TransientSamples;

for (int32 Index = 0; Index < AllClasses.Num(); ++Index)
{
	UClass Cls = AllClasses[Index];
	if (Cls == nullptr)
	{
		continue;
	}

	UObject Cdo = Cls.GetDefaultObject();
	if (Cdo == nullptr)
	{
		NullCdoCount += 1;
		continue;
	}

	ValidCdoCount += 1;
	if (Cdo.IsTransient())
	{
		TransientCdoCount += 1;
		if (TransientSamples.Num() < 30)
		{
			FJsonObject Item;
			Item.SetStringField("className", Cls.GetName().ToString());
			Item.SetStringField("cdoPath", Cdo.GetPathName());
			TransientSamples.AddObject(Item);
		}
	}

	if (Cdo.GetIsRooted())
	{
		RootedCdoCount += 1;
	}

	if (Cdo.GetOuter() == nullptr)
	{
		OrphanedOuterCount += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("totalClasses", AllClasses.Num());
Report.SetNumberField("validCdoCount", ValidCdoCount);
Report.SetNumberField("nullCdoCount", NullCdoCount);
Report.SetNumberField("transientCdoCount", TransientCdoCount);
Report.SetNumberField("rootedCdoCount", RootedCdoCount);
Report.SetNumberField("orphanedOuterCount", OrphanedOuterCount);
Report.SetArrayField("transientSamples", TransientSamples);

UE_LOGFMT(LogAngelscript, Log, "Audited {} CDOs across {} UClasses ({} transient, {} rooted, {} orphaned).", ValidCdoCount, AllClasses.Num(), TransientCdoCount, RootedCdoCount, OrphanedOuterCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
