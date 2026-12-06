/**
 * @version v1
 * @summary Audits registered APawn subclasses via ImplementsInterface to map which pawn classes implement engine navigation and gameplay interfaces.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Cap:EngineIntrospection
 *
 * audit-interface-implementers-on-pawn-hierarchy
 */
/**
 * @begin audit-interface-implementers-on-pawn-hierarchy
 * @summary Iterates APawn subclasses and checks ImplementsInterface on each class default object against INavAgentInterface.
 * @topic CodeMode
 */
TArray<UClass> PawnClasses;
UClass::GetAllSubclassesOf(APawn::StaticClass(), PawnClasses);

int32 NavAgentCount = 0;
int32 MissingCdoCount = 0;
FJsonArray NavAgentPawns;

for (int32 Index = 0; Index < PawnClasses.Num(); ++Index)
{
	UClass Cls = PawnClasses[Index];
	if (Cls == nullptr)
	{
		continue;
	}

	UObject Cdo = Cls.GetDefaultObject();
	if (Cdo == nullptr)
	{
		MissingCdoCount += 1;
		continue;
	}

	bool bImplementsNav = Cls.ImplementsInterface(UNavAgentInterface::StaticClass());
	if (bImplementsNav)
	{
		NavAgentCount += 1;
		if (NavAgentPawns.Num() < 40)
		{
			FJsonObject Item;
			Item.SetStringField("className", Cls.GetName());
			Item.SetStringField("pathName", Cls.GetPathName());
			Item.SetStringField("cdoName", Cdo.GetName());
			NavAgentPawns.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("pawnSubclassCount", PawnClasses.Num());
Report.SetNumberField("navAgentImplementerCount", NavAgentCount);
Report.SetNumberField("missingCdoCount", MissingCdoCount);
Report.SetArrayField("navAgentPawns", NavAgentPawns);

Log(f"Audited {PawnClasses.Num()} APawn subclasses: {NavAgentCount} implement UNavAgentInterface.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
