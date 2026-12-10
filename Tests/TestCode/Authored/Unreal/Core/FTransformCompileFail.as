/**
 * @summary FTransform instantiations that must not compile.
 * @topic Unreal, CoreStructs, GameTest, CompileFail
 */

/**
 * @begin direct-members-unsupported
 * @summary The isolated failing program: the three direct members do not exist on FTransform.
 */
void TryDirectMembers()
{
	FTransform T = FTransform::Identity;
	FVector Location = T.Location;
	FVector Scale = T.Scale3D;
	T.Rotation = FQuat::Identity;
}
/** @end */

/**
 * @begin math-lerp-unsupported
 * @summary FMath::Lerp is not bound for FTransform, so this program is rejected.
 */
// The isolated failing program: FMath::Lerp has no overload taking two transforms.
FTransform TryMathLerp()
{
	FTransform A = FTransform(FVector(0, 0, 0));
	FTransform B = FTransform(FVector(100, 100, 100));
	return FMath::Lerp(A, B, 0.5f);
}
/** @end */
