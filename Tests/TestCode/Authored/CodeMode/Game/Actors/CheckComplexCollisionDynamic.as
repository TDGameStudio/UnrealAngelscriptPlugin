/**
 * @version v1
 * @summary Audits collision profiles across dynamic and movable primitive components to surface Custom or BlockAll profile anomalies.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-complex-collision-dynamic
 */
/**
 * @begin check-complex-collision-dynamic
 * @summary Builds a collision profile histogram for Movable primitives and flags Custom or BlockAll profiles on dynamic actors.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for dynamic collision profile audit.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 MovablePrimCount = 0;
int32 CustomProfileCount = 0;
int32 BlockAllDynamicCount = 0;
TMap<FString, int32> ProfileHistogram;
FJsonArray Anomalies;

for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
{
	AActor Actor = Actors[ActorIdx];
	if (Actor == nullptr || Cast<APawn>(Actor) != nullptr)
	{
		continue;
	}

	TArray<UPrimitiveComponent> Prims;
	Actor.GetComponentsByClass(Prims);

	for (int32 PrimIdx = 0; PrimIdx < Prims.Num(); ++PrimIdx)
	{
		UPrimitiveComponent Prim = Prims[PrimIdx];
		if (Prim == nullptr || Prim.Mobility != EComponentMobility::Movable)
		{
			continue;
		}

		MovablePrimCount += 1;
		FString Profile = FString::Format("{}", Prim.GetCollisionProfileName());
		int32 Count = 0;
		ProfileHistogram.Find(Profile, Count);
		ProfileHistogram.Add(Profile, Count + 1);

		bool bIsCustom = Profile == "Custom";
		bool bIsBlockAll = Profile == "BlockAll" && Prim.IsSimulatingPhysics();
		if (bIsCustom)
		{
			CustomProfileCount += 1;
		}
		if (bIsBlockAll)
		{
			BlockAllDynamicCount += 1;
		}

		if (bIsCustom || bIsBlockAll)
		{
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", Prim.GetName()));
			Item.SetStringField("profile", Profile);
			Item.SetBoolField("simulatingPhysics", Prim.IsSimulatingPhysics());
			Anomalies.AddObject(Item);
		}
	}
}

FJsonObject HistogramJson;
TArray<FString> ProfileHistogramKeys;
ProfileHistogram.GetKeys(ProfileHistogramKeys);
for (int32 KeyIdx = 0; KeyIdx < ProfileHistogramKeys.Num(); ++KeyIdx)
{
	FString Key = ProfileHistogramKeys[KeyIdx];
	int32 Value = ProfileHistogram[Key];
	HistogramJson.SetNumberField(Key, Value);
}

FJsonObject Report;
Report.SetNumberField("movablePrimitiveCount", MovablePrimCount);
Report.SetNumberField("customProfileCount", CustomProfileCount);
Report.SetNumberField("blockAllPhysicsCount", BlockAllDynamicCount);
Report.SetObjectField("profileHistogram", HistogramJson);
Report.SetArrayField("anomalies", Anomalies);

UE_LOGFMT(LogAngelscript, Log, "Dynamic collision profile audit: {} Custom profiles and {} BlockAll physics primitives.", CustomProfileCount, BlockAllDynamicCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
