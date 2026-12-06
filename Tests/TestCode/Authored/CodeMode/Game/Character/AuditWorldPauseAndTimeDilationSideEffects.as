/**
 * @version v1
 * @summary Audits world pause state, global time dilation, and per-actor CustomTimeDilation for stuck freeze side effects after cutscene resume.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 * @topic Cap:WorldTime
 *
 * audit-world-pause-and-time-dilation-side-effects
 */
/**
 * @begin audit-world-pause-and-time-dilation-side-effects
 * @summary Checks UWorld pause state, global time dilation, and every actor's CustomTimeDilation to catch characters or AI left frozen after dialogue or cutscene pause.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for world pause and time dilation audit.");
}

bool bWorldPaused = Gameplay::IsGamePaused();
float32 GlobalDilation = Gameplay::GetGlobalTimeDilation();
bool bGlobalDilationAbnormal = (Math::Abs(GlobalDilation - 1.0f) > 0.05f);

TArray<APawn> Pawns;
GetAllActorsOfClass(Pawns);

FJsonArray AbnormalActors;
for (int32 i = 0; i < Pawns.Num(); ++i)
{
	APawn Pawn = Pawns[i];
	if (Pawn == nullptr)
	{
		continue;
	}

	float32 CustomDilation = Pawn.CustomTimeDilation;
	bool bFrozenOrSlowed = (CustomDilation <= 0.01f || Math::Abs(CustomDilation - 1.0f) > 0.05f);
	bool bTickDisabledUnexpectedly = (!Pawn.IsActorTickEnabled() && !Pawn.IsHidden());

	if (bFrozenOrSlowed || bTickDisabledUnexpectedly)
	{
		FJsonObject Entry;
		Entry.SetStringField("pawn", Pawn.GetActorNameOrLabel());
		Entry.SetStringField("class", Pawn.GetClass().GetName());
		Entry.SetNumberField("customTimeDilation", CustomDilation);
		Entry.SetBoolField("tickEnabled", Pawn.IsActorTickEnabled());
		Entry.SetBoolField("frozenOrSlowed", bFrozenOrSlowed);
		AbnormalActors.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetBoolField("worldPaused", bWorldPaused);
Report.SetNumberField("globalTimeDilation", GlobalDilation);
Report.SetBoolField("globalDilationAbnormal", bGlobalDilationAbnormal);
Report.SetNumberField("pawnsAudited", Pawns.Num());
Report.SetNumberField("abnormalActorCount", AbnormalActors.Num());
Report.SetArrayField("abnormalActors", AbnormalActors);

if (bWorldPaused || bGlobalDilationAbnormal || AbnormalActors.Num() > 0)
{
	Warning(f"World pause/dilation audit flagged paused={bWorldPaused}, globalDilation={GlobalDilation}, abnormalPawns={AbnormalActors.Num()}.");
}
else
{
	Log(f"World pause and time dilation audit clean across {Pawns.Num()} pawns.");
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
