#include "Bind_WorldCollision.h"

#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"

namespace
{
	FTraceDelegate MakeTraceDelegate(const FScriptTraceDelegate& ScriptDelegate)
	{
		if (!ScriptDelegate.IsBound())
		{
			return FTraceDelegate();
		}

		return FTraceDelegate::CreateWeakLambda(
			const_cast<UObject*>(ScriptDelegate.GetUObject()),
			[ScriptDelegate](const FTraceHandle& TraceHandle, FTraceDatum& TraceDatum)
			{
				ScriptDelegate.ExecuteIfBound(TraceHandle._Handle, TraceDatum.OutHits, TraceDatum.UserData);
			});
	}

	FOverlapDelegate MakeOverlapDelegate(const FScriptOverlapDelegate& ScriptDelegate)
	{
		if (!ScriptDelegate.IsBound())
		{
			return FOverlapDelegate();
		}

		return FOverlapDelegate::CreateWeakLambda(
			const_cast<UObject*>(ScriptDelegate.GetUObject()),
			[ScriptDelegate](const FTraceHandle& TraceHandle, FOverlapDatum& OverlapDatum)
			{
				ScriptDelegate.ExecuteIfBound(TraceHandle._Handle, OverlapDatum.OutOverlaps, OverlapDatum.UserData);
			});
	}
}

void FAngelscriptWorldCollisionBinds::ConstructTraceHandle(FTraceHandle* Address)
{
	new (Address) FTraceHandle();
}

void FAngelscriptWorldCollisionBinds::ConstructTraceHandleFromValue(FTraceHandle* Address, uint64 InHandle)
{
	FTraceHandle* TraceHandle = new (Address) FTraceHandle();
	TraceHandle->_Handle = InHandle;
}

void FAngelscriptWorldCollisionBinds::ConstructTraceDatum(FTraceDatum* Address)
{
	new (Address) FTraceDatum();
}

void FAngelscriptWorldCollisionBinds::ConstructOverlapDatum(FOverlapDatum* Address)
{
	new (Address) FOverlapDatum();
}

bool FAngelscriptWorldCollisionBinds::LineTraceTestByChannel(UWorld* This, const FVector& Start, const FVector& End, ECollisionChannel TraceChannel, const FCollisionQueryParams& Params, const FCollisionResponseParams& ResponseParam)
{
	return This->LineTraceTestByChannel(Start, End, TraceChannel, Params, ResponseParam);
}

bool FAngelscriptWorldCollisionBinds::LineTraceTestByObjectType(UWorld* This, const FVector& Start, const FVector& End, const FCollisionObjectQueryParams& ObjectQueryParams, const FCollisionQueryParams& Params)
{
	return This->LineTraceTestByObjectType(Start, End, ObjectQueryParams, Params);
}

bool FAngelscriptWorldCollisionBinds::LineTraceTestByProfile(UWorld* This, const FVector& Start, const FVector& End, FName ProfileName, const FCollisionQueryParams& Params)
{
	return This->LineTraceTestByProfile(Start, End, ProfileName, Params);
}

bool FAngelscriptWorldCollisionBinds::LineTraceSingleByChannel(UWorld* This, FHitResult& OutHit, const FVector& Start, const FVector& End, ECollisionChannel TraceChannel, const FCollisionQueryParams& Params, const FCollisionResponseParams& ResponseParam)
{
	return This->LineTraceSingleByChannel(OutHit, Start, End, TraceChannel, Params, ResponseParam);
}

bool FAngelscriptWorldCollisionBinds::LineTraceSingleByObjectType(UWorld* This, FHitResult& OutHit, const FVector& Start, const FVector& End, const FCollisionObjectQueryParams& ObjectQueryParams, const FCollisionQueryParams& Params)
{
	return This->LineTraceSingleByObjectType(OutHit, Start, End, ObjectQueryParams, Params);
}

bool FAngelscriptWorldCollisionBinds::LineTraceSingleByProfile(UWorld* This, FHitResult& OutHit, const FVector& Start, const FVector& End, FName ProfileName, const FCollisionQueryParams& Params)
{
	return This->LineTraceSingleByProfile(OutHit, Start, End, ProfileName, Params);
}

bool FAngelscriptWorldCollisionBinds::LineTraceMultiByChannel(UWorld* This, TArray<FHitResult>& OutHits, const FVector& Start, const FVector& End, ECollisionChannel TraceChannel, const FCollisionQueryParams& Params, const FCollisionResponseParams& ResponseParam)
{
	return This->LineTraceMultiByChannel(OutHits, Start, End, TraceChannel, Params, ResponseParam);
}

bool FAngelscriptWorldCollisionBinds::LineTraceMultiByObjectType(UWorld* This, TArray<FHitResult>& OutHits, const FVector& Start, const FVector& End, const FCollisionObjectQueryParams& ObjectQueryParams, const FCollisionQueryParams& Params)
{
	return This->LineTraceMultiByObjectType(OutHits, Start, End, ObjectQueryParams, Params);
}

bool FAngelscriptWorldCollisionBinds::LineTraceMultiByProfile(UWorld* This, TArray<FHitResult>& OutHits, const FVector& Start, const FVector& End, FName ProfileName, const FCollisionQueryParams& Params)
{
	return This->LineTraceMultiByProfile(OutHits, Start, End, ProfileName, Params);
}

bool FAngelscriptWorldCollisionBinds::SweepTestByChannel(UWorld* This, const FVector& Start, const FVector& End, const FQuat& Rot, ECollisionChannel TraceChannel, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params, const FCollisionResponseParams& ResponseParam)
{
	return This->SweepTestByChannel(Start, End, Rot, TraceChannel, CollisionShape, Params, ResponseParam);
}

bool FAngelscriptWorldCollisionBinds::SweepTestByObjectType(UWorld* This, const FVector& Start, const FVector& End, const FQuat& Rot, const FCollisionObjectQueryParams& ObjectQueryParams, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params)
{
	return This->SweepTestByObjectType(Start, End, Rot, ObjectQueryParams, CollisionShape, Params);
}

bool FAngelscriptWorldCollisionBinds::SweepTestByProfile(UWorld* This, const FVector& Start, const FVector& End, const FQuat& Rot, FName ProfileName, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params)
{
	return This->SweepTestByProfile(Start, End, Rot, ProfileName, CollisionShape, Params);
}

bool FAngelscriptWorldCollisionBinds::SweepSingleByChannel(UWorld* This, FHitResult& OutHit, const FVector& Start, const FVector& End, const FQuat& Rot, ECollisionChannel TraceChannel, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params, const FCollisionResponseParams& ResponseParam)
{
	return This->SweepSingleByChannel(OutHit, Start, End, Rot, TraceChannel, CollisionShape, Params, ResponseParam);
}

bool FAngelscriptWorldCollisionBinds::SweepSingleByObjectType(UWorld* This, FHitResult& OutHit, const FVector& Start, const FVector& End, const FQuat& Rot, const FCollisionObjectQueryParams& ObjectQueryParams, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params)
{
	return This->SweepSingleByObjectType(OutHit, Start, End, Rot, ObjectQueryParams, CollisionShape, Params);
}

bool FAngelscriptWorldCollisionBinds::SweepSingleByProfile(UWorld* This, FHitResult& OutHit, const FVector& Start, const FVector& End, const FQuat& Rot, FName ProfileName, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params)
{
	return This->SweepSingleByProfile(OutHit, Start, End, Rot, ProfileName, CollisionShape, Params);
}

bool FAngelscriptWorldCollisionBinds::SweepMultiByChannel(UWorld* This, TArray<FHitResult>& OutHits, const FVector& Start, const FVector& End, const FQuat& Rot, ECollisionChannel TraceChannel, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params, const FCollisionResponseParams& ResponseParam)
{
	return This->SweepMultiByChannel(OutHits, Start, End, Rot, TraceChannel, CollisionShape, Params, ResponseParam);
}

bool FAngelscriptWorldCollisionBinds::SweepMultiByObjectType(UWorld* This, TArray<FHitResult>& OutHits, const FVector& Start, const FVector& End, const FQuat& Rot, const FCollisionObjectQueryParams& ObjectQueryParams, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params)
{
	return This->SweepMultiByObjectType(OutHits, Start, End, Rot, ObjectQueryParams, CollisionShape, Params);
}

bool FAngelscriptWorldCollisionBinds::SweepMultiByProfile(UWorld* This, TArray<FHitResult>& OutHits, const FVector& Start, const FVector& End, const FQuat& Rot, FName ProfileName, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params)
{
	return This->SweepMultiByProfile(OutHits, Start, End, Rot, ProfileName, CollisionShape, Params);
}

bool FAngelscriptWorldCollisionBinds::OverlapBlockingTestByChannel(UWorld* This, const FVector& Pos, const FQuat& Rot, ECollisionChannel TraceChannel, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params, const FCollisionResponseParams& ResponseParam)
{
	return This->OverlapBlockingTestByChannel(Pos, Rot, TraceChannel, CollisionShape, Params, ResponseParam);
}

bool FAngelscriptWorldCollisionBinds::OverlapAnyTestByChannel(UWorld* This, const FVector& Pos, const FQuat& Rot, ECollisionChannel TraceChannel, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params, const FCollisionResponseParams& ResponseParam)
{
	return This->OverlapAnyTestByChannel(Pos, Rot, TraceChannel, CollisionShape, Params, ResponseParam);
}

bool FAngelscriptWorldCollisionBinds::OverlapAnyTestByObjectType(UWorld* This, const FVector& Pos, const FQuat& Rot, const FCollisionObjectQueryParams& ObjectQueryParams, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params)
{
	return This->OverlapAnyTestByObjectType(Pos, Rot, ObjectQueryParams, CollisionShape, Params);
}

bool FAngelscriptWorldCollisionBinds::OverlapBlockingTestByProfile(UWorld* This, const FVector& Pos, const FQuat& Rot, FName ProfileName, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params)
{
	return This->OverlapBlockingTestByProfile(Pos, Rot, ProfileName, CollisionShape, Params);
}

bool FAngelscriptWorldCollisionBinds::OverlapAnyTestByProfile(UWorld* This, const FVector& Pos, const FQuat& Rot, FName ProfileName, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params)
{
	return This->OverlapAnyTestByProfile(Pos, Rot, ProfileName, CollisionShape, Params);
}

bool FAngelscriptWorldCollisionBinds::OverlapMultiByChannel(UWorld* This, TArray<FOverlapResult>& OutOverlaps, const FVector& Pos, const FQuat& Rot, ECollisionChannel TraceChannel, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params, const FCollisionResponseParams& ResponseParam)
{
	return This->OverlapMultiByChannel(OutOverlaps, Pos, Rot, TraceChannel, CollisionShape, Params, ResponseParam);
}

bool FAngelscriptWorldCollisionBinds::OverlapMultiByObjectType(UWorld* This, TArray<FOverlapResult>& OutOverlaps, const FVector& Pos, const FQuat& Rot, const FCollisionObjectQueryParams& ObjectQueryParams, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params)
{
	return This->OverlapMultiByObjectType(OutOverlaps, Pos, Rot, ObjectQueryParams, CollisionShape, Params);
}

bool FAngelscriptWorldCollisionBinds::OverlapMultiByProfile(UWorld* This, TArray<FOverlapResult>& OutOverlaps, const FVector& Pos, const FQuat& Rot, FName ProfileName, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params)
{
	return This->OverlapMultiByProfile(OutOverlaps, Pos, Rot, ProfileName, CollisionShape, Params);
}

bool FAngelscriptWorldCollisionBinds::ComponentSweepMultiQuat(UWorld* This, TArray<FHitResult>& OutHits, UPrimitiveComponent* PrimComp, const FVector& Start, const FVector& End, const FQuat& Rot, const FComponentQueryParams& Params)
{
	if (PrimComp == nullptr)
	{
		OutHits.Reset();
		return false;
	}

	return This->ComponentSweepMulti(OutHits, PrimComp, Start, End, Rot, Params);
}

bool FAngelscriptWorldCollisionBinds::ComponentSweepMultiRotator(UWorld* This, TArray<FHitResult>& OutHits, UPrimitiveComponent* PrimComp, const FVector& Start, const FVector& End, const FRotator& Rot, const FComponentQueryParams& Params)
{
	if (PrimComp == nullptr)
	{
		OutHits.Reset();
		return false;
	}

	return This->ComponentSweepMulti(OutHits, PrimComp, Start, End, Rot, Params);
}

bool FAngelscriptWorldCollisionBinds::ComponentSweepMultiByChannelQuat(UWorld* This, TArray<FHitResult>& OutHits, UPrimitiveComponent* PrimComp, const FVector& Start, const FVector& End, const FQuat& Rot, ECollisionChannel TraceChannel, const FComponentQueryParams& Params)
{
	return This->ComponentSweepMultiByChannel(OutHits, PrimComp, Start, End, Rot, TraceChannel, Params);
}

bool FAngelscriptWorldCollisionBinds::ComponentSweepMultiByChannelRotator(UWorld* This, TArray<FHitResult>& OutHits, UPrimitiveComponent* PrimComp, const FVector& Start, const FVector& End, const FRotator& Rot, ECollisionChannel TraceChannel, const FComponentQueryParams& Params)
{
	return This->ComponentSweepMultiByChannel(OutHits, PrimComp, Start, End, Rot, TraceChannel, Params);
}

bool FAngelscriptWorldCollisionBinds::ComponentOverlapMultiQuat(UWorld* This, TArray<FOverlapResult>& OutOverlaps, const UPrimitiveComponent* PrimComp, const FVector& Pos, const FQuat& Rot, const FComponentQueryParams& Params, const FCollisionObjectQueryParams& ObjectQueryParams)
{
	if (PrimComp == nullptr)
	{
		OutOverlaps.Reset();
		return false;
	}

	return This->ComponentOverlapMulti(OutOverlaps, PrimComp, Pos, Rot, Params, ObjectQueryParams);
}

bool FAngelscriptWorldCollisionBinds::ComponentOverlapMultiRotator(UWorld* This, TArray<FOverlapResult>& OutOverlaps, const UPrimitiveComponent* PrimComp, const FVector& Pos, const FRotator& Rot, const FComponentQueryParams& Params, const FCollisionObjectQueryParams& ObjectQueryParams)
{
	if (PrimComp == nullptr)
	{
		OutOverlaps.Reset();
		return false;
	}

	return This->ComponentOverlapMulti(OutOverlaps, PrimComp, Pos, Rot, Params, ObjectQueryParams);
}

bool FAngelscriptWorldCollisionBinds::ComponentOverlapMultiByChannelQuat(UWorld* This, TArray<FOverlapResult>& OutOverlaps, const UPrimitiveComponent* PrimComp, const FVector& Pos, const FQuat& Rot, ECollisionChannel TraceChannel, const FComponentQueryParams& Params, const FCollisionObjectQueryParams& ObjectQueryParams)
{
	return This->ComponentOverlapMultiByChannel(OutOverlaps, PrimComp, Pos, Rot, TraceChannel, Params, ObjectQueryParams);
}

bool FAngelscriptWorldCollisionBinds::ComponentOverlapMultiByChannelRotator(UWorld* This, TArray<FOverlapResult>& OutOverlaps, const UPrimitiveComponent* PrimComp, const FVector& Pos, const FRotator& Rot, ECollisionChannel TraceChannel, const FComponentQueryParams& Params, const FCollisionObjectQueryParams& ObjectQueryParams)
{
	return This->ComponentOverlapMultiByChannel(OutOverlaps, PrimComp, Pos, Rot, TraceChannel, Params, ObjectQueryParams);
}

FTraceHandle FAngelscriptWorldCollisionBinds::AsyncLineTraceByChannel(UWorld* This, EAsyncTraceType InTraceType, const FVector& Start, const FVector& End, ECollisionChannel TraceChannel, const FCollisionQueryParams& Params, const FCollisionResponseParams& ResponseParam, const FScriptTraceDelegate& InDelegate, uint32 UserData)
{
	FTraceDelegate TraceDelegate = MakeTraceDelegate(InDelegate);
	return This->AsyncLineTraceByChannel(InTraceType, Start, End, TraceChannel, Params, ResponseParam, TraceDelegate.IsBound() ? &TraceDelegate : nullptr, UserData);
}

FTraceHandle FAngelscriptWorldCollisionBinds::AsyncLineTraceByObjectType(UWorld* This, EAsyncTraceType InTraceType, const FVector& Start, const FVector& End, const FCollisionObjectQueryParams& ObjectQueryParams, const FCollisionQueryParams& Params, const FScriptTraceDelegate& InDelegate, uint32 UserData)
{
	FTraceDelegate TraceDelegate = MakeTraceDelegate(InDelegate);
	return This->AsyncLineTraceByObjectType(InTraceType, Start, End, ObjectQueryParams, Params, TraceDelegate.IsBound() ? &TraceDelegate : nullptr, UserData);
}

FTraceHandle FAngelscriptWorldCollisionBinds::AsyncLineTraceByProfile(UWorld* This, EAsyncTraceType InTraceType, const FVector& Start, const FVector& End, FName ProfileName, const FCollisionQueryParams& Params, const FScriptTraceDelegate& InDelegate, uint32 UserData)
{
	FTraceDelegate TraceDelegate = MakeTraceDelegate(InDelegate);
	return This->AsyncLineTraceByProfile(InTraceType, Start, End, ProfileName, Params, TraceDelegate.IsBound() ? &TraceDelegate : nullptr, UserData);
}

FTraceHandle FAngelscriptWorldCollisionBinds::AsyncSweepByChannel(UWorld* This, EAsyncTraceType InTraceType, const FVector& Start, const FVector& End, const FQuat& Rot, ECollisionChannel TraceChannel, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params, const FCollisionResponseParams& ResponseParam, const FScriptTraceDelegate& InDelegate, uint32 UserData)
{
	FTraceDelegate TraceDelegate = MakeTraceDelegate(InDelegate);
	return This->AsyncSweepByChannel(InTraceType, Start, End, Rot, TraceChannel, CollisionShape, Params, ResponseParam, TraceDelegate.IsBound() ? &TraceDelegate : nullptr, UserData);
}

FTraceHandle FAngelscriptWorldCollisionBinds::AsyncSweepByObjectType(UWorld* This, EAsyncTraceType InTraceType, const FVector& Start, const FVector& End, const FQuat& Rot, const FCollisionObjectQueryParams& ObjectQueryParams, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params, const FScriptTraceDelegate& InDelegate, uint32 UserData)
{
	FTraceDelegate TraceDelegate = MakeTraceDelegate(InDelegate);
	return This->AsyncSweepByObjectType(InTraceType, Start, End, Rot, ObjectQueryParams, CollisionShape, Params, TraceDelegate.IsBound() ? &TraceDelegate : nullptr, UserData);
}

FTraceHandle FAngelscriptWorldCollisionBinds::AsyncSweepByProfile(UWorld* This, EAsyncTraceType InTraceType, const FVector& Start, const FVector& End, const FQuat& Rot, FName ProfileName, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params, const FScriptTraceDelegate& InDelegate, uint32 UserData)
{
	FTraceDelegate TraceDelegate = MakeTraceDelegate(InDelegate);
	return This->AsyncSweepByProfile(InTraceType, Start, End, Rot, ProfileName, CollisionShape, Params, TraceDelegate.IsBound() ? &TraceDelegate : nullptr, UserData);
}

FTraceHandle FAngelscriptWorldCollisionBinds::AsyncOverlapByChannel(UWorld* This, const FVector& Pos, const FQuat& Rot, ECollisionChannel TraceChannel, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params, const FCollisionResponseParams& ResponseParam, const FScriptOverlapDelegate& InDelegate, uint32 UserData)
{
	FOverlapDelegate OverlapDelegate = MakeOverlapDelegate(InDelegate);
	return This->AsyncOverlapByChannel(Pos, Rot, TraceChannel, CollisionShape, Params, ResponseParam, OverlapDelegate.IsBound() ? &OverlapDelegate : nullptr, UserData);
}

FTraceHandle FAngelscriptWorldCollisionBinds::AsyncOverlapByObjectType(UWorld* This, const FVector& Pos, const FQuat& Rot, const FCollisionObjectQueryParams& ObjectQueryParams, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params, const FScriptOverlapDelegate& InDelegate, uint32 UserData)
{
	FOverlapDelegate OverlapDelegate = MakeOverlapDelegate(InDelegate);
	return This->AsyncOverlapByObjectType(Pos, Rot, ObjectQueryParams, CollisionShape, Params, OverlapDelegate.IsBound() ? &OverlapDelegate : nullptr, UserData);
}

FTraceHandle FAngelscriptWorldCollisionBinds::AsyncOverlapByProfile(UWorld* This, const FVector& Pos, const FQuat& Rot, FName ProfileName, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params, const FScriptOverlapDelegate& InDelegate, uint32 UserData)
{
	FOverlapDelegate OverlapDelegate = MakeOverlapDelegate(InDelegate);
	return This->AsyncOverlapByProfile(Pos, Rot, ProfileName, CollisionShape, Params, OverlapDelegate.IsBound() ? &OverlapDelegate : nullptr, UserData);
}

FTraceHandle FAngelscriptWorldCollisionBinds::AsyncOverlapByProfileDefault(UWorld* This, const FVector& Pos, const FQuat& Rot, FName ProfileName, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params)
{
	return AsyncOverlapByProfile(This, Pos, Rot, ProfileName, CollisionShape, Params, FScriptOverlapDelegate(), 0);
}

bool FAngelscriptWorldCollisionBinds::QueryTraceData(UWorld* This, const FTraceHandle& Handle, FTraceDatum& OutData)
{
	return This->QueryTraceData(Handle, OutData);
}

bool FAngelscriptWorldCollisionBinds::QueryOverlapData(UWorld* This, const FTraceHandle& Handle, FOverlapDatum& OutData)
{
	return This->QueryOverlapData(Handle, OutData);
}

bool FAngelscriptWorldCollisionBinds::IsTraceHandleValid(UWorld* This, const FTraceHandle& Handle, bool bOverlapTrace)
{
	return This->IsTraceHandleValid(Handle, bOverlapTrace);
}
