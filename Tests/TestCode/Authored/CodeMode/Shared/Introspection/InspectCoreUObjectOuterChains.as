/**
 * @version v1
 * @summary Inspects CoreUObject CDO outer chains, root-set status, and transience flags for foundational engine classes.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EngineIntrospection
 *
 * inspect-core-u-object-outer-chains
 */
/**
 * @begin inspect-core-u-object-outer-chains
 * @summary Walks GetOuter, GetPathName, IsTransient, and GetIsRooted across default objects of core UE classes without requiring a UWorld.
 * @topic CodeMode
 */
TArray<UClass> CoreClasses;
CoreClasses.Add(UObject::StaticClass());
CoreClasses.Add(AActor::StaticClass());
CoreClasses.Add(APawn::StaticClass());
CoreClasses.Add(UActorComponent::StaticClass());
CoreClasses.Add(USceneComponent::StaticClass());

FJsonArray ClassReports;
int32 RootedCount = 0;

for (int32 Index = 0; Index < CoreClasses.Num(); ++Index)
{
	UClass Cls = CoreClasses[Index];
	if (Cls == nullptr)
	{
		continue;
	}

	UObject DefaultObj = Cls.GetDefaultObject();
	FString OuterChain = "";
	int32 ChainLength = 0;
	UObject Cursor = DefaultObj != nullptr ? DefaultObj.GetOuter() : nullptr;

	while (Cursor != nullptr && ChainLength < 8)
	{
		if (!OuterChain.IsEmpty())
		{
			OuterChain = OuterChain + " / ";
		}
		OuterChain = OuterChain + Cursor.GetName().ToString();
		Cursor = Cursor.GetOuter();
		ChainLength += 1;
	}

	bool bRooted = Cls.GetIsRooted();
	if (bRooted)
	{
		RootedCount += 1;
	}

	FJsonObject Item;
	Item.SetStringField("className", Cls.GetName().ToString());
	Item.SetStringField("classPath", Cls.GetPathName());
	Item.SetBoolField("classRooted", bRooted);
	Item.SetBoolField("classTransient", Cls.IsTransient());
	Item.SetBoolField("hasDefaultObject", DefaultObj != nullptr);
	Item.SetStringField("defaultObjectOuterChain", OuterChain);
	ClassReports.AddObject(Item);
}

FJsonObject Report;
Report.SetNumberField("inspectedCoreClasses", CoreClasses.Num());
Report.SetNumberField("rootedCoreClasses", RootedCount);
Report.SetArrayField("classes", ClassReports);

UE_LOGFMT(LogAngelscript, Log, "Inspected {} core UClass CDO outer chains ({} rooted).", CoreClasses.Num(), RootedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
