/**
 * @version v1
 * @summary Audits active UProjectileMovementComponent actor counts by class to detect projectile pool or spawn leaks.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ProjectileMovement
 *
 * check-active-projectile-count-leaks
 */
/**
 * @begin check-active-projectile-count-leaks
 * @summary Scans all live actors owning a UProjectileMovementComponent and flags classes or worlds exceeding active projectile budgets.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for active projectile count leak audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

const int32 GlobalProjectileBudget = 300;
const int32 PerClassProjectileBudget = 80;

int32 TotalProjectiles = 0;
int32 InactiveProjectiles = 0;
TMap<FString, int32> CountByClass;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UProjectileMovementComponent> ProjComps;
	Actor.GetComponentsByClass(ProjComps);
	if (ProjComps.Num() == 0)
	{
		continue;
	}

	TotalProjectiles += 1;
	if (!ProjComps[0].IsActive())
	{
		InactiveProjectiles += 1;
	}

	FString ClassName = Actor.GetClass().GetName().ToString();
	int32 Existing = 0;
	if (CountByClass.Find(ClassName, Existing))
	{
		CountByClass[ClassName] = Existing + 1;
	}
	else
	{
		CountByClass.Add(ClassName, 1);
	}
}

FJsonObject ClassHistogram;
FJsonArray LeakingClasses;
TArray<FString> ClassKeys;
CountByClass.GetKeys(ClassKeys);
for (int32 KeyIdx = 0; KeyIdx < ClassKeys.Num(); ++KeyIdx)
{
	FString ClassName = ClassKeys[KeyIdx];
	int32 Count = CountByClass[ClassName];
	ClassHistogram.SetNumberField(ClassName, Count);
	if (Count > PerClassProjectileBudget)
	{
		FJsonObject Item;
		Item.SetStringField("actorClass", ClassName);
		Item.SetNumberField("activeCount", Count);
		LeakingClasses.AddObject(Item);
		UE_LOGFMT(LogAngelscript, Warning, "Projectile class {} has {} live actors (budget {}).", ClassName, Count, PerClassProjectileBudget);
	}
}

bool bGlobalBudgetExceeded = TotalProjectiles > GlobalProjectileBudget;
if (bGlobalBudgetExceeded)
{
	UE_LOGFMT(LogAngelscript, Warning, "Total live projectiles ({}) exceed global budget ({}).", TotalProjectiles, GlobalProjectileBudget);
}

FJsonObject Report;
Report.SetNumberField("totalProjectiles", TotalProjectiles);
Report.SetNumberField("inactiveProjectiles", InactiveProjectiles);
Report.SetBoolField("globalBudgetExceeded", bGlobalBudgetExceeded);
Report.SetNumberField("leakingClassCount", LeakingClasses.Num());
Report.SetObjectField("countByClass", ClassHistogram);
Report.SetArrayField("leakingClasses", LeakingClasses);

UE_LOGFMT(LogAngelscript, Log, "Active projectile audit: {} live ({} inactive), {} classes over budget.", TotalProjectiles, InactiveProjectiles, LeakingClasses.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
