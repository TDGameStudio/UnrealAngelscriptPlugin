/**
 * @version v1
 * @summary FTransform host API observes merged from Bindings leftovers.
 * @topic Unreal
 * @topic FTransform
 */
/**
 * @begin blend-with
 * @summary Blend and BlendWith mutate the receiver.
 * @topic Unreal
 */
/**
 * @function ObserveBlendWithNominal
 * @summary Blend and BlendWith mutate the receiver.
 * @covers FTransform.blend-with
 * @inputs FTransform values exercised by this observe
 * @return true when the observe comparison holds
 */
// world axes plus translation, FTransform3f conversion,

bool ObserveBlendWithNominal()
{
	FTransform Current(FVector::ZeroVector);
	FTransform Other(FVector(10.0, 0.0, 0.0));
	Current.BlendWith(Other, 0.0);
	bool bKept = Current.GetTranslation().IsNearlyZero();
	Current.BlendWith(Other, 1.0);
	return bKept && Current.GetTranslation().Equals(FVector(10.0, 0.0, 0.0)) && Other.GetTranslation().X == 10.0;
}
/** @end */
/**
 * @begin transform-position-no-scale
 * @summary Transform* helpers return new vectors.
 * @topic Unreal
 */
/**
 * @function ObserveTransformPositionNoScaleNominal
 * @summary Transform* helpers return new vectors.
 * @covers FTransform.transform-position-no-scale
 * @inputs FTransform values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveTransformPositionNoScaleNominal()
{
	FTransform Scaled(FQuat::Identity, FVector(10.0, 0.0, 0.0), FVector(2.0, 2.0, 2.0));
	FVector WithoutScale = Scaled.TransformPositionNoScale(FVector(1.0, 0.0, 0.0));
	return WithoutScale.Equals(FVector(11.0, 0.0, 0.0));
}
/** @end */
/**
 * @begin transform-vector
 * @summary Transform* helpers return new vectors.
 * @topic Unreal
 */
/**
 * @function ObserveTransformVectorNominal
 * @summary Transform* helpers return new vectors.
 * @covers FTransform.transform-vector
 * @inputs FTransform values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveTransformVectorNominal()
{
	FVector Translated = FTransform(FVector(10.0, 0.0, 0.0)).TransformVector(FVector::ForwardVector);
	FVector Scaled = FTransform(FQuat::Identity, FVector::ZeroVector, FVector(2.0, 2.0, 2.0)).TransformVector(FVector::ForwardVector);
	FVector Rotated = FTransform(FRotator(0.0, 90.0, 0.0)).TransformVector(FVector::ForwardVector);
	return Translated.Equals(FVector::ForwardVector) &&
		Scaled.Equals(FVector(2.0, 0.0, 0.0)) &&
		Rotated.Equals(FVector::RightVector);
}
/** @end */
/**
 * @begin subtract-translations
 * @summary receiver.
 * @topic Unreal
 */
/**
 * @function ObserveSubtractTranslationsNominal
 * @summary receiver.
 * @covers FTransform.subtract-translations
 * @inputs FTransform values exercised by this observe
 * @return true when the observe comparison holds
 */
// Rotator of yaw

bool ObserveSubtractTranslationsNominal()
{
	FTransform Left(FVector(5.0, 0.0, 0.0));
	FTransform Right(FVector(2.0, 0.0, 0.0));
	FVector Difference = Left.SubtractTranslations(Right);
	FVector VsIdentity = Left.SubtractTranslations(FTransform::Identity);
	return Difference.Equals(FVector(3.0, 0.0, 0.0)) && VsIdentity.Equals(FVector(5.0, 0.0, 0.0));
}
/** @end */
/**
 * @begin concatenate-rotation
 * @summary receiver.
 * @topic Unreal
 */
/**
 * @function ObserveConcatenateRotationNominal
 * @summary receiver.
 * @covers FTransform.concatenate-rotation
 * @inputs FTransform values exercised by this observe
 * @return true when the observe comparison holds
 */
// Rotator of yaw

bool ObserveConcatenateRotationNominal()
{
	FTransform Transform = FTransform::Identity;
	Transform.ConcatenateRotation(FQuat(FRotator(0.0, 90.0, 0.0)));
	return Transform.Rotator().Equals(FRotator(0.0, 90.0, 0.0));
}
/** @end */
/**
 * @begin multiply-assign
 * @summary Boundary/ownership: * returns a new transform.
 * @topic Unreal
 */
/**
 * @function ObserveMultiplyAssignNominal
 * @summary Boundary/ownership: * returns a new transform.
 * @covers FTransform.multiply-assign
 * @inputs FTransform values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveMultiplyAssignNominal()
{
	FTransform Transform(FVector(1.0, 0.0, 0.0));
	Transform *= FTransform(FVector(2.0, 0.0, 0.0));
	FTransform Rotated = FTransform::Identity;
	Rotated *= FQuat(FRotator(0.0, 90.0, 0.0));
	return Transform.GetTranslation().X == 3.0 && Rotated.Rotator().Equals(FRotator(0.0, 90.0, 0.0));
}
/** @end */
/**
 * @begin set-to-relative-transform
 * @summary default tolerance is SMALL_NUMBER.
 * @topic Unreal
 */
/**
 * @function ObserveSetToRelativeTransformNominal
 * @summary default tolerance is SMALL_NUMBER.
 * @covers FTransform.set-to-relative-transform
 * @inputs FTransform values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveSetToRelativeTransformNominal()
{
	FTransform Child(FVector(13.0, 0.0, 0.0));
	FTransform Parent(FVector(10.0, 0.0, 0.0));
	Child.SetToRelativeTransform(Parent);
	return Child.GetTranslation().Equals(FVector(3.0, 0.0, 0.0));
}
/** @end */
/**
 * @begin add-to-translation
 * @summary default tolerance is SMALL_NUMBER.
 * @topic Unreal
 */
/**
 * @function ObserveAddToTranslationNominal
 * @summary default tolerance is SMALL_NUMBER.
 * @covers FTransform.add-to-translation
 * @inputs FTransform values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveAddToTranslationNominal()
{
	FTransform Transform(FVector(1.0, 2.0, 3.0));
	Transform.AddToTranslation(FVector(1.0, 0.0, 0.0));
	Transform.AddToTranslation(FVector::ZeroVector);
	return Transform.GetTranslation().Equals(FVector(2.0, 2.0, 3.0));
}
/** @end */
/**
 * @begin set-translation-and-scale-3-d
 * @summary default tolerance is SMALL_NUMBER.
 * @topic Unreal
 */
/**
 * @function ObserveSetTranslationAndScale3DNominal
 * @summary default tolerance is SMALL_NUMBER.
 * @covers FTransform.set-translation-and-scale-3-d
 * @inputs FTransform values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveSetTranslationAndScale3DNominal()
{
	FTransform Transform(FRotator(0.0, 90.0, 0.0));
	Transform.SetTranslationAndScale3D(FVector(1.0, 2.0, 3.0), FVector(2.0, 2.0, 2.0));
	return Transform.GetTranslation().Equals(FVector(1.0, 2.0, 3.0)) &&
		Transform.GetScale3D().Equals(FVector(2.0, 2.0, 2.0)) &&
		Transform.Rotator().Equals(FRotator(0.0, 90.0, 0.0));
}
/** @end */
/**
 * @begin get-relative-transform-reverse
 * @summary tolerance.
 * @topic Unreal
 */
/**
 * @function ObserveGetRelativeTransformReverseNominal
 * @summary tolerance.
 * @covers FTransform.get-relative-transform-reverse
 * @inputs FTransform values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveGetRelativeTransformReverseNominal()
{
	FTransform Parent(FVector(10.0, 0.0, 0.0));
	FTransform Child(FVector(13.0, 0.0, 0.0));
	FTransform Reverse = Parent.GetRelativeTransformReverse(Child);
	return Reverse.GetTranslation().Equals(FVector(3.0, 0.0, 0.0));
}
/** @end */
/**
 * @begin equals
 * @summary tolerance.
 * @topic Unreal
 */
/**
 * @function ObserveEqualsNominal
 * @summary tolerance.
 * @covers FTransform.equals
 * @inputs FTransform values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveEqualsNominal()
{
	FTransform Left(FVector(1.0, 2.0, 3.0));
	FTransform Right(FVector(1.0, 2.0, 3.0));
	FTransform Scaled(FQuat::Identity, FVector(1.0, 2.0, 3.0), FVector(2.0, 2.0, 2.0));
	return Left.Equals(Right) && Left.Equals(Right, KINDA_SMALL_NUMBER) && !Left.Equals(Scaled);
}
/** @end */
/**
 * @begin is-valid
 * @summary tolerance.
 * @topic Unreal
 */
/**
 * @function ObserveIsValidNominal
 * @summary tolerance.
 * @covers FTransform.is-valid
 * @inputs FTransform values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveIsValidNominal()
{
	FTransform Translated(FVector(1.0, 2.0, 3.0));
	return FTransform::Identity.IsValid() && Translated.IsValid();
}
/** @end */
/**
 * @begin get-scale-3-d
 * @summary Boundary/ownership: Accessors return copies and do not mutate the transform.
 * @topic Unreal
 */
/**
 * @function ObserveGetScale3DNominal
 * @summary Boundary/ownership: Accessors return copies and do not mutate the transform.
 * @covers FTransform.get-scale-3-d
 * @inputs FTransform values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveGetScale3DNominal()
{
	FTransform Scaled(FQuat::Identity, FVector::ZeroVector, FVector(2.0, 3.0, 4.0));
	return Scaled.GetScale3D().Equals(FVector(2.0, 3.0, 4.0)) &&
		FTransform::Identity.GetScale3D().Equals(FVector::OneVector);
}
/** @end */
/**
 * @begin operations
 * @summary Compare two transforms that share rotation and translation but differ in scale.
 * @topic Unreal
 */
/**
 * @function TestEqualsNoScale
 * @summary Compare two transforms that share rotation and translation but differ in scale.
 * @covers FTransform.GeometricOperations
 * @inputs none
 * @return true
 */
bool TestEqualsNoScale()
{
	FTransform A = FTransform(FQuat::Identity, FVector(1, 2, 3), FVector(1, 1, 1));
	FTransform B = FTransform(FQuat::Identity, FVector(1, 2, 3), FVector(4, 5, 6));
	return A.EqualsNoScale(B, 0.001);
}
/** @end */
/**
 * @begin transform
 * @summary Observe FTransform transform behavior.
 * @topic Unreal
 */
/**
 * @function ObserveTransformNominal
 * @summary Observe FTransform transform behavior.
 * @covers FTransform.transform
 * @inputs FTransform values exercised by this observe
 * @return true when the observe comparison holds
 */
// world axes plus translation, FTransform3f conversion,
// Inverse of (10,0,0),
// blend translations 0 and 10 at alpha 0/0.5/1.
// Expected observations: Default equals Identity. Copy is independent.
// Translation/quat/rotator/axes/FTransform3f store the supplied parts. Inverse
// of +10 X is -10 X. Blend alpha 0/1 selects endpoints; 0.5 is midpoint.
// BlendWith alpha 0 keeps the receiver.
// Boundary/ownership: Inverse/Blend results do not mutate the source atoms.
// Blend and BlendWith mutate the receiver.
bool ObserveTransformNominal()
{
	FTransform DefaultTransform;
	FTransform Copied(FTransform(FVector(1.0, 2.0, 3.0)));
	FTransform FromTranslation(FVector(1.0, 2.0, 3.0));
	FTransform FromQuat(FQuat::Identity);
	FTransform FromRotator(FRotator(0.0, 90.0, 0.0));
	FTransform FromAxes(FVector::ForwardVector, FVector::RightVector, FVector::UpVector, FVector(4.0, 5.0, 6.0));
	FTransform3f Single(FVector3f(7.0, 8.0, 9.0));
	FTransform FromSingle(Single);
	FTransform Original = Copied;
	Copied.SetTranslation(FVector::ZeroVector);
	return DefaultTransform.Equals(FTransform::Identity) &&
		Original.GetTranslation().X == 1.0 &&
		FromTranslation.GetTranslation().Equals(FVector(1.0, 2.0, 3.0)) &&
		FromQuat.GetRotation().Equals(FQuat::Identity) &&
		FromRotator.Rotator().Equals(FRotator(0.0, 90.0, 0.0)) &&
		FromAxes.GetTranslation().Equals(FVector(4.0, 5.0, 6.0)) &&
		FromAxes.GetRotation().Equals(FQuat::Identity) &&
		FromSingle.GetTranslation().Equals(FVector(7.0, 8.0, 9.0));
}
/** @end */
/**
 * @begin inverse
 * @summary Blend and BlendWith mutate the receiver.
 * @topic Unreal
 */
/**
 * @function ObserveInverseNominal
 * @summary Blend and BlendWith mutate the receiver.
 * @covers FTransform.inverse
 * @inputs FTransform values exercised by this observe
 * @return true when the observe comparison holds
 */
// world axes plus translation, FTransform3f conversion,

bool ObserveInverseNominal()
{
	FTransform Moved(FVector(10.0, 0.0, 0.0));
	FTransform Inverse = Moved.Inverse();
	FTransform IdentityInverse = FTransform::Identity.Inverse();
	return Inverse.GetTranslation().Equals(FVector(-10.0, 0.0, 0.0)) &&
		IdentityInverse.Equals(FTransform::Identity) &&
		Moved.GetTranslation().X == 10.0;
}
/** @end */
/**
 * @begin blend
 * @summary Blend and BlendWith mutate the receiver.
 * @topic Unreal
 */
/**
 * @function ObserveBlendNominal
 * @summary Blend and BlendWith mutate the receiver.
 * @covers FTransform.blend
 * @inputs FTransform values exercised by this observe
 * @return true when the observe comparison holds
 */
// world axes plus translation, FTransform3f conversion,

bool ObserveBlendNominal()
{
	FTransform Atom1(FVector::ZeroVector);
	FTransform Atom2(FVector(10.0, 0.0, 0.0));
	FTransform Blended;
	Blended.Blend(Atom1, Atom2, 0.0);
	bool bAlpha0 = Blended.GetTranslation().IsNearlyZero();
	Blended.Blend(Atom1, Atom2, 1.0);
	bool bAlpha1 = Blended.GetTranslation().Equals(FVector(10.0, 0.0, 0.0));
	Blended.Blend(Atom1, Atom2, 0.5);
	bool bAlphaHalf = Blended.GetTranslation().Equals(FVector(5.0, 0.0, 0.0));
	return bAlpha0 && bAlpha1 && bAlphaHalf && Atom2.GetTranslation().X == 10.0;
}
/** @end */
/**
 * @begin scale-translation
 * @summary Observe the container API.
 * @topic Unreal
 */
/**
 * @function ObserveScaleTranslationNominal
 * @summary Observe the container API.
 * @covers FTransform.scale-translation
 * @inputs FTransform values exercised by this observe
 * @return true when the observe comparison holds
 */
// Inputs: Translation (1,2,3), scale (2,2,2), yaw 90, Identity, and local
// (1,0,0).
// Expected observations: Per-axis ScaleTranslation yields (2,2,3). Uniform
// *2 doubles translation. Accumulate of (1,0,0)/(2,2,2) writes those parts.
// Identity TransformPosition preserves. Scale 2 scales positions but
// NoScale does not. Inverse of +10 X maps 11 back to 1. Yaw 90 maps X to Y.
// Boundary/ownership: ScaleTranslation and Accumulate mutate the receiver.
// Transform* helpers return new vectors.
bool ObserveScaleTranslationNominal()
{
	FTransform PerAxis(FVector(1.0, 2.0, 3.0));
	PerAxis.ScaleTranslation(FVector(2.0, 1.0, 1.0));
	FTransform Uniform(FVector(1.0, 2.0, 3.0));
	Uniform.ScaleTranslation(2.0);
	return PerAxis.GetTranslation().Equals(FVector(2.0, 2.0, 3.0)) &&
		Uniform.GetTranslation().Equals(FVector(2.0, 4.0, 6.0)) &&
		PerAxis.GetScale3D().Equals(FVector::OneVector);
}
/** @end */
/**
 * @begin accumulate
 * @summary Transform* helpers return new vectors.
 * @topic Unreal
 */
/**
 * @function ObserveAccumulateNominal
 * @summary Transform* helpers return new vectors.
 * @covers FTransform.accumulate
 * @inputs FTransform values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveAccumulateNominal()
{
	FTransform Base = FTransform::Identity;
	FTransform Delta(FQuat::Identity, FVector(1.0, 0.0, 0.0), FVector(2.0, 2.0, 2.0));
	Base.Accumulate(Delta);
	return Base.GetTranslation().Equals(FVector(1.0, 0.0, 0.0)) &&
		Base.GetScale3D().Equals(FVector(2.0, 2.0, 2.0)) &&
		Delta.GetTranslation().X == 1.0;
}
/** @end */
/**
 * @begin transform-position
 * @summary Transform* helpers return new vectors.
 * @topic Unreal
 */
/**
 * @function ObserveTransformPositionNominal
 * @summary Transform* helpers return new vectors.
 * @covers FTransform.transform-position
 * @inputs FTransform values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveTransformPositionNominal()
{
	FVector IdentityPos = FTransform::Identity.TransformPosition(FVector(1.0, 2.0, 3.0));
	FVector Translated = FTransform(FVector(10.0, 0.0, 0.0)).TransformPosition(FVector(1.0, 0.0, 0.0));
	FVector Scaled = FTransform(FQuat::Identity, FVector::ZeroVector, FVector(2.0, 2.0, 2.0)).TransformPosition(FVector(1.0, 0.0, 0.0));
	FVector Rotated = FTransform(FRotator(0.0, 90.0, 0.0)).TransformPosition(FVector::ForwardVector);
	return IdentityPos.Equals(FVector(1.0, 2.0, 3.0)) &&
		Translated.Equals(FVector(11.0, 0.0, 0.0)) &&
		Scaled.Equals(FVector(2.0, 0.0, 0.0)) &&
		Rotated.Equals(FVector::RightVector);
}
/** @end */
/**
 * @begin inverse-transform-position
 * @summary Transform* helpers return new vectors.
 * @topic Unreal
 */
/**
 * @function ObserveInverseTransformPositionNominal
 * @summary Transform* helpers return new vectors.
 * @covers FTransform.inverse-transform-position
 * @inputs FTransform values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveInverseTransformPositionNominal()
{
	FTransform Moved(FVector(10.0, 0.0, 0.0));
	FVector Local = Moved.InverseTransformPosition(FVector(11.0, 0.0, 0.0));
	FVector IdentityLocal = FTransform::Identity.InverseTransformPosition(FVector(1.0, 2.0, 3.0));
	return Local.Equals(FVector(1.0, 0.0, 0.0)) && IdentityLocal.Equals(FVector(1.0, 2.0, 3.0));
}
/** @end */
/**
 * @begin inverse-transform-position-no-scale
 * @summary Transform* helpers return new vectors.
 * @topic Unreal
 */
/**
 * @function ObserveInverseTransformPositionNoScaleNominal
 * @summary Transform* helpers return new vectors.
 * @covers FTransform.inverse-transform-position-no-scale
 * @inputs FTransform values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveInverseTransformPositionNoScaleNominal()
{
	FTransform Scaled(FQuat::Identity, FVector(10.0, 0.0, 0.0), FVector(2.0, 2.0, 2.0));
	FVector Local = Scaled.InverseTransformPositionNoScale(FVector(11.0, 0.0, 0.0));
	return Local.Equals(FVector(1.0, 0.0, 0.0));
}
/** @end */
/**
 * @begin transform-vector-no-scale
 * @summary Transform* helpers return new vectors.
 * @topic Unreal
 */
/**
 * @function ObserveTransformVectorNoScaleNominal
 * @summary Transform* helpers return new vectors.
 * @covers FTransform.transform-vector-no-scale
 * @inputs FTransform values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveTransformVectorNoScaleNominal()
{
	FTransform Scaled(FQuat::Identity, FVector(10.0, 0.0, 0.0), FVector(2.0, 2.0, 2.0));
	FVector WithoutScale = Scaled.TransformVectorNoScale(FVector::ForwardVector);
	FVector Rotated = FTransform(FRotator(0.0, 90.0, 0.0)).TransformVectorNoScale(FVector::ForwardVector);
	return WithoutScale.Equals(FVector::ForwardVector) && Rotated.Equals(FVector::RightVector);
}
/** @end */
/**
 * @begin inverse-transform-vector
 * @summary Transform* helpers return new vectors.
 * @topic Unreal
 */
/**
 * @function ObserveInverseTransformVectorNominal
 * @summary Transform* helpers return new vectors.
 * @covers FTransform.inverse-transform-vector
 * @inputs FTransform values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveInverseTransformVectorNominal()
{
	FTransform Yaw90(FRotator(0.0, 90.0, 0.0));
	FVector Local = Yaw90.InverseTransformVector(FVector::RightVector);
	FVector Scaled = FTransform(FQuat::Identity, FVector::ZeroVector, FVector(2.0, 2.0, 2.0)).InverseTransformVector(FVector(2.0, 0.0, 0.0));
	return Local.Equals(FVector::ForwardVector) && Scaled.Equals(FVector::ForwardVector);
}
/** @end */
/**
 * @begin inverse-transform-vector-no-scale
 * @summary Rotator of yaw
 * @topic Unreal
 */
/**
 * @function ObserveInverseTransformVectorNoScaleNominal
 * @summary Rotator of yaw
 * @covers FTransform.inverse-transform-vector-no-scale
 * @inputs FTransform values exercised by this observe
 * @return true when the observe comparison holds
 */
// Rotator of yaw
// 90 is (0,90,0). ConcatenateRotation of yaw 90 writes that
// yaw. InitFromString succeeds on ToString text and fails on empty.
// Boundary/ownership: NormalizeRotation and ConcatenateRotation mutate the
// receiver. InitFromString mutates and reports success.
bool ObserveInverseTransformVectorNoScaleNominal()
{
	FTransform Yaw90(FRotator(0.0, 90.0, 0.0));
	FVector Local = Yaw90.InverseTransformVectorNoScale(FVector::RightVector);
	FTransform Scaled(FQuat::Identity, FVector::ZeroVector, FVector(2.0, 2.0, 2.0));
	FVector Unscaled = Scaled.InverseTransformVectorNoScale(FVector(2.0, 0.0, 0.0));
	return Local.Equals(FVector::ForwardVector) && Unscaled.Equals(FVector(2.0, 0.0, 0.0));
}
/** @end */
/**
 * @begin transform-rotation
 * @summary receiver.
 * @topic Unreal
 */
/**
 * @function ObserveTransformRotationNominal
 * @summary receiver.
 * @covers FTransform.transform-rotation
 * @inputs FTransform values exercised by this observe
 * @return true when the observe comparison holds
 */
// Rotator of yaw

bool ObserveTransformRotationNominal()
{
	FQuat Yaw90 = FQuat(FRotator(0.0, 90.0, 0.0));
	FQuat Preserved = FTransform::Identity.TransformRotation(Yaw90);
	FQuat Rotated = FTransform(FRotator(0.0, 90.0, 0.0)).TransformRotation(FQuat::Identity);
	return Preserved.Equals(Yaw90) && !Rotated.Equals(FQuat::Identity);
}
/** @end */
/**
 * @begin inverse-transform-rotation
 * @summary receiver.
 * @topic Unreal
 */
/**
 * @function ObserveInverseTransformRotationNominal
 * @summary receiver.
 * @covers FTransform.inverse-transform-rotation
 * @inputs FTransform values exercised by this observe
 * @return true when the observe comparison holds
 */
// Rotator of yaw

bool ObserveInverseTransformRotationNominal()
{
	FQuat Yaw90 = FQuat(FRotator(0.0, 90.0, 0.0));
	FQuat Preserved = FTransform::Identity.InverseTransformRotation(Yaw90);
	FQuat Local = FTransform(FRotator(0.0, 90.0, 0.0)).InverseTransformRotation(Yaw90);
	return Preserved.Equals(Yaw90) && Local.Equals(FQuat::Identity);
}
/** @end */
/**
 * @begin normalize-rotation
 * @summary receiver.
 * @topic Unreal
 */
/**
 * @function ObserveNormalizeRotationNominal
 * @summary receiver.
 * @covers FTransform.normalize-rotation
 * @inputs FTransform values exercised by this observe
 * @return true when the observe comparison holds
 */
// Rotator of yaw

bool ObserveNormalizeRotationNominal()
{
	FTransform Identity = FTransform::Identity;
	Identity.NormalizeRotation();
	FTransform Yaw90(FRotator(0.0, 90.0, 0.0));
	Yaw90.NormalizeRotation();
	return Identity.IsRotationNormalized() &&
		Yaw90.IsRotationNormalized() &&
		Yaw90.Rotator().Equals(FRotator(0.0, 90.0, 0.0));
}
/** @end */
/**
 * @begin translation-equals
 * @summary receiver.
 * @topic Unreal
 */
/**
 * @function ObserveTranslationEqualsNominal
 * @summary receiver.
 * @covers FTransform.translation-equals
 * @inputs FTransform values exercised by this observe
 * @return true when the observe comparison holds
 */
// Rotator of yaw

bool ObserveTranslationEqualsNominal()
{
	FTransform Base(FQuat::Identity, FVector(1.0, 2.0, 3.0), FVector::OneVector);
	FTransform Scaled(FQuat::Identity, FVector(1.0, 2.0, 3.0), FVector(2.0, 2.0, 2.0));
	FTransform Moved(FVector(9.0, 0.0, 0.0));
	return Base.TranslationEquals(Scaled) &&
		Base.TranslationEquals(Scaled, KINDA_SMALL_NUMBER) &&
		!Base.TranslationEquals(Moved);
}
/** @end */
/**
 * @begin rotator
 * @summary receiver.
 * @topic Unreal
 */
/**
 * @function ObserveRotatorNominal
 * @summary receiver.
 * @covers FTransform.rotator
 * @inputs FTransform values exercised by this observe
 * @return true when the observe comparison holds
 */
// Rotator of yaw

bool ObserveRotatorNominal()
{
	FRotator IdentityRot = FTransform::Identity.Rotator();
	FRotator Yaw90 = FTransform(FRotator(0.0, 90.0, 0.0)).Rotator();
	return IdentityRot.Equals(FRotator::ZeroRotator) && Yaw90.Equals(FRotator(0.0, 90.0, 0.0));
}
/** @end */
/**
 * @begin init-from-string
 * @summary receiver.
 * @topic Unreal
 */
/**
 * @function ObserveInitFromStringNominal
 * @summary receiver.
 * @covers FTransform.init-from-string
 * @inputs FTransform values exercised by this observe
 * @return true when the observe comparison holds
 */
// Rotator of yaw

bool ObserveInitFromStringNominal()
{
	FTransform Source(FRotator(0.0, 90.0, 0.0), FVector(1.0, 2.0, 3.0), FVector::OneVector);
	FString Text = FString::Format("{}", Source);
	FTransform Parsed;
	bool bValid = Parsed.InitFromString(Text);
	FTransform Failed;
	bool bEmptyFailed = Failed.InitFromString("");
	return bValid && Parsed.Equals(Source) && !bEmptyFailed;
}
/** @end */
/**
 * @begin assignment
 * @summary Boundary/ownership: * returns a new transform.
 * @topic Unreal
 */
/**
 * @function ObserveAssignmentNominal
 * @summary Boundary/ownership: * returns a new transform.
 * @covers FTransform.assignment
 * @inputs FTransform values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveAssignmentNominal()
{
	FTransform Left;
	FTransform Right(FVector(1.0, 0.0, 0.0));
	FTransform Original = Right;
	Left = Right;
	FTransform Combined = Left * FTransform(FVector(2.0, 0.0, 0.0));
	FQuat Yaw90 = FQuat(FRotator(0.0, 90.0, 0.0));
	FTransform Rotated = FTransform::Identity * Yaw90;
	Right.SetTranslation(FVector(9.0, 0.0, 0.0));
	FString Text = FString::Format("{}", Left);
	return Left.GetTranslation().X == 1.0 &&
		Combined.GetTranslation().X == 3.0 &&
		Rotated.Rotator().Equals(FRotator(0.0, 90.0, 0.0)) &&
		Original.GetTranslation().X == 1.0 &&
		Text.Len() > 0;
}
/** @end */
/**
 * @begin to-matrix-with-scale
 * @summary Verify FTransform to matrix with scale behavior.
 * @topic Unreal
 */
/**
 * @function ObserveToMatrixWithScaleNominal
 * @summary Inverse
 * @covers FTransform.to-matrix-with-scale
 * @inputs FTransform values exercised by this observe
 * @return true when the observe comparison holds
 */
// Inverse
// matrix maps (10,0,0) back to the origin.
// Boundary/ownership: Matrix conversions return new matrices. They do not
// mutate the transform.
bool ObserveToMatrixWithScaleNominal()
{
	FTransform Moved(FVector(10.0, 0.0, 0.0));
	FMatrix WithTranslation = Moved.ToMatrixWithScale();
	FVector Origin = WithTranslation.GetOrigin();
	FTransform Scaled(FQuat::Identity, FVector::ZeroVector, FVector(2.0, 2.0, 2.0));
	FMatrix WithScale = Scaled.ToMatrixWithScale();
	FMatrix IdentityMatrix = FTransform::Identity.ToMatrixWithScale();
	return Origin.Equals(FVector(10.0, 0.0, 0.0)) &&
		WithScale.GetMaximumAxisScale() > 1.5 &&
		IdentityMatrix.GetOrigin().IsNearlyZero();
}
/** @end */
/**
 * @begin to-matrix-no-scale
 * @summary mutate the transform.
 * @topic Unreal
 */
/**
 * @function ObserveToMatrixNoScaleNominal
 * @summary mutate the transform.
 * @covers FTransform.to-matrix-no-scale
 * @inputs FTransform values exercised by this observe
 * @return true when the observe comparison holds
 */
// Inverse

bool ObserveToMatrixNoScaleNominal()
{
	FTransform Scaled(FQuat::Identity, FVector(5.0, 0.0, 0.0), FVector(2.0, 2.0, 2.0));
	FMatrix NoScale = Scaled.ToMatrixNoScale();
	FVector Origin = NoScale.GetOrigin();
	return NoScale.GetMaximumAxisScale() < 1.1 && Origin.Equals(FVector(5.0, 0.0, 0.0));
}
/** @end */
/**
 * @begin to-inverse-matrix-with-scale
 * @summary mutate the transform.
 * @topic Unreal
 */
/**
 * @function ObserveToInverseMatrixWithScaleNominal
 * @summary mutate the transform.
 * @covers FTransform.to-inverse-matrix-with-scale
 * @inputs FTransform values exercised by this observe
 * @return true when the observe comparison holds
 */
// Inverse

bool ObserveToInverseMatrixWithScaleNominal()
{
	FTransform Moved(FVector(10.0, 0.0, 0.0));
	FMatrix Inverse = Moved.ToInverseMatrixWithScale();
	FVector4 Back = Inverse.TransformPosition(FVector(10.0, 0.0, 0.0));
	FVector IdentityOrigin = FTransform::Identity.ToInverseMatrixWithScale().GetOrigin();
	return Back.X == 0.0 && Back.Y == 0.0 && Back.Z == 0.0 && IdentityOrigin.IsNearlyZero();
}
/** @end */
/**
 * @begin remove-scaling
 * @summary Observe the container API.
 * @topic Unreal
 */
/**
 * @function ObserveRemoveScalingNominal
 * @summary Observe the container API.
 * @covers FTransform.remove-scaling
 * @inputs FTransform values exercised by this observe
 * @return true when the observe comparison holds
 */
// Inputs: Scale (2,2,2), child 13 vs parent 10, location (1,2,3), add (1,0,0),
// yaw-90 quat, default SMALL_NUMBER, and a repeated SetLocation.
// Expected observations: RemoveScaling restores unit scale. Relative rewrite
// yields X=3. SetLocation/SetTranslation write GetLocation. AddToTranslation
// adds. SetRotation yields yaw 90. SetScale3D stores (2,3,4). Combined setter
// keeps rotation.
// Boundary/ownership: All listed methods mutate the receiver. RemoveScaling
// default tolerance is SMALL_NUMBER.
bool ObserveRemoveScalingNominal()
{
	FTransform Scaled(FQuat::Identity, FVector(1.0, 0.0, 0.0), FVector(2.0, 2.0, 2.0));
	Scaled.RemoveScaling();
	FTransform Explicit(FQuat::Identity, FVector::ZeroVector, FVector(3.0, 3.0, 3.0));
	Explicit.RemoveScaling(SMALL_NUMBER);
	return Scaled.GetScale3D().Equals(FVector::OneVector) &&
		Explicit.GetScale3D().Equals(FVector::OneVector) &&
		Scaled.GetTranslation().X == 1.0;
}
/** @end */
/**
 * @begin set-location
 * @summary default tolerance is SMALL_NUMBER.
 * @topic Unreal
 */
/**
 * @function ObserveSetLocationNominal
 * @summary default tolerance is SMALL_NUMBER.
 * @covers FTransform.set-location
 * @inputs FTransform values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveSetLocationNominal()
{
	FTransform Transform = FTransform::Identity;
	Transform.SetLocation(FVector(1.0, 2.0, 3.0));
	Transform.SetLocation(FVector(4.0, 5.0, 6.0));
	return Transform.GetLocation().Equals(FVector(4.0, 5.0, 6.0));
}
/** @end */
/**
 * @begin set-translation
 * @summary default tolerance is SMALL_NUMBER.
 * @topic Unreal
 */
/**
 * @function ObserveSetTranslationNominal
 * @summary default tolerance is SMALL_NUMBER.
 * @covers FTransform.set-translation
 * @inputs FTransform values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveSetTranslationNominal()
{
	FTransform Transform = FTransform::Identity;
	Transform.SetTranslation(FVector(1.0, 2.0, 3.0));
	return Transform.GetTranslation().Equals(FVector(1.0, 2.0, 3.0));
}
/** @end */
/**
 * @begin set-rotation
 * @summary default tolerance is SMALL_NUMBER.
 * @topic Unreal
 */
/**
 * @function ObserveSetRotationNominal
 * @summary default tolerance is SMALL_NUMBER.
 * @covers FTransform.set-rotation
 * @inputs FTransform values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveSetRotationNominal()
{
	FTransform Transform = FTransform::Identity;
	Transform.SetRotation(FQuat(FRotator(0.0, 90.0, 0.0)));
	return Transform.Rotator().Equals(FRotator(0.0, 90.0, 0.0));
}
/** @end */
/**
 * @begin set-scale-3-d
 * @summary default tolerance is SMALL_NUMBER.
 * @topic Unreal
 */
/**
 * @function ObserveSetScale3DNominal
 * @summary default tolerance is SMALL_NUMBER.
 * @covers FTransform.set-scale-3-d
 * @inputs FTransform values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveSetScale3DNominal()
{
	FTransform Transform = FTransform::Identity;
	Transform.SetScale3D(FVector(2.0, 3.0, 4.0));
	return Transform.GetScale3D().Equals(FVector(2.0, 3.0, 4.0));
}
/** @end */
/**
 * @begin surface-003
 * @summary Observe FTransform surface 003 behavior.
 * @topic Unreal
 */
/**
 * @function ObserveSurface003Nominal
 * @summary Observe FTransform surface 003 behavior.
 * @covers FTransform.surface-003
 * @inputs FTransform values exercised by this observe
 * @return true when the observe comparison holds
 */
// scale, and
// explicit scale (2,2,2).
// Expected observations: Identity has zero translation and unit scale. Omitted
// scale is OneVector. Explicit scale is stored. Rotation constructors keep
// the supplied translation.
// Boundary/ownership: Identity is a shared constant. Omitted InScale3D is
// FVector::OneVector.
// FTransform::Identity: zero translation, identity rotation, unit scale. Shared constant.
bool ObserveSurface003Nominal()
{
	FTransform Identity = FTransform::Identity;
	return Identity.GetTranslation().IsNearlyZero() &&
		Identity.GetScale3D().Equals(FVector::OneVector) &&
		Identity.GetRotation().Equals(FQuat::Identity);
}
/** @end */
/**
 * @begin FTransform-NamespaceAndGlobalFunctions_01-transform
 * @summary FTransform(Quat/Rotator, Translation, Scale=OneVector): omitted scale is OneVector.
 * @topic Unreal
 */
/**
 * @function ObserveTransformNominal
 * @summary FTransform(Quat/Rotator, Translation, Scale=OneVector): omitted scale is OneVector.
 * @covers FTransform.transform
 * @inputs FTransform values exercised by this observe
 * @return true when the observe comparison holds
 */
// scale, and

bool ObserveTransformNominal()
{
	FTransform FromQuatDefault(FQuat::Identity, FVector(1.0, 2.0, 3.0));
	FTransform FromQuatScale(FQuat::Identity, FVector(1.0, 2.0, 3.0), FVector(2.0, 2.0, 2.0));
	FTransform FromRotDefault(FRotator::ZeroRotator, FVector(1.0, 2.0, 3.0));
	FTransform FromRotScale(FRotator(0.0, 90.0, 0.0), FVector(1.0, 2.0, 3.0), FVector(2.0, 2.0, 2.0));
	return FromQuatDefault.GetScale3D().Equals(FVector::OneVector) &&
		FromRotDefault.GetScale3D().Equals(FVector::OneVector) &&
		FromQuatScale.GetScale3D().Equals(FVector(2.0, 2.0, 2.0)) &&
		FromRotScale.GetScale3D().Equals(FVector(2.0, 2.0, 2.0)) &&
		FromQuatDefault.GetTranslation().Equals(FVector(1.0, 2.0, 3.0)) &&
		FromRotScale.Rotator().Equals(FRotator(0.0, 90.0, 0.0));
}
/** @end */
/**
 * @begin get-maximum-axis-scale
 * @summary Observe the container API.
 * @topic Unreal
 */
/**
 * @function ObserveGetMaximumAxisScaleNominal
 * @summary Observe the container API.
 * @covers FTransform.get-maximum-axis-scale
 * @inputs FTransform values exercised by this observe
 * @return true when the observe comparison holds
 */
// Inputs: Scale (2,3,4), Identity, child translation 13 vs parent 10, same
// rotation/translation with different scale, default KINDA_SMALL_NUMBER.
// Expected observations: Max scale is 4, min is 2. Relative translation X is
// 3. Identity rotation is normalized and valid. EqualsNoScale is true across
// scale; Equals is false. GetLocation matches translation. ContainsNaN is
// false.
// Boundary/ownership: Relative queries return new transforms. Equals uses
// tolerance.
bool ObserveGetMaximumAxisScaleNominal()
{
	FTransform Scaled(FQuat::Identity, FVector::ZeroVector, FVector(2.0, 3.0, 4.0));
	return Scaled.GetMaximumAxisScale() == 4.0 && FTransform::Identity.GetMaximumAxisScale() == 1.0;
}
/** @end */
/**
 * @begin get-minimum-axis-scale
 * @summary tolerance.
 * @topic Unreal
 */
/**
 * @function ObserveGetMinimumAxisScaleNominal
 * @summary tolerance.
 * @covers FTransform.get-minimum-axis-scale
 * @inputs FTransform values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveGetMinimumAxisScaleNominal()
{
	FTransform Scaled(FQuat::Identity, FVector::ZeroVector, FVector(2.0, 3.0, 4.0));
	return Scaled.GetMinimumAxisScale() == 2.0 && FTransform::Identity.GetMinimumAxisScale() == 1.0;
}
/** @end */
/**
 * @begin get-relative-transform
 * @summary tolerance.
 * @topic Unreal
 */
/**
 * @function ObserveGetRelativeTransformNominal
 * @summary tolerance.
 * @covers FTransform.get-relative-transform
 * @inputs FTransform values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveGetRelativeTransformNominal()
{
	FTransform Parent(FVector(10.0, 0.0, 0.0));
	FTransform Child(FVector(13.0, 0.0, 0.0));
	FTransform Relative = Child.GetRelativeTransform(Parent);
	FTransform VsIdentity = Child.GetRelativeTransform(FTransform::Identity);
	return Relative.GetTranslation().Equals(FVector(3.0, 0.0, 0.0)) &&
		VsIdentity.GetTranslation().Equals(FVector(13.0, 0.0, 0.0));
}
/** @end */
/**
 * @begin is-rotation-normalized
 * @summary tolerance.
 * @topic Unreal
 */
/**
 * @function ObserveIsRotationNormalizedNominal
 * @summary tolerance.
 * @covers FTransform.is-rotation-normalized
 * @inputs FTransform values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveIsRotationNormalizedNominal()
{
	FTransform FromRotator(FRotator(0.0, 90.0, 0.0));
	return FTransform::Identity.IsRotationNormalized() && FromRotator.IsRotationNormalized();
}
/** @end */
/**
 * @begin equals-no-scale
 * @summary tolerance.
 * @topic Unreal
 */
/**
 * @function ObserveEqualsNoScaleNominal
 * @summary tolerance.
 * @covers FTransform.equals-no-scale
 * @inputs FTransform values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveEqualsNoScaleNominal()
{
	FTransform Base(FQuat::Identity, FVector(1.0, 2.0, 3.0), FVector::OneVector);
	FTransform Scaled(FQuat::Identity, FVector(1.0, 2.0, 3.0), FVector(2.0, 2.0, 2.0));
	FTransform Moved(FQuat::Identity, FVector(9.0, 0.0, 0.0), FVector::OneVector);
	return Base.EqualsNoScale(Scaled) &&
		Base.EqualsNoScale(Scaled, KINDA_SMALL_NUMBER) &&
		!Base.EqualsNoScale(Moved);
}
/** @end */
/**
 * @begin get-location
 * @summary tolerance.
 * @topic Unreal
 */
/**
 * @function ObserveGetLocationNominal
 * @summary tolerance.
 * @covers FTransform.get-location
 * @inputs FTransform values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveGetLocationNominal()
{
	FTransform Transform(FVector(1.0, 2.0, 3.0));
	return Transform.GetLocation().Equals(FVector(1.0, 2.0, 3.0)) &&
		FTransform::Identity.GetLocation().IsNearlyZero();
}
/** @end */
/**
 * @begin contains-na-n
 * @summary tolerance.
 * @topic Unreal
 */
/**
 * @function ObserveContainsNaNNominal
 * @summary tolerance.
 * @covers FTransform.contains-na-n
 * @inputs FTransform values exercised by this observe
 * @return true when the observe comparison holds
 */
//

bool ObserveContainsNaNNominal()
{
	FTransform Translated(FVector(1.0, 2.0, 3.0));
	return !FTransform::Identity.ContainsNaN() && !Translated.ContainsNaN();
}
/** @end */
/**
 * @begin get-determinant
 * @summary Boundary/ownership: Accessors return copies and do not mutate the transform.
 * @topic Unreal
 */
/**
 * @function ObserveGetDeterminantNominal
 * @summary Boundary/ownership: Accessors return copies and do not mutate the transform.
 * @covers FTransform.get-determinant
 * @inputs FTransform values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveGetDeterminantNominal()
{
	FTransform Scaled(FQuat::Identity, FVector::ZeroVector, FVector(2.0, 3.0, 4.0));
	return FTransform::Identity.GetDeterminant() == 1.0 && Scaled.GetDeterminant() == 24.0;
}
/** @end */
/**
 * @begin get-translation
 * @summary Boundary/ownership: Accessors return copies and do not mutate the transform.
 * @topic Unreal
 */
/**
 * @function ObserveGetTranslationNominal
 * @summary Boundary/ownership: Accessors return copies and do not mutate the transform.
 * @covers FTransform.get-translation
 * @inputs FTransform values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveGetTranslationNominal()
{
	FTransform Transform(FVector(1.0, 2.0, 3.0));
	return Transform.GetTranslation().Equals(FVector(1.0, 2.0, 3.0)) &&
		FTransform::Identity.GetTranslation().IsNearlyZero();
}
/** @end */
/**
 * @begin get-rotation
 * @summary Boundary/ownership: Accessors return copies and do not mutate the transform.
 * @topic Unreal
 */
/**
 * @function ObserveGetRotationNominal
 * @summary Boundary/ownership: Accessors return copies and do not mutate the transform.
 * @covers FTransform.get-rotation
 * @inputs FTransform values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveGetRotationNominal()
{
	FTransform Yaw90(FRotator(0.0, 90.0, 0.0));
	return FTransform::Identity.GetRotation().Equals(FQuat::Identity) &&
		!Yaw90.GetRotation().Equals(FQuat::Identity);
}
/** @end */
/**
 * @begin construction
 * @summary Observe that the default constructor yields the identity.
 * @topic Unreal
 */
/**
 * @function DefaultConstructionIsIdentity
 * @summary Observe that the default constructor yields the identity.
 * @covers FTransform.GeometricConstruction
 * @inputs none
 * @return true when the default equals identity
 */
bool DefaultConstructionIsIdentity()
{
	return TestDefaultConstruction().Equals(FTransform::Identity, 0.001);
}
/** @end */
/**
 * @begin render-transform-null-guard
 * @summary Read a widget render transform and return a code for the matching fields.
 * @topic Unreal
 */
/**
 * @function ReadWidgetTransform
 * @summary Read a widget render transform and return a code for the matching fields.
 * @covers FTransform.RenderTransformNullGuard
 * @inputs a widget
 * @return 1 on match, 10 on translation mismatch, 20 on scale mismatch, 30 on angle mismatch
 */
int ReadWidgetTransform(UWidget Widget)
{
	const FWidgetTransform Transform = Widget.GetRenderTransform();
	if (Transform.Translation.X != 13.5f || Transform.Translation.Y != -9.25f)
	{
		return 10;
	}
	if (Transform.Scale.X != 1.25f || Transform.Scale.Y != 0.75f)
	{
		return 20;
	}
	if (Transform.Angle != 42.0f)
	{
		return 30;
	}
	return 1;
}
/** @end */
/**
 * @begin transform-advanced-methods-and-mutators
 * @summary Compare two transforms that share rotation and translation but differ in scale.
 * @topic Unreal
 */
/**
 * @function CompareNoScale
 * @summary Compare two transforms that share rotation and translation but differ in scale.
 * @covers FTransform.AdvancedMethodsAndMutators
 * @inputs none
 * @return true
 */
bool CompareNoScale()
{
	FTransform A = FTransform(FQuat::Identity, FVector(1, 2, 3), FVector(1, 1, 1));
	FTransform B = FTransform(FQuat::Identity, FVector(1, 2, 3), FVector(4, 5, 6));
	return A.EqualsNoScale(B, 0.001);
}
/** @end */
/**
 * @begin transform-comparison
 * @summary Compare two identity transforms for equality.
 * @topic Unreal
 */
/**
 * @function CompareIdentity
 * @summary Compare two identity transforms for equality.
 * @covers FTransform.Comparison
 * @inputs none
 * @return true
 */
bool CompareIdentity()
{
	FTransform A = FTransform::Identity;
	FTransform B = FTransform::Identity;
	return A.Equals(B);
}
/** @end */
/**
 * @begin transform-composition
 * @summary Observe that two-transform composition matches the native product.
 * @topic Unreal
 */
/**
 * @function ComposeTransformsNominal
 * @summary Observe that two-transform composition matches the native product.
 * @covers FTransform.Composition
 * @inputs none
 * @return true when ComposeTransforms equals T1
 */
bool ComposeTransformsNominal()
{
	FTransform T1 = FTransform(FVector(100, 0, 0));
	FTransform T2 = FTransform(FVector(0, 200, 0));
	return ComposeTransforms().Equals(T1 * T2, 0.001);
}
/** @end */
/**
 * @begin transform-construction
 * @summary Construct a transform from a rotator and a location.
 * @topic Unreal
 */
/**
 * @function DefaultIsIdentity
 * @summary Construct a transform from a rotator and a location.
 * @covers FTransform.Construction
 * @inputs none
 * @return the transform for a ninety degree yaw at (50, 100, 150)
 */
/**
 * Observe that the default constructor yields the identity transform.
 *
 * @Kind Observe
 * @Covers FTransform.Construction
 * @Inputs none
 * @Return true when the default equals the identity constant
 */
UFUNCTION()
bool DefaultIsIdentity()
{
	return ConstructDefault().Equals(FTransform::Identity, 0.001);
}
/** @end */
/**
 * @begin transform-interpolation
 * @summary Observe that the mid-point blend matches the native Blend.
 * @topic Unreal
 */
/**
 * @function BlendTransformsNominal
 * @summary Observe that the mid-point blend matches the native Blend.
 * @covers FTransform.Interpolation
 * @inputs none
 * @return true when BlendTransforms equals the native Blend at 0.5
 */
bool BlendTransformsNominal()
{
	FTransform A = FTransform(FVector(0, 0, 0));
	FTransform B = FTransform(FVector(100, 100, 100));
	FTransform Expected;
	Expected.Blend(A, B, 0.5f);
	return BlendTransforms().Equals(Expected, 0.01);
}
/** @end */
/**
 * @begin transform-inverse
 * @summary Observe that GetInverse matches the native inverse.
 * @topic Unreal
 */
/**
 * @function GetInverseNominal
 * @summary Observe that GetInverse matches the native inverse.
 * @covers FTransform.Inverse
 * @inputs none
 * @return true when GetInverse equals T.Inverse()
 */
bool GetInverseNominal()
{
	FTransform T = FTransform(FVector(100, 200, 300));
	return GetInverse().Equals(T.Inverse(), 0.001);
}
/** @end */
/**
 * @begin transform-member-access
 * @summary Write a yaw-90 rotation onto the identity.
 * @topic Unreal
 */
/**
 * @function GetLocationNominal
 * @summary Write a yaw-90 rotation onto the identity.
 * @covers FTransform.MemberAccess
 * @inputs none
 * @return identity with a ninety degree yaw
 */
UFUNCTION()
bool GetLocationNominal()
{
	return GetLocation() == FVector(100, 200, 300);
}
/** @end */
