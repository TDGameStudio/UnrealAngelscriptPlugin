#include "Bind_WorldCollision.h"

#include "AngelscriptBinds.h"
#include "AngelscriptType.h"
#include "Binds/Bind_Delegates.h"
#include "WorldCollision.h"

/**
 * World collision query and asynchronous result binding surface.
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | AngelScript usage signature                                                                | Purpose / parameter notes                                                                                            |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | enum EAsyncTraceType;                                                                      | Declares the result mode requested for an asynchronous collision query.                                              |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | EAsyncTraceType::Test;                                                                     | Requests only whether the query produced a qualifying result.                                                        |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | EAsyncTraceType::Single;                                                                   | Requests one qualifying hit result.                                                                                  |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | EAsyncTraceType::Multi;                                                                    | Requests all qualifying hit results.                                                                                 |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | struct FTraceHandle;                                                                       | Declares the frame-scoped handle returned by asynchronous collision queries.                                         |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | FTraceHandle Handle();                                                                     | Constructs an invalid trace handle.                                                                                  |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | FTraceHandle Handle(uint64 InHandle);                                                      | Constructs a trace handle from its packed native value.                                                              |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | Handle == Other;                                                                           | Compares packed trace-handle identity.                                                                               |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | bool FTraceHandle.IsValid() const;                                                         | Returns whether the handle contains a non-zero trace identity.                                                       |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | uint64 FTraceHandle._Handle;                                                               | Exposes the packed native handle value.                                                                              |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | uint32 FTraceHandle._FrameNumber;                                                          | Exposes the frame number encoded in the handle.                                                                      |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | uint32 FTraceHandle._Index;                                                                | Exposes the per-frame query index encoded in the handle.                                                             |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | struct FTraceDatum;                                                                        | Declares completed asynchronous line/sweep query data.                                                               |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | FTraceDatum Data();                                                                        | Constructs empty trace result data.                                                                                  |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | FVector FTraceDatum.Start;                                                                 | Stores the world-space query start in Unreal units.                                                                  |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | FVector FTraceDatum.End;                                                                   | Stores the world-space query end in Unreal units.                                                                    |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | FQuat FTraceDatum.Rot;                                                                     | Stores the swept shape world-space orientation.                                                                      |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | TArray<FHitResult> FTraceDatum.OutHits;                                                    | Stores the completed hit results.                                                                                    |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | EAsyncTraceType FTraceDatum.TraceType;                                                     | Stores the requested asynchronous result mode.                                                                       |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | ECollisionChannel FTraceDatum.TraceChannel;                                                | Stores the collision trace channel.                                                                                  |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | uint32 FTraceDatum.UserData;                                                               | Stores caller-provided data copied through the async query.                                                          |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | struct FOverlapDatum;                                                                      | Declares completed asynchronous overlap query data.                                                                  |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | FOverlapDatum Data();                                                                      | Constructs empty overlap result data.                                                                                |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | FVector FOverlapDatum.Pos;                                                                 | Stores the world-space overlap position in Unreal units.                                                             |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | FQuat FOverlapDatum.Rot;                                                                   | Stores the overlap shape world-space orientation.                                                                    |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | TArray<FOverlapResult> FOverlapDatum.OutOverlaps;                                          | Stores the completed overlap results.                                                                                |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | ECollisionChannel FOverlapDatum.TraceChannel;                                              | Stores the collision trace channel.                                                                                  |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | uint32 FOverlapDatum.UserData;                                                             | Stores caller-provided data copied through the async query.                                                          |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | bool UWorld.LineTraceTestByChannel(const FVector& Start, const FVector& End,               | Tests whether the world-space line segment produces a qualifying collision.                                          |
 * |     ECollisionChannel TraceChannel, const FCollisionQueryParams& Params =                  | @param Start, End World-space endpoints in Unreal units.                                                             |
 * |     FCollisionQueryParams::DefaultQueryParam, const FCollisionResponseParams&              | @param TraceChannel Channel used for response filtering.                                                             |
 * |     ResponseParam = FCollisionResponseParams::DefaultResponseParam);                       | @param Params Controls complexity, ignored objects, result fields, and filtering.                                    |
 * |                                                                                            | @param ResponseParam Supplies per-channel collision responses.                                                       |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | bool UWorld.LineTraceTestByObjectType(const FVector& Start, const FVector& End, const      | Tests whether the world-space line segment produces a qualifying collision.                                          |
 * |     FCollisionObjectQueryParams& ObjectQueryParams, const FCollisionQueryParams& Params =  | @param Start, End World-space endpoints in Unreal units.                                                             |
 * |     FCollisionQueryParams::DefaultQueryParam);                                             | @param ObjectQueryParams Selects object channels included by the query.                                              |
 * |                                                                                            | @param Params Controls complexity, ignored objects, result fields, and filtering.                                    |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | bool UWorld.LineTraceTestByProfile(const FVector& Start, const FVector& End, FName         | Tests whether the world-space line segment produces a qualifying collision.                                          |
 * |     ProfileName, const FCollisionQueryParams& Params =                                     | @param Start, End World-space endpoints in Unreal units.                                                             |
 * |     FCollisionQueryParams::DefaultQueryParam);                                             | @param ProfileName Collision profile supplying channel responses.                                                    |
 * |                                                                                            | @param Params Controls complexity, ignored objects, result fields, and filtering.                                    |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | bool UWorld.LineTraceSingleByChannel(FHitResult& OutHit, const FVector& Start, const       | Finds one qualifying collision along the world-space line segment.                                                   |
 * |     FVector& End, ECollisionChannel TraceChannel, const FCollisionQueryParams& Params =    | @param OutHit Receives the selected hit result.                                                                      |
 * |     FCollisionQueryParams::DefaultQueryParam, const FCollisionResponseParams&              | @param Start, End World-space endpoints in Unreal units.                                                             |
 * |     ResponseParam = FCollisionResponseParams::DefaultResponseParam);                       | @param TraceChannel Channel used for response filtering.                                                             |
 * |                                                                                            | @param Params Controls complexity, ignored objects, result fields, and filtering.                                    |
 * |                                                                                            | @param ResponseParam Supplies per-channel collision responses.                                                       |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | bool UWorld.LineTraceSingleByObjectType(FHitResult& OutHit, const FVector& Start, const    | Finds one qualifying collision along the world-space line segment.                                                   |
 * |     FVector& End, const FCollisionObjectQueryParams& ObjectQueryParams, const              | @param OutHit Receives the selected hit result.                                                                      |
 * |     FCollisionQueryParams& Params = FCollisionQueryParams::DefaultQueryParam);             | @param Start, End World-space endpoints in Unreal units.                                                             |
 * |                                                                                            | @param ObjectQueryParams Selects object channels included by the query.                                              |
 * |                                                                                            | @param Params Controls complexity, ignored objects, result fields, and filtering.                                    |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | bool UWorld.LineTraceSingleByProfile(FHitResult& OutHit, const FVector& Start, const       | Finds one qualifying collision along the world-space line segment.                                                   |
 * |     FVector& End, FName ProfileName, const FCollisionQueryParams& Params =                 | @param OutHit Receives the selected hit result.                                                                      |
 * |     FCollisionQueryParams::DefaultQueryParam);                                             | @param Start, End World-space endpoints in Unreal units.                                                             |
 * |                                                                                            | @param ProfileName Collision profile supplying channel responses.                                                    |
 * |                                                                                            | @param Params Controls complexity, ignored objects, result fields, and filtering.                                    |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | bool UWorld.LineTraceMultiByChannel(TArray<FHitResult>& OutHits, const FVector& Start,     | Collects qualifying collisions along the world-space line segment.                                                   |
 * |     const FVector& End, ECollisionChannel TraceChannel, const FCollisionQueryParams&       | @param OutHits Receives hit results in engine query order.                                                           |
 * |     Params = FCollisionQueryParams::DefaultQueryParam, const FCollisionResponseParams&     | @param Start, End World-space endpoints in Unreal units.                                                             |
 * |     ResponseParam = FCollisionResponseParams::DefaultResponseParam);                       | @param TraceChannel Channel used for response filtering.                                                             |
 * |                                                                                            | @param Params Controls complexity, ignored objects, result fields, and filtering.                                    |
 * |                                                                                            | @param ResponseParam Supplies per-channel collision responses.                                                       |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | bool UWorld.LineTraceMultiByObjectType(TArray<FHitResult>& OutHits, const FVector& Start,  | Collects qualifying collisions along the world-space line segment.                                                   |
 * |     const FVector& End, const FCollisionObjectQueryParams& ObjectQueryParams, const        | @param OutHits Receives hit results in engine query order.                                                           |
 * |     FCollisionQueryParams& Params = FCollisionQueryParams::DefaultQueryParam);             | @param Start, End World-space endpoints in Unreal units.                                                             |
 * |                                                                                            | @param ObjectQueryParams Selects object channels included by the query.                                              |
 * |                                                                                            | @param Params Controls complexity, ignored objects, result fields, and filtering.                                    |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | bool UWorld.LineTraceMultiByProfile(TArray<FHitResult>& OutHits, const FVector& Start,     | Collects qualifying collisions along the world-space line segment.                                                   |
 * |     const FVector& End, FName ProfileName, const FCollisionQueryParams& Params =           | @param OutHits Receives hit results in engine query order.                                                           |
 * |     FCollisionQueryParams::DefaultQueryParam);                                             | @param Start, End World-space endpoints in Unreal units.                                                             |
 * |                                                                                            | @param ProfileName Collision profile supplying channel responses.                                                    |
 * |                                                                                            | @param Params Controls complexity, ignored objects, result fields, and filtering.                                    |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | bool UWorld.SweepTestByChannel(const FVector& Start, const FVector& End, const FQuat&      | Tests whether sweeping CollisionShape produces a qualifying collision.                                               |
 * |     Rot, ECollisionChannel TraceChannel, const FCollisionShape& CollisionShape, const      | @param Start, End World-space endpoints in Unreal units.                                                             |
 * |     FCollisionQueryParams& Params = FCollisionQueryParams::DefaultQueryParam, const        | @param Rot World-space shape or component orientation.                                                               |
 * |     FCollisionResponseParams& ResponseParam =                                              | @param TraceChannel Channel used for response filtering.                                                             |
 * |     FCollisionResponseParams::DefaultResponseParam);                                       | @param CollisionShape Shape dimensions used by the sweep or overlap.                                                 |
 * |                                                                                            | @param Params Controls complexity, ignored objects, result fields, and filtering.                                    |
 * |                                                                                            | @param ResponseParam Supplies per-channel collision responses.                                                       |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | bool UWorld.SweepTestByObjectType(const FVector& Start, const FVector& End, const FQuat&   | Tests whether sweeping CollisionShape produces a qualifying collision.                                               |
 * |     Rot, const FCollisionObjectQueryParams& ObjectQueryParams, const FCollisionShape&      | @param Start, End World-space endpoints in Unreal units.                                                             |
 * |     CollisionShape, const FCollisionQueryParams& Params =                                  | @param Rot World-space shape or component orientation.                                                               |
 * |     FCollisionQueryParams::DefaultQueryParam);                                             | @param ObjectQueryParams Selects object channels included by the query.                                              |
 * |                                                                                            | @param CollisionShape Shape dimensions used by the sweep or overlap.                                                 |
 * |                                                                                            | @param Params Controls complexity, ignored objects, result fields, and filtering.                                    |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | bool UWorld.SweepTestByProfile(const FVector& Start, const FVector& End, const FQuat&      | Tests whether sweeping CollisionShape produces a qualifying collision.                                               |
 * |     Rot, FName ProfileName, const FCollisionShape& CollisionShape, const                   | @param Start, End World-space endpoints in Unreal units.                                                             |
 * |     FCollisionQueryParams& Params = FCollisionQueryParams::DefaultQueryParam);             | @param Rot World-space shape or component orientation.                                                               |
 * |                                                                                            | @param ProfileName Collision profile supplying channel responses.                                                    |
 * |                                                                                            | @param CollisionShape Shape dimensions used by the sweep or overlap.                                                 |
 * |                                                                                            | @param Params Controls complexity, ignored objects, result fields, and filtering.                                    |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | bool UWorld.SweepSingleByChannel(FHitResult& OutHit, const FVector& Start, const FVector&  | Finds one qualifying collision while sweeping CollisionShape.                                                        |
 * |     End, const FQuat& Rot, ECollisionChannel TraceChannel, const FCollisionShape&          | @param OutHit Receives the selected hit result.                                                                      |
 * |     CollisionShape, const FCollisionQueryParams& Params =                                  | @param Start, End World-space endpoints in Unreal units.                                                             |
 * |     FCollisionQueryParams::DefaultQueryParam, const FCollisionResponseParams&              | @param Rot World-space shape or component orientation.                                                               |
 * |     ResponseParam = FCollisionResponseParams::DefaultResponseParam);                       | @param TraceChannel Channel used for response filtering.                                                             |
 * |                                                                                            | @param CollisionShape Shape dimensions used by the sweep or overlap.                                                 |
 * |                                                                                            | @param Params Controls complexity, ignored objects, result fields, and filtering.                                    |
 * |                                                                                            | @param ResponseParam Supplies per-channel collision responses.                                                       |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | bool UWorld.SweepSingleByObjectType(FHitResult& OutHit, const FVector& Start, const        | Finds one qualifying collision while sweeping CollisionShape.                                                        |
 * |     FVector& End, const FQuat& Rot, const FCollisionObjectQueryParams& ObjectQueryParams,  | @param OutHit Receives the selected hit result.                                                                      |
 * |     const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params =           | @param Start, End World-space endpoints in Unreal units.                                                             |
 * |     FCollisionQueryParams::DefaultQueryParam);                                             | @param Rot World-space shape or component orientation.                                                               |
 * |                                                                                            | @param ObjectQueryParams Selects object channels included by the query.                                              |
 * |                                                                                            | @param CollisionShape Shape dimensions used by the sweep or overlap.                                                 |
 * |                                                                                            | @param Params Controls complexity, ignored objects, result fields, and filtering.                                    |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | bool UWorld.SweepSingleByProfile(FHitResult& OutHit, const FVector& Start, const FVector&  | Finds one qualifying collision while sweeping CollisionShape.                                                        |
 * |     End, const FQuat& Rot, FName ProfileName, const FCollisionShape& CollisionShape, const | @param OutHit Receives the selected hit result.                                                                      |
 * |     FCollisionQueryParams& Params = FCollisionQueryParams::DefaultQueryParam);             | @param Start, End World-space endpoints in Unreal units.                                                             |
 * |                                                                                            | @param Rot World-space shape or component orientation.                                                               |
 * |                                                                                            | @param ProfileName Collision profile supplying channel responses.                                                    |
 * |                                                                                            | @param CollisionShape Shape dimensions used by the sweep or overlap.                                                 |
 * |                                                                                            | @param Params Controls complexity, ignored objects, result fields, and filtering.                                    |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | bool UWorld.SweepMultiByChannel(TArray<FHitResult>& OutHits, const FVector& Start, const   | Collects qualifying collisions while sweeping CollisionShape.                                                        |
 * |     FVector& End, const FQuat& Rot, ECollisionChannel TraceChannel, const FCollisionShape& | @param OutHits Receives hit results in engine query order.                                                           |
 * |     CollisionShape, const FCollisionQueryParams& Params =                                  | @param Start, End World-space endpoints in Unreal units.                                                             |
 * |     FCollisionQueryParams::DefaultQueryParam, const FCollisionResponseParams&              | @param Rot World-space shape or component orientation.                                                               |
 * |     ResponseParam = FCollisionResponseParams::DefaultResponseParam);                       | @param TraceChannel Channel used for response filtering.                                                             |
 * |                                                                                            | @param CollisionShape Shape dimensions used by the sweep or overlap.                                                 |
 * |                                                                                            | @param Params Controls complexity, ignored objects, result fields, and filtering.                                    |
 * |                                                                                            | @param ResponseParam Supplies per-channel collision responses.                                                       |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | bool UWorld.SweepMultiByObjectType(TArray<FHitResult>& OutHits, const FVector& Start,      | Collects qualifying collisions while sweeping CollisionShape.                                                        |
 * |     const FVector& End, const FQuat& Rot, const FCollisionObjectQueryParams&               | @param OutHits Receives hit results in engine query order.                                                           |
 * |     ObjectQueryParams, const FCollisionShape& CollisionShape, const FCollisionQueryParams& | @param Start, End World-space endpoints in Unreal units.                                                             |
 * |     Params = FCollisionQueryParams::DefaultQueryParam);                                    | @param Rot World-space shape or component orientation.                                                               |
 * |                                                                                            | @param ObjectQueryParams Selects object channels included by the query.                                              |
 * |                                                                                            | @param CollisionShape Shape dimensions used by the sweep or overlap.                                                 |
 * |                                                                                            | @param Params Controls complexity, ignored objects, result fields, and filtering.                                    |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | bool UWorld.SweepMultiByProfile(TArray<FHitResult>& OutHits, const FVector& Start, const   | Collects qualifying collisions while sweeping CollisionShape.                                                        |
 * |     FVector& End, const FQuat& Rot, FName ProfileName, const FCollisionShape&              | @param OutHits Receives hit results in engine query order.                                                           |
 * |     CollisionShape, const FCollisionQueryParams& Params =                                  | @param Start, End World-space endpoints in Unreal units.                                                             |
 * |     FCollisionQueryParams::DefaultQueryParam);                                             | @param Rot World-space shape or component orientation.                                                               |
 * |                                                                                            | @param ProfileName Collision profile supplying channel responses.                                                    |
 * |                                                                                            | @param CollisionShape Shape dimensions used by the sweep or overlap.                                                 |
 * |                                                                                            | @param Params Controls complexity, ignored objects, result fields, and filtering.                                    |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | bool UWorld.OverlapBlockingTestByChannel(const FVector& Pos, const FQuat& Rot,             | Tests whether CollisionShape has a blocking overlap at Pos.                                                          |
 * |     ECollisionChannel TraceChannel, const FCollisionShape& CollisionShape, const           | @param Pos World-space query position in Unreal units.                                                               |
 * |     FCollisionQueryParams& Params = FCollisionQueryParams::DefaultQueryParam, const        | @param Rot World-space shape or component orientation.                                                               |
 * |     FCollisionResponseParams& ResponseParam =                                              | @param TraceChannel Channel used for response filtering.                                                             |
 * |     FCollisionResponseParams::DefaultResponseParam);                                       | @param CollisionShape Shape dimensions used by the sweep or overlap.                                                 |
 * |                                                                                            | @param Params Controls complexity, ignored objects, result fields, and filtering.                                    |
 * |                                                                                            | @param ResponseParam Supplies per-channel collision responses.                                                       |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | bool UWorld.OverlapAnyTestByChannel(const FVector& Pos, const FQuat& Rot,                  | Tests whether CollisionShape has any qualifying overlap at Pos.                                                      |
 * |     ECollisionChannel TraceChannel, const FCollisionShape& CollisionShape, const           | @param Pos World-space query position in Unreal units.                                                               |
 * |     FCollisionQueryParams& Params = FCollisionQueryParams::DefaultQueryParam, const        | @param Rot World-space shape or component orientation.                                                               |
 * |     FCollisionResponseParams& ResponseParam =                                              | @param TraceChannel Channel used for response filtering.                                                             |
 * |     FCollisionResponseParams::DefaultResponseParam);                                       | @param CollisionShape Shape dimensions used by the sweep or overlap.                                                 |
 * |                                                                                            | @param Params Controls complexity, ignored objects, result fields, and filtering.                                    |
 * |                                                                                            | @param ResponseParam Supplies per-channel collision responses.                                                       |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | bool UWorld.OverlapAnyTestByObjectType(const FVector& Pos, const FQuat& Rot, const         | Tests whether CollisionShape has any qualifying overlap at Pos.                                                      |
 * |     FCollisionObjectQueryParams& ObjectQueryParams, const FCollisionShape& CollisionShape, | @param Pos World-space query position in Unreal units.                                                               |
 * |     const FCollisionQueryParams& Params = FCollisionQueryParams::DefaultQueryParam);       | @param Rot World-space shape or component orientation.                                                               |
 * |                                                                                            | @param ObjectQueryParams Selects object channels included by the query.                                              |
 * |                                                                                            | @param CollisionShape Shape dimensions used by the sweep or overlap.                                                 |
 * |                                                                                            | @param Params Controls complexity, ignored objects, result fields, and filtering.                                    |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | bool UWorld.OverlapBlockingTestByProfile(const FVector& Pos, const FQuat& Rot, FName       | Tests whether CollisionShape has a blocking overlap at Pos.                                                          |
 * |     ProfileName, const FCollisionShape& CollisionShape, const FCollisionQueryParams&       | @param Pos World-space query position in Unreal units.                                                               |
 * |     Params = FCollisionQueryParams::DefaultQueryParam);                                    | @param Rot World-space shape or component orientation.                                                               |
 * |                                                                                            | @param ProfileName Collision profile supplying channel responses.                                                    |
 * |                                                                                            | @param CollisionShape Shape dimensions used by the sweep or overlap.                                                 |
 * |                                                                                            | @param Params Controls complexity, ignored objects, result fields, and filtering.                                    |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | bool UWorld.OverlapAnyTestByProfile(const FVector& Pos, const FQuat& Rot, FName            | Tests whether CollisionShape has any qualifying overlap at Pos.                                                      |
 * |     ProfileName, const FCollisionShape& CollisionShape, const FCollisionQueryParams&       | @param Pos World-space query position in Unreal units.                                                               |
 * |     Params = FCollisionQueryParams::DefaultQueryParam);                                    | @param Rot World-space shape or component orientation.                                                               |
 * |                                                                                            | @param ProfileName Collision profile supplying channel responses.                                                    |
 * |                                                                                            | @param CollisionShape Shape dimensions used by the sweep or overlap.                                                 |
 * |                                                                                            | @param Params Controls complexity, ignored objects, result fields, and filtering.                                    |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | bool UWorld.OverlapMultiByChannel(TArray<FOverlapResult>& OutOverlaps, const FVector&      | Collects qualifying overlaps for CollisionShape at Pos.                                                              |
 * |     Pos, const FQuat& Rot, ECollisionChannel TraceChannel, const FCollisionShape&          | @param OutOverlaps Receives matching overlap results.                                                                |
 * |     CollisionShape, const FCollisionQueryParams& Params =                                  | @param Pos World-space query position in Unreal units.                                                               |
 * |     FCollisionQueryParams::DefaultQueryParam, const FCollisionResponseParams&              | @param Rot World-space shape or component orientation.                                                               |
 * |     ResponseParam = FCollisionResponseParams::DefaultResponseParam);                       | @param TraceChannel Channel used for response filtering.                                                             |
 * |                                                                                            | @param CollisionShape Shape dimensions used by the sweep or overlap.                                                 |
 * |                                                                                            | @param Params Controls complexity, ignored objects, result fields, and filtering.                                    |
 * |                                                                                            | @param ResponseParam Supplies per-channel collision responses.                                                       |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | bool UWorld.OverlapMultiByObjectType(TArray<FOverlapResult>& OutOverlaps, const FVector&   | Collects qualifying overlaps for CollisionShape at Pos.                                                              |
 * |     Pos, const FQuat& Rot, const FCollisionObjectQueryParams& ObjectQueryParams, const     | @param OutOverlaps Receives matching overlap results.                                                                |
 * |     FCollisionShape& CollisionShape, const FCollisionQueryParams& Params =                 | @param Pos World-space query position in Unreal units.                                                               |
 * |     FCollisionQueryParams::DefaultQueryParam);                                             | @param Rot World-space shape or component orientation.                                                               |
 * |                                                                                            | @param ObjectQueryParams Selects object channels included by the query.                                              |
 * |                                                                                            | @param CollisionShape Shape dimensions used by the sweep or overlap.                                                 |
 * |                                                                                            | @param Params Controls complexity, ignored objects, result fields, and filtering.                                    |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | bool UWorld.OverlapMultiByProfile(TArray<FOverlapResult>& OutOverlaps, const FVector&      | Collects qualifying overlaps for CollisionShape at Pos.                                                              |
 * |     Pos, const FQuat& Rot, FName ProfileName, const FCollisionShape& CollisionShape, const | @param OutOverlaps Receives matching overlap results.                                                                |
 * |     FCollisionQueryParams& Params = FCollisionQueryParams::DefaultQueryParam);             | @param Pos World-space query position in Unreal units.                                                               |
 * |                                                                                            | @param Rot World-space shape or component orientation.                                                               |
 * |                                                                                            | @param ProfileName Collision profile supplying channel responses.                                                    |
 * |                                                                                            | @param CollisionShape Shape dimensions used by the sweep or overlap.                                                 |
 * |                                                                                            | @param Params Controls complexity, ignored objects, result fields, and filtering.                                    |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | bool UWorld.ComponentSweepMulti(TArray<FHitResult>& OutHits, UPrimitiveComponent           | Sweeps PrimComp and collects matching hit results.                                                                   |
 * |     PrimComp, const FVector& Start, const FVector& End, const FQuat& Rot, const            | @param OutHits Receives hit results in engine query order.                                                           |
 * |     FComponentQueryParams& Params);                                                        | @param Start, End World-space endpoints in Unreal units.                                                             |
 * |                                                                                            | @param Rot World-space shape or component orientation.                                                               |
 * |                                                                                            | @param PrimComp Primitive component whose collision geometry is queried.                                             |
 * |                                                                                            | @param Params Controls complexity, ignored objects, result fields, and filtering.                                    |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | bool UWorld.ComponentSweepMulti(TArray<FHitResult>& OutHits, UPrimitiveComponent           | Sweeps PrimComp and collects matching hit results.                                                                   |
 * |     PrimComp, const FVector& Start, const FVector& End, const FRotator& Rot, const         | @param OutHits Receives hit results in engine query order.                                                           |
 * |     FComponentQueryParams& Params);                                                        | @param Start, End World-space endpoints in Unreal units.                                                             |
 * |                                                                                            | @param Rot World-space shape or component orientation.                                                               |
 * |                                                                                            | @param PrimComp Primitive component whose collision geometry is queried.                                             |
 * |                                                                                            | @param Params Controls complexity, ignored objects, result fields, and filtering.                                    |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | bool UWorld.ComponentSweepMultiByChannel(TArray<FHitResult>& OutHits, UPrimitiveComponent  | Sweeps PrimComp and collects channel-filtered hit results.                                                           |
 * |     PrimComp, const FVector& Start, const FVector& End, const FQuat& Rot,                  | @param OutHits Receives hit results in engine query order.                                                           |
 * |     ECollisionChannel TraceChannel, const FComponentQueryParams& Params);                  | @param Start, End World-space endpoints in Unreal units.                                                             |
 * |                                                                                            | @param Rot World-space shape or component orientation.                                                               |
 * |                                                                                            | @param PrimComp Primitive component whose collision geometry is queried.                                             |
 * |                                                                                            | @param TraceChannel Channel used for response filtering.                                                             |
 * |                                                                                            | @param Params Controls complexity, ignored objects, result fields, and filtering.                                    |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | bool UWorld.ComponentSweepMultiByChannel(TArray<FHitResult>& OutHits, UPrimitiveComponent  | Sweeps PrimComp and collects channel-filtered hit results.                                                           |
 * |     PrimComp, const FVector& Start, const FVector& End, const FRotator& Rot,               | @param OutHits Receives hit results in engine query order.                                                           |
 * |     ECollisionChannel TraceChannel, const FComponentQueryParams& Params);                  | @param Start, End World-space endpoints in Unreal units.                                                             |
 * |                                                                                            | @param Rot World-space shape or component orientation.                                                               |
 * |                                                                                            | @param PrimComp Primitive component whose collision geometry is queried.                                             |
 * |                                                                                            | @param TraceChannel Channel used for response filtering.                                                             |
 * |                                                                                            | @param Params Controls complexity, ignored objects, result fields, and filtering.                                    |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | bool UWorld.ComponentOverlapMulti(TArray<FOverlapResult>& OutOverlaps, const               | Tests PrimComp at Pos and collects matching overlaps.                                                                |
 * |     UPrimitiveComponent PrimComp, const FVector& Pos, const FQuat& Rot, const              | @param OutOverlaps Receives matching overlap results.                                                                |
 * |     FComponentQueryParams& Params = FComponentQueryParams::DefaultComponentQueryParams,    | @param Pos World-space query position in Unreal units.                                                               |
 * |     const FCollisionObjectQueryParams& ObjectQueryParams =                                 | @param Rot World-space shape or component orientation.                                                               |
 * |     FCollisionObjectQueryParams::DefaultObjectQueryParam);                                 | @param PrimComp Primitive component whose collision geometry is queried.                                             |
 * |                                                                                            | @param ObjectQueryParams Selects object channels included by the query.                                              |
 * |                                                                                            | @param Params Controls complexity, ignored objects, result fields, and filtering.                                    |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | bool UWorld.ComponentOverlapMulti(TArray<FOverlapResult>& OutOverlaps, const               | Tests PrimComp at Pos and collects matching overlaps.                                                                |
 * |     UPrimitiveComponent PrimComp, const FVector& Pos, const FRotator& Rot, const           | @param OutOverlaps Receives matching overlap results.                                                                |
 * |     FComponentQueryParams& Params = FComponentQueryParams::DefaultComponentQueryParams,    | @param Pos World-space query position in Unreal units.                                                               |
 * |     const FCollisionObjectQueryParams& ObjectQueryParams =                                 | @param Rot World-space shape or component orientation.                                                               |
 * |     FCollisionObjectQueryParams::DefaultObjectQueryParam);                                 | @param PrimComp Primitive component whose collision geometry is queried.                                             |
 * |                                                                                            | @param ObjectQueryParams Selects object channels included by the query.                                              |
 * |                                                                                            | @param Params Controls complexity, ignored objects, result fields, and filtering.                                    |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | bool UWorld.ComponentOverlapMultiByChannel(TArray<FOverlapResult>& OutOverlaps, const      | Tests PrimComp at Pos and collects channel-filtered overlaps.                                                        |
 * |     UPrimitiveComponent PrimComp, const FVector& Pos, const FQuat& Rot, ECollisionChannel  | @param OutOverlaps Receives matching overlap results.                                                                |
 * |     TraceChannel, const FComponentQueryParams& Params =                                    | @param Pos World-space query position in Unreal units.                                                               |
 * |     FComponentQueryParams::DefaultComponentQueryParams, const FCollisionObjectQueryParams& | @param Rot World-space shape or component orientation.                                                               |
 * |     ObjectQueryParams = FCollisionObjectQueryParams::DefaultObjectQueryParam);             | @param PrimComp Primitive component whose collision geometry is queried.                                             |
 * |                                                                                            | @param TraceChannel Channel used for response filtering.                                                             |
 * |                                                                                            | @param ObjectQueryParams Selects object channels included by the query.                                              |
 * |                                                                                            | @param Params Controls complexity, ignored objects, result fields, and filtering.                                    |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | bool UWorld.ComponentOverlapMultiByChannel(TArray<FOverlapResult>& OutOverlaps, const      | Tests PrimComp at Pos and collects channel-filtered overlaps.                                                        |
 * |     UPrimitiveComponent PrimComp, const FVector& Pos, const FRotator& Rot,                 | @param OutOverlaps Receives matching overlap results.                                                                |
 * |     ECollisionChannel TraceChannel, const FComponentQueryParams& Params =                  | @param Pos World-space query position in Unreal units.                                                               |
 * |     FComponentQueryParams::DefaultComponentQueryParams, const FCollisionObjectQueryParams& | @param Rot World-space shape or component orientation.                                                               |
 * |     ObjectQueryParams = FCollisionObjectQueryParams::DefaultObjectQueryParam);             | @param PrimComp Primitive component whose collision geometry is queried.                                             |
 * |                                                                                            | @param TraceChannel Channel used for response filtering.                                                             |
 * |                                                                                            | @param ObjectQueryParams Selects object channels included by the query.                                              |
 * |                                                                                            | @param Params Controls complexity, ignored objects, result fields, and filtering.                                    |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | FTraceHandle UWorld.AsyncLineTraceByChannel(EAsyncTraceType InTraceType, const FVector&    | Queues an asynchronous line trace and returns its frame-scoped handle.                                               |
 * |     Start,const FVector& End, ECollisionChannel TraceChannel, const FCollisionQueryParams& | @param Start, End World-space endpoints in Unreal units.                                                             |
 * |     Params = FCollisionQueryParams::DefaultQueryParam, const FCollisionResponseParams&     | @param TraceChannel Channel used for response filtering.                                                             |
 * |     ResponseParam = FCollisionResponseParams::DefaultResponseParam, const                  | @param Params Controls complexity, ignored objects, result fields, and filtering.                                    |
 * |     FScriptTraceDelegate& InDelegate = FScriptTraceDelegate(), uint32 UserData = 0);       | @param ResponseParam Supplies per-channel collision responses.                                                       |
 * |                                                                                            | @param InTraceType Selects test, single-hit, or multi-hit async results.                                             |
 * |                                                                                            | @param InDelegate Optional completion callback. @param UserData Copied to completed data.                            |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | FTraceHandle UWorld.AsyncLineTraceByObjectType(EAsyncTraceType InTraceType, const          | Queues an asynchronous line trace and returns its frame-scoped handle.                                               |
 * |     FVector& Start,const FVector& End, const FCollisionObjectQueryParams&                  | @param Start, End World-space endpoints in Unreal units.                                                             |
 * |     ObjectQueryParams, const FCollisionQueryParams& Params =                               | @param ObjectQueryParams Selects object channels included by the query.                                              |
 * |     FCollisionQueryParams::DefaultQueryParam, const FScriptTraceDelegate& InDelegate =     | @param Params Controls complexity, ignored objects, result fields, and filtering.                                    |
 * |     FScriptTraceDelegate(), uint32 UserData = 0 );                                         | @param InTraceType Selects test, single-hit, or multi-hit async results.                                             |
 * |                                                                                            | @param InDelegate Optional completion callback. @param UserData Copied to completed data.                            |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | FTraceHandle UWorld.AsyncLineTraceByProfile(EAsyncTraceType InTraceType, const FVector&    | Queues an asynchronous line trace and returns its frame-scoped handle.                                               |
 * |     Start, const FVector& End, FName ProfileName, const FCollisionQueryParams& Params =    | @param Start, End World-space endpoints in Unreal units.                                                             |
 * |     FCollisionQueryParams::DefaultQueryParam, const FScriptTraceDelegate& InDelegate =     | @param ProfileName Collision profile supplying channel responses.                                                    |
 * |     FScriptTraceDelegate(), uint32 UserData = 0);                                          | @param Params Controls complexity, ignored objects, result fields, and filtering.                                    |
 * |                                                                                            | @param InTraceType Selects test, single-hit, or multi-hit async results.                                             |
 * |                                                                                            | @param InDelegate Optional completion callback. @param UserData Copied to completed data.                            |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | FTraceHandle UWorld.AsyncSweepByChannel(EAsyncTraceType InTraceType, const FVector&        | Queues an asynchronous shape sweep and returns its frame-scoped handle.                                              |
 * |     Start, const FVector& End, const FQuat& Rot, ECollisionChannel TraceChannel, const     | @param Start, End World-space endpoints in Unreal units.                                                             |
 * |     FCollisionShape& CollisionShape, const FCollisionQueryParams& Params =                 | @param Rot World-space shape or component orientation.                                                               |
 * |     FCollisionQueryParams::DefaultQueryParam, const FCollisionResponseParams&              | @param TraceChannel Channel used for response filtering.                                                             |
 * |     ResponseParam = FCollisionResponseParams::DefaultResponseParam, const                  | @param CollisionShape Shape dimensions used by the sweep or overlap.                                                 |
 * |     FScriptTraceDelegate& InDelegate = FScriptTraceDelegate(), uint32 UserData = 0);       | @param Params Controls complexity, ignored objects, result fields, and filtering.                                    |
 * |                                                                                            | @param ResponseParam Supplies per-channel collision responses.                                                       |
 * |                                                                                            | @param InTraceType Selects test, single-hit, or multi-hit async results.                                             |
 * |                                                                                            | @param InDelegate Optional completion callback. @param UserData Copied to completed data.                            |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | FTraceHandle UWorld.AsyncSweepByObjectType(EAsyncTraceType InTraceType, const FVector&     | Queues an asynchronous shape sweep and returns its frame-scoped handle.                                              |
 * |     Start, const FVector& End, const FQuat& Rot, const FCollisionObjectQueryParams&        | @param Start, End World-space endpoints in Unreal units.                                                             |
 * |     ObjectQueryParams, const FCollisionShape& CollisionShape, const FCollisionQueryParams& | @param Rot World-space shape or component orientation.                                                               |
 * |     Params = FCollisionQueryParams::DefaultQueryParam, const FScriptTraceDelegate&         | @param ObjectQueryParams Selects object channels included by the query.                                              |
 * |     InDelegate = FScriptTraceDelegate(), uint32 UserData = 0);                             | @param CollisionShape Shape dimensions used by the sweep or overlap.                                                 |
 * |                                                                                            | @param Params Controls complexity, ignored objects, result fields, and filtering.                                    |
 * |                                                                                            | @param InTraceType Selects test, single-hit, or multi-hit async results.                                             |
 * |                                                                                            | @param InDelegate Optional completion callback. @param UserData Copied to completed data.                            |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | FTraceHandle UWorld.AsyncSweepByProfile(EAsyncTraceType InTraceType, const FVector&        | Queues an asynchronous shape sweep and returns its frame-scoped handle.                                              |
 * |     Start, const FVector& End, const FQuat& Rot, FName ProfileName, const FCollisionShape& | @param Start, End World-space endpoints in Unreal units.                                                             |
 * |     CollisionShape, const FCollisionQueryParams& Params =                                  | @param Rot World-space shape or component orientation.                                                               |
 * |     FCollisionQueryParams::DefaultQueryParam, const FScriptTraceDelegate& InDelegate =     | @param ProfileName Collision profile supplying channel responses.                                                    |
 * |     FScriptTraceDelegate(), uint32 UserData = 0);                                          | @param CollisionShape Shape dimensions used by the sweep or overlap.                                                 |
 * |                                                                                            | @param Params Controls complexity, ignored objects, result fields, and filtering.                                    |
 * |                                                                                            | @param InTraceType Selects test, single-hit, or multi-hit async results.                                             |
 * |                                                                                            | @param InDelegate Optional completion callback. @param UserData Copied to completed data.                            |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | FTraceHandle UWorld.AsyncOverlapByChannel(const FVector& Pos, const FQuat& Rot,            | Queues an asynchronous overlap query and returns its frame-scoped handle.                                            |
 * |     ECollisionChannel TraceChannel, const FCollisionShape& CollisionShape, const           | @param Pos World-space query position in Unreal units.                                                               |
 * |     FCollisionQueryParams& Params = FCollisionQueryParams::DefaultQueryParam, const        | @param Rot World-space shape or component orientation.                                                               |
 * |     FCollisionResponseParams& ResponseParam =                                              | @param TraceChannel Channel used for response filtering.                                                             |
 * |     FCollisionResponseParams::DefaultResponseParam, const FScriptOverlapDelegate&          | @param CollisionShape Shape dimensions used by the sweep or overlap.                                                 |
 * |     InDelegate = FScriptOverlapDelegate(), uint32 UserData = 0);                           | @param Params Controls complexity, ignored objects, result fields, and filtering.                                    |
 * |                                                                                            | @param ResponseParam Supplies per-channel collision responses.                                                       |
 * |                                                                                            | @param InDelegate Optional completion callback. @param UserData Copied to completed data.                            |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | FTraceHandle UWorld.AsyncOverlapByObjectType(const FVector& Pos, const FQuat& Rot, const   | Queues an asynchronous overlap query and returns its frame-scoped handle.                                            |
 * |     FCollisionObjectQueryParams& ObjectQueryParams, const FCollisionShape& CollisionShape, | @param Pos World-space query position in Unreal units.                                                               |
 * |     const FCollisionQueryParams& Params = FCollisionQueryParams::DefaultQueryParam, const  | @param Rot World-space shape or component orientation.                                                               |
 * |     FScriptOverlapDelegate& InDelegate = FScriptOverlapDelegate(), uint32 UserData = 0);   | @param ObjectQueryParams Selects object channels included by the query.                                              |
 * |                                                                                            | @param CollisionShape Shape dimensions used by the sweep or overlap.                                                 |
 * |                                                                                            | @param Params Controls complexity, ignored objects, result fields, and filtering.                                    |
 * |                                                                                            | @param InDelegate Optional completion callback. @param UserData Copied to completed data.                            |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | FTraceHandle UWorld.AsyncOverlapByProfile(const FVector& Pos, const FQuat& Rot, FName      | Queues an asynchronous overlap query and returns its frame-scoped handle.                                            |
 * |     ProfileName, const FCollisionShape& CollisionShape, const FCollisionQueryParams&       | @param Pos World-space query position in Unreal units.                                                               |
 * |     Params = FCollisionQueryParams::DefaultQueryParam, const FScriptOverlapDelegate&       | @param Rot World-space shape or component orientation.                                                               |
 * |     InDelegate = FScriptOverlapDelegate(), uint32 UserData = 0);                           | @param ProfileName Collision profile supplying channel responses.                                                    |
 * |                                                                                            | @param CollisionShape Shape dimensions used by the sweep or overlap.                                                 |
 * |                                                                                            | @param Params Controls complexity, ignored objects, result fields, and filtering.                                    |
 * |                                                                                            | @param InDelegate Optional completion callback. @param UserData Copied to completed data.                            |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | bool UWorld.QueryTraceData(const FTraceHandle& Handle, FTraceDatum& OutData);              | Copies completed line/sweep data for Handle when it is ready.                                                        |
 * |                                                                                            | @param OutData Receives completed data when the function returns true.                                               |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | bool UWorld.QueryOverlapData(const FTraceHandle& Handle, FOverlapDatum& OutData);          | Copies completed overlap data for Handle when it is ready.                                                           |
 * |                                                                                            | @param OutData Receives completed data when the function returns true.                                               |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | bool UWorld.IsTraceHandleValid(const FTraceHandle& Handle, bool bOverlapTrace);            | Returns whether Handle is valid for the current frame and query kind.                                                |
 * |                                                                                            | @param bOverlapTrace Selects overlap-handle validation when true.                                                    |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 */

namespace
{
	void ConstructScriptTraceDelegate(FScriptTraceDelegate* Address) { new(Address) FScriptTraceDelegate(); }
	void DestructScriptTraceDelegate(FScriptTraceDelegate* Address) { Address->~FScriptTraceDelegate(); }
	void CopyConstructScriptTraceDelegate(FScriptTraceDelegate* Address, const FScriptTraceDelegate& Other) { new(Address) FScriptTraceDelegate(Other); }
	FScriptTraceDelegate& AssignScriptTraceDelegate(FScriptTraceDelegate* Address, const FScriptTraceDelegate& Other) { return *Address = Other; }

	void ConstructScriptOverlapDelegate(FScriptOverlapDelegate* Address) { new(Address) FScriptOverlapDelegate(); }
	void DestructScriptOverlapDelegate(FScriptOverlapDelegate* Address) { Address->~FScriptOverlapDelegate(); }
	void CopyConstructScriptOverlapDelegate(FScriptOverlapDelegate* Address, const FScriptOverlapDelegate& Other) { new(Address) FScriptOverlapDelegate(Other); }
	FScriptOverlapDelegate& AssignScriptOverlapDelegate(FScriptOverlapDelegate* Address, const FScriptOverlapDelegate& Other) { return *Address = Other; }

	void BindScriptTraceTarget(FScriptTraceDelegate* Address, UObject* Object, const FName& Name)
	{
		UDelegateFunction* Signature = FindObject<UDelegateFunction>(UWorldCollisionStatics::StaticClass()->GetOutermost(), TEXT("ScriptTraceDelegate__DelegateSignature"));
		FAngelscriptDelegateOperations::BindUFunction_Signature(static_cast<FScriptDelegate*>(Address), Object, Name, Signature);
	}
	void BindScriptOverlapTarget(FScriptOverlapDelegate* Address, UObject* Object, const FName& Name)
	{
		UDelegateFunction* Signature = FindObject<UDelegateFunction>(UWorldCollisionStatics::StaticClass()->GetOutermost(), TEXT("ScriptOverlapDelegate__DelegateSignature"));
		FAngelscriptDelegateOperations::BindUFunction_Signature(static_cast<FScriptDelegate*>(Address), Object, Name, Signature);
	}

	void BindAsyncTraceTypeDeclarations(FAngelscriptBinds& Binds)
	{
		auto TraceType = Binds.EnumForTarget("EAsyncTraceType");
		TraceType["Test"] = EAsyncTraceType::Test;
		TraceType["Single"] = EAsyncTraceType::Single;
		TraceType["Multi"] = EAsyncTraceType::Multi;

		auto TraceDelegate = Binds.ValueClassForTarget<FScriptTraceDelegate>("FScriptTraceDelegate", FBindFlags());
		TraceDelegate.Constructor("void f()", &ConstructScriptTraceDelegate).NativeConstructor("FScriptTraceDelegate", true);
		TraceDelegate.Destructor("void f()", &DestructScriptTraceDelegate);
		TraceDelegate.Constructor("void f(const FScriptTraceDelegate& Other)", &CopyConstructScriptTraceDelegate);
		TraceDelegate.Method("FScriptTraceDelegate& opAssign(const FScriptTraceDelegate& Other)", &AssignScriptTraceDelegate);

		auto OverlapDelegate = Binds.ValueClassForTarget<FScriptOverlapDelegate>("FScriptOverlapDelegate", FBindFlags());
		OverlapDelegate.Constructor("void f()", &ConstructScriptOverlapDelegate).NativeConstructor("FScriptOverlapDelegate", true);
		OverlapDelegate.Destructor("void f()", &DestructScriptOverlapDelegate);
		OverlapDelegate.Constructor("void f(const FScriptOverlapDelegate& Other)", &CopyConstructScriptOverlapDelegate);
		OverlapDelegate.Method("FScriptOverlapDelegate& opAssign(const FScriptOverlapDelegate& Other)", &AssignScriptOverlapDelegate);
	}

	void BindTraceHandleTypeDeclarations(FAngelscriptBinds& Binds)
	{
		FBindFlags Flags;
		Flags.bPOD = true;
		Binds.ValueClassForTarget<FTraceHandle>("FTraceHandle", Flags);
	}

	void BindTraceHandleTypeInfrastructure(FAngelscriptBinds& Binds)
	{
		Binds.RegisterTypeForTarget(MakeShared<FTraceHandleType>());
	}

	void BindTraceHandle(FAngelscriptBinds& Binds)
	{
		auto TraceHandle = Binds.ExistingClassForTarget("FTraceHandle");
		TraceHandle.Constructor("void f()", &FAngelscriptWorldCollisionBinds::ConstructTraceHandle)
			.NativeConstructor("FTraceHandle", true);
		TraceHandle.Constructor("void f(uint64 InHandle)", &FAngelscriptWorldCollisionBinds::ConstructTraceHandleFromValue)
			.NativeConstructor("FTraceHandle", true);
		TraceHandle.Method("bool opEquals(const FTraceHandle& Other) const", METHODPR_TRIVIAL(bool, FTraceHandle, operator==, (const FTraceHandle&) const));
		TraceHandle.Method("bool IsValid() const", METHOD_TRIVIAL(FTraceHandle, IsValid));
		TraceHandle.Property("uint32 _FrameNumber", (size_t)&(((FTraceHandle*)nullptr)->_Data.FrameNumber));
		TraceHandle.Property("uint32 _Index", (size_t)&(((FTraceHandle*)nullptr)->_Data.Index));
		TraceHandle.PrimitivePropertyAlias("uint64 _Handle", &FTraceHandle::_Handle);
	}

	void BindTraceDatumTypeDeclarations(FAngelscriptBinds& Binds)
	{
		FBindFlags Flags;
		Binds.ValueClassForTarget<FTraceDatum>("FTraceDatum", Flags);
	}

	void BindTraceDatumTypeInfrastructure(FAngelscriptBinds& Binds)
	{
		Binds.RegisterTypeForTarget(MakeShared<FTraceDatumType>());
	}

	void BindTraceDatum(FAngelscriptBinds& Binds)
	{
		auto TraceDatum = Binds.ExistingClassForTarget("FTraceDatum");
		TraceDatum.Constructor("void f()", &FAngelscriptWorldCollisionBinds::ConstructTraceDatum)
			.NativeConstructor("FTraceDatum", true);
		TraceDatum.Property("FVector Start", &FTraceDatum::Start);
		TraceDatum.Property("FVector End", &FTraceDatum::End);
		TraceDatum.Property("FQuat Rot", &FTraceDatum::Rot);
		TraceDatum.Property("TArray<FHitResult> OutHits", &FTraceDatum::OutHits);
		TraceDatum.Property("EAsyncTraceType TraceType", &FTraceDatum::TraceType);
		TraceDatum.Property("ECollisionChannel TraceChannel", &FTraceDatum::TraceChannel);
		TraceDatum.Property("uint32 UserData", &FTraceDatum::UserData);
	}

	void BindOverlapDatumTypeDeclarations(FAngelscriptBinds& Binds)
	{
		FBindFlags Flags;
		Binds.ValueClassForTarget<FOverlapDatum>("FOverlapDatum", Flags);
	}

	void BindOverlapDatumTypeInfrastructure(FAngelscriptBinds& Binds)
	{
		Binds.RegisterTypeForTarget(MakeShared<FOverlapDatumType>());
	}

	void BindOverlapDatum(FAngelscriptBinds& Binds)
	{
		auto OverlapDatum = Binds.ExistingClassForTarget("FOverlapDatum");
		OverlapDatum.Constructor("void f()", &FAngelscriptWorldCollisionBinds::ConstructOverlapDatum)
			.NativeConstructor("FOverlapDatum", true);
		OverlapDatum.Property("FVector Pos", &FOverlapDatum::Pos);
		OverlapDatum.Property("FQuat Rot", &FOverlapDatum::Rot);
		OverlapDatum.Property("TArray<FOverlapResult> OutOverlaps", &FOverlapDatum::OutOverlaps);
		OverlapDatum.Property("ECollisionChannel TraceChannel", &FOverlapDatum::TraceChannel);
		OverlapDatum.Property("uint32 UserData", &FOverlapDatum::UserData);
	}

	void BindSyncQueries(FAngelscriptBinds& Binds)
	{
		auto UWorld_ = Binds.ExistingClassForTarget("UWorld");

		UWorld_.Method("bool LineTraceTestByChannel(const FVector& Start, const FVector& End, ECollisionChannel TraceChannel, const FCollisionQueryParams& Params = FCollisionQueryParams::DefaultQueryParam, const FCollisionResponseParams& ResponseParam = FCollisionResponseParams::DefaultResponseParam) const", &FAngelscriptWorldCollisionBinds::LineTraceTestByChannel);
		UWorld_.Method("bool LineTraceTestByObjectType(const FVector& Start, const FVector& End, const FCollisionObjectQueryParams& ObjectQueryParams, const FCollisionQueryParams& Params = FCollisionQueryParams::DefaultQueryParam) const", &FAngelscriptWorldCollisionBinds::LineTraceTestByObjectType);
		UWorld_.Method("bool LineTraceTestByProfile(const FVector& Start, const FVector& End, FName ProfileName, const FCollisionQueryParams& Params = FCollisionQueryParams::DefaultQueryParam) const", &FAngelscriptWorldCollisionBinds::LineTraceTestByProfile);
		UWorld_.Method("bool LineTraceSingleByChannel(FHitResult& OutHit, const FVector& Start, const FVector& End, ECollisionChannel TraceChannel, const FCollisionQueryParams& Params = FCollisionQueryParams::DefaultQueryParam, const FCollisionResponseParams& ResponseParam = FCollisionResponseParams::DefaultResponseParam) const", &FAngelscriptWorldCollisionBinds::LineTraceSingleByChannel);
		UWorld_.Method("bool LineTraceSingleByObjectType(FHitResult& OutHit, const FVector& Start, const FVector& End, const FCollisionObjectQueryParams& ObjectQueryParams, const FCollisionQueryParams& Params = FCollisionQueryParams::DefaultQueryParam) const", &FAngelscriptWorldCollisionBinds::LineTraceSingleByObjectType);
		UWorld_.Method("bool LineTraceSingleByProfile(FHitResult& OutHit, const FVector& Start, const FVector& End, FName ProfileName, const FCollisionQueryParams& Params = FCollisionQueryParams::DefaultQueryParam) const", &FAngelscriptWorldCollisionBinds::LineTraceSingleByProfile);
		UWorld_.Method("bool LineTraceMultiByChannel(TArray<FHitResult>& OutHits, const FVector& Start, const FVector& End, ECollisionChannel TraceChannel, const FCollisionQueryParams& Params = FCollisionQueryParams::DefaultQueryParam, const FCollisionResponseParams& ResponseParam = FCollisionResponseParams::DefaultResponseParam) const", &FAngelscriptWorldCollisionBinds::LineTraceMultiByChannel);
		UWorld_.Method("bool LineTraceMultiByObjectType(TArray<FHitResult>& OutHits, const FVector& Start, const FVector& End, const FCollisionObjectQueryParams& ObjectQueryParams, const FCollisionQueryParams& Params = FCollisionQueryParams::DefaultQueryParam) const", &FAngelscriptWorldCollisionBinds::LineTraceMultiByObjectType);
		UWorld_.Method("bool LineTraceMultiByProfile(TArray<FHitResult>& OutHits, const FVector& Start, const FVector& End, FName ProfileName, const FCollisionQueryParams& Params = FCollisionQueryParams::DefaultQueryParam) const", &FAngelscriptWorldCollisionBinds::LineTraceMultiByProfile);

		UWorld_.Method("bool SweepTestByChannel(const FVector& Start, const FVector& End, const FQuat& Rot, ECollisionChannel TraceChannel, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params = FCollisionQueryParams::DefaultQueryParam, const FCollisionResponseParams& ResponseParam = FCollisionResponseParams::DefaultResponseParam) const", &FAngelscriptWorldCollisionBinds::SweepTestByChannel);
		UWorld_.Method("bool SweepTestByObjectType(const FVector& Start, const FVector& End, const FQuat& Rot, const FCollisionObjectQueryParams& ObjectQueryParams, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params = FCollisionQueryParams::DefaultQueryParam) const", &FAngelscriptWorldCollisionBinds::SweepTestByObjectType);
		UWorld_.Method("bool SweepTestByProfile(const FVector& Start, const FVector& End, const FQuat& Rot, FName ProfileName, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params = FCollisionQueryParams::DefaultQueryParam) const", &FAngelscriptWorldCollisionBinds::SweepTestByProfile);
		UWorld_.Method("bool SweepSingleByChannel(FHitResult& OutHit, const FVector& Start, const FVector& End, const FQuat& Rot, ECollisionChannel TraceChannel, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params = FCollisionQueryParams::DefaultQueryParam, const FCollisionResponseParams& ResponseParam = FCollisionResponseParams::DefaultResponseParam) const", &FAngelscriptWorldCollisionBinds::SweepSingleByChannel);
		UWorld_.Method("bool SweepSingleByObjectType(FHitResult& OutHit, const FVector& Start, const FVector& End, const FQuat& Rot, const FCollisionObjectQueryParams& ObjectQueryParams, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params = FCollisionQueryParams::DefaultQueryParam) const", &FAngelscriptWorldCollisionBinds::SweepSingleByObjectType);
		UWorld_.Method("bool SweepSingleByProfile(FHitResult& OutHit, const FVector& Start, const FVector& End, const FQuat& Rot, FName ProfileName, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params = FCollisionQueryParams::DefaultQueryParam) const", &FAngelscriptWorldCollisionBinds::SweepSingleByProfile);
		UWorld_.Method("bool SweepMultiByChannel(TArray<FHitResult>& OutHits, const FVector& Start, const FVector& End, const FQuat& Rot, ECollisionChannel TraceChannel, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params = FCollisionQueryParams::DefaultQueryParam, const FCollisionResponseParams& ResponseParam = FCollisionResponseParams::DefaultResponseParam) const", &FAngelscriptWorldCollisionBinds::SweepMultiByChannel);
		UWorld_.Method("bool SweepMultiByObjectType(TArray<FHitResult>& OutHits, const FVector& Start, const FVector& End, const FQuat& Rot, const FCollisionObjectQueryParams& ObjectQueryParams, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params = FCollisionQueryParams::DefaultQueryParam) const", &FAngelscriptWorldCollisionBinds::SweepMultiByObjectType);
		UWorld_.Method("bool SweepMultiByProfile(TArray<FHitResult>& OutHits, const FVector& Start, const FVector& End, const FQuat& Rot, FName ProfileName, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params = FCollisionQueryParams::DefaultQueryParam) const", &FAngelscriptWorldCollisionBinds::SweepMultiByProfile);

		UWorld_.Method("bool OverlapBlockingTestByChannel(const FVector& Pos, const FQuat& Rot, ECollisionChannel TraceChannel, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params = FCollisionQueryParams::DefaultQueryParam, const FCollisionResponseParams& ResponseParam = FCollisionResponseParams::DefaultResponseParam) const", &FAngelscriptWorldCollisionBinds::OverlapBlockingTestByChannel);
		UWorld_.Method("bool OverlapAnyTestByChannel(const FVector& Pos, const FQuat& Rot, ECollisionChannel TraceChannel, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params = FCollisionQueryParams::DefaultQueryParam, const FCollisionResponseParams& ResponseParam = FCollisionResponseParams::DefaultResponseParam) const", &FAngelscriptWorldCollisionBinds::OverlapAnyTestByChannel);
		UWorld_.Method("bool OverlapAnyTestByObjectType(const FVector& Pos, const FQuat& Rot, const FCollisionObjectQueryParams& ObjectQueryParams, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params = FCollisionQueryParams::DefaultQueryParam) const", &FAngelscriptWorldCollisionBinds::OverlapAnyTestByObjectType);
		UWorld_.Method("bool OverlapBlockingTestByProfile(const FVector& Pos, const FQuat& Rot, FName ProfileName, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params = FCollisionQueryParams::DefaultQueryParam) const", &FAngelscriptWorldCollisionBinds::OverlapBlockingTestByProfile);
		UWorld_.Method("bool OverlapAnyTestByProfile(const FVector& Pos, const FQuat& Rot, FName ProfileName, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params = FCollisionQueryParams::DefaultQueryParam) const", &FAngelscriptWorldCollisionBinds::OverlapAnyTestByProfile);
		UWorld_.Method("bool OverlapMultiByChannel(TArray<FOverlapResult>& OutOverlaps, const FVector& Pos, const FQuat& Rot, ECollisionChannel TraceChannel, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params = FCollisionQueryParams::DefaultQueryParam, const FCollisionResponseParams& ResponseParam = FCollisionResponseParams::DefaultResponseParam) const", &FAngelscriptWorldCollisionBinds::OverlapMultiByChannel);
		UWorld_.Method("bool OverlapMultiByObjectType(TArray<FOverlapResult>& OutOverlaps, const FVector& Pos, const FQuat& Rot, const FCollisionObjectQueryParams& ObjectQueryParams, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params = FCollisionQueryParams::DefaultQueryParam) const", &FAngelscriptWorldCollisionBinds::OverlapMultiByObjectType);
		UWorld_.Method("bool OverlapMultiByProfile(TArray<FOverlapResult>& OutOverlaps, const FVector& Pos, const FQuat& Rot, FName ProfileName, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params = FCollisionQueryParams::DefaultQueryParam) const", &FAngelscriptWorldCollisionBinds::OverlapMultiByProfile);

		UWorld_.Method("bool ComponentSweepMulti(TArray<FHitResult>& OutHits, UPrimitiveComponent PrimComp, const FVector& Start, const FVector& End, const FQuat& Rot, const FComponentQueryParams& Params) const", &FAngelscriptWorldCollisionBinds::ComponentSweepMultiQuat);
		UWorld_.Method("bool ComponentSweepMulti(TArray<FHitResult>& OutHits, UPrimitiveComponent PrimComp, const FVector& Start, const FVector& End, const FRotator& Rot, const FComponentQueryParams& Params) const", &FAngelscriptWorldCollisionBinds::ComponentSweepMultiRotator);
		UWorld_.Method("bool ComponentSweepMultiByChannel(TArray<FHitResult>& OutHits, UPrimitiveComponent PrimComp, const FVector& Start, const FVector& End, const FQuat& Rot, ECollisionChannel TraceChannel, const FComponentQueryParams& Params) const", &FAngelscriptWorldCollisionBinds::ComponentSweepMultiByChannelQuat);
		UWorld_.Method("bool ComponentSweepMultiByChannel(TArray<FHitResult>& OutHits, UPrimitiveComponent PrimComp, const FVector& Start, const FVector& End, const FRotator& Rot, ECollisionChannel TraceChannel, const FComponentQueryParams& Params) const", &FAngelscriptWorldCollisionBinds::ComponentSweepMultiByChannelRotator);
		UWorld_.Method("bool ComponentOverlapMulti(TArray<FOverlapResult>& OutOverlaps, const UPrimitiveComponent PrimComp, const FVector& Pos, const FQuat& Rot, const FComponentQueryParams& Params = FComponentQueryParams::DefaultComponentQueryParams, const FCollisionObjectQueryParams& ObjectQueryParams = FCollisionObjectQueryParams::DefaultObjectQueryParam) const", &FAngelscriptWorldCollisionBinds::ComponentOverlapMultiQuat);
		UWorld_.Method("bool ComponentOverlapMulti(TArray<FOverlapResult>& OutOverlaps, const UPrimitiveComponent PrimComp, const FVector& Pos, const FRotator& Rot, const FComponentQueryParams& Params = FComponentQueryParams::DefaultComponentQueryParams, const FCollisionObjectQueryParams& ObjectQueryParams = FCollisionObjectQueryParams::DefaultObjectQueryParam) const", &FAngelscriptWorldCollisionBinds::ComponentOverlapMultiRotator);
		UWorld_.Method("bool ComponentOverlapMultiByChannel(TArray<FOverlapResult>& OutOverlaps, const UPrimitiveComponent PrimComp, const FVector& Pos, const FQuat& Rot, ECollisionChannel TraceChannel, const FComponentQueryParams& Params = FComponentQueryParams::DefaultComponentQueryParams, const FCollisionObjectQueryParams& ObjectQueryParams = FCollisionObjectQueryParams::DefaultObjectQueryParam) const", &FAngelscriptWorldCollisionBinds::ComponentOverlapMultiByChannelQuat);
		UWorld_.Method("bool ComponentOverlapMultiByChannel(TArray<FOverlapResult>& OutOverlaps, const UPrimitiveComponent PrimComp, const FVector& Pos, const FRotator& Rot, ECollisionChannel TraceChannel, const FComponentQueryParams& Params = FComponentQueryParams::DefaultComponentQueryParams, const FCollisionObjectQueryParams& ObjectQueryParams = FCollisionObjectQueryParams::DefaultObjectQueryParam) const", &FAngelscriptWorldCollisionBinds::ComponentOverlapMultiByChannelRotator);
	}

	void BindAsyncQueries(FAngelscriptBinds& Binds)
	{
		auto UWorld_ = Binds.ExistingClassForTarget("UWorld");

		UWorld_.Method("FTraceHandle AsyncLineTraceByChannel(EAsyncTraceType InTraceType, const FVector& Start, const FVector& End, ECollisionChannel TraceChannel, const FCollisionQueryParams& Params = FCollisionQueryParams::DefaultQueryParam, const FCollisionResponseParams& ResponseParam = FCollisionResponseParams::DefaultResponseParam, const FScriptTraceDelegate& InDelegate = FScriptTraceDelegate(), uint32 UserData = 0)", &FAngelscriptWorldCollisionBinds::AsyncLineTraceByChannel);
		UWorld_.Method("FTraceHandle AsyncLineTraceByObjectType(EAsyncTraceType InTraceType, const FVector& Start, const FVector& End, const FCollisionObjectQueryParams& ObjectQueryParams, const FCollisionQueryParams& Params = FCollisionQueryParams::DefaultQueryParam, const FScriptTraceDelegate& InDelegate = FScriptTraceDelegate(), uint32 UserData = 0)", &FAngelscriptWorldCollisionBinds::AsyncLineTraceByObjectType);
		UWorld_.Method("FTraceHandle AsyncLineTraceByProfile(EAsyncTraceType InTraceType, const FVector& Start, const FVector& End, FName ProfileName, const FCollisionQueryParams& Params = FCollisionQueryParams::DefaultQueryParam, const FScriptTraceDelegate& InDelegate = FScriptTraceDelegate(), uint32 UserData = 0)", &FAngelscriptWorldCollisionBinds::AsyncLineTraceByProfile);
		UWorld_.Method("FTraceHandle AsyncSweepByChannel(EAsyncTraceType InTraceType, const FVector& Start, const FVector& End, const FQuat& Rot, ECollisionChannel TraceChannel, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params = FCollisionQueryParams::DefaultQueryParam, const FCollisionResponseParams& ResponseParam = FCollisionResponseParams::DefaultResponseParam, const FScriptTraceDelegate& InDelegate = FScriptTraceDelegate(), uint32 UserData = 0)", &FAngelscriptWorldCollisionBinds::AsyncSweepByChannel);
		UWorld_.Method("FTraceHandle AsyncSweepByObjectType(EAsyncTraceType InTraceType, const FVector& Start, const FVector& End, const FQuat& Rot, const FCollisionObjectQueryParams& ObjectQueryParams, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params = FCollisionQueryParams::DefaultQueryParam, const FScriptTraceDelegate& InDelegate = FScriptTraceDelegate(), uint32 UserData = 0)", &FAngelscriptWorldCollisionBinds::AsyncSweepByObjectType);
		UWorld_.Method("FTraceHandle AsyncSweepByProfile(EAsyncTraceType InTraceType, const FVector& Start, const FVector& End, const FQuat& Rot, FName ProfileName, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params = FCollisionQueryParams::DefaultQueryParam, const FScriptTraceDelegate& InDelegate = FScriptTraceDelegate(), uint32 UserData = 0)", &FAngelscriptWorldCollisionBinds::AsyncSweepByProfile);
		UWorld_.Method("FTraceHandle AsyncOverlapByChannel(const FVector& Pos, const FQuat& Rot, ECollisionChannel TraceChannel, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params = FCollisionQueryParams::DefaultQueryParam, const FCollisionResponseParams& ResponseParam = FCollisionResponseParams::DefaultResponseParam, const FScriptOverlapDelegate& InDelegate = FScriptOverlapDelegate(), uint32 UserData = 0)", &FAngelscriptWorldCollisionBinds::AsyncOverlapByChannel);
		UWorld_.Method("FTraceHandle AsyncOverlapByObjectType(const FVector& Pos, const FQuat& Rot, const FCollisionObjectQueryParams& ObjectQueryParams, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params = FCollisionQueryParams::DefaultQueryParam, const FScriptOverlapDelegate& InDelegate = FScriptOverlapDelegate(), uint32 UserData = 0)", &FAngelscriptWorldCollisionBinds::AsyncOverlapByObjectType);
		UWorld_.Method("FTraceHandle AsyncOverlapByProfile(const FVector& Pos, const FQuat& Rot, FName ProfileName, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params = FCollisionQueryParams::DefaultQueryParam, const FScriptOverlapDelegate& InDelegate = FScriptOverlapDelegate(), uint32 UserData = 0)", &FAngelscriptWorldCollisionBinds::AsyncOverlapByProfile);
		UWorld_.Method("FTraceHandle AsyncOverlapByProfile(const FVector& Pos, const FQuat& Rot, FName ProfileName, const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params = FCollisionQueryParams::DefaultQueryParam)", &FAngelscriptWorldCollisionBinds::AsyncOverlapByProfileDefault);
		UWorld_.Method("bool QueryTraceData(const FTraceHandle& Handle, FTraceDatum& OutData)", &FAngelscriptWorldCollisionBinds::QueryTraceData);
		UWorld_.Method("bool QueryOverlapData(const FTraceHandle& Handle, FOverlapDatum& OutData)", &FAngelscriptWorldCollisionBinds::QueryOverlapData);
		UWorld_.Method("bool IsTraceHandleValid(const FTraceHandle& Handle, bool bOverlapTrace) const no_discard", &FAngelscriptWorldCollisionBinds::IsTraceHandleValid);
	}



}

AS_FORCE_LINK const FAngelscriptBind Bind_WorldCollision_TypeDeclarations(
	TEXT("WorldCollision.TypeDeclarations"),
	EAngelscriptBindPhase::TypeDeclarations,
	[](FAngelscriptBinds& Binds)
	{
		BindAsyncTraceTypeDeclarations(Binds);
		BindTraceHandleTypeDeclarations(Binds);
		BindTraceDatumTypeDeclarations(Binds);
		BindOverlapDatumTypeDeclarations(Binds);
	});

AS_FORCE_LINK const FAngelscriptBind Bind_WorldCollision_TypeInfrastructure(
	TEXT("WorldCollision.TypeInfrastructure"),
	EAngelscriptBindPhase::TypeInfrastructure,
	[](FAngelscriptBinds& Binds)
	{
		BindTraceHandleTypeInfrastructure(Binds);
		BindTraceDatumTypeInfrastructure(Binds);
		BindOverlapDatumTypeInfrastructure(Binds);
	});

AS_FORCE_LINK const FAngelscriptBind Bind_WorldCollision_ManualBindings(
	TEXT("WorldCollision.ExplicitBindings"),
	EAngelscriptBindPhase::ExplicitBindings,
	[](FAngelscriptBinds& Binds)
	{
		Binds.ExistingClassForTarget("FScriptTraceDelegate").Method("void BindUFunction(UObject Object, const FName& FunctionName)", &BindScriptTraceTarget);
		Binds.ExistingClassForTarget("FScriptOverlapDelegate").Method("void BindUFunction(UObject Object, const FName& FunctionName)", &BindScriptOverlapTarget);
		BindTraceHandle(Binds);
		BindTraceDatum(Binds);
		BindOverlapDatum(Binds);
		BindSyncQueries(Binds);
		BindAsyncQueries(Binds);
	});

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_WorldCollision() { return 1; } }
