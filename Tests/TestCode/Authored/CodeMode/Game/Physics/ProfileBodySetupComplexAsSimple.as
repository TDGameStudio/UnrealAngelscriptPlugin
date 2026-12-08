/**
 * @version v1
 * @summary Audits active runtime components using UBodySetup Complex-As-Simple triangle mesh collision to quantify narrowphase cost.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosPhysics
 *
 * profile-body-setup-complex-as-simple
 */
/**
 * @begin profile-body-setup-complex-as-simple
 * @summary Inspects UBodySetup::CollisionTraceFlag across all colliding primitives to flag dynamic or high-instance meshes using CTF_UseComplexAsSimple.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for Complex-As-Simple collision cost audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

TMap<FString, int32> InstanceCountBySetup;
int32 ComplexAsSimpleTotal = 0;
int32 ComplexAsSimpleMovable = 0;
FJsonArray MovableOffenders;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UPrimitiveComponent> Primitives;
	Actor.GetComponentsByClass(Primitives);
	for (int32 CompIdx = 0; CompIdx < Primitives.Num(); ++CompIdx)
	{
		UPrimitiveComponent Prim = Primitives[CompIdx];
		if (Prim == nullptr || Prim.GetCollisionEnabled() == ECollisionEnabled::NoCollision)
		{
			continue;
		}

		UBodySetup Setup = Prim.GetBodySetup();
		if (Setup == nullptr)
		{
			continue;
		}

		if (Setup.CollisionTraceFlag == ECollisionTraceFlag::CTF_UseComplexAsSimple)
		{
			ComplexAsSimpleTotal++;
			FString SetupPath = Setup.GetOuter() != nullptr ? Setup.GetOuter().GetPathName() : Setup.GetPathName();
			int32 Prev = 0;
			InstanceCountBySetup.Find(SetupPath, Prev);
			InstanceCountBySetup.Add(SetupPath, Prev + 1);

			if (Prim.Mobility == EComponentMobility::Movable || Prim.IsSimulatingPhysics())
			{
				ComplexAsSimpleMovable++;
				FJsonObject Item;
				Item.SetStringField("actor", Actor.GetActorNameOrLabel());
				Item.SetStringField("component", FString::Format("{}", Prim.GetName()));
				Item.SetStringField("assetPath", SetupPath);
				Item.SetBoolField("simulatingPhysics", Prim.IsSimulatingPhysics());
				MovableOffenders.AddObject(Item);
			}
		}
	}
}

FJsonObject HotAssets;
for (auto& __Pair : InstanceCountBySetup)
{
	auto Key = __Pair.Key;
	auto Value = __Pair.Value;
	if (Value >= 10)
	{
		HotAssets.SetNumberField(Key, Value);
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("complexAsSimpleTotal", ComplexAsSimpleTotal);
Report.SetNumberField("complexAsSimpleMovable", ComplexAsSimpleMovable);
Report.SetObjectField("highInstanceComplexAssets", HotAssets);
Report.SetArrayField("movableOffenders", MovableOffenders);

if (ComplexAsSimpleMovable > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} movable/simulating components using Complex-As-Simple triangle collision.", ComplexAsSimpleMovable);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Found {} static Complex-As-Simple components and 0 movable offenders.", ComplexAsSimpleTotal);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
