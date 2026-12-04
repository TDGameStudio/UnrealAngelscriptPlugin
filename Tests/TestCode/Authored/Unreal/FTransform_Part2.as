/**
 * @version v1
 * @summary FTransform fixture suite part 2 split from FTransform.as.
 * @topic Unreal
 * @topic FTransform
 */
/**
 * @begin transform-position-and-vector
 * @summary Observe that TransformPosition matches the native conversion.
 * @topic Unreal
 */
/**
 * @function TransformPositionNominal
 * @summary Observe that TransformPosition matches the native conversion.
 * @covers FTransform.PositionAndVector
 * @inputs none
 * @return true when the result equals the native TransformPosition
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
 * @topic Unreal
 */
/**
 * @function BeginPlay
 * @summary WorldStory: BeginPlay fills the array and the map with three transforms each, one per axis.
 * @covers FTransform.ContainerProperties
 * @inputs none
 * @return three entries in each container
 */
UCLASS()
class ACoverageFTransformContainerActor : AActor
{
	UPROPERTY()
	TArray<FTransform> TransformArray;

	UPROPERTY()
	TMap<int, FTransform> IntToTransformMap;

	/**
	 * WorldStory: BeginPlay fills the array and the map with three transforms each, one per
	 * axis.
	 *
	 * @Kind WorldStory
	 * @Covers FTransform.ContainerProperties
	 * @Inputs none
	 * @Return three entries in each container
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
 * @topic Unreal
 */
/**
 * @function IdentityTransformSpawned
 * @summary Observe that the identity-declared property reads as the identity transform.
 * @covers FTransform.DeclarationDefaults
 * @inputs none
 * @return true when the translation is the origin and the scale is all ones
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
 * @topic Unreal
 */
/**
 * @function BeginPlay
 * @summary SetLocation and SetScale3D writing a FTransform UPROPERTY during BeginPlay.
 * @covers FTransform.member-access
 * @inputs FTransform values for this case
 * @return true when the observe comparison holds
 */
UCLASS()
class ACoverageFTransformMemberActor : AActor
{
	UPROPERTY()
	FTransform MyTransform;

	/**
	 * WorldStory: BeginPlay writes the translation and the scale onto the property.
	 *
	 * @Kind WorldStory
	 * @Covers FTransform.MemberAccess
	 * @Inputs none
	 * @Return the translation

 set to (100, 200, 300) and the scale to (5, 5, 5)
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
 * @topic Unreal
 */
/**
 * @function DefaultEmpty
 * @summary Observe that an untouched property is the identity transform.
 * @covers FTransform.WriteRoundTrip
 * @inputs none
 * @return true when the translation is the origin and the scale is one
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
 * @topic Unreal
 */
namespace FTransformTest
{
	/**
	 * Compose two transforms, where the second defaults to the identity.
	 *
	 * @Kind Observe
	 * @Covers FTransform.FunctionDefaultParameters
	 * @Inputs a transform and an optional second transform
	 * @Return the product of the two
	 * @Param a the first transform
	 * @Param b the second transform, defaulting to identity
	 */
	UFUNCTION()
	FTransform ComposeWithDefault(FTransform a, FTransform b = FTransform::Identity)
	{
		return a * b;
	}

	/**
	 * Compose a transform relying on the parameter default.
	 *
	 * @Kind Observe
	 * @Covers FTransform.FunctionDefaultParameters
	 * @Inputs a transform
	 * @Return the transform composed with identity
	 * @Param a the transform to compose
	 */
	UFUNCTION()
	FTransform ComposeUsingDefault(FTransform a)
	{
		return ComposeWithDefault(a);
	}

	/**
	 * Observe that an explicitly supplied second argument is used.
	 *
	 * @Kind Observe
	 * @Covers FTransform.FunctionDefaultParameters
	 * @Inputs none
	 * @Return true when the product equals A * B
	 */
	UFUNCTION()
	bool ComposeWithDefaultExplicit()
	{
		FTransform Arg1 = FTransform(FVector(100, 0, 0));
		FTransform Arg2 = FTransform(FVector(0, 100, 0));
		FTransform Expected = Arg1 * Arg2;
		return ComposeWithDefault(Arg1, Arg2).Equals(Expected, 0.01);
	}

	/**
	 * Observe that the parameter default is applied when the caller omits it.
	 *
	 * @Kind Observe
	 * @Covers FTransform.FunctionDefaultParameters
	 * @Inputs none
	 * @Return true when the product equals A * Identity
	 */
	UFUNCTION()
	bool ComposeUsingDefaultNominal()
	{
		FTransform Arg1 = FTransform(FVector(100, 200, 300));
		FTransform Expected = Arg1 * FTransform::Identity;
		return ComposeUsingDefault(Arg1).Equals(Expected, 0.01);
	}

	/**
	 * Observe that composing an identity with the default stays at identity.
	 *
	 * @Kind Observe
	 * @Covers FTransform.FunctionDefaultParameters
	 * @Inputs a default-constructed transform
	 * @Return true when the product is identity with a zero location
	 * @Boundary default value
	 */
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

	/**
	 * Observe that mutating the returned product leaves the caller's argument alone.
	 *
	 * @Kind Observe
	 * @Covers FTransform.FunctionDefaultParameters
	 * @Inputs a transform and the mutated product built from it
	 * @Return true when the argument still reads (100, 200, 300)
	 * @Boundary copy independence
	 */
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
 * @topic Unreal
 */
namespace FTransformTest
{
	/**
	 * Read the translation of a transform passed by read-only reference.
	 *
	 * @Kind Observe
	 * @Covers FTransform.FunctionParametersIn
	 * @Inputs a transform
	 * @Return the translation of the transform
	 * @Param t the transform to read
	 */
	UFUNCTION()
	FVector AcceptTransformIn(FTransform&in t)
	{
		return t.GetLocation();
	}

	/**
	 * Observe that the measured translation matches the expected value.
	 *
	 * @Kind Observe
	 * @Covers FTransform.FunctionParametersIn
	 * @Inputs none
	 * @Return true when the translation is (50, 100, 150)
	 */
	UFUNCTION()
	bool AcceptTransformInNominal()
	{
		FTransform Input = FTransform(FVector(50, 100, 150));
		return AcceptTransformIn(Input).Equals(FVector(50, 100, 150), 0.01);
	}

	/**
	 * Observe that an empty argument reads as the origin.
	 *
	 * @Kind Observe
	 * @Covers FTransform.FunctionParametersIn
	 * @Inputs a default-constructed transform
	 * @Return true when the translation is the zero vector
	 * @Boundary default value
	 */
	UFUNCTION()
	bool AcceptTransformInDefaultEmpty()
	{
		FTransform Empty = FTransform();
		return AcceptTransformIn(Empty).Equals(FVector::ZeroVector, 0.01);
	}

	/**
	 * Observe that reading through the reference leaves the caller's transform alone.
	 *
	 * @Kind Observe
	 * @Covers FTransform.FunctionParametersIn
	 * @Inputs a transform read through the reference
	 * @Return true when the argument still reads (50, 100, 150)
	 * @Boundary copy independence
	 */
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
 * @topic Unreal
 */
namespace FTransformTest
{
	/**
	 * Replace a transform through a mutable reference, keeping rotation and location and
	 * writing a uniform scale of two.
	 *
	 * @Kind Action
	 * @Covers FTransform.FunctionParametersInOut
	 * @Inputs a transform
	 * @Return the transform reassigned with scale (2, 2, 2)
	 * @Param t the transform to replace
	 */
	UFUNCTION()
	void AssignScaleTransform(FTransform&inout t)
	{
		t = FTransform(t.GetRotation(), t.GetLocation(), FVector(2, 2, 2));
	}

	/**
	 * Replace a transform through a mutable reference, adding an offset to its translation.
	 *
	 * @Kind Action
	 * @Covers FTransform.FunctionParametersInOut
	 * @Inputs a transform and an offset
	 * @Return the transform reassigned with the offset added to its location
	 * @Param t the transform to replace
	 * @Param offset the translation to add
	 */
	UFUNCTION()
	void AssignTranslateTransform(FTransform&inout t, FVector offset)
	{
		t = FTransform(t.GetRotation(), t.GetLocation() + offset, t.GetScale3D());
	}

	/**
	 * Write the scale in place through a mutable reference.
	 *
	 * @Kind Action
	 * @Covers FTransform.FunctionParametersInOut
	 * @Inputs a transform
	 * @Return the transform with scale set to (2, 2, 2)
	 * @Param t the transform to mutate
	 */
	UFUNCTION()
	void MutateScaleTransform(FTransform&inout t)
	{
		t.SetScale3D(FVector(2, 2, 2));
	}

	/**
	 * Observe that the caller's transform is reassigned with a uniform scale of two.
	 *
	 * @Kind Observe
	 * @Covers FTransform.FunctionParametersInOut
	 * @Inputs none
	 * @Return true when the scale reads (2, 2, 2)
	 */
	UFUNCTION()
	bool AssignScaleTransformNominal()
	{
		FTransform Value = FTransform(FQuat::Identity, FVector::ZeroVector, FVector(1, 1, 1));
		AssignScaleTransform(Value);
		return Value.GetScale3D().Equals(FVector(2, 2, 2), 0.01);
	}

	/**
	 * Observe that the caller's translation is offset in place.
	 *
	 * @Kind Observe
	 * @Covers FTransform.FunctionParametersInOut
	 * @Inputs none
	 * @Return true when the location reads (15, 30, 45)
	 */
	UFUNCTION()
	bool AssignTranslateTransformNominal()
	{
		FTransform Value = FTransform(FVector(10, 20, 30));
		FVector Offset = FVector(5, 10, 15);
		AssignTranslateTransform(Value, Offset);
		return Value.GetLocation().Equals(FVector(15, 30, 45), 0.01);
	}

	/**
	 * Observe that SetScale3D writes through the mutable reference.
	 *
	 * @Kind Observe
	 * @Covers FTransform.FunctionParametersInOut
	 * @Inputs none
	 * @Return true when the scale reads (2, 2, 2)
	 */
	UFUNCTION()
	bool MutateScaleTransformNominal()
	{
		FTransform Value = FTransform(FQuat::Identity, FVector::ZeroVector, FVector(1, 1, 1));
		MutateScaleTransform(Value);
		return Value.GetScale3D().Equals(FVector(2, 2, 2), 0.01);
	}

	/**
	 * Observe that an identity scale remains (1, 1, 1) until it is mutated.
	 *
	 * @Kind Observe
	 * @Covers FTransform.FunctionParametersInOut
	 * @Inputs a default-scale transform
	 * @Return true when the scale is (1, 1, 1) and the location is zero
	 * @Boundary default value
	 */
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

	/**
	 * Observe that translating in place leaves the offset argument untouched.
	 *
	 * @Kind Observe
	 * @Covers FTransform.FunctionParametersInOut
	 * @Inputs a transform and an offset
	 * @Return true when the offset still reads (5, 10, 15) and the location is (15, 30, 45)
	 * @Boundary copy independence
	 */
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
 * @topic Unreal
 */
namespace FTransformTest
{
	/**
	 * Write a fixed transform into an out parameter.
	 *
	 * @Kind Action
	 * @Covers FTransform.FunctionParametersOut
	 * @Inputs none
	 * @Return the out parameter filled with FTransform(FVector(100, 200, 300))
	 * @Param t the transform to write into
	 */
	UFUNCTION()
	void WriteTransform(FTransform&out t)
	{
		t = FTransform(FVector(100, 200, 300));
	}

	/**
	 * Write two translations into two out parameters.
	 *
	 * @Kind Action
	 * @Covers FTransform.FunctionParametersOut
	 * @Inputs none
	 * @Return the first out parameter as (10, 0, 0), the second as (0, 20, 0)
	 * @Param a the first transform to write into
	 * @Param b the second transform to write into
	 */
	UFUNCTION()
	void WriteMultipleTransforms(FTransform&out a, FTransform&out b)
	{
		a = FTransform(FVector(10, 0, 0));
		b = FTransform(FVector(0, 20, 0));
	}

	/**
	 * Observe that the single out parameter receives the written translation.
	 *
	 * @Kind Observe
	 * @Covers FTransform.FunctionParametersOut
	 * @Inputs none
	 * @Return true when the out value reads (100, 200, 300)
	 */
	UFUNCTION()
	bool WriteTransformNominal()
	{
		FTransform OutValue;
		WriteTransform(OutValue);
		return OutValue.GetLocation().Equals(FVector(100, 200, 300), 0.01);
	}

	/**
	 * Observe that both out parameters receive their own translation.
	 *
	 * @Kind Observe
	 * @Covers FTransform.FunctionParametersOut
	 * @Inputs none
	 * @Return true when the first reads (10, 0, 0) and the second (0, 20, 0)
	 */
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

	/**
	 * Observe that an out parameter starts empty before it is written.
	 *
	 * @Kind Observe
	 * @Covers FTransform.FunctionParametersOut
	 * @Inputs an uninitialised out value
	 * @Return true when the translation is the zero vector
	 * @Boundary default value
	 */
	UFUNCTION()
	bool WriteTransformDefaultEmpty()
	{
		FTransform OutValue;
		return OutValue.GetLocation().Equals(FVector::ZeroVector, 0.01);
	}

	/**
	 * Observe that mutating one out value leaves the other untouched.
	 *
	 * @Kind Observe
	 * @Covers FTransform.FunctionParametersOut
	 * @Inputs two out values, the first mutated afterwards
	 * @Return true when the second still reads (0, 20, 0)
	 * @Boundary copy independence
	 */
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
 * @topic Unreal
 */
namespace FTransformTest
{
	/**
	 * Add a fixed translation to a transform passed by value.
	 *
	 * @Kind Observe
	 * @Covers FTransform.FunctionParametersValue
	 * @Inputs a transform
	 * @Return the transform with (100, 0, 0) added to its translation
	 * @Param t the transform to offset
	 */
	UFUNCTION()
	FTransform AcceptTransform(FTransform t)
	{
		FTransform Modified = t;
		Modified.AddToTranslation(FVector(100, 0, 0));
		return Modified;
	}

	/**
	 * Measure the world-space gap between two transforms passed by value.
	 *
	 * @Kind Observe
	 * @Covers FTransform.FunctionParametersValue
	 * @Inputs two transforms
	 * @Return the difference of their transformed origins
	 * @Param a the first transform
	 * @Param b the second transform
	 */
	UFUNCTION()
	FVector AcceptTwoTransforms(FTransform a, FTransform b)
	{
		FVector PosA = a.TransformPosition(FVector::ZeroVector);
		FVector PosB = b.TransformPosition(FVector::ZeroVector);
		return PosB - PosA;
	}

	/**
	 * Observe that the offset matches the expected translation.
	 *
	 * @Kind Observe
	 * @Covers FTransform.FunctionParametersValue
	 * @Inputs none
	 * @Return true when the result location is (110, 20, 30)
	 */
	UFUNCTION()
	bool AcceptTransformNominal()
	{
		FTransform Input = FTransform(FVector(10, 20, 30));
		return AcceptTransform(Input).GetLocation().Equals(FVector(110, 20, 30), 0.01);
	}

	/**
	 * Observe that the gap between two origins matches the expected vector.
	 *
	 * @Kind Observe
	 * @Covers FTransform.FunctionParametersValue
	 * @Inputs none
	 * @Return true when the gap is (300, 0, 0)
	 */
	UFUNCTION()
	bool AcceptTwoTransformsNominal()
	{
		FTransform A = FTransform(FVector(100, 0, 0));
		FTransform B = FTransform(FVector(400, 0, 0));
		return AcceptTwoTransforms(A, B).Equals(FVector(300, 0, 0), 0.01);
	}

	/**
	 * Observe that offsetting an identity yields a translation of (100, 0, 0).
	 *
	 * @Kind Observe
	 * @Covers FTransform.FunctionParametersValue
	 * @Inputs a default-constructed transform
	 * @Return true when the result location is (100, 0, 0)
	 * @Boundary default value
	 */
	UFUNCTION()
	bool AcceptTransformDefaultIdentity()
	{
		return AcceptTransform(FTransform()).GetLocation().Equals(FVector(100, 0, 0), 0.01);
	}

	/**
	 * Observe that mutating the returned transform leaves the caller's argument alone.
	 *
	 * @Kind Observe
	 * @Covers FTransform.FunctionParametersValue
	 * @Inputs a transform and the mutated result of passing it in
	 * @Return true when the argument still reads (10, 20, 30)
	 * @Boundary copy independence
	 */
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
 * @topic Unreal
 */
namespace FTransformTest
{
	/**
	 * Return the identity constant.
	 *
	 * @Kind Observe
	 * @Covers FTransform.FunctionReturnValues
	 * @Inputs none
	 * @Return FTransform::Identity
	 */
	UFUNCTION()
	FTransform ReturnIdentity()
	{
		return FTransform::Identity;
	}

	/**
	 * Return a literal translation.
	 *
	 * @Kind Observe
	 * @Covers FTransform.FunctionReturnValues
	 * @Inputs none
	 * @Return FTransform(FVector(50, 100, 150))
	 */
	UFUNCTION()
	FTransform ReturnCustomTransform()
	{
		return FTransform(FVector(50, 100, 150));
	}

	/**
	 * Return a product of two translations.
	 *
	 * @Kind Observe
	 * @Covers FTransform.FunctionReturnValues
	 * @Inputs none
	 * @Return A * B for (100, 0, 0) and (0, 100, 0)
	 */
	UFUNCTION()
	FTransform ReturnComputedTransform()
	{
		FTransform A = FTransform(FVector(100, 0, 0));
		FTransform B = FTransform(FVector(0, 100, 0));
		return A * B;
	}

	/**
	 * Return the inverse of a known translation.
	 *
	 * @Kind Observe
	 * @Covers FTransform.FunctionReturnValues
	 * @Inputs none
	 * @Return the inverse of FTransform(FVector(10, 20, 30))
	 */
	UFUNCTION()
	FTransform ReturnInverse()
	{
		FTransform T = FTransform(FVector(10, 20, 30));
		return T.Inverse();
	}

	/**
	 * Observe that the identity return matches the identity constant.
	 *
	 * @Kind Observe
	 * @Covers FTransform.FunctionReturnValues
	 * @Inputs none
	 * @Return true when the result equals identity
	 */
	UFUNCTION()
	bool ReturnIdentityNominal()
	{
		return ReturnIdentity().Equals(FTransform::Identity, 0.01);
	}

	/**
	 * Observe that the literal return keeps its translation.
	 *
	 * @Kind Observe
	 * @Covers FTransform.FunctionReturnValues
	 * @Inputs none
	 * @Return true when the location is (50, 100, 150)
	 */
	UFUNCTION()
	bool ReturnCustomTransformNominal()
	{
		return ReturnCustomTransform().GetLocation().Equals(FVector(50, 100, 150), 0.01);
	}

	/**
	 * Observe that the computed return matches the native product.
	 *
	 * @Kind Observe
	 * @Covers FTransform.FunctionReturnValues
	 * @Inputs none
	 * @Return true when the result equals A * B
	 */
	UFUNCTION()
	bool ReturnComputedTransformNominal()
	{
		FTransform A = FTransform(FVector(100, 0, 0));
		FTransform B = FTransform(FVector(0, 100, 0));
		FTransform Expected = A * B;
		return ReturnComputedTransform().Equals(Expected, 0.01);
	}

	/**
	 * Observe that the inverse return matches the native inverse.
	 *
	 * @Kind Observe
	 * @Covers FTransform.FunctionReturnValues
	 * @Inputs none
	 * @Return true when the result equals Inverse of (10, 20, 30)
	 */
	UFUNCTION()
	bool ReturnInverseNominal()
	{
		FTransform T = FTransform(FVector(10, 20, 30));
		FTransform Expected = T.Inverse();
		return ReturnInverse().Equals(Expected, 0.01);
	}

	/**
	 * Observe that a default transform equals the identity return.
	 *
	 * @Kind Observe
	 * @Covers FTransform.FunctionReturnValues
	 * @Inputs a default-constructed transform
	 * @Return true when it equals identity and the identity return
	 * @Boundary default value
	 */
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

	/**
	 * Observe that mutating a copy leaves the returned transform untouched.
	 *
	 * @Kind Observe
	 * @Covers FTransform.FunctionReturnValues
	 * @Inputs the returned transform and a mutated copy of it
	 * @Return true when the original still reads (50, 100, 150) and the copy is zero
	 * @Boundary copy independence
	 */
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
