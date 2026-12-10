/**
 * @summary FTransform fixture suite part 2 split from FTransform.as.
 * @topic Unreal, CoreStructs, TransformsAndMatrices, GameTest
 */

/**
 * @begin transform-position-and-vector
 * @summary Observe that TransformPosition matches the native conversion.
 * @topic JIT, Deferred
 */
bool TransformPositionNominal()
{
	FTransform T = FTransform(FVector(100, 0, 0));
	return TransformPosition().Equals(T.TransformPosition(FVector(10, 0, 0)), 0.001);
}
/** @end */

/**
 * @begin container-properties
 * @summary WorldStory: BeginPlay fills the array and the map with three transforms each, one per axis.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoverageFTransformContainerActor : AActor
{
	UPROPERTY()
	TArray<FTransform> TransformArray;

	UPROPERTY()
	TMap<int, FTransform> IntToTransformMap;

	/*
	 * WorldStory: BeginPlay fills the array and the map with three transforms each, one per
	 * axis.
	 */
	UFUNCTION(BlueprintOverride)

	void BeginPlay()
	{
		TransformArray.Add(FTransform(FVector(100, 0, 0)));
		TransformArray.Add(FTransform(FVector(0, 200, 0)));
		TransformArray.Add(FTransform(FVector(0, 0, 300)));

		IntToTransformMap.Add(1, FTransform(FVector(10, 0, 0)));
		IntToTransformMap.Add(2, FTransform(FVector(0, 20, 0)));
		IntToTransformMap.Add(3, FTransform(FVector(0, 0, 30)));
	}
/** @end */

/**
 * @begin declaration-defaults
 * @summary Observe that the identity-declared property reads as the identity transform.
 */
UCLASS()
class ACoverageFTransformDefaultsActor : AActor
{
	UPROPERTY()
	FTransform IdentityTransform = FTransform::Identity;

	UPROPERTY()
	FTransform CustomTransform = FTransform(FVector(100, 200, 300));

	UPROPERTY()
	FTransform NoDefaultTransform;

	UPROPERTY()
	FTransform FullTransform = FTransform(FQuat::Identity, FVector(10, 20, 30), FVector(2, 2, 2));

	bool IdentityTransformSpawned()
	{
		if (IdentityTransform.GetLocation().X != 0.0)
		{
			return false;
		}
		if (IdentityTransform.GetLocation().Y != 0.0)
		{
			return false;
		}
		if (IdentityTransform.GetLocation().Z != 0.0)
		{
			return false;
		}
		if (IdentityTransform.GetScale3D().X != 1.0)
		{
			return false;
		}
		if (IdentityTransform.GetScale3D().Y != 1.0)
		{
			return false;
		}
		return IdentityTransform.GetScale3D().Z == 1.0;
	}
/** @end */

/**
 * @begin member-access
 * @summary SetLocation and SetScale3D writing a FTransform UPROPERTY during BeginPlay.
 * @topic BeginPlay
 */
UCLASS()
class ACoverageFTransformMemberActor : AActor
{
	UPROPERTY()
	FTransform MyTransform;

	/*
	 * WorldStory: BeginPlay writes the translation and the scale onto the property.
	 * set to (100, 200, 300) and the scale to (5, 5, 5)
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		MyTransform.SetLocation(FVector(100, 200, 300));
		MyTransform.SetScale3D(FVector(5, 5, 5));
	}
/** @end */

/**
 * @begin write-round-trip
 * @summary Observe that an untouched property is the identity transform.
 */
UCLASS()
class ACoverageFTransformWriteActor : AActor
{
	UPROPERTY()
	FTransform TransformValue;

	bool DefaultEmpty()
	{
		if (TransformValue.GetLocation().X != 0.0)
		{
			return false;
		}
		if (TransformValue.GetLocation().Y != 0.0)
		{
			return false;
		}
		if (TransformValue.GetLocation().Z != 0.0)
		{
			return false;
		}
		return TransformValue.GetScale3D().X == 1.0;
	}
/** @end */

/**
 * @begin function-default-parameters
 * @summary A defaulted transform parameter, exercised both with and without the caller supplying it. C++ executes each entrypoint and checks the value it produces, so those names are part of the contract and are kept verbatim. The.
 * @topic JIT
 */
namespace FTransformTest
{
	// Compose two transforms, where the second defaults to the identity.
	UFUNCTION()
	FTransform ComposeWithDefault(FTransform a, FTransform b = FTransform::Identity)
	{
		return a * b;
	}

	// Compose a transform relying on the parameter default.
	UFUNCTION()
	FTransform ComposeUsingDefault(FTransform a)
	{
		return ComposeWithDefault(a);
	}

	// Observe that an explicitly supplied second argument is used.
	UFUNCTION()
	bool ComposeWithDefaultExplicit()
	{
		FTransform Arg1 = FTransform(FVector(100, 0, 0));
		FTransform Arg2 = FTransform(FVector(0, 100, 0));
		FTransform Expected = Arg1 * Arg2;
		return ComposeWithDefault(Arg1, Arg2).Equals(Expected, 0.01);
	}

	// Observe that the parameter default is applied when the caller omits it.
	UFUNCTION()
	bool ComposeUsingDefaultNominal()
	{
		FTransform Arg1 = FTransform(FVector(100, 200, 300));
		FTransform Expected = Arg1 * FTransform::Identity;
		return ComposeUsingDefault(Arg1).Equals(Expected, 0.01);
	}

	// Observe that composing an identity with the default stays at identity.
	UFUNCTION()
	bool ComposeUsingDefaultIdentityEmpty()
	{
		FTransform Empty = FTransform::Identity;

		if (!ComposeUsingDefault(Empty).Equals(FTransform::Identity, 0.01))
		{
			return false;
		}
		return ComposeUsingDefault(Empty).GetLocation().Equals(FVector::ZeroVector, 0.01);
	}

	// Observe that mutating the returned product leaves the caller's argument alone.
	UFUNCTION()
	bool ComposeUsingDefaultCopyIndependence()
	{
		FTransform Arg1 = FTransform(FVector(100, 200, 300));
		FTransform Result = ComposeUsingDefault(Arg1);
		Result.SetLocation(FVector::ZeroVector);
		return Arg1.GetLocation().Equals(FVector(100, 200, 300), 0.01);
	}
}
/** @end */

/**
 * @begin function-parameters-in
 * @summary A FTransform passed by read-only reference, where the callee reads the translation without taking a copy. C++ executes the entrypoint and checks the value it produces, so the name is part of the contract and is kept.
 * @topic JIT
 */
namespace FTransformTest
{
	// Read the translation of a transform passed by read-only reference.
	UFUNCTION()
	FVector AcceptTransformIn(const FTransform& t)
	{
		return t.GetLocation();
	}

	// Observe that the measured translation matches the expected value.
	UFUNCTION()
	bool AcceptTransformInNominal()
	{
		FTransform Input = FTransform(FVector(50, 100, 150));
		return AcceptTransformIn(Input).Equals(FVector(50, 100, 150), 0.01);
	}

	// Observe that an empty argument reads as the origin.
	UFUNCTION()
	bool AcceptTransformInDefaultEmpty()
	{
		FTransform Empty = FTransform();
		return AcceptTransformIn(Empty).Equals(FVector::ZeroVector, 0.01);
	}

	// Observe that reading through the reference leaves the caller's transform alone.
	UFUNCTION()
	bool AcceptTransformInCopyIndependence()
	{
		FTransform Input = FTransform(FVector(50, 100, 150));
		FVector Result = AcceptTransformIn(Input);
		Result.X = 0.0;
		return Input.GetLocation().Equals(FVector(50, 100, 150), 0.01);
	}
}
/** @end */

/**
 * @begin function-parameters-in-out
 * @summary A FTransform passed by mutable reference and rewritten or mutated in place. C++ executes each entrypoint and checks the value written back, so those names are part of the contract and are kept verbatim. The observers.
 * @topic JIT
 */
namespace FTransformTest
{
	/*
	 * Replace a transform through a mutable reference, keeping rotation and location and
	 * writing a uniform scale of two.
	 */
	UFUNCTION()
	void AssignScaleTransform(FTransform& t)
	{
		t = FTransform(t.GetRotation(), t.GetLocation(), FVector(2, 2, 2));
	}

	// Replace a transform through a mutable reference, adding an offset to its translation.
	UFUNCTION()
	void AssignTranslateTransform(FTransform& t, FVector offset)
	{
		t = FTransform(t.GetRotation(), t.GetLocation() + offset, t.GetScale3D());
	}

	// Write the scale in place through a mutable reference.
	UFUNCTION()
	void MutateScaleTransform(FTransform& t)
	{
		t.SetScale3D(FVector(2, 2, 2));
	}

	// Observe that the caller's transform is reassigned with a uniform scale of two.
	UFUNCTION()
	bool AssignScaleTransformNominal()
	{
		FTransform Value = FTransform(FQuat::Identity, FVector::ZeroVector, FVector(1, 1, 1));
		AssignScaleTransform(Value);
		return Value.GetScale3D().Equals(FVector(2, 2, 2), 0.01);
	}

	// Observe that the caller's translation is offset in place.
	UFUNCTION()
	bool AssignTranslateTransformNominal()
	{
		FTransform Value = FTransform(FVector(10, 20, 30));
		FVector Offset = FVector(5, 10, 15);
		AssignTranslateTransform(Value, Offset);
		return Value.GetLocation().Equals(FVector(15, 30, 45), 0.01);
	}

	// Observe that SetScale3D writes through the mutable reference.
	UFUNCTION()
	bool MutateScaleTransformNominal()
	{
		FTransform Value = FTransform(FQuat::Identity, FVector::ZeroVector, FVector(1, 1, 1));
		MutateScaleTransform(Value);
		return Value.GetScale3D().Equals(FVector(2, 2, 2), 0.01);
	}

	// Observe that an identity scale remains (1, 1, 1) until it is mutated.
	UFUNCTION()
	bool AssignScaleTransformDefaultEmpty()
	{
		FTransform Value = FTransform(FQuat::Identity, FVector::ZeroVector, FVector(1, 1, 1));

		if (!Value.GetScale3D().Equals(FVector(1, 1, 1), 0.01))
		{
			return false;
		}
		return Value.GetLocation().Equals(FVector::ZeroVector, 0.01);
	}

	// Observe that translating in place leaves the offset argument untouched.
	UFUNCTION()
	bool AssignTranslateTransformCopyIndependence()
	{
		FTransform Value = FTransform(FVector(10, 20, 30));
		FVector Offset = FVector(5, 10, 15);
		AssignTranslateTransform(Value, Offset);

		if (!Offset.Equals(FVector(5, 10, 15), 0.01))
		{
			return false;
		}
		return Value.GetLocation().Equals(FVector(15, 30, 45), 0.01);
	}
}
/** @end */

/**
 * @begin function-parameters-out
 * @summary FTransforms written through out parameters, where the callee fills in the caller's variable. C++ executes each entrypoint and checks the values written, so those names are part of the contract and are kept verbatim. The.
 * @topic JIT
 */
namespace FTransformTest
{
	// Write a fixed transform into an out parameter.
	UFUNCTION()
	void WriteTransform(FTransform& t)
	{
		t = FTransform(FVector(100, 200, 300));
	}

	// Write two translations into two out parameters.
	UFUNCTION()
	void WriteMultipleTransforms(FTransform& a, FTransform& b)
	{
		a = FTransform(FVector(10, 0, 0));
		b = FTransform(FVector(0, 20, 0));
	}

	// Observe that the single out parameter receives the written translation.
	UFUNCTION()
	bool WriteTransformNominal()
	{
		FTransform OutValue;
		WriteTransform(OutValue);
		return OutValue.GetLocation().Equals(FVector(100, 200, 300), 0.01);
	}

	// Observe that both out parameters receive their own translation.
	UFUNCTION()
	bool WriteMultipleTransformsNominal()
	{
		FTransform OutA;
		FTransform OutB;
		WriteMultipleTransforms(OutA, OutB);

		if (!OutA.GetLocation().Equals(FVector(10, 0, 0), 0.01))
		{
			return false;
		}
		return OutB.GetLocation().Equals(FVector(0, 20, 0), 0.01);
	}

	// Observe that an out parameter starts empty before it is written.
	UFUNCTION()
	bool WriteTransformDefaultEmpty()
	{
		FTransform OutValue;
		return OutValue.GetLocation().Equals(FVector::ZeroVector, 0.01);
	}

	// Observe that mutating one out value leaves the other untouched.
	UFUNCTION()
	bool WriteMultipleTransformsCopyIndependence()
	{
		FTransform OutA;
		FTransform OutB;
		WriteMultipleTransforms(OutA, OutB);
		OutA.SetLocation(FVector::ZeroVector);
		return OutB.GetLocation().Equals(FVector(0, 20, 0), 0.01);
	}
}
/** @end */

/**
 * @begin function-parameters-value
 * @summary FTransforms passed by value, where the callee receives its own copy. C++ executes each entrypoint and checks the value it produces, so those names are part of the contract and are kept verbatim. The observers cover the.
 * @topic JIT
 */
namespace FTransformTest
{
	// Add a fixed translation to a transform passed by value.
	UFUNCTION()
	FTransform AcceptTransform(FTransform t)
	{
		FTransform Modified = t;
		Modified.AddToTranslation(FVector(100, 0, 0));
		return Modified;
	}

	// Measure the world-space gap between two transforms passed by value.
	UFUNCTION()
	FVector AcceptTwoTransforms(FTransform a, FTransform b)
	{
		FVector PosA = a.TransformPosition(FVector::ZeroVector);
		FVector PosB = b.TransformPosition(FVector::ZeroVector);
		return PosB - PosA;
	}

	// Observe that the offset matches the expected translation.
	UFUNCTION()
	bool AcceptTransformNominal()
	{
		FTransform Input = FTransform(FVector(10, 20, 30));
		return AcceptTransform(Input).GetLocation().Equals(FVector(110, 20, 30), 0.01);
	}

	// Observe that the gap between two origins matches the expected vector.
	UFUNCTION()
	bool AcceptTwoTransformsNominal()
	{
		FTransform A = FTransform(FVector(100, 0, 0));
		FTransform B = FTransform(FVector(400, 0, 0));
		return AcceptTwoTransforms(A, B).Equals(FVector(300, 0, 0), 0.01);
	}

	// Observe that offsetting an identity yields a translation of (100, 0, 0).
	UFUNCTION()
	bool AcceptTransformDefaultIdentity()
	{
		return AcceptTransform(FTransform()).GetLocation().Equals(FVector(100, 0, 0), 0.01);
	}

	// Observe that mutating the returned transform leaves the caller's argument alone.
	UFUNCTION()
	bool AcceptTransformCopyIndependence()
	{
		FTransform Input = FTransform(FVector(10, 20, 30));
		FTransform Result = AcceptTransform(Input);
		Result.SetLocation(FVector::ZeroVector);
		return Input.GetLocation().Equals(FVector(10, 20, 30), 0.01);
	}
}
/** @end */

/**
 * @begin function-return-values
 * @summary Transforms returned from functions: the identity constant, a literal translation, a computed product and an inverse. C++ executes each entrypoint and compares the result with the native equivalent, so those names are.
 * @topic JIT
 */
namespace FTransformTest
{
	// Return the identity constant.
	UFUNCTION()
	FTransform ReturnIdentity()
	{
		return FTransform::Identity;
	}

	// Return a literal translation.
	UFUNCTION()
	FTransform ReturnCustomTransform()
	{
		return FTransform(FVector(50, 100, 150));
	}

	// Return a product of two translations.
	UFUNCTION()
	FTransform ReturnComputedTransform()
	{
		FTransform A = FTransform(FVector(100, 0, 0));
		FTransform B = FTransform(FVector(0, 100, 0));
		return A * B;
	}

	// Return the inverse of a known translation.
	UFUNCTION()
	FTransform ReturnInverse()
	{
		FTransform T = FTransform(FVector(10, 20, 30));
		return T.Inverse();
	}

	// Observe that the identity return matches the identity constant.
	UFUNCTION()
	bool ReturnIdentityNominal()
	{
		return ReturnIdentity().Equals(FTransform::Identity, 0.01);
	}

	// Observe that the literal return keeps its translation.
	UFUNCTION()
	bool ReturnCustomTransformNominal()
	{
		return ReturnCustomTransform().GetLocation().Equals(FVector(50, 100, 150), 0.01);
	}

	// Observe that the computed return matches the native product.
	UFUNCTION()
	bool ReturnComputedTransformNominal()
	{
		FTransform A = FTransform(FVector(100, 0, 0));
		FTransform B = FTransform(FVector(0, 100, 0));
		FTransform Expected = A * B;
		return ReturnComputedTransform().Equals(Expected, 0.01);
	}

	// Observe that the inverse return matches the native inverse.
	UFUNCTION()
	bool ReturnInverseNominal()
	{
		FTransform T = FTransform(FVector(10, 20, 30));
		FTransform Expected = T.Inverse();
		return ReturnInverse().Equals(Expected, 0.01);
	}

	// Observe that a default transform equals the identity return.
	UFUNCTION()
	bool ReturnIdentityDefaultEmpty()
	{
		FTransform Empty = FTransform();

		if (!Empty.Equals(FTransform::Identity, 0.01))
		{
			return false;
		}
		return ReturnIdentity().Equals(Empty, 0.01);
	}

	// Observe that mutating a copy leaves the returned transform untouched.
	UFUNCTION()
	bool ReturnCustomTransformCopyIndependence()
	{
		FTransform Original = ReturnCustomTransform();
		FTransform Copy = Original;
		Copy.SetLocation(FVector::ZeroVector);

		if (!Original.GetLocation().Equals(FVector(50, 100, 150), 0.01))
		{
			return false;
		}
		return Copy.GetLocation().Equals(FVector::ZeroVector, 0.01);
	}
}
/** @end */
