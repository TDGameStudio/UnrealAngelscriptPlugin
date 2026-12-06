/**
 * @version v1
 * @summary Catalogs UClass hierarchies implementing target UInterface types to audit polymorphic contract adoption across modules.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Cap:EngineIntrospection
 *
 * inspect-interface-implementers-across-class-hierarchy
 */
/**
 * @begin inspect-interface-implementers-across-class-hierarchy
 * @summary Scans all registered classes and inspects UInterface subclasses alongside their outer packages and root-set flags.
 * @topic CodeMode
 */
TArray<UClass> InterfaceClasses;
UClass::GetAllSubclassesOf(UInterface::StaticClass(), InterfaceClasses);

TArray<UClass> ActorClasses;
UClass::GetAllSubclassesOf(AActor::StaticClass(), ActorClasses);

int32 MatchedImplementations = 0;
FJsonArray SampleBindings;

for (int32 ActorIdx = 0; ActorIdx < ActorClasses.Num(); ++ActorIdx)
{
	UClass ActorCls = ActorClasses[ActorIdx];
	if (ActorCls == nullptr)
	{
		continue;
	}

	int32 ImplementedForActor = 0;
	for (int32 IfaceIdx = 0; IfaceIdx < InterfaceClasses.Num(); ++IfaceIdx)
	{
		UClass IfaceCls = InterfaceClasses[IfaceIdx];
		if (IfaceCls == nullptr || IfaceCls == UInterface::StaticClass())
		{
			continue;
		}

		if (ActorCls.ImplementsInterface(IfaceCls))
		{
			ImplementedForActor += 1;
			MatchedImplementations += 1;
			if (SampleBindings.Num() < 120)
			{
				FJsonObject Pair;
				Pair.SetStringField("actorClass", ActorCls.GetName());
				Pair.SetStringField("interfaceClass", IfaceCls.GetName());
				SampleBindings.AddObject(Pair);
			}
		}
	}

	if (ImplementedForActor >= 4)
	{
		Log(f"Actor class {ActorCls.GetName()} implements {ImplementedForActor} UInterfaces.");
	}
}

FJsonObject Report;
Report.SetNumberField("interfaceTypeCount", InterfaceClasses.Num());
Report.SetNumberField("actorClassCount", ActorClasses.Num());
Report.SetNumberField("totalInterfaceBindings", MatchedImplementations);
Report.SetArrayField("sampleBindings", SampleBindings);

Log(f"Found {MatchedImplementations} actor-to-interface implementations across {ActorClasses.Num()} actor classes.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
