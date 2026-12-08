/**
 * @version v1
 * @summary Catalogs UClass hierarchies implementing target UInterface types to audit polymorphic contract adoption across modules.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EngineIntrospection
 *
 * inspect-actor-interface-implementers
 */
/**
 * @begin inspect-actor-interface-implementers
 * @summary Scans all registered classes and inspects UInterface subclasses alongside their outer packages and root-set flags.
 * @topic CodeMode
 */
TArray<UClass> AllRegistered_InterfaceClasses;
UClass::GetAllClasses(AllRegistered_InterfaceClasses);
TArray<UClass> InterfaceClasses;
for (int32 SubIdx = 0; SubIdx < AllRegistered_InterfaceClasses.Num(); ++SubIdx)
{
	UClass Candidate = AllRegistered_InterfaceClasses[SubIdx];
	if (Candidate != nullptr && Candidate.IsChildOf(UInterface::StaticClass()))
	{
		InterfaceClasses.Add(Candidate);
	}
}

TArray<UClass> AllRegistered_ActorClasses;
UClass::GetAllClasses(AllRegistered_ActorClasses);
TArray<UClass> ActorClasses;
for (int32 SubIdx = 0; SubIdx < AllRegistered_ActorClasses.Num(); ++SubIdx)
{
	UClass Candidate = AllRegistered_ActorClasses[SubIdx];
	if (Candidate != nullptr && Candidate.IsChildOf(AActor::StaticClass()))
	{
		ActorClasses.Add(Candidate);
	}
}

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
				Pair.SetStringField("actorClass", ActorCls.GetName().ToString());
				Pair.SetStringField("interfaceClass", IfaceCls.GetName().ToString());
				SampleBindings.AddObject(Pair);
			}
		}
	}

	if (ImplementedForActor >= 4)
	{
		UE_LOGFMT(LogAngelscript, Log, "Actor class {} implements {} UInterfaces.", ActorCls.GetName().ToString(), ImplementedForActor);
	}
}

FJsonObject Report;
Report.SetNumberField("interfaceTypeCount", InterfaceClasses.Num());
Report.SetNumberField("actorClassCount", ActorClasses.Num());
Report.SetNumberField("totalInterfaceBindings", MatchedImplementations);
Report.SetArrayField("sampleBindings", SampleBindings);

UE_LOGFMT(LogAngelscript, Log, "Found {} actor-to-interface implementations across {} actor classes.", MatchedImplementations, ActorClasses.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
