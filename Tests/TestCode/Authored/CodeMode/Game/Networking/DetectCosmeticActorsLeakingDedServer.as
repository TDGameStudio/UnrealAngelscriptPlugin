/**
 * @version v1
 * @summary Detect cosmetic-only actors such as decals, audio emitters, and point lights leaking onto a Dedicated Server world.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * detect-cosmetic-actors-leaking-ded-server
 */
/**
 * @begin detect-cosmetic-actors-leaking-ded-server
 * @summary Scan the active world for purely cosmetic actors with no collision or gameplay components that should not spawn on a Dedicated Server.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for Dedicated Server cosmetic leak audit.");
}

bool bIsDedicatedServer = (World.GetNetMode() == ENetMode::NM_DedicatedServer);
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

TMap<FString, int32> LeakCountByClass;
FJsonArray LeakedCosmeticActors;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr || Cast<AInfo>(Actor) != nullptr || Cast<APawn>(Actor) != nullptr)
	{
		continue;
	}

	TArray<UActorComponent> Components;
	Actor.GetComponentsByClass(Components);
	if (Components.Num() == 0)
	{
		continue;
	}

	bool bHasCosmeticComp = false;
	bool bHasGameplayOrCollisionComp = false;

	for (int32 CompIdx = 0; CompIdx < Components.Num(); ++CompIdx)
	{
		UActorComponent Comp = Components[CompIdx];
		if (Comp == nullptr)
		{
			continue;
		}

		if (Cast<UAudioComponent>(Comp) != nullptr || Cast<ULightComponent>(Comp) != nullptr || Cast<UDecalComponent>(Comp) != nullptr)
		{
			bHasCosmeticComp = true;
		}
		else
		{
			UPrimitiveComponent Prim = Cast<UPrimitiveComponent>(Comp);
			if (Prim != nullptr && Prim.GetCollisionEnabled() != ECollisionEnabled::NoCollision)
			{
				bHasGameplayOrCollisionComp = true;
			}
		}
	}

	if (bHasCosmeticComp && !bHasGameplayOrCollisionComp && Actor.GetRemoteRole() == ENetRole::ROLE_None)
	{
		FString ClassName = Actor.GetClass().GetName().ToString();
		int32 Prev = 0;
		if (LeakCountByClass.Find(ClassName, Prev))
		{
			LeakCountByClass[ClassName] = Prev + 1;
		}
		else
		{
			LeakCountByClass.Add(ClassName, 1);
		}

		FJsonObject Item;
		Item.SetStringField("actor", Actor.GetActorNameOrLabel());
		Item.SetStringField("class", ClassName);
		Item.SetNumberField("componentCount", Components.Num());
		Item.SetBoolField("tickEnabled", Actor.IsActorTickEnabled());
		LeakedCosmeticActors.AddObject(Item);
	}
}

FJsonObject ClassSummary;
TArray<FString> ClassKeys;
LeakCountByClass.GetKeys(ClassKeys);
for (int32 KeyIdx = 0; KeyIdx < ClassKeys.Num(); ++KeyIdx)
{
	FString ClassName = ClassKeys[KeyIdx];
	ClassSummary.SetNumberField(ClassName, LeakCountByClass[ClassName]);
}

FJsonObject Report;
Report.SetBoolField("isDedicatedServer", bIsDedicatedServer);
Report.SetNumberField("leakedCosmeticActorCount", LeakedCosmeticActors.Num());
Report.SetObjectField("byClass", ClassSummary);
Report.SetArrayField("leakedActors", LeakedCosmeticActors);

if (bIsDedicatedServer && LeakedCosmeticActors.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Dedicated Server holds {} cosmetic-only non-replicated actors.", LeakedCosmeticActors.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Cosmetic leak audit scanned {} actors; found {} cosmetic-only candidates (DedicatedServer={}).", AllActors.Num(), LeakedCosmeticActors.Num(), bIsDedicatedServer);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
