/**
 * @summary WorldCollision fixture suite part 2 split from WorldCollision.as.
 * @topic Unreal, Physics, GameTest
 */

/**
 * @begin overlap-any-test-by-channel
 * @summary owned by the query.
 * @topic Deferred
 */
bool ObserveOverlapAnyTestByChannelNominal(const FVector& Start, const FVector& End, bool bExpectHit)
{
	FCollisionShape Sphere = FCollisionShape::MakeSphere(16.0);
	bool bDefaulted = GetCurrentWorld().OverlapAnyTestByChannel(Start, FQuat::Identity, ECollisionChannel::WorldStatic, Sphere);
	bool bExplicit = GetCurrentWorld().OverlapAnyTestByChannel(
		Start,
		FQuat::Identity,
		ECollisionChannel::Visibility,
		Sphere,
		FCollisionQueryParams::DefaultQueryParam,
		FCollisionResponseParams::DefaultResponseParam);
	return bDefaulted == bExpectHit && bExplicit == bExpectHit;
}
/** @end */

/**
 * @begin overlap-any-test-by-object-type
 * @summary owned by the query.
 * @topic Deferred
 */
bool ObserveOverlapAnyTestByObjectTypeNominal(const FVector& Start, const FVector& End, bool bExpectHit)
{
	FCollisionShape Sphere = FCollisionShape::MakeSphere(16.0);
	FCollisionObjectQueryParams ObjectQueryParams(ECollisionChannel::WorldStatic);
	bool bDefaulted = GetCurrentWorld().OverlapAnyTestByObjectType(Start, FQuat::Identity, ObjectQueryParams, Sphere);
	bool bExplicit = GetCurrentWorld().OverlapAnyTestByObjectType(
		Start,
		FQuat::Identity,
		ObjectQueryParams,
		Sphere,
		FCollisionQueryParams::DefaultQueryParam);
	return bDefaulted == bExpectHit && bExplicit == bExpectHit;
}
/** @end */

/**
 * @begin overlap-blocking-test-by-profile
 * @summary owned by the query.
 */
bool ObserveOverlapBlockingTestByProfileNominal(const FVector& Start, const FVector& End, bool bExpectHit)
{
	FCollisionShape Sphere = FCollisionShape::MakeSphere(16.0);
	FName ProfileName = FName("BlockAll");
	bool bDefaulted = GetCurrentWorld().OverlapBlockingTestByProfile(Start, FQuat::Identity, ProfileName, Sphere);
	bool bExplicit = GetCurrentWorld().OverlapBlockingTestByProfile(
		Start,
		FQuat::Identity,
		ProfileName,
		Sphere,
		FCollisionQueryParams::DefaultQueryParam);
	return bDefaulted == bExpectHit && bExplicit == bExpectHit;
}
/** @end */

/**
 * @begin overlap-any-test-by-profile
 * @summary owned by the query.
 */
bool ObserveOverlapAnyTestByProfileNominal(const FVector& Start, const FVector& End, bool bExpectHit)
{
	FCollisionShape Sphere = FCollisionShape::MakeSphere(16.0);
	FName ProfileName = FName("BlockAll");
	bool bDefaulted = GetCurrentWorld().OverlapAnyTestByProfile(Start, FQuat::Identity, ProfileName, Sphere);
	bool bExplicit = GetCurrentWorld().OverlapAnyTestByProfile(
		Start,
		FQuat::Identity,
		ProfileName,
		Sphere,
		FCollisionQueryParams::DefaultQueryParam);
	return bDefaulted == bExpectHit && bExplicit == bExpectHit;
}
/** @end */

/**
 * @begin overlap-multi-by-channel
 * @summary owned by the query.
 * @topic Deferred
 */
bool ObserveOverlapMultiByChannelNominal(const FVector& Start, const FVector& End, bool bExpectHit, TArray<FOverlapResult>& OutHits)
{
	FCollisionShape Sphere = FCollisionShape::MakeSphere(16.0);
	int32 Before = OutHits.Num();
	bool bDefaulted = GetCurrentWorld().OverlapMultiByChannel(OutHits, Start, FQuat::Identity, ECollisionChannel::WorldStatic, Sphere);
	TArray<FOverlapResult> ExplicitHits;
	bool bExplicit = GetCurrentWorld().OverlapMultiByChannel(
		ExplicitHits,
		Start,
		FQuat::Identity,
		ECollisionChannel::Visibility,
		Sphere,
		FCollisionQueryParams::DefaultQueryParam,
		FCollisionResponseParams::DefaultResponseParam);
	if (bExpectHit)
	{
		return bDefaulted && OutHits.Num() > Before && bExplicit && ExplicitHits.Num() > 0;
	}
	return !bDefaulted && OutHits.Num() == Before && !bExplicit && ExplicitHits.Num() == 0;
}
/** @end */

/**
 * @begin overlap-multi-by-object-type
 * @summary owned by the query.
 * @topic Deferred
 */
bool ObserveOverlapMultiByObjectTypeNominal(const FVector& Start, const FVector& End, bool bExpectHit, TArray<FOverlapResult>& OutHits)
{
	FCollisionShape Sphere = FCollisionShape::MakeSphere(16.0);
	FCollisionObjectQueryParams ObjectQueryParams(ECollisionChannel::WorldStatic);
	int32 Before = OutHits.Num();
	bool bDefaulted = GetCurrentWorld().OverlapMultiByObjectType(OutHits, Start, FQuat::Identity, ObjectQueryParams, Sphere);
	TArray<FOverlapResult> ExplicitHits;
	bool bExplicit = GetCurrentWorld().OverlapMultiByObjectType(
		ExplicitHits,
		Start,
		FQuat::Identity,
		ObjectQueryParams,
		Sphere,
		FCollisionQueryParams::DefaultQueryParam);
	if (bExpectHit)
	{
		return bDefaulted && OutHits.Num() > Before && bExplicit && ExplicitHits.Num() > 0;
	}
	return !bDefaulted && OutHits.Num() == Before && !bExplicit && ExplicitHits.Num() == 0;
}
/** @end */

/**
 * @begin overlap-multi-by-profile
 * @summary owned by the query.
 */
bool ObserveOverlapMultiByProfileNominal(const FVector& Start, const FVector& End, bool bExpectHit, TArray<FOverlapResult>& OutHits)
{
	FCollisionShape Sphere = FCollisionShape::MakeSphere(16.0);
	FName ProfileName = FName("BlockAll");
	int32 Before = OutHits.Num();
	bool bDefaulted = GetCurrentWorld().OverlapMultiByProfile(OutHits, Start, FQuat::Identity, ProfileName, Sphere);
	TArray<FOverlapResult> ExplicitHits;
	bool bExplicit = GetCurrentWorld().OverlapMultiByProfile(
		ExplicitHits,
		Start,
		FQuat::Identity,
		ProfileName,
		Sphere,
		FCollisionQueryParams::DefaultQueryParam);
	if (bExpectHit)
	{
		return bDefaulted && OutHits.Num() > Before && bExplicit && ExplicitHits.Num() > 0;
	}
	return !bDefaulted && OutHits.Num() == Before && !bExplicit && ExplicitHits.Num() == 0;
}
/** @end */

/**
 * @begin component-sweep-multi
 * @summary owned by the query.
 * @topic Deferred
 */
bool ObserveComponentSweepMultiNominal(UPrimitiveComponent PrimComp, const FVector& Start, const FVector& End, bool bExpectHit, TArray<FHitResult>& OutHits)
{
	if (PrimComp == nullptr)
	{
		throw("TS_WorldCollision_NamespaceAndGlobalFunctions_03 setup: required PrimComp is null");
	}
	int32 Before = OutHits.Num();
	bool bSwept = GetCurrentWorld().ComponentSweepMulti(
		OutHits,
		PrimComp,
		Start,
		End,
		FQuat::Identity,
		FComponentQueryParams::DefaultComponentQueryParams);
	if (bExpectHit)
	{
		return bSwept && OutHits.Num() > Before;
	}
	return !bSwept && OutHits.Num() == Before;
}
/** @end */

/**
 * @begin WorldCollision-NamespaceAndGlobalFunctions_04-component-sweep-multi
 * @summary FixtureIsolated.
 * @topic Deferred
 */
bool ObserveComponentSweepMultiNominal(UPrimitiveComponent PrimComp, const FVector& Start, const FVector& End, bool bExpectHit, TArray<FHitResult>& OutHits)
{
	if (PrimComp == nullptr)
	{
		throw("TS_WorldCollision_NamespaceAndGlobalFunctions_04 setup: required PrimComp is null");
	}
	int32 Before = OutHits.Num();
	bool bSwept = GetCurrentWorld().ComponentSweepMulti(
		OutHits,
		PrimComp,
		Start,
		End,
		FRotator::ZeroRotator,
		FComponentQueryParams::DefaultComponentQueryParams);
	if (bExpectHit)
	{
		return bSwept && OutHits.Num() > Before;
	}
	return !bSwept && OutHits.Num() == Before;
}
/** @end */

/**
 * @begin component-sweep-multi-by-channel
 * @summary FixtureIsolated.
 * @topic Deferred
 */
bool ObserveComponentSweepMultiByChannelNominal(UPrimitiveComponent PrimComp, const FVector& Start, const FVector& End, bool bExpectHit, TArray<FHitResult>& OutHits)
{
	if (PrimComp == nullptr)
	{
		throw("TS_WorldCollision_NamespaceAndGlobalFunctions_04 setup: required PrimComp is null");
	}
	int32 Before = OutHits.Num();
	bool bQuat = GetCurrentWorld().ComponentSweepMultiByChannel(
		OutHits,
		PrimComp,
		Start,
		End,
		FQuat::Identity,
		ECollisionChannel::WorldStatic,
		FComponentQueryParams::DefaultComponentQueryParams);
	TArray<FHitResult> RotatorHits;
	bool bRotator = GetCurrentWorld().ComponentSweepMultiByChannel(
		RotatorHits,
		PrimComp,
		Start,
		End,
		FRotator::ZeroRotator,
		ECollisionChannel::Visibility,
		FComponentQueryParams::DefaultComponentQueryParams);
	if (bExpectHit)
	{
		return bQuat && OutHits.Num() > Before && bRotator && RotatorHits.Num() > 0;
	}
	return !bQuat && OutHits.Num() == Before && !bRotator && RotatorHits.Num() == 0;
}
/** @end */

/**
 * @begin component-overlap-multi
 * @summary FixtureIsolated.
 * @topic Deferred
 */
bool ObserveComponentOverlapMultiNominal(UPrimitiveComponent PrimComp, const FVector& Start, const FVector& End, bool bExpectHit, TArray<FOverlapResult>& OutHits)
{
	if (PrimComp == nullptr)
	{
		throw("TS_WorldCollision_NamespaceAndGlobalFunctions_04 setup: required PrimComp is null");
	}
	int32 Before = OutHits.Num();
	bool bQuatDefaulted = GetCurrentWorld().ComponentOverlapMulti(OutHits, PrimComp, Start, FQuat::Identity);
	TArray<FOverlapResult> QuatExplicit;
	bool bQuatExplicit = GetCurrentWorld().ComponentOverlapMulti(
		QuatExplicit,
		PrimComp,
		Start,
		FQuat::Identity,
		FComponentQueryParams::DefaultComponentQueryParams,
		FCollisionObjectQueryParams::DefaultObjectQueryParam);
	TArray<FOverlapResult> RotatorHits;
	bool bRotatorDefaulted = GetCurrentWorld().ComponentOverlapMulti(RotatorHits, PrimComp, Start, FRotator::ZeroRotator);
	TArray<FOverlapResult> RotatorExplicit;
	bool bRotatorExplicit = GetCurrentWorld().ComponentOverlapMulti(
		RotatorExplicit,
		PrimComp,
		Start,
		FRotator::ZeroRotator,
		FComponentQueryParams::DefaultComponentQueryParams,
		FCollisionObjectQueryParams::DefaultObjectQueryParam);
	if (bExpectHit)
	{
		return bQuatDefaulted && OutHits.Num() > Before && bQuatExplicit && QuatExplicit.Num() > 0 && bRotatorDefaulted && RotatorHits.Num() > 0 && bRotatorExplicit && RotatorExplicit.Num() > 0;
	}
	return !bQuatDefaulted && OutHits.Num() == Before && !bQuatExplicit && QuatExplicit.Num() == 0 && !bRotatorDefaulted && RotatorHits.Num() == 0 && !bRotatorExplicit && RotatorExplicit.Num() == 0;
}
/** @end */

/**
 * @begin component-overlap-multi-by-channel
 * @summary FixtureIsolated.
 * @topic Deferred
 */
bool ObserveComponentOverlapMultiByChannelNominal(UPrimitiveComponent PrimComp, const FVector& Start, const FVector& End, bool bExpectHit, TArray<FOverlapResult>& OutHits)
{
	if (PrimComp == nullptr)
	{
		throw("TS_WorldCollision_NamespaceAndGlobalFunctions_04 setup: required PrimComp is null");
	}
	int32 Before = OutHits.Num();
	bool bQuatDefaulted = GetCurrentWorld().ComponentOverlapMultiByChannel(
		OutHits,
		PrimComp,
		Start,
		FQuat::Identity,
		ECollisionChannel::WorldStatic);
	TArray<FOverlapResult> QuatExplicit;
	bool bQuatExplicit = GetCurrentWorld().ComponentOverlapMultiByChannel(
		QuatExplicit,
		PrimComp,
		Start,
		FQuat::Identity,
		ECollisionChannel::WorldStatic,
		FComponentQueryParams::DefaultComponentQueryParams,
		FCollisionObjectQueryParams::DefaultObjectQueryParam);
	TArray<FOverlapResult> RotatorHits;
	bool bRotatorDefaulted = GetCurrentWorld().ComponentOverlapMultiByChannel(
		RotatorHits,
		PrimComp,
		Start,
		FRotator::ZeroRotator,
		ECollisionChannel::Visibility);
	TArray<FOverlapResult> RotatorExplicit;
	bool bRotatorExplicit = GetCurrentWorld().ComponentOverlapMultiByChannel(
		RotatorExplicit,
		PrimComp,
		Start,
		FRotator::ZeroRotator,
		ECollisionChannel::Visibility,
		FComponentQueryParams::DefaultComponentQueryParams,
		FCollisionObjectQueryParams::DefaultObjectQueryParam);
	if (bExpectHit)
	{
		return bQuatDefaulted && OutHits.Num() > Before && bQuatExplicit && QuatExplicit.Num() > 0 && bRotatorDefaulted && RotatorHits.Num() > 0 && bRotatorExplicit && RotatorExplicit.Num() > 0;
	}
	return !bQuatDefaulted && OutHits.Num() == Before && !bQuatExplicit && QuatExplicit.Num() == 0 && !bRotatorDefaulted && RotatorHits.Num() == 0 && !bRotatorExplicit && RotatorExplicit.Num() == 0;
}
/** @end */

/**
 * @begin is-valid
 * @summary frame-scoped.
 */
bool ObserveIsValidNominal()
{
	FTraceHandle Invalid;
	uint64 PackedValue = 1;
	FTraceHandle Packed(PackedValue);
	return !Invalid.IsValid() && Packed.IsValid();
}
/** @end */

/**
 * @begin query-trace-data
 * @summary frame-scoped.
 * @topic Deferred
 */
bool ObserveQueryTraceDataNominal(const FVector& Start, const FVector& End, bool bExpectHit, FTraceDatum& OutData)
{
	FTraceHandle Invalid;
	int32 HitsBefore = OutData.OutHits.Num();
	bool bInvalidReady = GetCurrentWorld().QueryTraceData(Invalid, OutData);
	int32 HitsAfterInvalid = OutData.OutHits.Num();
	FTraceHandle Queued = GetCurrentWorld().AsyncLineTraceByChannel(EAsyncTraceType::Single, Start, End, ECollisionChannel::WorldStatic);
	bool bQueuedReady = GetCurrentWorld().QueryTraceData(Queued, OutData);
	if (bExpectHit)
	{
		return !bInvalidReady && HitsAfterInvalid == HitsBefore && Queued.IsValid() && OutData.OutHits.Num() >= HitsAfterInvalid;
	}
	return !bInvalidReady && HitsAfterInvalid == HitsBefore && !Queued.IsValid() && !bQueuedReady;
}
/** @end */

/**
 * @begin query-overlap-data
 * @summary frame-scoped.
 * @topic Deferred
 */
bool ObserveQueryOverlapDataNominal(const FVector& Start, const FVector& End, bool bExpectHit, FOverlapDatum& OutData)
{
	FTraceHandle Invalid;
	int32 OverlapsBefore = OutData.OutOverlaps.Num();
	bool bInvalidReady = GetCurrentWorld().QueryOverlapData(Invalid, OutData);
	int32 OverlapsAfterInvalid = OutData.OutOverlaps.Num();
	FCollisionShape Sphere = FCollisionShape::MakeSphere(16.0);
	FTraceHandle Queued = GetCurrentWorld().AsyncOverlapByChannel(Start, FQuat::Identity, ECollisionChannel::WorldStatic, Sphere);
	bool bQueuedReady = GetCurrentWorld().QueryOverlapData(Queued, OutData);
	if (bExpectHit)
	{
		return !bInvalidReady && OverlapsAfterInvalid == OverlapsBefore && Queued.IsValid() && OutData.OutOverlaps.Num() >= OverlapsAfterInvalid;
	}
	return !bInvalidReady && OverlapsAfterInvalid == OverlapsBefore && !Queued.IsValid() && !bQueuedReady;
}
/** @end */

/**
 * @begin is-trace-handle-valid
 * @summary frame-scoped.
 * @topic Deferred
 */
bool ObserveIsTraceHandleValidNominal(const FVector& Start, const FVector& End, bool bExpectHit)
{
	FTraceHandle Invalid;
	bool bInvalidTrace = GetCurrentWorld().IsTraceHandleValid(Invalid, false);
	bool bInvalidOverlap = GetCurrentWorld().IsTraceHandleValid(Invalid, true);
	FTraceHandle Line = GetCurrentWorld().AsyncLineTraceByChannel(EAsyncTraceType::Test, Start, End, ECollisionChannel::WorldStatic);
	bool bLineAsTrace = GetCurrentWorld().IsTraceHandleValid(Line, false);
	bool bLineAsOverlap = GetCurrentWorld().IsTraceHandleValid(Line, true);
	if (bExpectHit)
	{
		return !bInvalidTrace && !bInvalidOverlap && bLineAsTrace && !bLineAsOverlap;
	}
	return !bInvalidTrace && !bInvalidOverlap && !bLineAsTrace && !bLineAsOverlap;
}
/** @end */
