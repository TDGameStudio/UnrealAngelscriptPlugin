/**
 * @summary Migrated Features MixinPositive scenarios (18 cases).
 * @topic Unreal, Features, GameTest
 */

/**
 * @begin as-seconds-mixin-compiles
 * @summary The FQualifiedFrameTime.AsSeconds mixin binding compiles and links. C++ expects AsSeconds_Compiles() to return 1. The observers cover the default zero seconds and the independence of two default times.
 */
namespace MixinTest
{
	/*
	 * Call AsSeconds on a default FQualifiedFrameTime so the mixin binding
	 * compiles and links.
	 */
	UFUNCTION()
	int AsSeconds_Compiles()
	{
		FQualifiedFrameTime DefaultTime;
		DefaultTime.AsSeconds();
		return 1;
	}

	// Observe that a default FQualifiedFrameTime reports zero seconds.
	UFUNCTION()
	double DefaultAsSecondsIsZero()
	{
		FQualifiedFrameTime DefaultTime;
		return DefaultTime.AsSeconds();
	}

	// Observe that two default times both report zero seconds.
	UFUNCTION()
	bool TwoDefaultTimesMatch()
	{
		FQualifiedFrameTime First;
		FQualifiedFrameTime Second;
		if (First.AsSeconds() != 0.0)
		{
			return false;
		}
		return Second.AsSeconds() == 0.0;
	}
}
/** @end */

/**
 * @begin free-function-mixin-dispatch-and-defaults
 * @summary Free-function mixins dispatch onto an actor, including default arguments. C++ expects after BeginPlay: bReady==true, Score==12 (5+7), OtherScore==15 (12+3). The observers cover the empty handle, pre-BeginPlay zeros, and.
 * @topic BeginPlay, Deferred
 */
// Mixin that marks the host ready.
mixin void MarkReady(ACoverageMixinHostActor Self)
{
	Self.bReady = true;
}

// Mixin that adds to Score, defaulting the amount to 5.
mixin void AddScore(ACoverageMixinHostActor Self, int Amount = 5)
{
	Self.Score += Amount;
}

// Mixin that copies Score onto another host with an optional bonus.
mixin void CopyScoreTo(ACoverageMixinHostActor Self, ACoverageMixinHostActor Other, int Bonus = 1)
{
	if (Other != nullptr)
	{
		Other.Score = Self.Score + Bonus;
	}
}

UCLASS()
class ACoverageMixinHostActor : AActor
{
	UPROPERTY()
	bool bReady = false;

	UPROPERTY()
	int Score = 0;

	UPROPERTY()
	int OtherScore = 0;

	// WorldStory: MarkReady, AddScore with default then 7, CopyScoreTo a peer with bonus 3.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		this.MarkReady();
		this.AddScore();
		this.AddScore(7);

		ACoverageMixinHostActor Other = Cast<ACoverageMixinHostActor>(SpawnActor(ACoverageMixinPeerActor::StaticClass()));
		this.CopyScoreTo(Other, 3);
		if (Other != nullptr)
		{
			OtherScore = Other.Score;
			Other.DestroyActor();
		}
	}

	// Observe that an unset host handle is null.
	UFUNCTION()
	bool NullDefault()
	{
		ACoverageMixinHostActor Actor;
		return Actor == nullptr;
	}

	// Observe that the host is not ready and both scores are zero before BeginPlay.
	UFUNCTION()
	bool DefaultsAreZero()
	{
		if (bReady)
		{
			return false;
		}
		if (Score != 0)
		{
			return false;
		}
		return OtherScore == 0;
	}

	// Observe the BeginPlay oracle: ready, Score 12, OtherScore 15.
	UFUNCTION()
	bool ReadyScoreAfterPlay()
	{
		if (!bReady)
		{
			return false;
		}
		if (Score != 12)
		{
			return false;
		}
		return OtherScore == 15;
	}

	// Observe that CopyScoreTo(nullptr) leaves OtherScore unchanged.
	UFUNCTION()
	int CopyScoreToNullLeavesOtherScore()
	{
		CopyScoreTo(nullptr, 3);
		return OtherScore;
	}
}

UCLASS()
class ACoverageMixinPeerActor : ACoverageMixinHostActor
{
	// No-op BeginPlay keeps the spawned peer from recursively spawning more peers.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
	}
}
/** @end */

/**
 * @begin get-attached-actors
 * @summary A parent actor that enumerates attached children through GetAttachedActors. C++ expects RunGetAttachedTest() to return 1 when the list is empty then holds two attached children. The observers cover the empty handle and.
 * @topic Deferred
 */
UCLASS()
class ATestMixinAttachChild : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent ChildRoot;
}

UCLASS()
class ATestMixinAttachParent : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent ParentRoot;

	// WorldStory: GetAttachedActors is empty, then two children attach, then the list is 2.
	UFUNCTION()
	int RunGetAttachedTest()
	{
		TArray<AActor> Before;
		GetAttachedActors(Before);
		if (Before.Num() != 0)
		{
			return 10;
		}

		AActor Child1 = SpawnActor(ATestMixinAttachChild::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, n"Child1");
		if (Child1 == nullptr)
		{
			return 20;
		}
		Child1.AttachToActor(this, n"NAME_None", EAttachmentRule::KeepWorld, EAttachmentRule::KeepWorld, EAttachmentRule::KeepWorld, false);

		AActor Child2 = SpawnActor(ATestMixinAttachChild::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, n"Child2");
		if (Child2 == nullptr)
		{
			return 30;
		}
		Child2.AttachToActor(this, n"NAME_None", EAttachmentRule::KeepWorld, EAttachmentRule::KeepWorld, EAttachmentRule::KeepWorld, false);

		TArray<AActor> After;
		GetAttachedActors(After);
		if (After.Num() != 2)
		{
			return 40;
		}

		return 1;
	}

	// Observe that an unset parent handle is null.
	UFUNCTION()
	bool NullDefault()
	{
		ATestMixinAttachParent Actor;
		return Actor == nullptr;
	}

	// Observe that GetAttachedActors starts empty before any children attach.
	UFUNCTION()
	int EmptyAttachedList()
	{
		TArray<AActor> Before;
		GetAttachedActors(Before);
		return Before.Num();
	}
}
/** @end */

/**
 * @begin get-attached-actors-of-class-null-guards
 * @summary A parent actor that filters attached children through GetAttachedActorsOfClass. C++ expects RunValidClassFilter() and RunNullClass() to return 1. The observers cover the empty handle and the default null-class filter.
 * @topic Deferred
 */
UCLASS()
class ATestMixinAttachedFilterChild : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent ChildRoot;
}

UCLASS()
class ATestMixinAttachedFilterOther : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent OtherRoot;
}

UCLASS()
class ATestMixinAttachedFilterParent : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent ParentRoot;

	// WorldStory: GetAttachedActorsOfClass keeps only the matching child class.
	UFUNCTION()
	int RunValidClassFilter()
	{
		AActor MatchingChild = SpawnActor(ATestMixinAttachedFilterChild::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, n"MatchingChild");
		if (MatchingChild == nullptr)
		{
			return 10;
		}
		MatchingChild.AttachToActor(this, n"NAME_None", EAttachmentRule::KeepWorld, EAttachmentRule::KeepWorld, EAttachmentRule::KeepWorld, false);

		AActor OtherChild = SpawnActor(ATestMixinAttachedFilterOther::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, n"OtherChild");
		if (OtherChild == nullptr)
		{
			return 20;
		}
		OtherChild.AttachToActor(this, n"NAME_None", EAttachmentRule::KeepWorld, EAttachmentRule::KeepWorld, EAttachmentRule::KeepWorld, false);

		TArray<AActor> FilteredActors = GetAttachedActorsOfClass(ATestMixinAttachedFilterChild::StaticClass());
		if (FilteredActors.Num() != 1)
		{
			return 30;
		}
		if (!FilteredActors[0].IsA(ATestMixinAttachedFilterChild::StaticClass()))
		{
			return 40;
		}

		return 1;
	}

	// WorldStory: a null TSubclassOf filter returns an empty attached list.
	UFUNCTION()
	int RunNullClass()
	{
		AActor Child = SpawnActor(ATestMixinAttachedFilterChild::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, n"NullClassChild");
		if (Child == nullptr)
		{
			return 10;
		}
		Child.AttachToActor(this, n"NAME_None", EAttachmentRule::KeepWorld, EAttachmentRule::KeepWorld, EAttachmentRule::KeepWorld, false);

		TSubclassOf<AActor> NullClass;
		TArray<AActor> FilteredActors = GetAttachedActorsOfClass(NullClass);
		return FilteredActors.Num() == 0 ? 1 : 20;
	}

	// Observe that an unset parent handle is null.
	UFUNCTION()
	bool NullDefault()
	{
		ATestMixinAttachedFilterParent Actor;
		return Actor == nullptr;
	}

	// Observe that a null class filter is empty before any children attach.
	UFUNCTION()
	int NullClassEmptyDefault()
	{
		TSubclassOf<AActor> NullClass;
		TArray<AActor> FilteredActors = GetAttachedActorsOfClass(NullClass);
		return FilteredActors.Num();
	}
}
/** @end */

/**
 * @begin mix-apply
 * @summary A mixin applied to an actor subclass. C++ currently wraps the compile in #if 0 because mixin class syntax is unsupported. The observers cover default Health 100, writing Health to 0, and instance independence.
 * @topic Deferred
 */
mixin class UHealthMixinApply
{
	UPROPERTY()
	int Health = 100;
}

class AMixApplyActor : AActor
{
	mixin UHealthMixinApply;

	// Observe that Health starts at 100.
	UFUNCTION()
	int DefaultHealth()
	{
		return Health;
	}

	// Observe that writing Health to 0 reads back 0.
	UFUNCTION()
	int ZeroHealthBoundary()
	{
		Health = 0;
		return Health;
	}

	// Observe that writing this actor leaves another actor at 100.
	UFUNCTION()
	bool HealthWriteIsIndependent(AMixApplyActor Second)
	{
		if (Second is null)
		{
			throw("MixApply setup: required Second is null");
		}
		Health = 0;
		if (Health != 0)
		{
			return false;
		}
		return Second.Health == 100;
	}
}
/** @end */

/**
 * @begin mix-basic-decl
 * @summary A mixin class declaring Health and TakeDamage, applied to an actor host. C++ currently wraps the compile in #if 0 because mixin class syntax is unsupported. The observers cover TakeDamage(30) leaving 70, default Health.
 * @topic Deferred
 */
mixin class UHealthMixinBasic
{
	UPROPERTY()
	int Health = 100;

	// Subtracts Amount from Health.
	void TakeDamage(int Amount)
	{
		Health -= Amount;
	}
}

class AMixBasicHost : AActor
{
	mixin UHealthMixinBasic;

	// Observe that TakeDamage(30) leaves Health at 70.
	UFUNCTION()
	int TakeDamageLeavesSeventy()
	{
		TakeDamage(30);
		return Health;
	}

	// Observe that Health starts at 100.
	UFUNCTION()
	int DefaultHealth()
	{
		return Health;
	}

	// Observe that TakeDamage(0) keeps Health at 100.
	UFUNCTION()
	int TakeDamageZeroKeepsHealth()
	{
		TakeDamage(0);
		return Health;
	}

	// Observe that damaging this host leaves another host at 100.
	UFUNCTION()
	bool TakeDamageIsIndependent(AMixBasicHost Second)
	{
		if (Second is null)
		{
			throw("MixBasicDecl setup: required Second is null");
		}
		TakeDamage(30);
		if (Health != 70)
		{
			return false;
		}
		return Second.Health == 100;
	}
}
/** @end */

/**
 * @begin mixin-conflict-resolution-uses-explicit-base-receiver-view
 * @summary An explicit parent-typed view selects the parent mixin overload. C++ expects after BeginPlay: ParentViewTrace==1, ChildViewTrace==12, ParentRouteCount==1, ChildRouteCount==1. The observers cover the empty handle and.
 * @topic BeginPlay, Deferred
 */
// Parent-receiver mixin that records a 1 into RouteTrace and counts the parent route.
mixin void RouteConflict(ACoverageMixinBaseReceiverParent Self)
{
	Self.RouteTrace = Self.RouteTrace * 10 + 1;
	Self.ParentRouteCount += 1;
}

// Child-receiver mixin that records a 2 into RouteTrace and counts the child route.
mixin void RouteConflict(ACoverageMixinBaseReceiverChild Self)
{
	Self.RouteTrace = Self.RouteTrace * 10 + 2;
	Self.ChildRouteCount += 1;
}

UCLASS()
class ACoverageMixinBaseReceiverParent : AActor
{
	UPROPERTY()
	int RouteTrace = 0;

	UPROPERTY()
	int ParentRouteCount = 0;
}

UCLASS()
class ACoverageMixinBaseReceiverChild : ACoverageMixinBaseReceiverParent
{
	UPROPERTY()
	int ChildRouteCount = 0;

	UPROPERTY()
	int ParentViewTrace = 0;

	UPROPERTY()
	int ChildViewTrace = 0;

	// WorldStory: a parent-typed view routes 1, then this routes 2, producing traces 1 then 12.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		ACoverageMixinBaseReceiverParent ParentView = Cast<ACoverageMixinBaseReceiverParent>(this);
		if (ParentView != nullptr)
		{
			ParentView.RouteConflict();
			ParentViewTrace = RouteTrace;
		}

		this.RouteConflict();
		ChildViewTrace = RouteTrace;
	}

	// Observe that an unset child handle is null.
	UFUNCTION()
	bool NullDefault()
	{
		ACoverageMixinBaseReceiverChild Actor;
		return Actor == nullptr;
	}

	// Observe that all route counters are zero before BeginPlay.
	UFUNCTION()
	int DefaultsAreZero()
	{
		return RouteTrace + ParentRouteCount + ChildRouteCount + ParentViewTrace + ChildViewTrace;
	}

	// Observe the BeginPlay oracle: parent view 1, child view 12, both counts 1.
	UFUNCTION()
	bool ParentThenChildRouteAfterPlay()
	{
		if (ParentViewTrace != 1)
		{
			return false;
		}
		if (ChildViewTrace != 12)
		{
			return false;
		}
		if (ParentRouteCount != 1)
		{
			return false;
		}
		return ChildRouteCount == 1;
	}
}
/** @end */

/**
 * @begin mixin-dispatches-virtual-calls-to-overrides
 * @summary A mixin virtual call dispatches to BlueprintOverride. C++ expects parent MixinResult==11 DirectResult==11 and child MixinResult==77 DirectResult==77. The observers cover the empty handle, pre-BeginPlay zeros, and the.
 * @topic BeginPlay, Deferred
 */
// Mixin that reads the virtual value through GetVirtualValue.
mixin int ReadVirtualValue(ACoverageMixinVirtualParent Self)
{
	return Self.GetVirtualValue();
}

// Mixin that stores the virtual value into MixinResult.
mixin void StoreVirtualValue(ACoverageMixinVirtualParent Self)
{
	Self.MixinResult = Self.ReadVirtualValue();
}

UCLASS()
class ACoverageMixinVirtualParent : AActor
{
	UPROPERTY()
	int MixinResult = 0;

	UPROPERTY()
	int DirectResult = 0;

	// Parent virtual value, 11.
	UFUNCTION(BlueprintEvent)
	int GetVirtualValue()
	{
		return 11;
	}

	// WorldStory: store the mixin virtual value and the direct virtual value.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		this.StoreVirtualValue();
		DirectResult = GetVirtualValue();
	}

	// Observe that mixin and direct results are zero before BeginPlay.
	UFUNCTION()
	int DefaultsAreZero()
	{
		return MixinResult + DirectResult;
	}

	// Observe the parent BeginPlay oracle: both results are 11.
	UFUNCTION()
	bool ParentVirtualAfterPlay()
	{
		if (MixinResult != 11)
		{
			return false;
		}
		return DirectResult == 11;
	}
}

UCLASS()
class ACoverageMixinVirtualChild : ACoverageMixinVirtualParent
{
	// Child virtual value, 77.
	UFUNCTION(BlueprintOverride)
	int GetVirtualValue()
	{
		return 77;
	}

	// WorldStory: store the mixin virtual value and the direct virtual value on the child.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		this.StoreVirtualValue();
		DirectResult = GetVirtualValue();
	}

	// Observe that an unset child handle is null.
	UFUNCTION()
	bool NullDefault()
	{
		ACoverageMixinVirtualChild Actor;
		return Actor == nullptr;
	}

	// Observe the child BeginPlay oracle: both results are 77.
	UFUNCTION()
	bool ChildVirtualAfterPlay()
	{
		if (MixinResult != 77)
		{
			return false;
		}
		return DirectResult == 77;
	}

	// Observe the child's direct virtual value.
	UFUNCTION()
	int DirectChildValue()
	{
		return GetVirtualValue();
	}
}
/** @end */

/**
 * @begin mixin-methods-can-be-composed
 * @summary A query mixin and a mutating mixin compose on one actor. C++ expects after BeginPlay: bBelowBeforeClamp==false, Score==20, bWithinAfterClamp==true. The observers cover the empty handle, a default Score still below 30.
 * @topic BeginPlay, Deferred
 */
// Mixin that asks whether Score is at least a threshold.
mixin bool IsScoreAtLeast(ACoverageMixinCompositionActor Self, int Threshold)
{
	return Self.Score >= Threshold;
}

// Mixin that clamps Score into [MinValue, MaxValue].
mixin void ClampScore(ACoverageMixinCompositionActor Self, int MinValue, int MaxValue)
{
	if (Self.Score < MinValue)
	{
		Self.Score = MinValue;
	}
	else if (Self.Score > MaxValue)
	{
		Self.Score = MaxValue;
	}
}

UCLASS()
class ACoverageMixinCompositionActor : AActor
{
	UPROPERTY()
	int Score = 0;

	UPROPERTY()
	bool bBelowBeforeClamp = false;

	UPROPERTY()
	bool bWithinAfterClamp = false;

	// WorldStory: Score 25 is below 30, ClampScore(0, 20) leaves 20, then the score is at least 20.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Score = 25;
		bBelowBeforeClamp = this.IsScoreAtLeast(30);
		this.ClampScore(0, 20);
		bWithinAfterClamp = this.IsScoreAtLeast(20);
	}

	// Observe that an unset host handle is null.
	UFUNCTION()
	bool NullDefault()
	{
		ACoverageMixinCompositionActor Actor;
		return Actor == nullptr;
	}

	// Observe that default Score 0 is not at least 30.
	UFUNCTION()
	bool DefaultScoreNotAtLeast()
	{
		if (IsScoreAtLeast(30))
		{
			return false;
		}
		return Score == 0;
	}

	// Observe the BeginPlay oracle: not below 30 after the query, Score 20, within after clamp.
	UFUNCTION()
	bool ClampedScoreAfterPlay()
	{
		if (bBelowBeforeClamp)
		{
			return false;
		}
		if (Score != 20)
		{
			return false;
		}
		return bWithinAfterClamp;
	}

	// Observe that ClampScore raises a negative Score to the lower bound.
	UFUNCTION()
	int ClampLowBoundary()
	{
		Score = -5;
		ClampScore(0, 20);
		return Score;
	}
}
/** @end */

/**
 * @begin mixin-overloads-resolve-across-script-inheritance
 * @summary Mixin overloads resolve by receiver type across script inheritance. C++ expects parent RouteValue==10 LayerTotal==2; child RouteValue==20 ChildRouteValue==30 LayerTotal==30 ChildLayerTotal==3; grandchild RouteValue==20.
 * @topic BeginPlay, Deferred
 */
// Parent-receiver mixin that sets RouteValue to 10.
mixin void MarkSource(ACoverageMixinConflictParent Self)
{
	Self.RouteValue = 10;
}

// Child-receiver mixin that sets RouteValue to 20 and ChildRouteValue to 30.
mixin void MarkSource(ACoverageMixinConflictChild Self)
{
	Self.RouteValue = 20;
	Self.ChildRouteValue = 30;
}

// Parent-receiver mixin that adds Amount to LayerTotal.
mixin void AddLayer(ACoverageMixinConflictParent Self, int Amount)
{
	Self.LayerTotal += Amount;
}

// Child-receiver mixin that adds Amount*10 to LayerTotal and Amount to ChildLayerTotal.
mixin void AddLayer(ACoverageMixinConflictChild Self, int Amount)
{
	Self.LayerTotal += Amount * 10;
	Self.ChildLayerTotal += Amount;
}

UCLASS()
class ACoverageMixinConflictParent : AActor
{
	UPROPERTY()
	int RouteValue = 0;

	UPROPERTY()
	int LayerTotal = 0;

	// WorldStory: MarkSource and AddLayer(2) on the parent receiver.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		this.MarkSource();
		this.AddLayer(2);
	}

	// Observe the parent BeginPlay oracle: RouteValue 10 and LayerTotal 2.
	UFUNCTION()
	bool ParentRouteAfterPlay()
	{
		if (RouteValue != 10)
		{
			return false;
		}
		return LayerTotal == 2;
	}
}

UCLASS()
class ACoverageMixinConflictChild : ACoverageMixinConflictParent
{
	UPROPERTY()
	int ChildRouteValue = 0;

	UPROPERTY()
	int ChildLayerTotal = 0;

	// WorldStory: MarkSource and AddLayer(3) on the child receiver.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		this.MarkSource();
		this.AddLayer(3);
	}

	// Observe the child BeginPlay oracle: route 20/30 and layers 30/3.
	UFUNCTION()
	bool ChildRouteAfterPlay()
	{
		if (RouteValue != 20)
		{
			return false;
		}
		if (ChildRouteValue != 30)
		{
			return false;
		}
		if (LayerTotal != 30)
		{
			return false;
		}
		return ChildLayerTotal == 3;
	}
}

UCLASS()
class ACoverageMixinConflictGrandchild : ACoverageMixinConflictChild
{
	UPROPERTY()
	int GrandchildRouteValue = 0;

	UPROPERTY()
	int GrandchildLayerTotal = 0;

	/*
	 * WorldStory: an explicit child-typed view selects the nearest overload, then
	 * GrandchildRouteValue and GrandchildLayerTotal record the sums.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		ACoverageMixinConflictChild ChildView = this;
		ChildView.MarkSource();
		ChildView.AddLayer(4);
		GrandchildRouteValue = ChildRouteValue + RouteValue;
		GrandchildLayerTotal = ChildLayerTotal + LayerTotal;
	}

	// Observe that an unset grandchild handle is null.
	UFUNCTION()
	bool NullDefault()
	{
		ACoverageMixinConflictGrandchild Actor;
		return Actor == nullptr;
	}

	// Observe that route counters are zero before BeginPlay.
	UFUNCTION()
	int DefaultsAreZero()
	{
		return RouteValue + LayerTotal + GrandchildRouteValue;
	}

	// Observe the grandchild BeginPlay oracle: child routes plus grandchild sums.
	UFUNCTION()
	bool GrandchildRouteAfterPlay()
	{
		if (RouteValue != 20)
		{
			return false;
		}
		if (ChildRouteValue != 30)
		{
			return false;
		}
		if (LayerTotal != 40)
		{
			return false;
		}
		if (ChildLayerTotal != 4)
		{
			return false;
		}
		if (GrandchildRouteValue != 50)
		{
			return false;
		}
		return GrandchildLayerTotal == 44;
	}
}
/** @end */

/**
 * @begin mixin-reads-and-writes-u-property-boundaries
 * @summary A mixin reads and writes UPROPERTY state, first through a null link then a spawned peer. C++ expects after BeginPlay: bSawNullLinkedActor==true, bCopiedLinkedScore==true, Score==43, LinkedScoreAfterMixin==44.
 * @topic BeginPlay, Deferred
 */
// Mixin that copies LinkedActor.Score plus Bonus, then adds 4 to the linked score.
mixin bool CopyLinkedScore(ACoverageMixinPropertyActor Self)
{
	if (Self.LinkedActor == nullptr)
	{
		Self.bSawNullLinkedActor = true;
		return false;
	}

	Self.Score = Self.LinkedActor.Score + Self.Bonus;
	Self.LinkedActor.Score += 4;
	return true;
}

// Mixin that writes Marker.
mixin void ApplyNameMarker(ACoverageMixinPropertyActor Self, FName Marker)
{
	Self.Marker = Marker;
}

UCLASS()
class ACoverageMixinPropertyActor : AActor
{
	UPROPERTY()
	ACoverageMixinPropertyActor LinkedActor;

	UPROPERTY()
	int Score = 0;

	UPROPERTY()
	int Bonus = 3;

	UPROPERTY()
	int LinkedScoreAfterMixin = 0;

	UPROPERTY()
	bool bSawNullLinkedActor = false;

	UPROPERTY()
	bool bCopiedLinkedScore = false;

	UPROPERTY()
	FName Marker = NAME_None;

	// WorldStory: CopyLinkedScore on a null link, then on a peer with Score 40, then ApplyNameMarker.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		bCopiedLinkedScore = this.CopyLinkedScore();

		LinkedActor = Cast<ACoverageMixinPropertyActor>(SpawnActor(ACoverageMixinPropertyPeerActor::StaticClass()));
		if (LinkedActor != nullptr)
		{
			LinkedActor.Score = 40;
			bCopiedLinkedScore = this.CopyLinkedScore();
			LinkedScoreAfterMixin = LinkedActor.Score;
			LinkedActor.DestroyActor();
		}

		this.ApplyNameMarker(n"MixinTouchedProperty");
	}

	// Observe that an unset host handle is null.
	UFUNCTION()
	bool NullDefault()
	{
		ACoverageMixinPropertyActor Actor;
		return Actor == nullptr;
	}

	// Observe that LinkedActor, Marker and Score start unset.
	UFUNCTION()
	bool DefaultLinkedNull()
	{
		if (LinkedActor != nullptr)
		{
			return false;
		}
		if (Marker != NAME_None)
		{
			return false;
		}
		return Score == 0;
	}

	// Observe the BeginPlay oracle: null-link seen, copy succeeded, scores 43/44, marker set.
	UFUNCTION()
	bool LinkedScoreAfterPlay()
	{
		if (!bSawNullLinkedActor)
		{
			return false;
		}
		if (!bCopiedLinkedScore)
		{
			return false;
		}
		if (Score != 43)
		{
			return false;
		}
		if (LinkedScoreAfterMixin != 44)
		{
			return false;
		}
		return Marker == n"MixinTouchedProperty";
	}

	// Observe that ApplyNameMarker can write an empty name.
	UFUNCTION()
	FName EmptyMarkerBoundary()
	{
		ApplyNameMarker(n"");
		return Marker;
	}
}

UCLASS()
class ACoverageMixinPropertyPeerActor : ACoverageMixinPropertyActor
{
	// No-op BeginPlay keeps the linked peer from recursively spawning.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
	}
}
/** @end */

/**
 * @begin mixin-signatures-compile-and-dispatch-at-runtime
 * @summary Mixin signatures with defaults dispatch from BeginPlay. C++ expects after BeginPlay: SimpleTagged==true, AccumulatedScore==12, PairResult==true. The observers cover the empty handle, pre-BeginPlay false/0, and.
 * @topic BeginPlay, Deferred
 */
// Mixin that sets SimpleTagged on the host.
mixin void TagMixin(AFunctionalMixinHostActor Self)
{
	Self.SimpleTagged = true;
}

// Mixin that adds to AccumulatedScore, defaulting the increment to 5.
mixin void TagDefaultedMixin(AFunctionalMixinHostActor Self, int Increment = 5)
{
	Self.AccumulatedScore += Increment;
}

// Mixin that records whether a positive threshold met a non-null other host.
mixin void TagPairMixin(AFunctionalMixinHostActor Self, AFunctionalMixinHostActor Other, float Threshold = 500.0)
{
	Self.PairResult = (Threshold > 0.0 && Other != nullptr);
}

UCLASS()
class AFunctionalMixinHostActor : AActor
{
	UPROPERTY()
	bool SimpleTagged = false;

	UPROPERTY()
	int32 AccumulatedScore = 0;

	UPROPERTY()
	bool PairResult = false;

	// WorldStory: TagMixin, TagDefaultedMixin default then 7, TagPairMixin(this).
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		this.TagMixin();
		this.TagDefaultedMixin();
		this.TagDefaultedMixin(7);

		AFunctionalMixinHostActor Other = this;
		this.TagPairMixin(Other);
	}

	// Observe that an unset host handle is null.
	UFUNCTION()
	bool NullDefault()
	{
		AFunctionalMixinHostActor Actor;
		return Actor == nullptr;
	}

	// Observe that tags and score are unset before BeginPlay.
	UFUNCTION()
	bool DefaultsAreUnset()
	{
		if (SimpleTagged)
		{
			return false;
		}
		if (AccumulatedScore != 0)
		{
			return false;
		}
		return !PairResult;
	}

	// Observe the BeginPlay oracle: tagged, score 12, pair true.
	UFUNCTION()
	bool TaggedScoreAfterPlay()
	{
		if (!SimpleTagged)
		{
			return false;
		}
		if (AccumulatedScore != 12)
		{
			return false;
		}
		return PairResult;
	}

	// Observe that TagPairMixin(nullptr) clears PairResult.
	UFUNCTION()
	bool NullOtherPairIsFalse()
	{
		TagPairMixin(nullptr);
		return !PairResult;
	}
}
/** @end */

/**
 * @begin mix-method
 * @summary A mixin method GetDamage. C++ currently wraps the compile in #if 0 because mixin class syntax is unsupported. The observers cover GetDamage()==10, writing Damage to 0, and instance independence.
 * @topic Deferred
 */
mixin class UCombatMixin
{
	int Damage = 10;

	// Returns the mixin's Damage.
	int GetDamage()
	{
		return Damage;
	}
}

class AMixCombatHost : AActor
{
	mixin UCombatMixin;

	// Observe that GetDamage returns the default 10.
	UFUNCTION()
	int DefaultGetDamage()
	{
		return GetDamage();
	}

	// Observe that writing Damage to 0 makes GetDamage return 0.
	UFUNCTION()
	int ZeroDamageBoundary()
	{
		Damage = 0;
		return GetDamage();
	}

	// Observe that writing this host leaves another host at GetDamage 10.
	UFUNCTION()
	bool DamageWriteIsIndependent(AMixCombatHost Second)
	{
		if (Second is null)
		{
			throw("MixMethod setup: required Second is null");
		}
		Damage = 0;
		if (GetDamage() != 0)
		{
			return false;
		}
		return Second.GetDamage() == 10;
	}
}
/** @end */

/**
 * @begin mix-multiple
 * @summary Two mixins on one actor. C++ currently wraps the compile in #if 0 because mixin class syntax is unsupported. The observers cover default Health 100, default Speed 5.0, writing both to zero, and instance independence.
 * @topic Deferred
 */
mixin class UHealthMixinMulti
{
	int Health = 100;
}

mixin class UMoveMixin
{
	float Speed = 5.0f;
}

class AMixMultiActor : AActor
{
	mixin UHealthMixinMulti;
	mixin UMoveMixin;

	// Observe that Health starts at 100.
	UFUNCTION()
	int DefaultHealth()
	{
		return Health;
	}

	// Observe that Speed starts at 5.0.
	UFUNCTION()
	float DefaultSpeed()
	{
		return Speed;
	}

	// Observe that writing Health and Speed to zero reads Health back as 0.
	UFUNCTION()
	int ZeroHealthAndSpeedBoundary()
	{
		Health = 0;
		Speed = 0.0f;
		return Health;
	}

	// Observe that writing this actor leaves another actor at Health 100 and Speed 5.0.
	UFUNCTION()
	bool HealthAndSpeedWriteIsIndependent(AMixMultiActor Second)
	{
		if (Second is null)
		{
			throw("MixMultiple setup: required Second is null");
		}
		Health = 0;
		Speed = 0.0f;
		if (Health != 0)
		{
			return false;
		}
		if (Second.Health != 100)
		{
			return false;
		}
		return Second.Speed == 5.0f;
	}
}
/** @end */

/**
 * @begin script-mixin-calls-from-angelscript
 * @summary UAssetManager script mixin probes. C++ expects each Run*Probe to return 1 after the initial scan, and CallbackCount==1. The observers cover a null probe handle, default CallbackCount, a null AssetManager, and a null.
 * @topic Deferred
 */
UCLASS()
class UAssetManagerScriptCallProbe : UObject
{
	UPROPERTY()
	int CallbackCount;

	// Initial-scan callback that increments CallbackCount.
	UFUNCTION()
	void OnInitialScanComplete()
	{
		CallbackCount += 1;
	}

	// Probe GetPrimaryAssetData for a missing asset id.
	UFUNCTION()
	int RunGetPrimaryAssetDataProbe(UAssetManager AssetManager)
	{
		Log(n"AssetManagerBindings", "ASAssetManagerScriptMixinCalls.GetPrimaryAssetData: begin");

		if (AssetManager == null)
		{
			Log(n"AssetManagerBindings", "ASAssetManagerScriptMixinCalls.GetPrimaryAssetData: AssetManager is null, result=10");
			return 10;
		}

		FPrimaryAssetId MissingAssetId("ASAssetManagerMissingType:ASAssetManagerMissingName");
		FAssetData AssetData;
		bool bFoundAssetData = AssetManager.GetPrimaryAssetData(MissingAssetId, AssetData);
		Log(n"AssetManagerBindings", "ASAssetManagerScriptMixinCalls.GetPrimaryAssetData: found=" + bFoundAssetData);
		return bFoundAssetData ? 30 : 1;
	}

	// Probe GetPrimaryAssetDataList for a missing asset type.
	UFUNCTION()
	int RunGetPrimaryAssetDataListProbe(UAssetManager AssetManager)
	{
		Log(n"AssetManagerBindings", "ASAssetManagerScriptMixinCalls.GetPrimaryAssetDataList: begin");

		if (AssetManager == null)
		{
			Log(n"AssetManagerBindings", "ASAssetManagerScriptMixinCalls.GetPrimaryAssetDataList: AssetManager is null, result=10");
			return 10;
		}

		FPrimaryAssetType MissingAssetType(n"ASAssetManagerMissingType");
		TArray<FAssetData> AssetDataList;
		bool bFoundAssetDataList = AssetManager.GetPrimaryAssetDataList(MissingAssetType, AssetDataList);
		Log(n"AssetManagerBindings", "ASAssetManagerScriptMixinCalls.GetPrimaryAssetDataList: found=" + bFoundAssetDataList + " count=" + AssetDataList.Num());
		if (bFoundAssetDataList)
		{
			return 40;
		}
		if (AssetDataList.Num() != 0)
		{
			return 41;
		}
		return 1;
	}

	// Probe GetPrimaryAssetObject for a missing asset id.
	UFUNCTION()
	int RunGetPrimaryAssetObjectProbe(UAssetManager AssetManager)
	{
		Log(n"AssetManagerBindings", "ASAssetManagerScriptMixinCalls.GetPrimaryAssetObject: begin");

		if (AssetManager == null)
		{
			Log(n"AssetManagerBindings", "ASAssetManagerScriptMixinCalls.GetPrimaryAssetObject: AssetManager is null, result=10");
			return 10;
		}

		FPrimaryAssetId MissingAssetId("ASAssetManagerMissingType:ASAssetManagerMissingName");
		UObject FoundObject = AssetManager.GetPrimaryAssetObject(MissingAssetId);
		Log(n"AssetManagerBindings", "ASAssetManagerScriptMixinCalls.GetPrimaryAssetObject: isValid=" + (FoundObject != null));
		return FoundObject != null ? 50 : 1;
	}

	// Probe GetPrimaryAssetIdForObject for a non-primary object.
	UFUNCTION()
	int RunGetPrimaryAssetIdForObjectProbe(UAssetManager AssetManager, UObject ProbeObject)
	{
		Log(n"AssetManagerBindings", "ASAssetManagerScriptMixinCalls.GetPrimaryAssetIdForObject: begin");

		if (AssetManager == null)
		{
			Log(n"AssetManagerBindings", "ASAssetManagerScriptMixinCalls.GetPrimaryAssetIdForObject: AssetManager is null, result=10");
			return 10;
		}

		if (ProbeObject == null)
		{
			Log(n"AssetManagerBindings", "ASAssetManagerScriptMixinCalls.GetPrimaryAssetIdForObject: ProbeObject is null, result=20");
			return 20;
		}

		FPrimaryAssetId ObjectAssetId = AssetManager.GetPrimaryAssetIdForObject(ProbeObject);
		bool bObjectAssetIdValid = ObjectAssetId.IsValid();
		Log(n"AssetManagerBindings", "ASAssetManagerScriptMixinCalls.GetPrimaryAssetIdForObject: isValid=" + bObjectAssetIdValid);
		return bObjectAssetIdValid ? 60 : 1;
	}

	// Probe GetPrimaryAssetIdList for a missing asset type.
	UFUNCTION()
	int RunGetPrimaryAssetIdListProbe(UAssetManager AssetManager)
	{
		Log(n"AssetManagerBindings", "ASAssetManagerScriptMixinCalls.GetPrimaryAssetIdList: begin");

		if (AssetManager == null)
		{
			Log(n"AssetManagerBindings", "ASAssetManagerScriptMixinCalls.GetPrimaryAssetIdList: AssetManager is null, result=10");
			return 10;
		}

		FPrimaryAssetType MissingAssetType(n"ASAssetManagerMissingType");
		TArray<FPrimaryAssetId> PrimaryAssetIds;
		bool bFoundPrimaryAssetIds = AssetManager.GetPrimaryAssetIdList(MissingAssetType, PrimaryAssetIds);
		Log(n"AssetManagerBindings", "ASAssetManagerScriptMixinCalls.GetPrimaryAssetIdList: found=" + bFoundPrimaryAssetIds + " count=" + PrimaryAssetIds.Num());
		if (bFoundPrimaryAssetIds)
		{
			return 70;
		}
		if (PrimaryAssetIds.Num() != 0)
		{
			return 71;
		}
		return 1;
	}

	// Probe CallOrRegister_OnCompletedInitialScan and expect CallbackCount==1.
	UFUNCTION()
	int RunInitialScanCallbackProbe(UAssetManager AssetManager)
	{
		Log(n"AssetManagerBindings", "ASAssetManagerScriptMixinCalls.InitialScanCallback: begin");

		if (AssetManager == null)
		{
			Log(n"AssetManagerBindings", "ASAssetManagerScriptMixinCalls.InitialScanCallback: AssetManager is null, result=10");
			return 10;
		}

		Log(n"AssetManagerBindings", "ASAssetManagerScriptMixinCalls.InitialScanCallback: callback count before=" + CallbackCount);
		AssetManager.CallOrRegister_OnCompletedInitialScan(this, n"OnInitialScanComplete");
		int Result = CallbackCount == 1 ? 1 : 80;
		Log(n"AssetManagerBindings", "ASAssetManagerScriptMixinCalls.InitialScanCallback: callback count after=" + CallbackCount + " result=" + Result);
		return Result;
	}

	// Observe that an unset probe handle is null.
	UFUNCTION()
	bool NullDefault()
	{
		UAssetManagerScriptCallProbe Probe;
		return Probe == nullptr;
	}

	// Observe that CallbackCount starts at 0.
	UFUNCTION()
	int DefaultCallbackCount()
	{
		return CallbackCount;
	}

	// Observe that a null AssetManager returns 10 from GetPrimaryAssetData.
	UFUNCTION()
	int NullAssetManagerData()
	{
		return RunGetPrimaryAssetDataProbe(null);
	}

	// Observe that a null ProbeObject returns 20 from GetPrimaryAssetIdForObject.
	UFUNCTION()
	int NullProbeObject(UAssetManager AssetManager)
	{
		return RunGetPrimaryAssetIdForObjectProbe(AssetManager, null);
	}
}
/** @end */

/**
 * @begin set-actor-location-and-rotation
 * @summary An actor that applies the SetActorLocationAndRotation mixin to (100,200,300) and yaw 90. C++ expects RunSetLocAndRotTest() to return 1. The observers cover the empty handle and the default location.
 * @topic Deferred
 */
UCLASS()
class ATestActorMixinSetLocAndRot : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent RootScene;

	// WorldStory: SetActorLocationAndRotation writes location and yaw together.
	UFUNCTION()
	int RunSetLocAndRotTest()
	{
		FVector TargetLoc = FVector(100.0, 200.0, 300.0);
		FRotator TargetRot = FRotator(0.0, 90.0, 0.0);
		FHitResult Hit;

		bool bMoved = SetActorLocationAndRotation(TargetLoc, TargetRot, false, Hit, false);
		if (!bMoved)
		{
			return 10;
		}

		FVector ResultLoc = GetActorLocation();
		if (!ResultLoc.Equals(TargetLoc))
		{
			return 20;
		}

		FRotator ResultRot = GetActorRotation();
		float YawDiff = Math::Abs(ResultRot.Yaw - 90.0);
		if (YawDiff > 1.0)
		{
			return 30;
		}

		return 1;
	}

	// Observe that an unset actor handle is null.
	UFUNCTION()
	bool NullDefault()
	{
		ATestActorMixinSetLocAndRot Actor;
		return Actor == nullptr;
	}

	// Observe the actor's location before SetActorLocationAndRotation runs.
	UFUNCTION()
	FVector DefaultLocation()
	{
		return GetActorLocation();
	}
}
/** @end */

/**
 * @begin set-actor-location-sweep
 * @summary An actor that applies the SetActorLocation mixin with unused hit and sweep arguments. C++ expects RunSetLocSweepTest() to return 1 after moving to (500,0,0) then (1000,200,0). The observers cover the empty handle and the.
 */
UCLASS()
class ATestActorMixinSetLocSweep : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent RootScene;

	// WorldStory: SetActorLocation moves to (500,0,0) then (1000,200,0).
	UFUNCTION()
	int RunSetLocSweepTest()
	{
		FHitResult Hit;
		bool bMoved = SetActorLocation(FVector(500.0, 0.0, 0.0), false, Hit, false);
		if (!bMoved)
		{
			return 10;
		}

		FVector NewLoc = GetActorLocation();
		if (!NewLoc.Equals(FVector(500.0, 0.0, 0.0)))
		{
			return 20;
		}

		FHitResult Hit2;
		bool bMoved2 = SetActorLocation(FVector(1000.0, 200.0, 0.0), false, Hit2, true);
		if (!bMoved2)
		{
			return 30;
		}

		FVector FinalLoc = GetActorLocation();
		if (!FinalLoc.Equals(FVector(1000.0, 200.0, 0.0)))
		{
			return 40;
		}

		return 1;
	}

	// Observe that an unset actor handle is null.
	UFUNCTION()
	bool NullDefault()
	{
		ATestActorMixinSetLocSweep Actor;
		return Actor == nullptr;
	}

	// Observe the actor's location before SetActorLocation runs.
	UFUNCTION()
	FVector DefaultLocation()
	{
		return GetActorLocation();
	}
}
/** @end */

/**
 * @begin set-actor-quat
 * @summary An actor that applies the SetActorQuat mixin, first to yaw 90 then to yaw 45. C++ expects RunSetQuatTest() to return 1 when each yaw is within one degree. The observers cover the empty handle and the default rotation.
 * @topic Deferred
 */
UCLASS()
class ATestActorMixinSetQuat : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent RootScene;

	// WorldStory: SetActorQuat applies yaw 90 then yaw 45.
	UFUNCTION()
	int RunSetQuatTest()
	{
		FQuat Target = FQuat(FRotator(0.0, 90.0, 0.0));
		SetActorQuat(Target);

		FRotator Result = GetActorRotation();
		float YawDiff = Math::Abs(Result.Yaw - 90.0);
		if (YawDiff > 1.0)
		{
			return 10;
		}

		SetActorQuat(FQuat(FRotator(0.0, 45.0, 0.0)));
		FRotator Result2 = GetActorRotation();
		float YawDiff2 = Math::Abs(Result2.Yaw - 45.0);
		if (YawDiff2 > 1.0)
		{
			return 20;
		}

		return 1;
	}

	// Observe that an unset actor handle is null.
	UFUNCTION()
	bool NullDefault()
	{
		ATestActorMixinSetQuat Actor;
		return Actor == nullptr;
	}

	// Observe the actor's rotation before SetActorQuat runs.
	UFUNCTION()
	FRotator DefaultRotation()
	{
		return GetActorRotation();
	}
}
/** @end */
