/**
 * @version v1
 * @summary Inspect APlayerCameraManager::ModifierList via Clang auto-bind to detect duplicate, disabled-with-alpha, or stuck camera modifiers.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:CameraDiagnostics
 *
 * inspect-camera-modifier-stack
 */
/**
 * @begin inspect-camera-modifier-stack
 * @summary Audits active UCameraModifier instances per APlayerCameraManager, flagging duplicate modifier classes and lingering blend alphas.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for camera modifier stack audit.");
}

TArray<APlayerController> Controllers;
GetAllActorsOfClass(Controllers);

FJsonArray Anomalies;
int32 TotalModifiers = 0;

for (int32 CtrlIdx = 0; CtrlIdx < Controllers.Num(); ++CtrlIdx)
{
	APlayerController PC = Controllers[CtrlIdx];
	if (PC == nullptr || PC.PlayerCameraManager == nullptr)
	{
		continue;
	}

	TArray<UCameraModifier> Modifiers;
	CameraDebug::GetCameraModifiers(PC.PlayerCameraManager, Modifiers);
	TotalModifiers += Modifiers.Num();

	TMap<FString, int32> ClassCounts;
	for (int32 ModIdx = 0; ModIdx < Modifiers.Num(); ++ModIdx)
	{
		UCameraModifier Mod = Modifiers[ModIdx];
		if (Mod == nullptr)
		{
			continue;
		}

		FString ClassName = Mod.GetClass().GetName();
		if (ClassCounts.Contains(ClassName))
		{
			ClassCounts[ClassName] = ClassCounts[ClassName] + 1;
		}
		else
		{
			ClassCounts.Add(ClassName, 1);
		}

		bool bDisabled = Mod.IsDisabled();
		float64 Alpha = Mod.Alpha;
		if (bDisabled && Alpha > 0.01)
		{
			FJsonObject Item;
			Item.SetStringField("controller", PC.GetActorNameOrLabel());
			Item.SetStringField("modifierClass", ClassName);
			Item.SetNumberField("alpha", Alpha);
			Item.SetStringField("issue", "DisabledModifierRetainingNonZeroAlpha");
			Anomalies.AddObject(Item);
		}
	}

	for (auto& __Pair : ClassCounts)
	{
		auto Key = __Pair.Key;
		auto Value = __Pair.Value;
		if (Value > 1)
		{
			FJsonObject Dup;
			Dup.SetStringField("controller", PC.GetActorNameOrLabel());
			Dup.SetStringField("modifierClass", Key);
			Dup.SetNumberField("instanceCount", Value);
			Dup.SetStringField("issue", "DuplicateCameraModifierInstances");
			Anomalies.AddObject(Dup);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("totalModifiers", TotalModifiers);
Report.SetNumberField("anomalyCount", Anomalies.Num());
Report.SetArrayField("anomalies", Anomalies);

UE_LOGFMT(LogAngelscript, Log, "Camera modifier stack audit inspected {} modifiers ({} anomalies).", TotalModifiers, Anomalies.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
