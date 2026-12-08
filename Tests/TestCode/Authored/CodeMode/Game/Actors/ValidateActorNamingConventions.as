/**
 * @version v1
 * @summary Audits level actor labels against studio naming conventions, flagging default engine labels, padding spaces, and excessive length.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * validate-actor-naming-conventions
 */
/**
 * @begin validate-actor-naming-conventions
 * @summary Checks GetActorNameOrLabel for default engine prefixes, leading or trailing whitespace, and labels exceeding 64 characters.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for actor naming convention audit.");
}

const int32 MaxLabelLength = 64;
TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 DefaultNameCount = 0;
int32 WhitespacePaddingCount = 0;
int32 TooLongCount = 0;
FJsonArray Violations;

for (int32 Idx = 0; Idx < Actors.Num(); ++Idx)
{
	AActor Actor = Actors[Idx];
	if (Actor == nullptr)
	{
		continue;
	}

	FString Label = Actor.GetActorNameOrLabel();
	FJsonArray Reasons;

	if (Label.StartsWith("StaticMeshActor") || Label.StartsWith("PointLight") || Label.StartsWith("SpotLight") || Label.StartsWith("Actor_"))
	{
		DefaultNameCount += 1;
		Reasons.AddString("default-auto-label");
	}

	if (Label.StartsWith(" ") || Label.EndsWith(" "))
	{
		WhitespacePaddingCount += 1;
		Reasons.AddString("edge-whitespace");
	}

	if (Label.Len() > MaxLabelLength)
	{
		TooLongCount += 1;
		Reasons.AddString("exceeds-max-length");
	}

	if (Reasons.Num() > 0)
	{
		FJsonObject Item;
		Item.SetStringField("label", Label);
		Item.SetStringField("className", FString::Format("{}", Actor.GetClass().GetName()));
		Item.SetNumberField("length", Label.Len());
		Item.SetArrayField("reasons", Reasons);
		Violations.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedActors", Actors.Num());
Report.SetNumberField("defaultNameCount", DefaultNameCount);
Report.SetNumberField("whitespacePaddingCount", WhitespacePaddingCount);
Report.SetNumberField("tooLongCount", TooLongCount);
Report.SetArrayField("violations", Violations);

UE_LOGFMT(LogAngelscript, Log, "Naming audit: {} actors failed naming rules ({} default, {} too long).", Violations.Num(), DefaultNameCount, TooLongCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
