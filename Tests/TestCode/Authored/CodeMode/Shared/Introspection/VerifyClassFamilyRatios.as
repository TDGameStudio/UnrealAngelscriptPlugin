/**
 * @version v1
 * @summary Measures class family ratios across all registered UClasses by testing IsChildOf against core Actor, Component, Widget, and DataAsset bases.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EngineIntrospection
 *
 * verify-class-family-ratios
 */
/**
 * @begin verify-class-family-ratios
 * @summary Categorizes every registered UClass into Actor, ActorComponent, UserWidget, DataAsset, Subsystem, or Other families with percentage metrics.
 * @topic CodeMode
 */
TArray<UClass> AllClasses;
UClass::GetAllClasses(AllClasses);

int32 ActorFamily = 0;
int32 ComponentFamily = 0;
int32 WidgetFamily = 0;
int32 DataAssetFamily = 0;
int32 SubsystemFamily = 0;
int32 OtherFamily = 0;

for (int32 Index = 0; Index < AllClasses.Num(); ++Index)
{
	UClass Cls = AllClasses[Index];
	if (Cls == nullptr)
	{
		continue;
	}

	if (Cls.IsChildOf(AActor::StaticClass()))
	{
		ActorFamily += 1;
	}
	else if (Cls.IsChildOf(UActorComponent::StaticClass()))
	{
		ComponentFamily += 1;
	}
	else if (Cls.IsChildOf(UUserWidget::StaticClass()))
	{
		WidgetFamily += 1;
	}
	else if (Cls.IsChildOf(UDataAsset::StaticClass()))
	{
		DataAssetFamily += 1;
	}
	else if (Cls.IsChildOf(USubsystem::StaticClass()))
	{
		SubsystemFamily += 1;
	}
	else
	{
		OtherFamily += 1;
	}
}

int32 TotalValid = ActorFamily + ComponentFamily + WidgetFamily + DataAssetFamily + SubsystemFamily + OtherFamily;
float32 ActorRatio = TotalValid > 0 ? float32(ActorFamily) / float32(TotalValid) : 0.0f;
float32 ComponentRatio = TotalValid > 0 ? float32(ComponentFamily) / float32(TotalValid) : 0.0f;

FJsonObject Counts;
Counts.SetNumberField("actor", ActorFamily);
Counts.SetNumberField("actorComponent", ComponentFamily);
Counts.SetNumberField("userWidget", WidgetFamily);
Counts.SetNumberField("dataAsset", DataAssetFamily);
Counts.SetNumberField("subsystem", SubsystemFamily);
Counts.SetNumberField("other", OtherFamily);

FJsonObject Report;
Report.SetNumberField("totalValidClasses", TotalValid);
Report.SetNumberField("actorRatio", ActorRatio);
Report.SetNumberField("componentRatio", ComponentRatio);
Report.SetObjectField("familyCounts", Counts);

UE_LOGFMT(LogAngelscript, Log, "Class family breakdown across {} UClasses: {} Actors, {} Components, {} Widgets, {} DataAssets.", TotalValid, ActorFamily, ComponentFamily, WidgetFamily, DataAssetFamily);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
