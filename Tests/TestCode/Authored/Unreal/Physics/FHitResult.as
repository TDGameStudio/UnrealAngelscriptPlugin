/**
 * @summary FHitResult host API observes merged from Bindings leftovers.
 * @topic Unreal, Physics, GameTest
 */

/**
 * @begin hit
 * @summary Observe the container API.
 * @topic Deferred
 */
// FHitResult Hit(const FVector& TraceStart, const FVector& TraceEnd);
// int Hit.FaceIndex; uint8 Hit.ElementIndex; int Hit.Item; int Hit.MyItem;
// float32 Hit.PenetrationDepth; float32 Hit.Distance; float32 Hit.Time;
// FVector Hit.TraceStart;
// Inputs: AActor CDO, UBoxComponent CDO, HitLoc (1,2,3), HitNorm (0,0,1),
// TraceStart ZeroVector, TraceEnd (100,0,0), FaceIndex 3, ElementIndex 2,
// Item 7, MyItem 8, PenetrationDepth 1.5, Distance 50, Time 0.5.
// Expected observations: Actor/component constructor stores location and
// normal. Trace constructor stores start/end. Each field round-trips.
// Boundary/ownership: Constructors copy contact data. FaceIndex is the
// triangle index. Null actor/component is the diagnostic companion.
// FHitResult actor/component and trace-segment constructors.
// Inputs: Actor CDO, Box CDO, HitLoc (1,2,3), HitNorm (0,0,1), start Zero, end (100,0,0).
// Oracle: stored handles and vectors match. Null CDO is setup failure.
bool ObserveHitNominal()
{
	AActor ActorCdo = TSubclassOf<AActor>(AActor::StaticClass()).GetDefaultObject();
	UBoxComponent BoxCdo = TSubclassOf<UBoxComponent>(UBoxComponent::StaticClass()).GetDefaultObject();
	if (ActorCdo == nullptr)
	{
		throw("TS_FHitResult_Behavior_01 setup: required Actor CDO is null");
	}
	if (BoxCdo == nullptr)
	{
		throw("TS_FHitResult_Behavior_01 setup: required UBoxComponent CDO is null");
	}
	FVector HitLoc(1.0, 2.0, 3.0);
	FVector HitNorm(0.0, 0.0, 1.0);
	FHitResult Contact(ActorCdo, BoxCdo, HitLoc, HitNorm);
	FVector TraceStart = FVector::ZeroVector;
	FVector TraceEnd(100.0, 0.0, 0.0);
	FHitResult Trace(TraceStart, TraceEnd);
	return Contact.GetActor() == ActorCdo && Contact.GetComponent() == BoxCdo && Contact.Location.Equals(HitLoc) && Contact.Normal.Equals(HitNorm) && Trace.TraceStart.Equals(TraceStart) && Trace.TraceEnd.Equals(TraceEnd);
}
/** @end */

/**
 * @begin fhitresult-faceindex
 * @summary FHitResult.FaceIndex.
 */
//

bool ObserveSurface003Nominal()
{
	FHitResult Hit(FVector::ZeroVector, FVector(100.0, 0.0, 0.0));
	int DefaultIndex = Hit.FaceIndex;
	Hit.FaceIndex = 3;
	int Assigned = Hit.FaceIndex;
	return Assigned == 3 && DefaultIndex != 3;
}
/** @end */

/**
 * @begin fhitresult-elementindex
 * @summary FHitResult.ElementIndex.
 */
//

bool ObserveSurface004Nominal()
{
	FHitResult Hit(FVector::ZeroVector, FVector(100.0, 0.0, 0.0));
	Hit.ElementIndex = 2;
	uint8 Assigned = Hit.ElementIndex;
	return Assigned == 2;
}
/** @end */

/**
 * @begin fhitresult-item
 * @summary FHitResult.Item.
 */
//

bool ObserveSurface005Nominal()
{
	FHitResult Hit(FVector::ZeroVector, FVector(100.0, 0.0, 0.0));
	Hit.Item = 7;
	int Assigned = Hit.Item;
	return Assigned == 7;
}
/** @end */

/**
 * @begin fhitresult-myitem
 * @summary FHitResult.MyItem.
 */
//

bool ObserveSurface006Nominal()
{
	FHitResult Hit(FVector::ZeroVector, FVector(100.0, 0.0, 0.0));
	Hit.MyItem = 8;
	int Assigned = Hit.MyItem;
	return Assigned == 8;
}
/** @end */

/**
 * @begin fhitresult-penetrationdepth
 * @summary FHitResult.PenetrationDepth.
 */
//

bool ObserveSurface007Nominal()
{
	FHitResult Hit(FVector::ZeroVector, FVector(100.0, 0.0, 0.0));
	Hit.PenetrationDepth = 1.5;
	float32 Assigned = Hit.PenetrationDepth;
	return Assigned == 1.5;
}
/** @end */

/**
 * @begin fhitresult-distance
 * @summary FHitResult.Distance.
 */
//

bool ObserveSurface008Nominal()
{
	FHitResult Hit(FVector::ZeroVector, FVector(100.0, 0.0, 0.0));
	Hit.Distance = 50.0;
	float32 Assigned = Hit.Distance;
	return Assigned == 50.0;
}
/** @end */

/**
 * @begin fhitresult-time
 * @summary FHitResult.Time.
 */
//

bool ObserveSurface009Nominal()
{
	FHitResult Hit(FVector::ZeroVector, FVector(100.0, 0.0, 0.0));
	Hit.Time = 0.5;
	float32 Assigned = Hit.Time;
	return Assigned == 0.5;
}
/** @end */

/**
 * @begin oracle-equals-zerovector
 * @summary Observe FHitResult oracle equals zerovector behavior.
 */
// assigned equals (5,6,7).
bool ObserveSurface010Nominal()
{
	FHitResult Hit(FVector::ZeroVector, FVector(100.0, 0.0, 0.0));
	FVector DefaultStart = Hit.TraceStart;
	Hit.TraceStart = FVector(5.0, 6.0, 7.0);
	FVector Assigned = Hit.TraceStart;
	return DefaultStart.Equals(FVector::ZeroVector) && Assigned.Equals(FVector(5.0, 6.0, 7.0));
}
/** @end */

/**
 * @begin surface-011
 * @summary Observe FHitResult surface 011 behavior.
 */
// Inputs:
// Trace hit (0,0,0)-(100,0,0), ImpactNormal (0,0,1), ImpactPoint
// (50,0,0), Location (50,0,0), Normal (0,1,0), BoneName n"spine_01",
// MyBoneName n"weapon_r".
// Expected observations: TraceEnd matches the constructor end. Each vector
// field round-trips. Bone names intern as FName and differ from NAME_None.
// Boundary/ownership: Fields are copies of contact data. BoneName is the
// target bone; MyBoneName is the source bone.
// FHitResult.TraceEnd. Inputs: constructor end (100,0,0), assign (200,0,0).
// Oracle: default equals constructor end, assigned equals (200,0,0).
bool ObserveSurface011Nominal()
{
	FHitResult Hit(FVector::ZeroVector, FVector(100.0, 0.0, 0.0));
	FVector DefaultEnd = Hit.TraceEnd;
	Hit.TraceEnd = FVector(200.0, 0.0, 0.0);
	FVector Assigned = Hit.TraceEnd;
	return DefaultEnd.Equals(FVector(100.0, 0.0, 0.0)) && Assigned.Equals(FVector(200.0, 0.0, 0.0));
}
/** @end */

/**
 * @begin fhitresult-impactnormal
 * @summary FHitResult.ImpactNormal.
 */
// Inputs:
// Inputs: assign (0,0,1). Oracle: assigned equals (0,0,1).
bool ObserveSurface012Nominal()
{
	FHitResult Hit(FVector::ZeroVector, FVector(100.0, 0.0, 0.0));
	Hit.ImpactNormal = FVector(0.0, 0.0, 1.0);
	FVector Assigned = Hit.ImpactNormal;
	return Assigned.Equals(FVector(0.0, 0.0, 1.0));
}
/** @end */

/**
 * @begin fhitresult-impactpoint
 * @summary FHitResult.ImpactPoint.
 */
// Inputs:
// Inputs: assign (50,0,0). Oracle: assigned equals (50,0,0).
bool ObserveSurface013Nominal()
{
	FHitResult Hit(FVector::ZeroVector, FVector(100.0, 0.0, 0.0));
	Hit.ImpactPoint = FVector(50.0, 0.0, 0.0);
	FVector Assigned = Hit.ImpactPoint;
	return Assigned.Equals(FVector(50.0, 0.0, 0.0));
}
/** @end */

/**
 * @begin fhitresult-location
 * @summary FHitResult.Location.
 */
// Inputs:
// Inputs: assign (50,0,0). Oracle: assigned equals (50,0,0).
bool ObserveSurface014Nominal()
{
	FHitResult Hit(FVector::ZeroVector, FVector(100.0, 0.0, 0.0));
	Hit.Location = FVector(50.0, 0.0, 0.0);
	FVector Assigned = Hit.Location;
	return Assigned.Equals(FVector(50.0, 0.0, 0.0));
}
/** @end */

/**
 * @begin fhitresult-normal
 * @summary FHitResult.Normal.
 */
// Inputs:
// Inputs: assign (0,1,0). Oracle: assigned equals (0,1,0).
bool ObserveSurface015Nominal()
{
	FHitResult Hit(FVector::ZeroVector, FVector(100.0, 0.0, 0.0));
	Hit.Normal = FVector(0.0, 1.0, 0.0);
	FVector Assigned = Hit.Normal;
	return Assigned.Equals(FVector(0.0, 1.0, 0.0));
}
/** @end */

/**
 * @begin oracle-name-none-assigned
 * @summary Oracle: default is NAME_None, assigned is spine_01.
 */
// Inputs:

bool ObserveSurface016Nominal()
{
	FHitResult Hit(FVector::ZeroVector, FVector(100.0, 0.0, 0.0));
	FName DefaultName = Hit.BoneName;
	Hit.BoneName = FName("spine_01");
	FName Assigned = Hit.BoneName;
	return DefaultName == NAME_None && Assigned == FName("spine_01");
}
/** @end */

/**
 * @begin FHitResult-Behavior_02-oracle-name-none-assigned
 * @summary Oracle: default is NAME_None, assigned is weapon_r.
 */
// Inputs:

bool ObserveSurface017Nominal()
{
	FHitResult Hit(FVector::ZeroVector, FVector(100.0, 0.0, 0.0));
	FName DefaultName = Hit.MyBoneName;
	Hit.MyBoneName = FName("weapon_r");
	FName Assigned = Hit.MyBoneName;
	return DefaultName == NAME_None && Assigned == FName("weapon_r");
}
/** @end */

/**
 * @begin set-component
 * @summary hit without destroying the value.
 * @topic Deferred
 */
bool ObserveSetComponentNominal()
{
	FHitResult Hit(FVector::ZeroVector, FVector(100.0, 0.0, 0.0));
	UBoxComponent BoxCdo = TSubclassOf<UBoxComponent>(UBoxComponent::StaticClass()).GetDefaultObject();
	if (BoxCdo == nullptr)
	{
		throw("TS_FHitResult_MutationAndLifecycle_01 setup: required UBoxComponent CDO is null");
	}
	Hit.SetComponent(BoxCdo);
	UPrimitiveComponent After = Hit.GetComponent();
	UPrimitiveComponent NullComponent;
	Hit.SetComponent(NullComponent);
	UPrimitiveComponent AfterNull = Hit.GetComponent();
	return After == BoxCdo && AfterNull == nullptr;
}
/** @end */

/**
 * @begin set-actor
 * @summary hit without destroying the value.
 * @topic Deferred
 */
bool ObserveSetActorNominal()
{
	FHitResult Hit(FVector::ZeroVector, FVector(100.0, 0.0, 0.0));
	AActor ActorCdo = TSubclassOf<AActor>(AActor::StaticClass()).GetDefaultObject();
	if (ActorCdo == nullptr)
	{
		throw("TS_FHitResult_MutationAndLifecycle_01 setup: required Actor CDO is null");
	}
	Hit.SetActor(ActorCdo);
	AActor After = Hit.GetActor();
	AActor NullActor;
	Hit.SetActor(NullActor);
	AActor AfterNull = Hit.GetActor();
	return After == ActorCdo && AfterNull == nullptr;
}
/** @end */

/**
 * @begin reset
 * @summary hit without destroying the value.
 * @topic Deferred
 */
bool ObserveResetNominal()
{
	AActor ActorCdo = TSubclassOf<AActor>(AActor::StaticClass()).GetDefaultObject();
	UBoxComponent BoxCdo = TSubclassOf<UBoxComponent>(UBoxComponent::StaticClass()).GetDefaultObject();
	if (ActorCdo == nullptr)
	{
		throw("TS_FHitResult_MutationAndLifecycle_01 setup: required Actor CDO is null");
	}
	if (BoxCdo == nullptr)
	{
		throw("TS_FHitResult_MutationAndLifecycle_01 setup: required UBoxComponent CDO is null");
	}
	FHitResult Hit(ActorCdo, BoxCdo, FVector(1.0, 2.0, 3.0), FVector(0.0, 0.0, 1.0));
	Hit.SetBlockingHit(true);
	Hit.SetbStartPenetrating(true);
	Hit.Reset();
	return Hit.GetbBlockingHit() == false && Hit.GetbStartPenetrating() == false;
}
/** @end */

/**
 * @begin set-blocking-hit
 * @summary hit without destroying the value.
 */
bool ObserveSetBlockingHitNominal()
{
	FHitResult Hit(FVector::ZeroVector, FVector(100.0, 0.0, 0.0));
	Hit.SetBlockingHit(true);
	bool bTrue = Hit.GetbBlockingHit();
	Hit.SetBlockingHit(false);
	bool bFalse = Hit.GetbBlockingHit();
	return bTrue && !bFalse;
}
/** @end */

/**
 * @begin setb-blocking-hit
 * @summary hit without destroying the value.
 */
bool ObserveSetbBlockingHitNominal()
{
	FHitResult Hit(FVector::ZeroVector, FVector(100.0, 0.0, 0.0));
	Hit.SetbBlockingHit(true);
	bool bTrue = Hit.GetbBlockingHit();
	Hit.SetbBlockingHit(false);
	bool bFalse = Hit.GetbBlockingHit();
	return bTrue && !bFalse;
}
/** @end */

/**
 * @begin setb-start-penetrating
 * @summary hit without destroying the value.
 */
bool ObserveSetbStartPenetratingNominal()
{
	FHitResult Hit(FVector::ZeroVector, FVector(100.0, 0.0, 0.0));
	Hit.SetbStartPenetrating(true);
	bool bTrue = Hit.GetbStartPenetrating();
	Hit.SetbStartPenetrating(false);
	bool bFalse = Hit.GetbStartPenetrating();
	return bTrue && !bFalse;
}
/** @end */

/**
 * @begin get-component
 * @summary Observe FHitResult get component behavior.
 * @topic Deferred
 */
// Inputs: Trace-
// segment hit (0,0,0)-(100,0,0), actor/component constructor
// with AActor CDO and UBoxComponent CDO, and SetBlockingHit /
// SetbStartPenetrating true/false.
// Expected observations: Empty trace GetComponent/GetActor are null. CDO
// constructor preserves those identities. Default blocking and start-
// penetrating flags are false; setters make them true then false.
// Boundary/ownership: GetComponent/GetActor return borrowed weak handles.
// Null means no associated primitive or actor.
bool ObserveGetComponentNominal()
{
	FHitResult Empty(FVector::ZeroVector, FVector(100.0, 0.0, 0.0));
	UPrimitiveComponent EmptyComponent = Empty.GetComponent();
	AActor ActorCdo = TSubclassOf<AActor>(AActor::StaticClass()).GetDefaultObject();
	UBoxComponent BoxCdo = TSubclassOf<UBoxComponent>(UBoxComponent::StaticClass()).GetDefaultObject();
	if (ActorCdo == nullptr)
	{
		throw("TS_FHitResult_Queries_01 setup: required Actor CDO is null");
	}
	if (BoxCdo == nullptr)
	{
		throw("TS_FHitResult_Queries_01 setup: required UBoxComponent CDO is null");
	}
	FHitResult Hit(ActorCdo, BoxCdo, FVector(1.0, 2.0, 3.0), FVector(0.0, 0.0, 1.0));
	UPrimitiveComponent HitComponent = Hit.GetComponent();
	return EmptyComponent == nullptr && HitComponent == BoxCdo;
}
/** @end */

/**
 * @begin get-actor
 * @summary Null means no associated primitive or actor.
 * @topic Deferred
 */
// Inputs: Trace-

bool ObserveGetActorNominal()
{
	FHitResult Empty(FVector::ZeroVector, FVector(100.0, 0.0, 0.0));
	AActor EmptyActor = Empty.GetActor();
	AActor ActorCdo = TSubclassOf<AActor>(AActor::StaticClass()).GetDefaultObject();
	UBoxComponent BoxCdo = TSubclassOf<UBoxComponent>(UBoxComponent::StaticClass()).GetDefaultObject();
	if (ActorCdo == nullptr)
	{
		throw("TS_FHitResult_Queries_01 setup: required Actor CDO is null");
	}
	if (BoxCdo == nullptr)
	{
		throw("TS_FHitResult_Queries_01 setup: required UBoxComponent CDO is null");
	}
	FHitResult Hit(ActorCdo, BoxCdo, FVector(1.0, 2.0, 3.0), FVector(0.0, 0.0, 1.0));
	AActor HitActor = Hit.GetActor();
	return EmptyActor == nullptr && HitActor == ActorCdo;
}
/** @end */

/**
 * @begin getb-blocking-hit
 * @summary Null means no associated primitive or actor.
 */
// Inputs: Trace-

bool ObserveGetbBlockingHitNominal()
{
	FHitResult Hit(FVector::ZeroVector, FVector(100.0, 0.0, 0.0));
	bool bDefaultBlocking = Hit.GetbBlockingHit();
	Hit.SetBlockingHit(true);
	bool bSetTrue = Hit.GetbBlockingHit();
	Hit.SetBlockingHit(false);
	bool bSetFalse = Hit.GetbBlockingHit();
	return !bDefaultBlocking && bSetTrue && !bSetFalse;
}
/** @end */

/**
 * @begin getb-start-penetrating
 * @summary Null means no associated primitive or actor.
 */
// Inputs: Trace-

bool ObserveGetbStartPenetratingNominal()
{
	FHitResult Hit(FVector::ZeroVector, FVector(100.0, 0.0, 0.0));
	bool bDefaultPenetrating = Hit.GetbStartPenetrating();
	Hit.SetbStartPenetrating(true);
	bool bSetTrue = Hit.GetbStartPenetrating();
	Hit.SetbStartPenetrating(false);
	bool bSetFalse = Hit.GetbStartPenetrating();
	return !bDefaultPenetrating && bSetTrue && !bSetFalse;
}
/** @end */
