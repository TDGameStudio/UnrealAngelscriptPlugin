#pragma once

#include "CoreMinimal.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Engine/OverlapResult.h"
#include "FunctionLibraries/WorldCollisionStatics.h"
#include "Helper_CppType.h"
#include "WorldCollision.h"

class UPrimitiveComponent;
class UWorld;

struct FTraceHandleType : TAngelscriptCppType<FTraceHandle>
{
	FString GetAngelscriptTypeName() const override;
	bool GetCppForm(const FAngelscriptTypeUsage& Usage, FCppForm& OutCppForm) const override;
	bool NeverRequiresGC(const FAngelscriptTypeUsage& Usage) const override;
};

struct FTraceDatumType : TAngelscriptCppType<FTraceDatum>
{
	FString GetAngelscriptTypeName() const override;
	bool GetCppForm(const FAngelscriptTypeUsage& Usage, FCppForm& OutCppForm) const override;
	bool NeverRequiresGC(const FAngelscriptTypeUsage& Usage) const override;
};

struct FOverlapDatumType : TAngelscriptCppType<FOverlapDatum>
{
	FString GetAngelscriptTypeName() const override;
	bool GetCppForm(const FAngelscriptTypeUsage& Usage, FCppForm& OutCppForm) const override;
	bool NeverRequiresGC(const FAngelscriptTypeUsage& Usage) const override;
};

struct FAngelscriptWorldCollisionBinds
{
	static void ConstructTraceHandle(FTraceHandle* Address);
	static void ConstructTraceHandleFromValue(FTraceHandle* Address, uint64 InHandle);
	static void ConstructTraceDatum(FTraceDatum* Address);
	static void ConstructOverlapDatum(FOverlapDatum* Address);

	static bool LineTraceTestByChannel(UWorld* This, const FVector& Start, const FVector& End, ECollisionChannel TraceChannel, const FCollisionQueryParams& Params, const FCollisionResponseParams& ResponseParam);
	static bool LineTraceTestByObjectType(UWorld* This, const FVector& Start, const FVector& End, const FCollisionObjectQueryParams& ObjectQueryParams, const FCollisionQueryParams& Params);
	static bool LineTraceTestByProfile(UWorld* This, const FVector& Start, const FVector& End, FName ProfileName, const FCollisionQueryParams& Params);
	static bool LineTraceSingleByChannel(UWorld* This, FHitResult& OutHit, const FVector& Start, const FVector& End, ECollisionChannel TraceChannel, const FCollisionQueryParams& Params, const FCollisionResponseParams& ResponseParam);
	static bool LineTraceSingleByObjectType(UWorld* This, FHitResult& OutHit, const FVector& Start, const FVector& End, const FCollisionObjectQueryParams& ObjectQueryParams, const FCollisionQueryParams& Params);
	static bool LineTraceSingleByProfile(UWorld* This, FHitResult& OutHit, const FVector& Start, const FVector& End, FName ProfileName, const FCollisionQueryParams& Params);
	static bool LineTraceMultiByChannel(UWorld* This, TArray<FHitResult>& OutHits, const FVector& Start, const FVector& End, ECollisionChannel TraceChannel, const FCollisionQueryParams& Params, const FCollisionResponseParams& ResponseParam);
	static bool LineTraceMultiByObjectType(UWorld* This, TArray<FHitResult>& OutHits, const FVector& Start, const FVector& End, const FCollisionObjectQueryParams& ObjectQueryParams, const FCollisionQueryParams& Params);
	static bool LineTraceMultiByProfile(UWorld* This, TArray<FHitResult>& OutHits, const FVector& Start, const FVector& End, FName ProfileName, const FCollisionQueryParams& Params);

	static bool SweepTestByChannel(UWorld* This, const FVector& Start, const FVector& End, const FQuat& Rot, ECollisionChannel TraceChannel, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params, const FCollisionResponseParams& ResponseParam);
	static bool SweepTestByObjectType(UWorld* This, const FVector& Start, const FVector& End, const FQuat& Rot, const FCollisionObjectQueryParams& ObjectQueryParams, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params);
	static bool SweepTestByProfile(UWorld* This, const FVector& Start, const FVector& End, const FQuat& Rot, FName ProfileName, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params);
	static bool SweepSingleByChannel(UWorld* This, FHitResult& OutHit, const FVector& Start, const FVector& End, const FQuat& Rot, ECollisionChannel TraceChannel, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params, const FCollisionResponseParams& ResponseParam);
	static bool SweepSingleByObjectType(UWorld* This, FHitResult& OutHit, const FVector& Start, const FVector& End, const FQuat& Rot, const FCollisionObjectQueryParams& ObjectQueryParams, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params);
	static bool SweepSingleByProfile(UWorld* This, FHitResult& OutHit, const FVector& Start, const FVector& End, const FQuat& Rot, FName ProfileName, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params);
	static bool SweepMultiByChannel(UWorld* This, TArray<FHitResult>& OutHits, const FVector& Start, const FVector& End, const FQuat& Rot, ECollisionChannel TraceChannel, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params, const FCollisionResponseParams& ResponseParam);
	static bool SweepMultiByObjectType(UWorld* This, TArray<FHitResult>& OutHits, const FVector& Start, const FVector& End, const FQuat& Rot, const FCollisionObjectQueryParams& ObjectQueryParams, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params);
	static bool SweepMultiByProfile(UWorld* This, TArray<FHitResult>& OutHits, const FVector& Start, const FVector& End, const FQuat& Rot, FName ProfileName, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params);

	static bool OverlapBlockingTestByChannel(UWorld* This, const FVector& Pos, const FQuat& Rot, ECollisionChannel TraceChannel, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params, const FCollisionResponseParams& ResponseParam);
	static bool OverlapAnyTestByChannel(UWorld* This, const FVector& Pos, const FQuat& Rot, ECollisionChannel TraceChannel, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params, const FCollisionResponseParams& ResponseParam);
	static bool OverlapAnyTestByObjectType(UWorld* This, const FVector& Pos, const FQuat& Rot, const FCollisionObjectQueryParams& ObjectQueryParams, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params);
	static bool OverlapBlockingTestByProfile(UWorld* This, const FVector& Pos, const FQuat& Rot, FName ProfileName, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params);
	static bool OverlapAnyTestByProfile(UWorld* This, const FVector& Pos, const FQuat& Rot, FName ProfileName, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params);
	static bool OverlapMultiByChannel(UWorld* This, TArray<FOverlapResult>& OutOverlaps, const FVector& Pos, const FQuat& Rot, ECollisionChannel TraceChannel, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params, const FCollisionResponseParams& ResponseParam);
	static bool OverlapMultiByObjectType(UWorld* This, TArray<FOverlapResult>& OutOverlaps, const FVector& Pos, const FQuat& Rot, const FCollisionObjectQueryParams& ObjectQueryParams, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params);
	static bool OverlapMultiByProfile(UWorld* This, TArray<FOverlapResult>& OutOverlaps, const FVector& Pos, const FQuat& Rot, FName ProfileName, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params);

	static bool ComponentSweepMultiQuat(UWorld* This, TArray<FHitResult>& OutHits, UPrimitiveComponent* PrimComp, const FVector& Start, const FVector& End, const FQuat& Rot, const FComponentQueryParams& Params);
	static bool ComponentSweepMultiRotator(UWorld* This, TArray<FHitResult>& OutHits, UPrimitiveComponent* PrimComp, const FVector& Start, const FVector& End, const FRotator& Rot, const FComponentQueryParams& Params);
	static bool ComponentSweepMultiByChannelQuat(UWorld* This, TArray<FHitResult>& OutHits, UPrimitiveComponent* PrimComp, const FVector& Start, const FVector& End, const FQuat& Rot, ECollisionChannel TraceChannel, const FComponentQueryParams& Params);
	static bool ComponentSweepMultiByChannelRotator(UWorld* This, TArray<FHitResult>& OutHits, UPrimitiveComponent* PrimComp, const FVector& Start, const FVector& End, const FRotator& Rot, ECollisionChannel TraceChannel, const FComponentQueryParams& Params);
	static bool ComponentOverlapMultiQuat(UWorld* This, TArray<FOverlapResult>& OutOverlaps, const UPrimitiveComponent* PrimComp, const FVector& Pos, const FQuat& Rot, const FComponentQueryParams& Params, const FCollisionObjectQueryParams& ObjectQueryParams);
	static bool ComponentOverlapMultiRotator(UWorld* This, TArray<FOverlapResult>& OutOverlaps, const UPrimitiveComponent* PrimComp, const FVector& Pos, const FRotator& Rot, const FComponentQueryParams& Params, const FCollisionObjectQueryParams& ObjectQueryParams);
	static bool ComponentOverlapMultiByChannelQuat(UWorld* This, TArray<FOverlapResult>& OutOverlaps, const UPrimitiveComponent* PrimComp, const FVector& Pos, const FQuat& Rot, ECollisionChannel TraceChannel, const FComponentQueryParams& Params, const FCollisionObjectQueryParams& ObjectQueryParams);
	static bool ComponentOverlapMultiByChannelRotator(UWorld* This, TArray<FOverlapResult>& OutOverlaps, const UPrimitiveComponent* PrimComp, const FVector& Pos, const FRotator& Rot, ECollisionChannel TraceChannel, const FComponentQueryParams& Params, const FCollisionObjectQueryParams& ObjectQueryParams);

	static FTraceHandle AsyncLineTraceByChannel(UWorld* This, EAsyncTraceType InTraceType, const FVector& Start, const FVector& End, ECollisionChannel TraceChannel, const FCollisionQueryParams& Params, const FCollisionResponseParams& ResponseParam, const FScriptTraceDelegate& InDelegate, uint32 UserData);
	static FTraceHandle AsyncLineTraceByObjectType(UWorld* This, EAsyncTraceType InTraceType, const FVector& Start, const FVector& End, const FCollisionObjectQueryParams& ObjectQueryParams, const FCollisionQueryParams& Params, const FScriptTraceDelegate& InDelegate, uint32 UserData);
	static FTraceHandle AsyncLineTraceByProfile(UWorld* This, EAsyncTraceType InTraceType, const FVector& Start, const FVector& End, FName ProfileName, const FCollisionQueryParams& Params, const FScriptTraceDelegate& InDelegate, uint32 UserData);
	static FTraceHandle AsyncSweepByChannel(UWorld* This, EAsyncTraceType InTraceType, const FVector& Start, const FVector& End, const FQuat& Rot, ECollisionChannel TraceChannel, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params, const FCollisionResponseParams& ResponseParam, const FScriptTraceDelegate& InDelegate, uint32 UserData);
	static FTraceHandle AsyncSweepByObjectType(UWorld* This, EAsyncTraceType InTraceType, const FVector& Start, const FVector& End, const FQuat& Rot, const FCollisionObjectQueryParams& ObjectQueryParams, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params, const FScriptTraceDelegate& InDelegate, uint32 UserData);
	static FTraceHandle AsyncSweepByProfile(UWorld* This, EAsyncTraceType InTraceType, const FVector& Start, const FVector& End, const FQuat& Rot, FName ProfileName, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params, const FScriptTraceDelegate& InDelegate, uint32 UserData);
	static FTraceHandle AsyncOverlapByChannel(UWorld* This, const FVector& Pos, const FQuat& Rot, ECollisionChannel TraceChannel, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params, const FCollisionResponseParams& ResponseParam, const FScriptOverlapDelegate& InDelegate, uint32 UserData);
	static FTraceHandle AsyncOverlapByObjectType(UWorld* This, const FVector& Pos, const FQuat& Rot, const FCollisionObjectQueryParams& ObjectQueryParams, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params, const FScriptOverlapDelegate& InDelegate, uint32 UserData);
	static FTraceHandle AsyncOverlapByProfile(UWorld* This, const FVector& Pos, const FQuat& Rot, FName ProfileName, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params, const FScriptOverlapDelegate& InDelegate, uint32 UserData);
	static FTraceHandle AsyncOverlapByProfileDefault(UWorld* This, const FVector& Pos, const FQuat& Rot, FName ProfileName, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params);
	static bool QueryTraceData(UWorld* This, const FTraceHandle& Handle, FTraceDatum& OutData);
	static bool QueryOverlapData(UWorld* This, const FTraceHandle& Handle, FOverlapDatum& OutData);
	static bool IsTraceHandleValid(UWorld* This, const FTraceHandle& Handle, bool bOverlapTrace);
};
