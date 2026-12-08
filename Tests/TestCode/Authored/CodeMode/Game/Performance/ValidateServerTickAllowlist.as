/**
 * @version v1
 * @summary Audit FTickTaskManager entries with bAllowTickOnDedicatedServer enabled on cosmetic or client-only classes.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * validate-server-tick-allowlist
 */
/**
 * @begin validate-server-tick-allowlist
 * @summary Scans registered FTickFunctions for bAllowTickOnDedicatedServer on Niagara, Audio, Decal, Widget, or PostProcess owners.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for dedicated server tick function allowlist audit.");
}

auto TickFunctions = TickGraph::GetRegisteredTickFunctions(World);
int32 AllowedOnServerCount = 0;
int32 CosmeticAllowedCount = 0;
FJsonArray CosmeticOffenders;

for (int32 Idx = 0; Idx < TickFunctions.Num(); ++Idx)
{
	auto Fn = TickFunctions[Idx];
	if (!Fn.bAllowTickOnDedicatedServer || !Fn.bCanEverTick)
	{
		continue;
	}

	AllowedOnServerCount += 1;
	FString OwnerClass = Fn.OwnerClassName;
	bool bIsCosmetic = OwnerClass.Contains("Niagara")
		|| OwnerClass.Contains("Particle")
		|| OwnerClass.Contains("Audio")
		|| OwnerClass.Contains("Decal")
		|| OwnerClass.Contains("Widget")
		|| OwnerClass.Contains("PostProcess");

	if (bIsCosmetic)
	{
		CosmeticAllowedCount += 1;
		if (CosmeticOffenders.Num() < 50)
		{
			FJsonObject Item;
			Item.SetStringField("ownerName", Fn.OwnerName);
			Item.SetStringField("ownerClass", OwnerClass);
			Item.SetBoolField("currentlyEnabled", Fn.bTickEnabled);
			Item.SetNumberField("tickInterval", Fn.TickInterval);
			CosmeticOffenders.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("totalRegisteredTicks", TickFunctions.Num());
Report.SetNumberField("allowedOnDedicatedServerCount", AllowedOnServerCount);
Report.SetNumberField("cosmeticAllowedOnServerCount", CosmeticAllowedCount);
Report.SetArrayField("cosmeticOffenders", CosmeticOffenders);

UE_LOGFMT(LogAngelscript, Log, "Dedicated server tick allowlist: {} cosmetic tick functions allow dedicated server ticking out of {}.", CosmeticAllowedCount, AllowedOnServerCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
