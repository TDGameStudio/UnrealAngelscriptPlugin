/**
 * @version v1
 * @summary Audits registered APawn subclasses via ImplementsInterface to map which pawn classes implement engine navigation and gameplay interfaces.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EngineIntrospection
 *
 * check-pawn-hierarchy-interface-implementers
 */
/**
 * @begin check-pawn-hierarchy-interface-implementers
 * @summary Iterates APawn subclasses and checks ImplementsInterface on each class default object against INavAgentInterface.
 * @topic CodeMode
 */
TArray<UClass> AllRegistered_PawnClasses;
UClass::GetAllClasses(AllRegistered_PawnClasses);
TArray<UClass> PawnClasses;
for (int32 SubIdx = 0; SubIdx < AllRegistered_PawnClasses.Num(); ++SubIdx)
{
	UClass Candidate = AllRegistered_PawnClasses[SubIdx];
	if (Candidate != nullptr && Candidate.IsChildOf(APawn::StaticClass()))
	{
		PawnClasses.Add(Candidate);
	}
}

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
			Item.SetStringField("className", Cls.GetName().ToString());
			Item.SetStringField("pathName", Cls.GetPathName());
			Item.SetStringField("cdoName", Cdo.GetName().ToString());
			NavAgentPawns.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("pawnSubclassCount", PawnClasses.Num());
Report.SetNumberField("navAgentImplementerCount", NavAgentCount);
Report.SetNumberField("missingCdoCount", MissingCdoCount);
Report.SetArrayField("navAgentPawns", NavAgentPawns);

UE_LOGFMT(LogAngelscript, Log, "Audited {} APawn subclasses: {} implement UNavAgentInterface.", PawnClasses.Num(), NavAgentCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
