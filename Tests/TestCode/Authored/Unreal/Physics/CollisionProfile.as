/**
 * @summary CollisionProfile host API observes merged from Bindings leftovers.
 * @topic Unreal, Physics, GameTest
 */

/**
 * @begin ownership-bind-time-constants
 * @summary Ownership: bind-time constants.
 * @topic Deferred
 */
bool ObserveSurface001Nominal()
{
	FName BlockAll = UCollisionProfile::BlockAll;
	FName OverlapAll = UCollisionProfile::OverlapAll;
	FName Pawn = UCollisionProfile::Pawn;
	FName Camera = UCollisionProfile::Camera;
	FName Trigger = UCollisionProfile::Trigger;
	return BlockAll == FName("BlockAll") &&
		BlockAll != NAME_None &&
		OverlapAll != NAME_None &&
		OverlapAll != BlockAll &&
		Pawn != NAME_None &&
		Pawn != BlockAll &&
		Camera != NAME_None &&
		Camera != Pawn &&
		Trigger != NAME_None &&
		Trigger != Camera;
}
/** @end */
