/**
 * @version v1
 * @summary Audits all primitive components in the level for null material slots that fall back to the default checker material.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-null-primitive-material-slots
 */
/**
 * @begin check-null-primitive-material-slots
 * @summary Iterates every UPrimitiveComponent material slot and reports actors with unassigned materials and their exact slot indices.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for material slot audit.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 AuditedPrimitives = 0;
int32 TotalMaterialSlots = 0;
int32 NullSlotCount = 0;
FJsonArray AffectedComponents;

for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
{
	AActor Actor = Actors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UPrimitiveComponent> Primitives;
	Actor.GetComponentsByClass(Primitives);

	for (int32 PrimIdx = 0; PrimIdx < Primitives.Num(); ++PrimIdx)
	{
		UPrimitiveComponent Prim = Primitives[PrimIdx];
		if (Prim == nullptr)
		{
			continue;
		}

		AuditedPrimitives += 1;
		int32 NumSlots = Prim.GetNumMaterials();
		TotalMaterialSlots += NumSlots;

		FJsonArray MissingIndices;
		for (int32 Slot = 0; Slot < NumSlots; ++Slot)
		{
			if (Prim.GetMaterial(Slot) == nullptr)
			{
				NullSlotCount += 1;
				MissingIndices.AddNumber(Slot);
			}
		}

		if (MissingIndices.Num() > 0)
		{
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", Prim.GetName()));
			Item.SetNumberField("totalSlots", NumSlots);
			Item.SetArrayField("nullSlotIndices", MissingIndices);
			AffectedComponents.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("auditedPrimitives", AuditedPrimitives);
Report.SetNumberField("totalMaterialSlots", TotalMaterialSlots);
Report.SetNumberField("nullMaterialSlotCount", NullSlotCount);
Report.SetArrayField("affectedComponents", AffectedComponents);

if (NullSlotCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} null material slots across {} primitive components.", NullSlotCount, AffectedComponents.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} material slots across {} primitives with zero nulls.", TotalMaterialSlots, AuditedPrimitives);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
