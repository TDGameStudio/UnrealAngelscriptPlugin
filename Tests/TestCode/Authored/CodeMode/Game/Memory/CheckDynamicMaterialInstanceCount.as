/**
 * @version v1
 * @summary Audit runtime UMaterialInstanceDynamic allocations across primitive components to detect unpooled dynamic material proliferation.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-dynamic-material-instance-count
 */
/**
 * @begin check-dynamic-material-instance-count
 * @summary Inspects all primitive component material slots, counts UMaterialInstanceDynamic instances per parent material, and flags excessive runtime MID creation.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for dynamic material instance audit.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

TMap<FString, int32> MidCountByParent;
TMap<FString, int32> MidCountByActorClass;
int32 TotalPrimitiveComps = 0;
int32 TotalMidSlots = 0;
int32 UniqueMidPaths = 0;
TSet<FString> SeenMidPaths;

for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
{
	AActor Owner = Actors[ActorIdx];
	if (Owner == nullptr)
	{
		continue;
	}

	TArray<UPrimitiveComponent> PrimComps;
	Owner.GetComponentsByClass(PrimComps);

	for (int32 CompIdx = 0; CompIdx < PrimComps.Num(); ++CompIdx)
	{
		UPrimitiveComponent Prim = PrimComps[CompIdx];
		if (Prim == nullptr)
		{
			continue;
		}

		TotalPrimitiveComps += 1;
		int32 NumMats = Prim.GetNumMaterials();
		for (int32 SlotIdx = 0; SlotIdx < NumMats; ++SlotIdx)
		{
			UMaterialInterface Mat = Prim.GetMaterial(SlotIdx);
			UMaterialInstanceDynamic Mid = Cast<UMaterialInstanceDynamic>(Mat);
			if (Mid == nullptr)
			{
				continue;
			}

			TotalMidSlots += 1;
			FString MidPath = Mid.GetPathName();
			if (!SeenMidPaths.Contains(MidPath))
			{
				SeenMidPaths.Add(MidPath);
				UniqueMidPaths += 1;

				FString ParentKey = Mid.GetOuter() != nullptr ? Mid.GetOuter().GetPathName() : "None";
				if (MidCountByParent.Contains(ParentKey))
				{
					MidCountByParent[ParentKey] = MidCountByParent[ParentKey] + 1;
				}
				else
				{
					MidCountByParent.Add(ParentKey, 1);
				}

				FString ActorClassKey = Owner.GetClass().GetName().ToString();
				if (MidCountByActorClass.Contains(ActorClassKey))
				{
					MidCountByActorClass[ActorClassKey] = MidCountByActorClass[ActorClassKey] + 1;
				}
				else
				{
					MidCountByActorClass.Add(ActorClassKey, 1);
				}
			}
		}
	}
}

FJsonArray HotParents;
TArray<FString> MidCountByParentKeys;
MidCountByParent.GetKeys(MidCountByParentKeys);
for (int32 MidCountByParentIdx = 0; MidCountByParentIdx < MidCountByParentKeys.Num(); ++MidCountByParentIdx)
{
	FString Key = MidCountByParentKeys[MidCountByParentIdx];
	int32 Value = MidCountByParent[Key];
	if (Value >= 8)
	{
		FJsonObject Entry;
		Entry.SetStringField("parentMaterial", Key);
		Entry.SetNumberField("midCount", Value);
		HotParents.AddObject(Entry);
	}
}

FJsonArray HotClasses;
TArray<FString> MidCountByActorClassKeys;
MidCountByActorClass.GetKeys(MidCountByActorClassKeys);
for (int32 MidCountByActorClassIdx = 0; MidCountByActorClassIdx < MidCountByActorClassKeys.Num(); ++MidCountByActorClassIdx)
{
	FString Key = MidCountByActorClassKeys[MidCountByActorClassIdx];
	int32 Value = MidCountByActorClass[Key];
	FJsonObject Entry;
	Entry.SetStringField("actorClass", Key);
	Entry.SetNumberField("midCount", Value);
	HotClasses.AddObject(Entry);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("primitiveComponents", TotalPrimitiveComps);
Report.SetNumberField("totalMidSlotRefs", TotalMidSlots);
Report.SetNumberField("uniqueMidObjects", UniqueMidPaths);
Report.SetNumberField("hotParentCount", HotParents.Num());
Report.SetArrayField("hotParents", HotParents);
Report.SetArrayField("midByActorClass", HotClasses);

UE_LOGFMT(LogAngelscript, Log, "MID audit: {} unique UMaterialInstanceDynamic objects across {} primitives ({} hot parent materials).", UniqueMidPaths, TotalPrimitiveComps, HotParents.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
