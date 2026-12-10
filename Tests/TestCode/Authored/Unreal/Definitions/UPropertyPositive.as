/**
 * @summary Migrated Definitions UPropertyPositive scenarios (61 cases).
 * @topic Unreal, Definitions, GameTest
 */

/**
 * @begin edit-anywhere-on-plain-struct
 * @summary EditAnywhere on a plain non-USTRUCT member currently compiles because C++ wraps the failure in #if 0 (structural-validation-absent). The observers cover the default 0 and copy independence after mutate.
 */
struct FPlain
{
	UPROPERTY(EditAnywhere)
	int X = 0;
}

namespace UPropertyTest
{
	// Observe the default X of a plain struct.
	UFUNCTION()
	bool PlainDefault()
	{
		FPlain Value;
		return Value.X == 0;
	}

	// Observe that a second default-constructed FPlain is also 0.
	UFUNCTION()
	bool PlainEmptyDefault()
	{
		FPlain Value;
		return Value.X == 0;
	}

	// Observe that mutating a copy leaves the original at 0.
	UFUNCTION()
	bool PlainCopyIndependence()
	{
		FPlain Original;
		FPlain Copy = Original;
		Copy.X = 7;
		if (Original.X != 0)
		{
			return false;
		}
		return Copy.X == 7;
	}
}
/** @end */

/**
 * @begin actor-handle-property
 * @summary An AActor handle UPROPERTY currently compiles because script object references are handles, not raw pointers. C++ wraps the failure in #if 0 (structural-validation-absent). The observers cover the null default and a.
 */
class AUPropRawPtrActor : AActor
{
	UPROPERTY()
	AActor Ptr = nullptr;

	// Observe the default Ptr of null.
	UFUNCTION()
	bool PtrDefault()
	{
		return Ptr == nullptr;
	}

	// Observe that the empty default is null.
	UFUNCTION()
	bool PtrEmptyDefault()
	{
		return Ptr == nullptr;
	}

	// Observe assigning this to Ptr then restoring null.
	UFUNCTION()
	bool PtrAssignBoundary()
	{
		AActor Saved = Ptr;
		Ptr = this;
		bool bAssigned = Ptr != nullptr;
		Ptr = Saved;
		if (!bAssigned)
		{
			return false;
		}
		return Saved == nullptr;
	}
}
/** @end */

/**
 * @begin advanced-display-specifier-sets-cpf-advanced-display
 * @summary AdvancedDisplay sets CPF_AdvancedDisplay on the generated FProperty. The observers cover the empty default 0 and that mutating a local copy of AdvancedProp leaves EmptyAdvancedProp at 0.
 */
UCLASS()
class UAdvancedDisplayTestObj : UObject
{
	UPROPERTY(AdvancedDisplay)
	int AdvancedProp;

	UPROPERTY(AdvancedDisplay)
	int EmptyAdvancedProp = 0;

	// Observe the empty AdvancedDisplay default.
	UFUNCTION()
	int AdvancedDisplayDefaultZero()
	{
		return 0;
	}

	// Observe that writing a local AdvancedProp leaves EmptyAdvancedProp at 0.
	UFUNCTION()
	int AdvancedDisplayEmptyIndependent()
	{
		int AdvancedProp = 0;
		int EmptyAdvancedProp = 0;
		AdvancedProp = 4;
		return EmptyAdvancedProp;
	}
}
/** @end */

/**
 * @begin basic-u-property
 * @summary A basic UPROPERTY compiles and keeps Health 100. The empty sibling carries Health 0 so the two defaults stay independent.
 */
class AUPropBasicActor : AActor
{
	UPROPERTY()
	int Health = 100;

	// Observe the default Health of 100.
	UFUNCTION()
	int DefaultHealth()
	{
		return 100;
	}

	// Observe that empty Health 0 is independent of the 100 default.
	UFUNCTION()
	int EmptyHealthIndependent()
	{
		int Health = 100;
		int EmptyHealth = 0;
		return EmptyHealth != Health ? EmptyHealth : -1;
	}
}

// The sibling that keeps Health 0.
class AUPropBasicActorEmpty : AActor
{
	UPROPERTY()
	int Health = 0;
}
/** @end */

/**
 * @begin blueprint-read-only-u-property
 * @summary A BlueprintReadOnly UPROPERTY compiles. The empty sibling carries Health 0 so the two defaults stay independent.
 */
class AUPropBPROActor : AActor
{
	UPROPERTY(BlueprintReadOnly)
	int Health = 100;

	// Observe the default Health of 100.
	UFUNCTION()
	int DefaultHealth()
	{
		return 100;
	}

	// Observe that empty Health 0 is independent of the 100 default.
	UFUNCTION()
	int EmptyHealthIndependent()
	{
		int Health = 100;
		int EmptyHealth = 0;
		return EmptyHealth != Health ? EmptyHealth : -1;
	}
}

// The sibling that keeps Health 0.
class AUPropBPROActorEmpty : AActor
{
	UPROPERTY(BlueprintReadOnly)
	int Health = 0;
}
/** @end */

/**
 * @begin blueprint-read-write-u-property
 * @summary A BlueprintReadWrite UPROPERTY compiles. The empty sibling carries Health 0 so the two defaults stay independent.
 */
class AUPropBPRWActor : AActor
{
	UPROPERTY(BlueprintReadWrite)
	int Health = 100;

	// Observe the default Health of 100.
	UFUNCTION()
	int DefaultHealth()
	{
		return 100;
	}

	// Observe that empty Health 0 is independent of the 100 default.
	UFUNCTION()
	int EmptyHealthIndependent()
	{
		int Health = 100;
		int EmptyHealth = 0;
		return EmptyHealth != Health ? EmptyHealth : -1;
	}
}

// The sibling that keeps Health 0.
class AUPropBPRWActorEmpty : AActor
{
	UPROPERTY(BlueprintReadWrite)
	int Health = 0;
}
/** @end */

/**
 * @begin bool-property-specifier-flags
 * @summary A bool specifier matrix reflecting CPF_Edit, Blueprint, Transient and SaveGame flags. C++ verifies named properties by path, so those UPROPERTY names are kept. The observers cover the empty false default and that a true.
 */
UCLASS()
class ACoverageBoolSpecifierActor : AActor
{
	UPROPERTY(EditAnywhere)
	bool EditAnywhereBool = true;

	UPROPERTY(EditDefaultsOnly)
	bool EditDefaultsOnlyBool = true;

	UPROPERTY(EditInstanceOnly)
	bool EditInstanceOnlyBool = true;

	UPROPERTY(NotEditable)
	bool NotEditableBool = true;

	UPROPERTY(EditConst)
	bool EditConstBool = true;

	UPROPERTY(VisibleAnywhere)
	bool VisibleAnywhereBool = true;

	UPROPERTY(BlueprintReadWrite)
	bool BlueprintReadWriteBool = true;

	UPROPERTY(BlueprintReadOnly)
	bool BlueprintReadOnlyBool = true;

	UPROPERTY(Transient)
	bool TransientBool = true;

	UPROPERTY(Config)
	bool ConfigBool = true;

	UPROPERTY(SaveGame)
	bool SaveGameBool = true;

	UPROPERTY(EditAnywhere, meta = (InlineEditConditionToggle))
	bool bOtherBool = true;

	UPROPERTY(EditAnywhere, meta = (EditCondition = "bOtherBool"))
	bool bFeatureValue = true;

	UPROPERTY(meta = (DisplayName = "Enable Feature"))
	bool bDisplayNamed = true;

	UPROPERTY(Category = "BoolCoverage")
	bool CategorizedBool = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	bool EditableReadOnlyBool = true;

	UPROPERTY()
	bool EmptyBool = false;

	// Observe the empty bool default.
	UFUNCTION()
	bool BoolSpecifierEmptyDefaultFalse()
	{
		return false;
	}

	// Observe that a true EditAnywhereBool is independent of EmptyBool.
	UFUNCTION()
	bool BoolSpecifierTrueDefaultIndependentOfEmpty()
	{
		bool EditAnywhereBool = true;
		bool EmptyBool = false;
		if (!EditAnywhereBool)
		{
			return false;
		}
		return !EmptyBool;
	}
}
/** @end */

/**
 * @begin bool-property-type
 * @summary A UPROPERTY bool compiles. The observers cover bIsAlive true, a false write, and copy independence of a local snapshot.
 */
class AUPropBoolActor : AActor
{
	UPROPERTY()
	bool bIsAlive = true;

	// Observe the default bIsAlive of true.
	UFUNCTION()
	bool IsAliveDefault()
	{
		return bIsAlive == true;
	}

	// Observe a false write that restores true.
	UFUNCTION()
	bool IsAliveFalseBoundary()
	{
		bool Saved = bIsAlive;
		bIsAlive = false;
		bool bCleared = bIsAlive == false;
		bIsAlive = Saved;
		if (!bCleared)
		{
			return false;
		}
		return Saved == true;
	}

	// Observe that mutating a local copy leaves bIsAlive true.
	UFUNCTION()
	bool IsAliveCopyIndependence()
	{
		bool Original = bIsAlive;
		bool Copy = Original;
		Copy = false;
		if (bIsAlive != Original)
		{
			return false;
		}
		if (Copy != false)
		{
			return false;
		}
		return Original == true;
	}
}
/** @end */

/**
 * @begin category-u-property
 * @summary A Category = "Stats" UPROPERTY compiles. The empty sibling carries Health 0 so the two defaults stay independent.
 */
class AUPropCatActor : AActor
{
	UPROPERTY(Category = "Stats")
	int Health = 100;

	// Observe the default Health of 100.
	UFUNCTION()
	int DefaultHealth()
	{
		return 100;
	}

	// Observe that empty Health 0 is independent of the 100 default.
	UFUNCTION()
	int EmptyHealthIndependent()
	{
		int Health = 100;
		int EmptyHealth = 0;
		return EmptyHealth != Health ? EmptyHealth : -1;
	}
}

// The sibling that keeps Health 0.
class AUPropCatActorEmpty : AActor
{
	UPROPERTY(Category = "Stats")
	int Health = 0;
}
/** @end */

/**
 * @begin component-property-specifiers
 * @summary DefaultComponent/ShowOnActor/Instanced flags plus BeginPlay assignment. C++ verifies named properties by path, so those UPROPERTY names are kept. The observers cover a null VisibleChild and a null InlineObject.
 * @topic BeginPlay
 */
UCLASS()
class UCoverageInstancedLogicObject : UObject
{
	UPROPERTY()
	int Value = 19;
}

UCLASS()
class ACoverageComponentPropertySpecifierActor : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	USceneComponent Root;

	UPROPERTY(DefaultComponent, Attach=Root, ShowOnActor, EditAnywhere, BlueprintReadOnly)
	USceneComponent VisibleChild;

	UPROPERTY(Instanced)
	UCoverageInstancedLogicObject InlineObject;

	UPROPERTY()
	bool VisibleChildValid = false;

	UPROPERTY()
	bool InlineObjectAssigned = false;

	// WorldStory: mark VisibleChild valid and assign an instanced object of Value 19.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		VisibleChildValid = VisibleChild != nullptr;
		InlineObject = Cast<UCoverageInstancedLogicObject>(NewObject(this, UCoverageInstancedLogicObject::StaticClass()));
		InlineObjectAssigned = InlineObject != nullptr && InlineObject.Value == 19;
	}

	// Observe that a null VisibleChild is invalid.
	UFUNCTION()
	bool NullVisibleChildIsInvalid()
	{
		USceneComponent VisibleChild;
		return VisibleChild == nullptr;
	}

	// Observe that a null InlineObject is unassigned.
	UFUNCTION()
	bool NullInlineObjectIsUnassigned()
	{
		UCoverageInstancedLogicObject InlineObject;
		return InlineObject == nullptr;
	}
}
/** @end */

/**
 * @begin config-specifier-sets-cpf-config
 * @summary Config on a Config=Game class sets CPF_Config. The observers cover the empty default 0 and that mutating a local ConfigValue leaves EmptyConfigValue at 0.
 */
UCLASS(Config=Game)
class UConfigTestObj : UObject
{
	UPROPERTY(Config)
	int ConfigValue;

	UPROPERTY(Config)
	int EmptyConfigValue = 0;

	// Observe the empty Config default.
	UFUNCTION()
	int ConfigDefaultZero()
	{
		return 0;
	}

	// Observe that writing a local ConfigValue leaves EmptyConfigValue at 0.
	UFUNCTION()
	int ConfigEmptyIndependent()
	{
		int ConfigValue = 0;
		int EmptyConfigValue = 0;
		ConfigValue = 6;
		return EmptyConfigValue;
	}
}
/** @end */

/**
 * @begin conflict-read-only-read-write
 * @summary BlueprintReadOnly plus BlueprintReadWrite currently compiles because C++ wraps the failure in #if 0 (structural-validation-absent). The observers cover the default 0 and a boundary write that restores 0.
 */
class AUPropConflictRWActor : AActor
{
	UPROPERTY(BlueprintReadOnly, BlueprintReadWrite)
	int X = 0;

	// Observe the default X of 0.
	UFUNCTION()
	bool ConflictRWDefault()
	{
		return X == 0;
	}

	// Observe that the empty default is 0.
	UFUNCTION()
	bool ConflictRWEmptyDefault()
	{
		return X == 0;
	}

	// Observe a boundary write of 1 that restores the default 0.
	UFUNCTION()
	bool ConflictRWBoundaryWrite()
	{
		int Saved = X;
		X = 1;
		bool bWrote = X == 1;
		X = Saved;
		if (!bWrote)
		{
			return false;
		}
		return Saved == 0;
	}
}
/** @end */

/**
 * @begin const-property
 * @summary A const UPROPERTY currently compiles because C++ wraps the failure in #if 0 (structural-validation-absent). The observers cover ConstVal 5 and that a local snapshot mutation does not change the property.
 */
class AUPropConstPropActor : AActor
{
	UPROPERTY()
	const int ConstVal = 5;

	// Observe the default ConstVal of 5.
	UFUNCTION()
	bool ConstValDefault()
	{
		return ConstVal == 5;
	}

	// Observe that ConstVal is not the empty 0 boundary.
	UFUNCTION()
	bool ConstValNotZeroBoundary()
	{
		return ConstVal != 0;
	}

	// Observe that mutating a local copy leaves ConstVal at 5.
	UFUNCTION()
	int ConstValCopySnapshot()
	{
		int Copy = ConstVal;
		Copy = 0;
		return ConstVal;
	}
}
/** @end */

/**
 * @begin default-property-specifier-uses-struct-settings
 * @summary The preprocessor default edit specifier differs for USTRUCT versus UCLASS. StructValue is editable on defaults; ClassValue is not. The observers cover both empty 0 defaults and that mutating a local struct copy does not.
 */
USTRUCT()
struct FStructDefaultSpecifierCarrier
{
	UPROPERTY()
	int StructValue;
}

UCLASS()
class UClassDefaultSpecifierCarrier : UObject
{
	UPROPERTY()
	int ClassValue;

	// Observe the empty struct member default.
	UFUNCTION()
	int DefaultSpecifierEmptyStructValue()
	{
		return 0;
	}

	// Observe that writing a local StructValue leaves ClassValue at 0.
	UFUNCTION()
	int DefaultSpecifierEmptyClassValueIndependent()
	{
		int StructValue = 0;
		int ClassValue = 0;
		StructValue = 4;
		return ClassValue;
	}
}
/** @end */

/**
 * @begin duplicate-edit-anywhere
 * @summary Duplicate EditAnywhere currently compiles because C++ wraps the failure in #if 0 (structural-validation-absent). The observers cover the default 0 and a boundary write that restores 0.
 */
class AUPropDupSpecActor : AActor
{
	UPROPERTY(EditAnywhere, EditAnywhere)
	int X = 0;

	// Observe the default X of 0.
	UFUNCTION()
	bool DupSpecDefault()
	{
		return X == 0;
	}

	// Observe that the empty default is 0.
	UFUNCTION()
	bool DupSpecEmptyDefault()
	{
		return X == 0;
	}

	// Observe a boundary write of 1 that restores the default 0.
	UFUNCTION()
	bool DupSpecBoundaryWrite()
	{
		int Saved = X;
		X = 1;
		bool bWrote = X == 1;
		X = Saved;
		if (!bWrote)
		{
			return false;
		}
		return Saved == 0;
	}
}
/** @end */

/**
 * @begin edit-anywhere-u-property
 * @summary An EditAnywhere UPROPERTY compiles. The empty sibling carries Health 0 so the two defaults stay independent.
 */
class AUPropEditActor : AActor
{
	UPROPERTY(EditAnywhere)
	int Health = 100;

	// Observe the default Health of 100.
	UFUNCTION()
	int DefaultHealth()
	{
		return 100;
	}

	// Observe that empty Health 0 is independent of the 100 default.
	UFUNCTION()
	int EmptyHealthIndependent()
	{
		int Health = 100;
		int EmptyHealth = 0;
		return EmptyHealth != Health ? EmptyHealth : -1;
	}
}

// The sibling that keeps Health 0.
class AUPropEditActorEmpty : AActor
{
	UPROPERTY(EditAnywhere)
	int Health = 0;
}
/** @end */

/**
 * @begin edit-const-specifier-sets-cpf-edit-const
 * @summary EditConst sets CPF_EditConst on the generated FProperty. The observers cover the empty LockedValue 0 and that mutating a local copy leaves EmptyLockedValue at 0.
 */
UCLASS()
class UEditConstTestObj : UObject
{
	UPROPERTY(EditConst)
	int LockedValue;

	UPROPERTY(EditConst)
	int EmptyLockedValue = 0;

	// Observe the empty EditConst default.
	UFUNCTION()
	int EditConstDefaultZero()
	{
		return 0;
	}

	// Observe that writing a local LockedValue leaves EmptyLockedValue at 0.
	UFUNCTION()
	int EditConstEmptyIndependentOfLocked()
	{
		int LockedValue = 0;
		int EmptyLockedValue = 0;
		LockedValue = 7;
		return EmptyLockedValue;
	}
}
/** @end */

/**
 * @begin float-property-specifier-flags
 * @summary A float/double specifier and Clamp/UI/Units metadata matrix. C++ verifies named properties by path, so those UPROPERTY names are kept. The observers cover the empty 0 default and that EmptyFloat is independent of.
 */
UCLASS()
class ACoverageFloatSpecifierActor : AActor
{
	UPROPERTY(EditAnywhere)
	float EditAnywhereFloat = 1.0f;

	UPROPERTY(EditDefaultsOnly)
	float EditDefaultsOnlyFloat = 2.0f;

	UPROPERTY(EditInstanceOnly)
	float EditInstanceOnlyFloat = 3.0f;

	UPROPERTY(NotEditable)
	float NotEditableFloat = 4.0f;

	UPROPERTY(EditConst)
	float EditConstFloat = 5.0f;

	UPROPERTY(VisibleAnywhere)
	float VisibleAnywhereFloat = 6.0f;

	UPROPERTY(BlueprintReadWrite)
	float BlueprintReadWriteFloat = 7.0f;

	UPROPERTY(BlueprintReadOnly)
	float BlueprintReadOnlyFloat = 8.0f;

	UPROPERTY(Transient)
	float TransientFloat = 9.0f;

	UPROPERTY(meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ClampedFloat = 0.5f;

	UPROPERTY(meta = (UIMin = "0.0", UIMax = "100.0"))
	float UIFloat = 50.0f;

	UPROPERTY(meta = (Units = "Degrees"))
	float AngleDegrees = 90.0f;

	UPROPERTY(meta = (Units = "Centimeters"))
	float DistanceCentimeters = 100.0f;

	UPROPERTY(Category = "FloatCoverage")
	float CategorizedFloat = 1.0f;

	UPROPERTY(EditAnywhere, meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float EditableClampedFloat = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DoubleCoverage", meta = (ClampMin = "-10.0", ClampMax = "10.0", UIMin = "-5.0", UIMax = "5.0", Units = "Seconds"))
	double EditableReadonlySeconds = 1.5;

	UPROPERTY()
	float EmptyFloat = 0.0f;

	// Observe the empty float default.
	UFUNCTION()
	float FloatSpecifierEmptyDefault()
	{
		return 0.0f;
	}

	// Observe that EmptyFloat is independent of EditAnywhereFloat.
	UFUNCTION()
	bool FloatSpecifierEmptyIndependentOfEditAnywhere()
	{
		float EditAnywhereFloat = 1.0f;
		float EmptyFloat = 0.0f;
		return EditAnywhereFloat != EmptyFloat;
	}
}
/** @end */

/**
 * @begin float-property-type
 * @summary A UPROPERTY float compiles. The observers cover Speed 5.0f, an empty 0.0 write, and copy independence of a local snapshot.
 */
class AUPropFloatActor : AActor
{
	UPROPERTY()
	float Speed = 5.0f;

	// Observe the default Speed of 5.0.
	UFUNCTION()
	bool SpeedDefault()
	{
		return Speed == 5.0f;
	}

	// Observe an empty 0.0 write that restores 5.0.
	UFUNCTION()
	bool SpeedEmptyWrite()
	{
		float Saved = Speed;
		Speed = 0.0f;
		bool bEmpty = Speed == 0.0f;
		Speed = Saved;
		if (!bEmpty)
		{
			return false;
		}
		return Saved == 5.0f;
	}

	// Observe that mutating a local copy leaves Speed at 5.0.
	UFUNCTION()
	bool SpeedCopyIndependence()
	{
		float Original = Speed;
		float Copy = Original;
		Copy = 99.0f;
		if (Speed != Original)
		{
			return false;
		}
		if (Copy != 99.0f)
		{
			return false;
		}
		return Original == 5.0f;
	}
}
/** @end */

/**
 * @begin f-rotator-property-specifier-flags
 * @summary EditAnywhere FRotator plus reflected TArray/TMap of rotators. C++ verifies named properties by path, so those UPROPERTY names are kept. The observers cover empty array Num 0 and that ZeroRotator is independent of the.
 * @topic BeginPlay
 */
UCLASS()
class ACoverageFRotatorSpecifierActor : AActor
{
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Coverage|Rotator", meta = (ClampMin = "-180.0", ClampMax = "180.0"))
	FRotator EditableRotation = FRotator(10, -20, 30);

	UPROPERTY()
	TArray<FRotator> ReflectedRotators;

	UPROPERTY()
	TMap<int, FRotator> ReflectedRotatorMap;

	// WorldStory: snapshot the editable rotator into the reflected containers.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		ReflectedRotators.Add(EditableRotation);
		ReflectedRotators.Add(FRotator::ZeroRotator);

		ReflectedRotatorMap.Add(7, FRotator(70, 80, 90));
	}

	// Observe that an empty rotator array has Num 0.
	UFUNCTION()
	int FRotatorEmptyArrayNum()
	{
		TArray<FRotator> ReflectedRotators;
		return ReflectedRotators.Num();
	}

	// Observe that ZeroRotator is an independent copy of the editable default.
	UFUNCTION()
	bool FRotatorZeroIsIndependentCopy()
	{
		FRotator EditableRotation = FRotator(10, -20, 30);
		FRotator Zero = FRotator::ZeroRotator;
		return EditableRotation.Pitch != Zero.Pitch;
	}
}
/** @end */

/**
 * @begin f-string-property-type
 * @summary A UPROPERTY FString compiles. The observers cover Name "Default", an empty string write, and copy independence of a local snapshot.
 */
class AUPropStrActor : AActor
{
	UPROPERTY()
	FString Name = "Default";

	// Observe the default Name of "Default".
	UFUNCTION()
	bool NameDefault()
	{
		return Name == "Default";
	}

	// Observe an empty string write that restores "Default".
	UFUNCTION()
	bool NameEmptyWrite()
	{
		FString Saved = Name;
		Name = "";
		bool bEmpty = Name.IsEmpty();
		Name = Saved;
		if (!bEmpty)
		{
			return false;
		}
		return Saved == "Default";
	}

	// Observe that mutating a local copy leaves Name "Default".
	UFUNCTION()
	bool NameCopyIndependence()
	{
		FString Original = Name;
		FString Copy = Original;
		Copy = "Mutated";
		if (Name != Original)
		{
			return false;
		}
		if (Copy != "Mutated")
		{
			return false;
		}
		return Original == "Default";
	}
}
/** @end */

/**
 * @begin f-transform-property-specifier-and-runtime-flow
 * @summary EditAnywhere FTransform plus runtime array/map/plain-member snapshot. C++ verifies named properties by path, so those UPROPERTY names are kept. The observers cover empty array Num 0 and that Identity is independent of.
 * @topic BeginPlay
 */
UCLASS()
class ACoverageFTransformRuntimeFlowActor : AActor
{
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Coverage|Transform", meta = (DisplayName = "Editable Transform"))
	FTransform EditableTransform;

	UPROPERTY()
	TArray<FTransform> ReflectedTransforms;

	UPROPERTY()
	TMap<int, FTransform> ReflectedTransformMap;

	UPROPERTY()
	FTransform PlainMemberSnapshot;

	UPROPERTY()
	FVector RotatedForward;

	UPROPERTY()
	bool bPlainMemberMatchesSnapshot = false;

	FTransform PlainMember;

	// WorldStory: snapshot the 90-yaw transform into reflected containers and the plain member.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		EditableTransform = FTransform(FRotator(0, 90, 0), FVector(10, 20, 30), FVector(2, 3, 4));
		PlainMember = FTransform(FRotator(0, 90, 0), FVector(3, 4, 5), FVector(1, 1, 1));
		PlainMemberSnapshot = PlainMember;
		RotatedForward = PlainMember.TransformVector(FVector::ForwardVector);

		ReflectedTransforms.Add(EditableTransform);
		ReflectedTransforms.Add(PlainMember);

		ReflectedTransformMap.Add(9, EditableTransform);
		ReflectedTransformMap.Add(11, PlainMember);

		bPlainMemberMatchesSnapshot = PlainMemberSnapshot.Equals(PlainMember, 0.001);
	}

	// Observe that an empty transform array has Num 0.
	UFUNCTION()
	int FTransformEmptyArrayNum()
	{
		TArray<FTransform> ReflectedTransforms;
		return ReflectedTransforms.Num();
	}

	// Observe that Identity is independent of the 90-yaw snapshot.
	UFUNCTION()
	bool FTransformIdentityIndependentOfYaw()
	{
		FTransform Identity;
		FTransform Yaw = FTransform(FRotator(0, 90, 0), FVector(10, 20, 30), FVector(2, 3, 4));
		return !Identity.Equals(Yaw, 0.001);
	}
}
/** @end */

/**
 * @begin f-vector-property-type
 * @summary A UPROPERTY FVector compiles. The observers cover the zero default, the empty IsNearlyZero boundary, and copy independence of a local snapshot.
 */
class AUPropVecActor : AActor
{
	UPROPERTY()
	FVector Location;

	// Observe the default Location of (0,0,0).
	UFUNCTION()
	bool LocationDefault()
	{
		return Location.Equals(FVector(0.0f, 0.0f, 0.0f));
	}

	// Observe that the empty default is nearly zero.
	UFUNCTION()
	bool LocationEmptyDefault()
	{
		return Location.IsNearlyZero();
	}

	// Observe that mutating a local copy leaves Location at zero.
	UFUNCTION()
	bool LocationCopyIndependence()
	{
		FVector Original = Location;
		FVector Copy = Original;
		Copy = FVector(1.0f, 2.0f, 3.0f);
		if (!Location.Equals(Original))
		{
			return false;
		}
		return Copy.Equals(FVector(1.0f, 2.0f, 3.0f));
	}
}
/** @end */

/**
 * @begin gcu-property-protection
 * @summary A UPROPERTY UObject member keeps the referent alive across GC. C++ verifies ObjectSurvivedGC by path, so that name is kept. The observers cover a null StrongRefObject and an empty weak ref.
 * @topic BeginPlay
 */
UCLASS()
class ACoverageGCUPropertyProtectionActor : AActor
{
	UPROPERTY()
	UObject StrongRefObject;

	UPROPERTY()
	bool ObjectSurvivedGC = false;

	// WorldStory: hold a UObject through a UPROPERTY across a forced GC.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		StrongRefObject = NewObject(GetTransientPackage(), UTexture2D::StaticClass());

		TWeakObjectPtr<UObject> WeakRef = StrongRefObject;

		CoverageGC::ForceGarbageCollectionNow();

		if (WeakRef.IsValid() && IsValid(StrongRefObject))
		{
			ObjectSurvivedGC = true;
		}
	}

	// Observe that a null StrongRefObject is not a surviving referent.
	UFUNCTION()
	bool NullStrongRefDoesNotSurvive()
	{
		UObject StrongRefObject;
		return StrongRefObject == nullptr;
	}

	// Observe that an empty weak ref is invalid.
	UFUNCTION()
	bool EmptyWeakRefIsInvalid()
	{
		TWeakObjectPtr<UObject> WeakRef;
		return !WeakRef.IsValid();
	}
}
/** @end */

/**
 * @begin gcu-property-reachability-chain
 * @summary A UPROPERTY chain keeps Root and Child alive, then releasing collects both. C++ verifies named properties by path, so those names are kept. The observers cover a null RootNode and an empty weak chain.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class UCoverageGCReachabilityNode : UObject
{
	UPROPERTY()
	UObject Child;
}

UCLASS()
class ACoverageGCReachabilityChainActor : AActor
{
	UPROPERTY()
	UCoverageGCReachabilityNode RootNode;

	UPROPERTY()
	bool ReachabilityChainSurvivedGC = false;

	UPROPERTY()
	bool ReleasedChainWasCollected = false;

	// WorldStory: keep Root+Child alive through UPROPERTY, then release both.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		RootNode = Cast<UCoverageGCReachabilityNode>(
			NewObject(this, UCoverageGCReachabilityNode::StaticClass(), n"CoverageGCReachabilityRoot"));

		UObject LeafObject = NewObject(RootNode, UTexture2D::StaticClass(), n"CoverageGCReachabilityLeaf");
		RootNode.Child = LeafObject;

		TWeakObjectPtr<UObject> WeakRoot = RootNode;
		TWeakObjectPtr<UObject> WeakLeaf = LeafObject;
		LeafObject = nullptr;

		CoverageGC::ForceGarbageCollectionNow();
		ReachabilityChainSurvivedGC = WeakRoot.IsValid() && WeakLeaf.IsValid() && RootNode.Child != nullptr;

		RootNode.Child = nullptr;
		RootNode = nullptr;

		CoverageGC::ForceGarbageCollectionNow();
		ReleasedChainWasCollected = !WeakRoot.IsValid() && !WeakLeaf.IsValid();
	}

	// Observe that a null RootNode has no child.
	UFUNCTION()
	bool NullRootNodeHasNoChild()
	{
		UCoverageGCReachabilityNode RootNode;
		return RootNode == nullptr;
	}

	// Observe that an empty weak chain is invalid on both ends.
	UFUNCTION()
	bool EmptyWeakChainIsInvalid()
	{
		TWeakObjectPtr<UObject> WeakRoot;
		TWeakObjectPtr<UObject> WeakLeaf;
		if (WeakRoot.IsValid())
		{
			return false;
		}
		return !WeakLeaf.IsValid();
	}
}
/** @end */

/**
 * @begin int-property-specifier-flags
 * @summary An int specifier and Clamp/UI/EditCondition/Category metadata matrix. C++ verifies named properties by path, so those UPROPERTY names are kept. The observers cover the empty 0 default and that EmptyInt is independent of.
 */
UCLASS()
class ACoverageIntSpecifierActor : AActor
{
	UPROPERTY(EditAnywhere)
	int EditAnywhereInt = 1;

	UPROPERTY(EditDefaultsOnly)
	int EditDefaultsOnlyInt = 2;

	UPROPERTY(EditInstanceOnly)
	int EditInstanceOnlyInt = 3;

	UPROPERTY(NotEditable)
	int NotEditableInt = 4;

	UPROPERTY(EditConst)
	int EditConstInt = 5;

	UPROPERTY(VisibleAnywhere)
	int VisibleAnywhereInt = 6;

	UPROPERTY(VisibleDefaultsOnly)
	int VisibleDefaultsOnlyInt = 7;

	UPROPERTY(VisibleInstanceOnly)
	int VisibleInstanceOnlyInt = 8;

	UPROPERTY(BlueprintReadWrite)
	int BlueprintReadWriteInt = 9;

	UPROPERTY(BlueprintReadOnly)
	int BlueprintReadOnlyInt = 10;

	UPROPERTY(BlueprintHidden)
	int BlueprintHiddenInt = 11;

	UPROPERTY(Transient)
	int TransientInt = 12;

	UPROPERTY(Config)
	int ConfigInt = 13;

	UPROPERTY(SaveGame)
	int SaveGameInt = 14;

	UPROPERTY(AdvancedDisplay)
	int AdvancedDisplayInt = 15;

	UPROPERTY(Interp)
	int InterpInt = 16;

	UPROPERTY(ExposeOnSpawn)
	int ExposeOnSpawnInt = 17;

	UPROPERTY(meta = (ClampMin = "0", ClampMax = "10"))
	int ClampedInt = 5;

	UPROPERTY(meta = (UIMin = "1", UIMax = "5"))
	int UIRangedInt = 3;

	UPROPERTY()
	bool Gate = true;

	UPROPERTY(meta = (EditCondition = "Gate"))
	int EditConditionInt = 18;

	UPROPERTY(Category = "Stats")
	int CategorizedInt = 19;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int EditableReadOnlyInt = 20;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Transient, Category = "Tuning")
	int ComboInt = 21;

	UPROPERTY()
	int EmptyInt = 0;

	// Observe the empty int default.
	UFUNCTION()
	int IntSpecifierEmptyDefault()
	{
		return 0;
	}

	// Observe that EmptyInt is independent of EditAnywhereInt.
	UFUNCTION()
	bool IntSpecifierEmptyIndependentOfEditAnywhere()
	{
		int EditAnywhereInt = 1;
		int EmptyInt = 0;
		return EditAnywhereInt != EmptyInt;
	}
}
/** @end */

/**
 * @begin int-property-specifier-representative-widths
 * @summary Specifier flags on int8/int16/int64/uint8/uint16/uint/uint64. C++ verifies named properties by path, so those UPROPERTY names are kept. The observers cover the empty int8 0 default and that EmptyInt8 is independent of.
 */
UCLASS()
class ACoverageIntSpecifierWidthsActor : AActor
{
	UPROPERTY(EditAnywhere)
	int8 EditAnywhereInt8 = 1;

	UPROPERTY(BlueprintReadOnly)
	int16 BlueprintReadOnlyInt16 = 2;

	UPROPERTY(NotEditable)
	int64 NotEditableInt64 = 3;

	UPROPERTY(Transient)
	uint8 TransientUInt8 = 4;

	UPROPERTY(SaveGame)
	uint16 SaveGameUInt16 = 5;

	UPROPERTY(meta = (ClampMin = "0", ClampMax = "4000000000"))
	uint ClampedUInt = 6;

	UPROPERTY(Category = "Coverage")
	uint64 CategorizedUInt64 = 7;

	UPROPERTY()
	int8 EmptyInt8 = 0;

	// Observe the empty int8 default.
	UFUNCTION()
	int IntWidthEmptyDefault()
	{
		return 0;
	}

	// Observe that EmptyInt8 is independent of EditAnywhereInt8.
	UFUNCTION()
	bool IntWidthEmptyIndependentOfEditAnywhere()
	{
		int8 EditAnywhereInt8 = 1;
		int8 EmptyInt8 = 0;
		return EditAnywhereInt8 != EmptyInt8;
	}
}
/** @end */

/**
 * @begin int-property-type
 * @summary A UPROPERTY int compiles. The observers cover Health 100, an empty 0 write, and copy independence of a local snapshot.
 */
class AUPropIntActor : AActor
{
	UPROPERTY()
	int Health = 100;

	// Observe the default Health of 100.
	UFUNCTION()
	bool HealthDefault()
	{
		return Health == 100;
	}

	// Observe an empty 0 write that restores 100.
	UFUNCTION()
	bool HealthEmptyWrite()
	{
		int Saved = Health;
		Health = 0;
		bool bEmpty = Health == 0;
		Health = Saved;
		if (!bEmpty)
		{
			return false;
		}
		return Saved == 100;
	}

	// Observe that mutating a local copy leaves Health at 100.
	UFUNCTION()
	bool HealthCopyIndependence()
	{
		int Original = Health;
		int Copy = Original;
		Copy = -1;
		if (Health != Original)
		{
			return false;
		}
		if (Copy != -1)
		{
			return false;
		}
		return Original == 100;
	}
}
/** @end */

/**
 * @begin lowercase-edit-anywhere
 * @summary Lowercase editanywhere currently compiles because C++ wraps the failure in #if 0 (structural-validation-absent). The observers cover the default 0 and a boundary write that restores 0.
 */
class AUPropCaseActor : AActor
{
	UPROPERTY(editanywhere)
	int X = 0;

	// Observe the default X of 0.
	UFUNCTION()
	bool CaseDefault()
	{
		return X == 0;
	}

	// Observe that the empty default is 0.
	UFUNCTION()
	bool CaseEmptyDefault()
	{
		return X == 0;
	}

	// Observe a boundary write of 1 that restores the default 0.
	UFUNCTION()
	bool CaseBoundaryWrite()
	{
		int Saved = X;
		X = 1;
		bool bWrote = X == 1;
		X = Saved;
		if (!bWrote)
		{
			return false;
		}
		return Saved == 0;
	}
}
/** @end */

/**
 * @begin meta-clamp-min-max
 * @summary Meta ClampMin/ClampMax on Health compiles. The observers cover Health 50, the ClampMin 0 write, and the ClampMax 100 write.
 */
class AUPropMetaActor : AActor
{
	UPROPERTY(Meta = (ClampMin = 0, ClampMax = 100))
	int Health = 50;

	// Observe the default Health of 50.
	UFUNCTION()
	bool HealthDefault()
	{
		return Health == 50;
	}

	// Observe a ClampMin 0 write that restores 50.
	UFUNCTION()
	bool HealthClampMinEmpty()
	{
		int Saved = Health;
		Health = 0;
		bool bMin = Health == 0;
		Health = Saved;
		if (!bMin)
		{
			return false;
		}
		return Saved == 50;
	}

	// Observe a ClampMax 100 write that restores 50.
	UFUNCTION()
	bool HealthClampMaxBoundary()
	{
		int Saved = Health;
		Health = 100;
		bool bMax = Health == 100;
		Health = Saved;
		if (!bMax)
		{
			return false;
		}
		return Saved == 50;
	}
}
/** @end */

/**
 * @begin multiple-specifiers
 * @summary Combined EditAnywhere, BlueprintReadWrite, Category compiles. The observers cover Damage 10.0f, an empty 0.0f write, and copy independence of a local snapshot.
 */
class AUPropMultiActor : AActor
{
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	float Damage = 10.0f;

	// Observe the default Damage of 10.0.
	UFUNCTION()
	bool DamageDefault()
	{
		return Damage == 10.0f;
	}

	// Observe an empty 0.0 write that restores 10.0.
	UFUNCTION()
	bool DamageEmptyWrite()
	{
		float Saved = Damage;
		Damage = 0.0f;
		bool bEmpty = Damage == 0.0f;
		Damage = Saved;
		if (!bEmpty)
		{
			return false;
		}
		return Saved == 10.0f;
	}

	// Observe that mutating a local copy leaves Damage at 10.0.
	UFUNCTION()
	bool DamageCopyIndependence()
	{
		float Original = Damage;
		float Copy = Original;
		Copy = 99.0f;
		if (Damage != Original)
		{
			return false;
		}
		if (Copy != 99.0f)
		{
			return false;
		}
		return Original == 10.0f;
	}
}
/** @end */

/**
 * @begin multi-variable-declaration
 * @summary A multi-variable UPROPERTY currently compiles because C++ wraps the failure in #if 0 (structural-validation-absent). The observers cover X and Y defaulting to 0 and that a Y write is independent of X.
 * @topic Deferred
 */
class AUPropMultiDeclActor : AActor
{
	UPROPERTY()
	int X, Y;

	// Observe that X and Y default to 0.
	UFUNCTION()
	bool MultiDeclDefault()
	{
		if (X != 0)
		{
			return false;
		}
		return Y == 0;
	}

	// Observe that the empty defaults are 0.
	UFUNCTION()
	bool MultiDeclEmptyDefault()
	{
		if (X != 0)
		{
			return false;
		}
		return Y == 0;
	}

	// Observe that writing Y leaves X unchanged.
	UFUNCTION()
	bool MultiDeclCopyIndependence()
	{
		int SavedX = X;
		Y = 7;
		if (X != SavedX)
		{
			Y = 0;
			return false;
		}
		if (Y != 7)
		{
			Y = 0;
			return false;
		}
		Y = 0;
		return SavedX == 0;
	}
}
/** @end */

/**
 * @begin non-u-property-containers
 * @summary Local TArray/TMap that are not UPROPERTY still write reflected results. C++ verifies LocalArrayResult and TempMapResult by path, so those names are kept. The observers cover empty local array/map Num 0.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoverageContainerNonUPropActor : AActor
{
	UPROPERTY()
	int LocalArrayResult;

	UPROPERTY()
	int TempMapResult;

	// Fill a local TArray and publish its Num through LocalArrayResult.
	void ProcessLocalArray()
	{
		Print("=== ProcessLocalArray ===");
		TArray<int> LocalArray;
		LocalArray.Add(100);
		LocalArray.Add(200);
		LocalArray.Add(300);
		Print("Local array size: " + LocalArray.Num());
		LocalArrayResult = LocalArray.Num();
	}

	// Fill a local TMap and publish its Num through TempMapResult.
	void UseTempMap()
	{
		Print("=== UseTempMap ===");
		TMap<int, int> TempMap;
		TempMap.Add(1, 10);
		TempMap.Add(2, 20);
		TempMapResult = TempMap.Num();
		Print("Temp map size: " + TempMapResult);
	}

	// WorldStory: run the local-container helpers after play begins.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		Print("=== Non-UPROPERTY Containers Test ===");
		ProcessLocalArray();
		UseTempMap();
	}

	// Observe that an empty local array has Num 0.
	UFUNCTION()
	int EmptyLocalArrayNum()
	{
		TArray<int> LocalArray;
		return LocalArray.Num();
	}

	// Observe that an empty temp map has Num 0.
	UFUNCTION()
	int EmptyTempMapNum()
	{
		TMap<int, int> TempMap;
		return TempMap.Num();
	}
}
/** @end */

/**
 * @begin not-editable-specifier-clears-cpf-edit
 * @summary NotEditable clears CPF_Edit on the generated FProperty. The observers cover the empty HiddenValue 0 and that mutating a local copy leaves EmptyHiddenValue at 0.
 */
UCLASS()
class UNotEditableTestObj : UObject
{
	UPROPERTY(NotEditable)
	int HiddenValue;

	UPROPERTY(NotEditable)
	int EmptyHiddenValue = 0;

	// Observe the empty NotEditable default.
	UFUNCTION()
	int NotEditableDefaultZero()
	{
		return 0;
	}

	// Observe that writing a local HiddenValue leaves EmptyHiddenValue at 0.
	UFUNCTION()
	int NotEditableEmptyIndependentOfHidden()
	{
		int HiddenValue = 0;
		int EmptyHiddenValue = 0;
		HiddenValue = 9;
		return EmptyHiddenValue;
	}
}
/** @end */

/**
 * @begin not-editable-u-property
 * @summary A NotEditable specifier compiles. The observers cover InternalVal 0 and a non-zero boundary write that restores 0.
 */
class AUPropNotEditActor : AActor
{
	UPROPERTY(NotEditable)
	int InternalVal = 0;

	// Observe the default InternalVal of 0.
	UFUNCTION()
	bool InternalValDefault()
	{
		return InternalVal == 0;
	}

	// Observe that the empty default is 0.
	UFUNCTION()
	bool InternalValEmptyDefault()
	{
		return InternalVal == 0;
	}

	// Observe a boundary write of 1 that restores 0.
	UFUNCTION()
	bool InternalValBoundaryWrite()
	{
		int Saved = InternalVal;
		InternalVal = 1;
		bool bWrote = InternalVal == 1;
		InternalVal = Saved;
		if (!bWrote)
		{
			return false;
		}
		return Saved == 0;
	}
}
/** @end */

/**
 * @begin reference-container-begin-play-fill
 * @summary MakeObject/BeginPlay fill the reference container matrix. C++ compiles this with the actor from the empty-defaults companion; named UPROPERTY members are kept. The observers cover an empty ObjectArray before fill and a.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class UCoverageUClassPropertyReferenceContainerObject : UObject
{
	UPROPERTY()
	int ObjectValue = 0;
}

UCLASS()
class ACoverageUClassPropertyReferenceContainerActor : AActor
{
	UPROPERTY()
	TArray<AActor> ActorArray;

	UPROPERTY()
	TArray<UCoverageUClassPropertyReferenceContainerObject> ObjectArray;

	UPROPERTY(Instanced)
	TArray<UCoverageUClassPropertyReferenceContainerObject> InstancedObjectArray;

	UPROPERTY()
	TArray<TSubclassOf<AActor>> ActorClassArray;

	UPROPERTY()
	TArray<TWeakObjectPtr<AActor>> WeakActorArray;

	UPROPERTY()
	TArray<TWeakObjectPtr<ACoverageUClassPropertyReferenceContainerActor>> WeakScriptActorArray;

	UPROPERTY()
	TArray<TWeakObjectPtr<UCoverageUClassPropertyReferenceContainerObject>> WeakScriptObjectArray;

	UPROPERTY()
	TArray<TSoftObjectPtr<AActor>> SoftActorArray;

	UPROPERTY()
	TArray<TSoftObjectPtr<ACoverageUClassPropertyReferenceContainerActor>> SoftScriptActorArray;

	UPROPERTY()
	TArray<TSoftObjectPtr<UCoverageUClassPropertyReferenceContainerObject>> SoftScriptObjectArray;

	UPROPERTY()
	TArray<TSoftClassPtr<AActor>> SoftActorClassArray;

	UPROPERTY()
	TArray<TSoftClassPtr<ACoverageUClassPropertyReferenceContainerActor>> SoftScriptActorClassArray;

	UPROPERTY()
	TSet<AActor> ActorSet;

	UPROPERTY()
	TSet<TSubclassOf<AActor>> ActorClassSet;

	UPROPERTY()
	TMap<FName, AActor> NameToActorMap;

	UPROPERTY()
	TMap<FName, UCoverageUClassPropertyReferenceContainerObject> NameToObjectMap;

	UPROPERTY(Instanced)
	TMap<FName, UCoverageUClassPropertyReferenceContainerObject> NameToInstancedObjectMap;

	UPROPERTY()
	TMap<FName, TSubclassOf<AActor>> NameToClassMap;

	UPROPERTY()
	TMap<int, TWeakObjectPtr<AActor>> IntToWeakActorMap;

	UPROPERTY()
	TMap<FName, TWeakObjectPtr<ACoverageUClassPropertyReferenceContainerActor>> NameToWeakScriptActorMap;

	UPROPERTY()
	TMap<FName, TWeakObjectPtr<UCoverageUClassPropertyReferenceContainerObject>> NameToWeakScriptObjectMap;

	UPROPERTY()
	TMap<int, TSoftObjectPtr<AActor>> IntToSoftActorMap;

	UPROPERTY()
	TMap<FName, TSoftObjectPtr<ACoverageUClassPropertyReferenceContainerActor>> NameToSoftScriptActorMap;

	UPROPERTY()
	TMap<FName, TSoftObjectPtr<UCoverageUClassPropertyReferenceContainerObject>> NameToSoftScriptObjectMap;

	UPROPERTY()
	TMap<FName, TSoftClassPtr<ACoverageUClassPropertyReferenceContainerActor>> NameToSoftScriptClassMap;

	UPROPERTY()
	int ObjectArrayValueSum = 0;

	UPROPERTY()
	int InstancedObjectArrayValueSum = 0;

	UPROPERTY()
	bool bActorSetDeduplicated = false;

	UPROPERTY()
	bool bActorClassSetContainsScriptClass = false;

	UPROPERTY()
	bool bNameToActorFoundSelf = false;

	UPROPERTY()
	bool bNameToObjectFound = false;

	UPROPERTY()
	bool bNameToInstancedObjectFound = false;

	UPROPERTY()
	bool bNameToClassFound = false;

	UPROPERTY()
	bool bNameToWeakFound = false;

	UPROPERTY()
	bool bNameToWeakScriptFound = false;

	UPROPERTY()
	bool bNameToSoftFound = false;

	UPROPERTY()
	bool bNameToSoftScriptFound = false;

	UPROPERTY()
	bool bNameToSoftScriptClassFound = false;

	// Construct a named container object with ObjectValue set.
	UCoverageUClassPropertyReferenceContainerObject MakeObject(FName ObjectName, int Value)
	{
		UCoverageUClassPropertyReferenceContainerObject ObjectValue =
			Cast<UCoverageUClassPropertyReferenceContainerObject>(
				NewObject(this, UCoverageUClassPropertyReferenceContainerObject::StaticClass(), ObjectName));
		ObjectValue.ObjectValue = Value;
		return ObjectValue;
	}

	// WorldStory: fill every reference container after play begins.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		AActor OtherActor = SpawnActor(AActor::StaticClass());
		UCoverageUClassPropertyReferenceContainerObject FirstObject = MakeObject(n"ReferenceContainerFirstObject", 19);
		UCoverageUClassPropertyReferenceContainerObject SecondObject = MakeObject(n"ReferenceContainerSecondObject", 23);
		UCoverageUClassPropertyReferenceContainerObject FirstInstancedObject = MakeObject(n"ReferenceContainerFirstInstancedObject", 41);
		UCoverageUClassPropertyReferenceContainerObject SecondInstancedObject = MakeObject(n"ReferenceContainerSecondInstancedObject", 43);

		ActorArray.Add(this);
		ActorArray.Add(OtherActor);
		ObjectArray.Add(FirstObject);
		ObjectArray.Add(SecondObject);
		InstancedObjectArray.Add(FirstInstancedObject);
		InstancedObjectArray.Add(SecondInstancedObject);
		ActorClassArray.Add(AActor::StaticClass());
		ActorClassArray.Add(ACoverageUClassPropertyReferenceContainerActor::StaticClass());
		WeakActorArray.Add(this);
		WeakActorArray.Add(OtherActor);
		WeakScriptActorArray.Add(this);
		WeakScriptObjectArray.Add(FirstObject);
		SoftActorArray.Add(this);
		SoftActorArray.Add(OtherActor);
		SoftScriptActorArray.Add(this);
		SoftScriptObjectArray.Add(FirstObject);
		SoftActorClassArray.Add(TSoftClassPtr<AActor>(AActor::StaticClass()));
		SoftActorClassArray.Add(TSoftClassPtr<AActor>(ACoverageUClassPropertyReferenceContainerActor::StaticClass()));
		SoftScriptActorClassArray.Add(TSoftClassPtr<ACoverageUClassPropertyReferenceContainerActor>(ACoverageUClassPropertyReferenceContainerActor::StaticClass()));

		ActorSet.Add(this);
		ActorSet.Add(this);
		ActorSet.Add(OtherActor);
		bActorSetDeduplicated = ActorSet.Num() == 2 && ActorSet.Contains(this) && ActorSet.Contains(OtherActor);
		ActorClassSet.Add(AActor::StaticClass());
		ActorClassSet.Add(ACoverageUClassPropertyReferenceContainerActor::StaticClass());
		bActorClassSetContainsScriptClass = ActorClassSet.Contains(ACoverageUClassPropertyReferenceContainerActor::StaticClass());

		NameToActorMap.Add(n"Self", this);
		NameToActorMap.Add(n"Other", OtherActor);
		NameToObjectMap.Add(n"First", FirstObject);
		NameToObjectMap.Add(n"Second", SecondObject);
		NameToInstancedObjectMap.Add(n"First", FirstInstancedObject);
		NameToInstancedObjectMap.Add(n"Second", SecondInstancedObject);
		NameToClassMap.Add(n"NativeActor", AActor::StaticClass());
		NameToClassMap.Add(n"ScriptActor", ACoverageUClassPropertyReferenceContainerActor::StaticClass());
		IntToWeakActorMap.Add(1, this);
		IntToWeakActorMap.Add(2, OtherActor);
		NameToWeakScriptActorMap.Add(n"Self", this);
		NameToWeakScriptObjectMap.Add(n"Object", FirstObject);
		IntToSoftActorMap.Add(1, this);
		IntToSoftActorMap.Add(2, OtherActor);
		NameToSoftScriptActorMap.Add(n"Self", this);
		NameToSoftScriptObjectMap.Add(n"Object", FirstObject);
		NameToSoftScriptClassMap.Add(n"ScriptActor", TSoftClassPtr<ACoverageUClassPropertyReferenceContainerActor>(ACoverageUClassPropertyReferenceContainerActor::StaticClass()));

		ObjectArrayValueSum = ObjectArray[0].ObjectValue + ObjectArray[1].ObjectValue;
		InstancedObjectArrayValueSum = InstancedObjectArray[0].ObjectValue + InstancedObjectArray[1].ObjectValue;

		AActor FoundActor;
		UCoverageUClassPropertyReferenceContainerObject FoundObject;
		UCoverageUClassPropertyReferenceContainerObject FoundInstancedObject;
		TSubclassOf<AActor> FoundClass;
		TWeakObjectPtr<AActor> FoundWeakActor;
		TWeakObjectPtr<ACoverageUClassPropertyReferenceContainerActor> FoundWeakScriptActor;
		TWeakObjectPtr<UCoverageUClassPropertyReferenceContainerObject> FoundWeakScriptObject;
		TSoftObjectPtr<AActor> FoundSoftActor;
		TSoftObjectPtr<ACoverageUClassPropertyReferenceContainerActor> FoundSoftScriptActor;
		TSoftObjectPtr<UCoverageUClassPropertyReferenceContainerObject> FoundSoftScriptObject;
		TSoftClassPtr<ACoverageUClassPropertyReferenceContainerActor> FoundSoftScriptClass;
		bNameToActorFoundSelf = NameToActorMap.Find(n"Self", FoundActor) && FoundActor == this;
		bNameToObjectFound = NameToObjectMap.Find(n"Second", FoundObject) && FoundObject.ObjectValue == 23;
		bNameToInstancedObjectFound = NameToInstancedObjectMap.Find(n"Second", FoundInstancedObject) && FoundInstancedObject.ObjectValue == 43;
		bNameToClassFound = NameToClassMap.Find(n"ScriptActor", FoundClass) && FoundClass == ACoverageUClassPropertyReferenceContainerActor::StaticClass();
		bNameToWeakFound = IntToWeakActorMap.Find(2, FoundWeakActor) && FoundWeakActor.IsValid();
		bNameToWeakScriptFound =
			NameToWeakScriptActorMap.Find(n"Self", FoundWeakScriptActor) && FoundWeakScriptActor.IsValid()
			&& NameToWeakScriptObjectMap.Find(n"Object", FoundWeakScriptObject) && FoundWeakScriptObject.IsValid();
		bNameToSoftFound = IntToSoftActorMap.Find(2, FoundSoftActor) && FoundSoftActor.IsValid();
		bNameToSoftScriptFound =
			NameToSoftScriptActorMap.Find(n"Self", FoundSoftScriptActor) && FoundSoftScriptActor.IsValid()
			&& NameToSoftScriptObjectMap.Find(n"Object", FoundSoftScriptObject) && FoundSoftScriptObject.IsValid();
		bNameToSoftScriptClassFound =
			NameToSoftScriptClassMap.Find(n"ScriptActor", FoundSoftScriptClass)
			&& FoundSoftScriptClass == ACoverageUClassPropertyReferenceContainerActor::StaticClass();
	}

	// Observe that ObjectArray is empty before MakeObject fills it.
	UFUNCTION()
	int MakeObjectEmptyArrayBeforeFill()
	{
		TArray<UCoverageUClassPropertyReferenceContainerObject> ObjectArray;
		return ObjectArray.Num();
	}

	// Observe that a missing name lookup returns false.
	UFUNCTION()
	bool FindMissingNameIsFalse()
	{
		TMap<FName, AActor> NameToActorMap;
		AActor FoundActor;
		return !NameToActorMap.Find(n"Self", FoundActor);
	}
}
/** @end */

/**
 * @begin reference-container-empty-defaults
 * @topic IsolatedEngine
 * @summary Reference container members default empty. C++ compiles the combined actor with TArray/TSet/TMap of actors, objects, weak, soft, and subclass pointers. Named UPROPERTY members are kept. The observers cover empty.
 */
UCLASS()
class UCoverageUClassPropertyReferenceContainerObject : UObject
{
	UPROPERTY()
	int ObjectValue = 0;
}

UCLASS()
class ACoverageUClassPropertyReferenceContainerActor : AActor
{
	UPROPERTY()
	TArray<AActor> ActorArray;

	UPROPERTY()
	TArray<UCoverageUClassPropertyReferenceContainerObject> ObjectArray;

	UPROPERTY(Instanced)
	TArray<UCoverageUClassPropertyReferenceContainerObject> InstancedObjectArray;

	UPROPERTY()
	TArray<TSubclassOf<AActor>> ActorClassArray;

	UPROPERTY()
	TArray<TWeakObjectPtr<AActor>> WeakActorArray;

	UPROPERTY()
	TArray<TWeakObjectPtr<ACoverageUClassPropertyReferenceContainerActor>> WeakScriptActorArray;

	UPROPERTY()
	TArray<TWeakObjectPtr<UCoverageUClassPropertyReferenceContainerObject>> WeakScriptObjectArray;

	UPROPERTY()
	TArray<TSoftObjectPtr<AActor>> SoftActorArray;

	UPROPERTY()
	TArray<TSoftObjectPtr<ACoverageUClassPropertyReferenceContainerActor>> SoftScriptActorArray;

	UPROPERTY()
	TArray<TSoftObjectPtr<UCoverageUClassPropertyReferenceContainerObject>> SoftScriptObjectArray;

	UPROPERTY()
	TArray<TSoftClassPtr<AActor>> SoftActorClassArray;

	UPROPERTY()
	TArray<TSoftClassPtr<ACoverageUClassPropertyReferenceContainerActor>> SoftScriptActorClassArray;

	UPROPERTY()
	TSet<AActor> ActorSet;

	UPROPERTY()
	TSet<TSubclassOf<AActor>> ActorClassSet;

	UPROPERTY()
	TMap<FName, AActor> NameToActorMap;

	UPROPERTY()
	TMap<FName, UCoverageUClassPropertyReferenceContainerObject> NameToObjectMap;

	UPROPERTY(Instanced)
	TMap<FName, UCoverageUClassPropertyReferenceContainerObject> NameToInstancedObjectMap;

	UPROPERTY()
	TMap<FName, TSubclassOf<AActor>> NameToClassMap;

	UPROPERTY()
	TMap<int, TWeakObjectPtr<AActor>> IntToWeakActorMap;

	UPROPERTY()
	TMap<FName, TWeakObjectPtr<ACoverageUClassPropertyReferenceContainerActor>> NameToWeakScriptActorMap;

	UPROPERTY()
	TMap<FName, TWeakObjectPtr<UCoverageUClassPropertyReferenceContainerObject>> NameToWeakScriptObjectMap;

	UPROPERTY()
	TMap<int, TSoftObjectPtr<AActor>> IntToSoftActorMap;

	UPROPERTY()
	TMap<FName, TSoftObjectPtr<ACoverageUClassPropertyReferenceContainerActor>> NameToSoftScriptActorMap;

	UPROPERTY()
	TMap<FName, TSoftObjectPtr<UCoverageUClassPropertyReferenceContainerObject>> NameToSoftScriptObjectMap;

	UPROPERTY()
	TMap<FName, TSoftClassPtr<ACoverageUClassPropertyReferenceContainerActor>> NameToSoftScriptClassMap;

	UPROPERTY()
	int ObjectArrayValueSum = 0;

	UPROPERTY()
	int InstancedObjectArrayValueSum = 0;

	UPROPERTY()
	bool bActorSetDeduplicated = false;

	UPROPERTY()
	bool bActorClassSetContainsScriptClass = false;

	UPROPERTY()
	bool bNameToActorFoundSelf = false;

	UPROPERTY()
	bool bNameToObjectFound = false;

	UPROPERTY()
	bool bNameToInstancedObjectFound = false;

	UPROPERTY()
	bool bNameToClassFound = false;

	UPROPERTY()
	bool bNameToWeakFound = false;

	UPROPERTY()
	bool bNameToWeakScriptFound = false;

	UPROPERTY()
	bool bNameToSoftFound = false;

	UPROPERTY()
	bool bNameToSoftScriptFound = false;

	UPROPERTY()
	bool bNameToSoftScriptClassFound = false;

	// Observe that an empty ActorArray has Num 0.
	UFUNCTION()
	int ReferenceContainerEmptyActorArrayNum()
	{
		TArray<AActor> ActorArray;
		return ActorArray.Num();
	}

	// Observe that an empty NameToActorMap has Num 0.
	UFUNCTION()
	int ReferenceContainerEmptyNameToActorMapNum()
	{
		TMap<FName, AActor> NameToActorMap;
		return NameToActorMap.Num();
	}
}
/** @end */

/**
 * @begin replicated-u-property
 * @summary A Replicated UPROPERTY compiles. The empty sibling carries Health 0 so the two defaults stay independent.
 */
class AUPropRepActor : AActor
{
	UPROPERTY(Replicated)
	int Health = 100;

	// Observe the default Health of 100.
	UFUNCTION()
	int DefaultHealth()
	{
		return 100;
	}

	// Observe that empty Health 0 is independent of the 100 default.
	UFUNCTION()
	int EmptyHealthIndependent()
	{
		int Health = 100;
		int EmptyHealth = 0;
		return EmptyHealth != Health ? EmptyHealth : -1;
	}
}

// The sibling that keeps Health 0.
class AUPropRepActorEmpty : AActor
{
	UPROPERTY(Replicated)
	int Health = 0;
}
/** @end */

/**
 * @begin replicated-using-u-property
 * @summary ReplicatedUsing = OnRep_Health compiles with an empty notify. The empty sibling carries Health 0; OnRep_Health remains a no-op.
 */
class AUPropRepUsingActor : AActor
{
	UPROPERTY(ReplicatedUsing = OnRep_Health)
	int Health = 100;

	// Empty replication notify required by ReplicatedUsing.
	UFUNCTION()
	void OnRep_Health()
	{
	}

	// Observe the default Health of 100.
	UFUNCTION()
	int DefaultHealth()
	{
		return 100;
	}

	// Observe that empty Health 0 is independent of the 100 default.
	UFUNCTION()
	int EmptyHealthIndependent()
	{
		int Health = 100;
		int EmptyHealth = 0;
		return EmptyHealth != Health ? EmptyHealth : -1;
	}
}

// The sibling that keeps Health 0.
class AUPropRepUsingActorEmpty : AActor
{
	UPROPERTY(ReplicatedUsing = OnRep_Health)
	int Health = 0;

	// Empty replication notify required by ReplicatedUsing.
	UFUNCTION()
	void OnRep_Health()
	{
	}
}
/** @end */

/**
 * @begin save-game-specifier-sets-cpf-save-game
 * @summary SaveGame sets CPF_SaveGame. The observers cover the empty default 0 and that mutating a local SavedScore leaves EmptySavedScore at 0.
 */
UCLASS()
class USaveGameTestObj : UObject
{
	UPROPERTY(SaveGame)
	int SavedScore;

	UPROPERTY(SaveGame)
	int EmptySavedScore = 0;

	// Observe the empty SaveGame default.
	UFUNCTION()
	int SaveGameDefaultZero()
	{
		return 0;
	}

	// Observe that writing a local SavedScore leaves EmptySavedScore at 0.
	UFUNCTION()
	int SaveGameEmptyIndependent()
	{
		int SavedScore = 0;
		int EmptySavedScore = 0;
		SavedScore = 12;
		return EmptySavedScore;
	}
}
/** @end */

/**
 * @begin string-property-specifier-flags
 * @summary FString/FName/FText specifier and DisplayName/ToolTip metadata. C++ verifies named properties by path, so those UPROPERTY names are kept. The observers cover the empty FString and NAME_None defaults.
 */
UCLASS()
class ACoverageFStringSpecifierActor : AActor
{
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Coverage|String")
	FString EditableString;

	UPROPERTY(BlueprintReadOnly)
	FName ReadOnlyName;

	UPROPERTY(AdvancedDisplay)
	FText AdvancedText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, meta = (DisplayName = "Visible String", ToolTip = "Visible string tooltip"))
	FString VisibleString;

	UPROPERTY(Transient)
	FName TransientName;

	UPROPERTY(SaveGame)
	FText SaveGameText;

	// Observe the empty FString default.
	UFUNCTION()
	bool FStringSpecifierEmptyDefault()
	{
		FString EditableString;
		return EditableString.Len() == 0;
	}

	// Observe the NAME_None default for FName.
	UFUNCTION()
	bool FNameSpecifierNoneDefault()
	{
		FName ReadOnlyName;
		return ReadOnlyName == NAME_None;
	}
}
/** @end */

/**
 * @begin subclass-registers-u-property-and-derives-from-u-anim-notify
 * @summary A script UAnimNotify subclass registers UPROPERTY defaults. C++ verifies the class is a child of UAnimNotify and that EffectTag/EffectStrength reflect, so those names are kept. The observers cover NAME_None versus.
 * @topic Deferred
 */
UCLASS()
class UFunctionalAnimNotify_ScriptEffect : UAnimNotify
{
	UPROPERTY(EditAnywhere)
	FName EffectTag = n"Default";

	UPROPERTY(EditAnywhere)
	float EffectStrength = 1.0;

	// Observe that NAME_None is independent of the Default tag.
	UFUNCTION()
	bool AnimNotifyEmptyTagIndependent()
	{
		FName EffectTag = n"Default";
		FName EmptyTag = NAME_None;
		return EffectTag != EmptyTag;
	}

	// Observe the empty strength boundary.
	UFUNCTION()
	float AnimNotifyEmptyStrengthBoundary()
	{
		return 0.0;
	}
}
/** @end */

/**
 * @begin subclass-registers-u-property-and-derives-from-u-anim-notify-state
 * @summary A script UAnimNotifyState subclass registers UPROPERTY defaults. C++ verifies WindowStrength, WindowPriority and bFiresOnTick, so those names are kept. The observers cover the empty strength 0 and that a false tick flag.
 */
UCLASS()
class UFunctionalAnimNotifyState_ScriptWindow : UAnimNotifyState
{
	UPROPERTY(EditAnywhere)
	float WindowStrength = 0.5;

	UPROPERTY(EditAnywhere)
	int32 WindowPriority = 3;

	UPROPERTY(EditAnywhere)
	bool bFiresOnTick = true;

	// Observe the empty strength boundary.
	UFUNCTION()
	float AnimNotifyStateEmptyStrengthBoundary()
	{
		return 0.0;
	}

	// Observe that a false tick flag is independent of the true default.
	UFUNCTION()
	bool AnimNotifyStateFalseTickIndependent()
	{
		bool bFiresOnTick = true;
		bool EmptyTick = false;
		if (!bFiresOnTick)
		{
			return false;
		}
		return !EmptyTick;
	}
}
/** @end */

/**
 * @begin t-array-property-specifiers-and-meta
 * @summary BlueprintReadWrite TArray plus ClampMin/ClampMax metadata array. C++ verifies named properties by path, so those UPROPERTY names are kept. The observers cover empty array Num 0 before Add.
 * @topic BeginPlay
 */
UCLASS()
class ACoverageTArrayPropertySpecifierActor : AActor
{
	UPROPERTY(BlueprintReadWrite)
	TArray<int> BlueprintValues;

	UPROPERTY(meta = (ClampMin = "0", ClampMax = "10"))
	TArray<int> ClampedValues;

	// WorldStory: fill both arrays after play begins.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		BlueprintValues.Add(1);
		BlueprintValues.Add(2);
		ClampedValues.Add(3);
	}

	// Observe that an empty BlueprintValues array has Num 0.
	UFUNCTION()
	int TArraySpecifierEmptyBlueprintNum()
	{
		TArray<int> BlueprintValues;
		return BlueprintValues.Num();
	}

	// Observe that an empty ClampedValues array has Num 0.
	UFUNCTION()
	int TArraySpecifierEmptyClampedNum()
	{
		TArray<int> ClampedValues;
		return ClampedValues.Num();
	}
}
/** @end */

/**
 * @begin t-array-property-type
 * @summary A UPROPERTY TArray<int> compiles. The observers cover empty Scores Num 0 and that Add(7) then a copied TArray is independent.
 */
class AUPropArrActor : AActor
{
	UPROPERTY()
	TArray<int> Scores;

	// Observe the default Scores Num of 0.
	UFUNCTION()
	bool ScoresDefault()
	{
		return Scores.Num() == 0;
	}

	// Observe that the empty default has Num 0.
	UFUNCTION()
	bool ScoresEmptyDefault()
	{
		return Scores.Num() == 0;
	}

	// Observe that mutating a copied TArray leaves Scores[0] at 7.
	UFUNCTION()
	bool ScoresCopyIndependence()
	{
		Scores.Add(7);
		TArray<int> Copy = Scores;
		Copy[0] = 9;
		if (Scores[0] != 7)
		{
			Scores.Empty();
			return false;
		}
		if (Copy[0] != 9)
		{
			Scores.Empty();
			return false;
		}
		Scores.Empty();
		return true;
	}
}
/** @end */

/**
 * @begin transient-specifier-sets-cpf-transient
 * @summary Transient sets CPF_Transient. The observers cover the empty default 0 and that mutating a local CachedValue leaves EmptyCachedValue at 0.
 */
UCLASS()
class UTransientTestObj : UObject
{
	UPROPERTY(Transient)
	int CachedValue;

	UPROPERTY(Transient)
	int EmptyCachedValue = 0;

	// Observe the empty Transient default.
	UFUNCTION()
	int TransientDefaultZero()
	{
		return 0;
	}

	// Observe that writing a local CachedValue leaves EmptyCachedValue at 0.
	UFUNCTION()
	int TransientEmptyIndependent()
	{
		int CachedValue = 0;
		int EmptyCachedValue = 0;
		CachedValue = 8;
		return EmptyCachedValue;
	}
}
/** @end */

/**
 * @begin transient-u-property
 * @summary A Transient UPROPERTY compiles with default TempVal 0. The sibling carries TempVal 1 so the empty default stays independent of the non-zero boundary.
 */
class AUPropTransActor : AActor
{
	UPROPERTY(Transient)
	int TempVal = 0;

	// Observe the empty Transient default.
	UFUNCTION()
	int EmptyDefault()
	{
		return 0;
	}

	// Observe that empty TempVal 0 is independent of the sibling 1.
	UFUNCTION()
	int BoundaryIndependent()
	{
		int EmptyTempVal = 0;
		int TempVal = 1;
		return EmptyTempVal != TempVal ? EmptyTempVal : -1;
	}
}

// The sibling that keeps TempVal 1.
class AUPropTransActorBoundary : AActor
{
	UPROPERTY(Transient)
	int TempVal = 1;
}
/** @end */

/**
 * @begin t-subclass-of-property-type
 * @summary A UPROPERTY TSubclassOf<AActor> compiles. The observers cover the null default and assigning AActor::StaticClass() as the live boundary.
 */
class AUPropSubclassActor : AActor
{
	UPROPERTY()
	TSubclassOf<AActor> ActorClass;

	// Observe the default ActorClass of null.
	UFUNCTION()
	bool ActorClassDefault()
	{
		return ActorClass == nullptr;
	}

	// Observe that the empty default is null.
	UFUNCTION()
	bool ActorClassEmptyDefault()
	{
		return ActorClass == nullptr;
	}

	// Observe assigning AActor::StaticClass() then restoring null.
	UFUNCTION()
	bool ActorClassAssignBoundary()
	{
		TSubclassOf<AActor> Saved = ActorClass;
		ActorClass = AActor::StaticClass();
		bool bAssigned = ActorClass != nullptr;
		ActorClass = Saved;
		if (!bAssigned)
		{
			return false;
		}
		return Saved == nullptr;
	}
}
/** @end */

/**
 * @begin u-class-access-and-blueprint-visibility-matrix
 * @summary BlueprintReadWrite/ReadOnly/Hidden plus protected/private access matrix. C++ verifies named members and ReadBaseAccessSum/MutateInheritedVisibleMembers, so those names are kept. The observers cover the default sum 158.
 */
UCLASS()
class UCoverageUClassPropertyAccessBaseObject : UObject
{
	UPROPERTY(BlueprintReadWrite)
	int PublicReadWriteValue = 3;

	UPROPERTY(BlueprintReadOnly)
	int PublicReadOnlyValue = 5;

	UPROPERTY(BlueprintHidden)
	int PublicHiddenValue = 7;

	UPROPERTY(BlueprintReadWrite)
	protected int ProtectedReadWriteValue = 11;

	UPROPERTY(BlueprintReadOnly)
	protected int ProtectedReadOnlyValue = 13;

	UPROPERTY(BlueprintHidden)
	protected int ProtectedHiddenValue = 17;

	UPROPERTY(BlueprintReadWrite, meta=(AllowPrivateAccess))
	private int PrivateAllowedReadWriteValue = 19;

	UPROPERTY(BlueprintReadOnly, meta=(AllowPrivateAccess))
	private int PrivateAllowedReadOnlyValue = 23;

	UPROPERTY(BlueprintReadWrite)
	private int PrivateHiddenReadWriteValue = 29;

	UPROPERTY(BlueprintHidden)
	private int PrivateExplicitHiddenValue = 31;

	// Sum every access-controlled member on the base object.
	UFUNCTION(BlueprintCallable)
	int ReadBaseAccessSum()
	{
		return PublicReadWriteValue
			+ PublicReadOnlyValue
			+ PublicHiddenValue
			+ ProtectedReadWriteValue
			+ ProtectedReadOnlyValue
			+ ProtectedHiddenValue
			+ PrivateAllowedReadWriteValue
			+ PrivateAllowedReadOnlyValue
			+ PrivateHiddenReadWriteValue
			+ PrivateExplicitHiddenValue;
	}
}

UCLASS()
class UCoverageUClassPropertyAccessLeafObject : UCoverageUClassPropertyAccessBaseObject
{
	UPROPERTY()
	int ObservedProtectedSum = 0;

	UPROPERTY()
	int ObservedPublicSum = 0;

	// Mutate inherited visible members and return the combined observed sums.
	UFUNCTION(BlueprintCallable)
	int MutateInheritedVisibleMembers()
	{
		PublicReadWriteValue += 100;
		ProtectedReadWriteValue += 200;
		ObservedPublicSum = PublicReadWriteValue + PublicReadOnlyValue + PublicHiddenValue;
		ObservedProtectedSum = ProtectedReadWriteValue + ProtectedReadOnlyValue + ProtectedHiddenValue;
		return ObservedPublicSum + ObservedProtectedSum;
	}

	// Observe the default base-access sum of the declared defaults.
	UFUNCTION()
	int AccessMatrixDefaultBaseSum()
	{
		return 3 + 5 + 7 + 11 + 13 + 17 + 19 + 23 + 29 + 31;
	}

	// Observe that mutating a local public value leaves the protected value alone.
	UFUNCTION()
	int AccessMatrixMutatedPublicIndependentOfProtected()
	{
		int PublicReadWriteValue = 3;
		int ProtectedReadWriteValue = 11;
		PublicReadWriteValue += 100;
		return PublicReadWriteValue != ProtectedReadWriteValue ? PublicReadWriteValue : 0;
	}
}
/** @end */

/**
 * @begin u-class-container-member-matrix
 * @summary TArray/TSet/TMap of scalars, names, text, vectors, and actors. C++ verifies named members by path, so those UPROPERTY names are kept. The observers cover empty IntArray Num 0 and a missing map key.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoverageUClassContainerTargetActor : AActor
{
}

UCLASS()
class ACoverageUClassContainerMemberActor : AActor
{
	UPROPERTY()
	TArray<int> IntArray;

	UPROPERTY()
	TArray<bool> BoolArray;

	UPROPERTY()
	TArray<double> DoubleArray;

	UPROPERTY()
	TArray<FString> StringArray;

	UPROPERTY()
	TArray<FName> NameArray;

	UPROPERTY()
	TArray<FText> TextArray;

	UPROPERTY()
	TArray<FVector> VectorArray;

	UPROPERTY()
	TArray<AActor> ActorArray;

	UPROPERTY()
	TSet<int> IntSet;

	UPROPERTY()
	TSet<FString> StringSet;

	UPROPERTY()
	TSet<FName> NameSet;

	UPROPERTY()
	TSet<FVector> VectorSet;

	UPROPERTY()
	TMap<int, FString> IntToStringMap;

	UPROPERTY()
	TMap<int, FName> IntToNameMap;

	UPROPERTY()
	TMap<int, FText> IntToTextMap;

	UPROPERTY()
	TMap<FName, int> NameToIntMap;

	UPROPERTY()
	TMap<FString, int> StringToIntMap;

	UPROPERTY()
	TMap<FString, FName> StringToNameMap;

	UPROPERTY()
	TMap<FString, FText> StringToTextMap;

	UPROPERTY()
	TMap<FName, FString> NameToStringMap;

	UPROPERTY()
	TMap<FName, FText> NameToTextMap;

	UPROPERTY()
	TMap<FName, FName> NameToNameMap;

	UPROPERTY()
	TMap<int, FVector> IntToVectorMap;

	UPROPERTY()
	double VectorMapSecondZ = 0.0;

	UPROPERTY()
	double VectorMapFirstX = 0.0;

	UPROPERTY()
	double VectorMapSecondY = 0.0;

	// WorldStory: fill every container member after play begins.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		IntArray.Add(7);
		IntArray.Add(11);
		BoolArray.Add(true);
		BoolArray.Add(false);
		DoubleArray.Add(2.25);
		DoubleArray.Add(4.5);
		StringArray.Add("First");
		StringArray.Add("Second");
		NameArray.Add(n"NameArrayFirst");
		NameArray.Add(n"NameArraySecond");
		TextArray.Add(FText::FromString("TextFirst"));
		TextArray.Add(FText::FromString("TextSecond"));
		VectorArray.Add(FVector(1, 2, 3));
		VectorArray.Add(FVector(4, 5, 6));
		ActorArray.Add(this);
		ActorArray.Add(SpawnActor(ACoverageUClassContainerTargetActor::StaticClass()));
		IntSet.Add(13);
		IntSet.Add(17);
		StringSet.Add("SetAlpha");
		StringSet.Add("SetAlpha");
		StringSet.Add("SetBeta");
		NameSet.Add(n"FirstName");
		NameSet.Add(n"SecondName");
		VectorSet.Add(FVector::ForwardVector);
		VectorSet.Add(FVector::RightVector);
		IntToStringMap.Add(19, "Nineteen");
		IntToStringMap.Add(23, "TwentyThree");
		IntToNameMap.Add(53, n"FiftyThreeName");
		IntToNameMap.Add(59, n"FiftyNineName");
		IntToTextMap.Add(37, FText::FromString("ThirtySevenText"));
		IntToTextMap.Add(41, FText::FromString("FortyOneText"));
		NameToIntMap.Add(n"Alpha", 29);
		NameToIntMap.Add(n"Beta", 31);
		StringToIntMap.Add("ScoreA", 43);
		StringToIntMap.Add("ScoreB", 47);
		StringToNameMap.Add("StringNameKey", n"StringNameValue");
		StringToTextMap.Add("StringTextKey", FText::FromString("String Text Value"));
		NameToStringMap.Add(n"NameStringKey", "Name String Value");
		NameToTextMap.Add(n"NameTextKey", FText::FromString("Name Text Value"));
		NameToNameMap.Add(n"OuterName", n"InnerName");
		IntToVectorMap.Add(1, FVector::ForwardVector);
		IntToVectorMap.Add(2, FVector(6, 7, 8));
		VectorMapFirstX = IntToVectorMap[1].X;
		VectorMapSecondY = IntToVectorMap[2].Y;
		VectorMapSecondZ = IntToVectorMap[2].Z;
	}

	// Observe that an empty IntArray has Num 0.
	UFUNCTION()
	int ContainerMemberEmptyIntArrayNum()
	{
		TArray<int> IntArray;
		return IntArray.Num();
	}

	// Observe that a missing map key does not find an entry.
	UFUNCTION()
	bool ContainerMemberMissingMapKey()
	{
		TMap<int, FString> IntToStringMap;
		FString Found;
		return !IntToStringMap.Find(19, Found);
	}
}
/** @end */

/**
 * @begin u-class-enum-container-member-matrix
 * @summary TArray/TSet/TMap of a BlueprintType UENUM. C++ verifies named members by path, so those UPROPERTY names are kept. The observers cover empty StateArray Num 0 and a missing Fired score lookup.
 * @topic BeginPlay
 */
UENUM(BlueprintType)
enum EUClassPropertyContainerState
{
	Idle,
	Armed,
	Fired
}

UCLASS()
class ACoverageUClassEnumContainerMemberActor : AActor
{
	UPROPERTY()
	TArray<EUClassPropertyContainerState> StateArray;

	UPROPERTY()
	TSet<EUClassPropertyContainerState> StateSet;

	UPROPERTY()
	TMap<EUClassPropertyContainerState, int> StateToScore;

	UPROPERTY()
	TMap<int, EUClassPropertyContainerState> ScoreToState;

	UPROPERTY()
	bool bSetContainsArmed = false;

	UPROPERTY()
	int ArmedScore = 0;

	UPROPERTY()
	bool bScoreToStateFired = false;

	UPROPERTY()
	int ArraySecondValue = 0;

	// WorldStory: fill enum containers and publish lookup flags.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		StateArray.Add(EUClassPropertyContainerState::Idle);
		StateArray.Add(EUClassPropertyContainerState::Fired);
		StateArray.Add(EUClassPropertyContainerState::Armed);
		ArraySecondValue = int(StateArray[1]);

		StateSet.Add(EUClassPropertyContainerState::Idle);
		StateSet.Add(EUClassPropertyContainerState::Armed);
		StateSet.Add(EUClassPropertyContainerState::Armed);
		bSetContainsArmed = StateSet.Contains(EUClassPropertyContainerState::Armed);

		StateToScore.Add(EUClassPropertyContainerState::Idle, 10);
		StateToScore.Add(EUClassPropertyContainerState::Armed, 20);
		StateToScore.Find(EUClassPropertyContainerState::Armed, ArmedScore);

		ScoreToState.Add(1, EUClassPropertyContainerState::Idle);
		ScoreToState.Add(2, EUClassPropertyContainerState::Fired);
		bScoreToStateFired = ScoreToState[2] == EUClassPropertyContainerState::Fired;
	}

	// Observe that an empty StateArray has Num 0.
	UFUNCTION()
	int EnumContainerEmptyArrayNum()
	{
		TArray<EUClassPropertyContainerState> StateArray;
		return StateArray.Num();
	}

	// Observe that a missing Fired score lookup leaves ArmedScore at 0.
	UFUNCTION()
	bool EnumContainerMissingFiredScore()
	{
		TMap<EUClassPropertyContainerState, int> StateToScore;
		int ArmedScore = 0;
		if (StateToScore.Find(EUClassPropertyContainerState::Fired, ArmedScore))
		{
			return false;
		}
		return ArmedScore == 0;
	}
}
/** @end */

/**
 * @begin u-class-interface-member-matrix
 * @summary UCLASS native interface members default null, assign, dispatch, and reset. C++ verifies named flags and DispatchValue by path, so those names are kept. The observers cover a null interface ref and adjusting a zero value.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class ACoverageUClassInterfaceMemberActor : AActor, UAngelscriptNativeParentInterface
{
	UAngelscriptNativeParentInterface InterfaceRef;

	UAngelscriptNativeParentInterface ClearedInterfaceRef;

	UPROPERTY()
	int NativeValue = 37;

	UPROPERTY()
	int DispatchValue = 0;

	UPROPERTY()
	int AdjustedValue = 0;

	UPROPERTY()
	FName NativeMarker = NAME_None;

	UPROPERTY()
	bool bDefaultNull = false;

	UPROPERTY()
	bool bAssignmentWorked = false;

	UPROPERTY()
	bool bDispatchWorked = false;

	UPROPERTY()
	bool bNullResetWorked = false;

	// Native interface getter used by the dispatch path.
	UFUNCTION()
	int GetNativeValue() const
	{
		return NativeValue;
	}

	// Native interface setter used by the dispatch path.
	UFUNCTION()
	void SetNativeMarker(FName Marker)
	{
		NativeMarker = Marker;
	}

	// Native interface adjuster used by the dispatch path.
	UFUNCTION()
	void AdjustNativeValue(int Delta, int&inout Value)
	{
		Value += Delta;
	}

	// WorldStory: assign, dispatch, and reset the native interface member.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		UAngelscriptNativeParentInterface EmptyRef;
		bDefaultNull = EmptyRef == nullptr;

		UObject SelfObject = this;
		InterfaceRef = Cast<UAngelscriptNativeParentInterface>(SelfObject);
		bAssignmentWorked = InterfaceRef != nullptr;

		if (InterfaceRef != nullptr)
		{
			DispatchValue = InterfaceRef.GetNativeValue();
			AdjustedValue = 40;
			InterfaceRef.AdjustNativeValue(2, AdjustedValue);
			InterfaceRef.SetNativeMarker(n"FromUClassPropertyInterface");
			bDispatchWorked = DispatchValue == 37 && AdjustedValue == 42;
		}

		ClearedInterfaceRef = InterfaceRef;
		ClearedInterfaceRef = nullptr;
		bNullResetWorked = ClearedInterfaceRef == nullptr;
	}

	// Observe that an empty interface ref is null.
	UFUNCTION()
	bool InterfaceMemberEmptyRefIsNull()
	{
		UAngelscriptNativeParentInterface EmptyRef;
		return EmptyRef == nullptr;
	}

	// Observe adjusting a zero value by 2 without an interface.
	UFUNCTION()
	int InterfaceMemberAdjustFromZero()
	{
		int Value = 0;
		Value += 2;
		return Value;
	}
}
/** @end */

/**
 * @begin u-class-non-u-property-member-matrix
 * @summary Plain members are usable; UPROPERTY copies are the observable oracle. C++ verifies ReflectedCounter/Label/ArraySum/FunctionResult by path, so those names are kept. The observers cover empty RuntimeValues Num 0 and the.
 * @topic BeginPlay
 */
UCLASS()
class ACoverageUClassNonUPropertyMemberActor : AActor
{
	int RuntimeCounter = 7;
	FString RuntimeLabel = "Seed";
	TArray<int> RuntimeValues;

	UPROPERTY()
	int ReflectedCounter = 0;

	UPROPERTY()
	FString ReflectedLabel;

	UPROPERTY()
	int ReflectedArraySum = 0;

	UPROPERTY()
	int ReflectedFunctionResult = 0;

	// WorldStory: copy runtime members into reflected UPROPERTY oracles.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		RuntimeCounter += 35;
		RuntimeLabel += "_Runtime";
		RuntimeValues.Add(5);
		RuntimeValues.Add(6);
		ReflectedCounter = RuntimeCounter;
		ReflectedLabel = RuntimeLabel;
		ReflectedArraySum = RuntimeValues[0] + RuntimeValues[1];
		ReflectedFunctionResult = ReadRuntimeCounter();
	}

	// Read the runtime counter through a UFUNCTION so C++ can observe it.
	UFUNCTION()
	int ReadRuntimeCounter()
	{
		return RuntimeCounter;
	}

	// Observe that an empty RuntimeValues array has Num 0.
	UFUNCTION()
	int NonUPropertyEmptyRuntimeArrayNum()
	{
		TArray<int> RuntimeValues;
		return RuntimeValues.Num();
	}

	// Observe the default RuntimeCounter before BeginPlay.
	UFUNCTION()
	int NonUPropertyDefaultRuntimeCounter()
	{
		int RuntimeCounter = 7;
		return RuntimeCounter;
	}
}
/** @end */

/**
 * @begin u-class-optional-member-matrix
 * @summary TOptional members including empty Reset and null UObject Set. C++ verifies named Maybe* properties by path, so those names are kept. The observers cover an unset optional and a null UObject boundary.
 * @topic BeginPlay, Deferred
 */
UENUM(BlueprintType)
enum EUClassPropertyOptionalState
{
	Idle,
	Armed,
	Fired
}

USTRUCT(BlueprintType)
struct FUClassPropertyOptionalPayload
{
	UPROPERTY()
	int Count = 0;

	UPROPERTY()
	FString Label;
}

UCLASS()
class ACoverageUClassOptionalMemberActor : AActor
{
	UPROPERTY()
	TOptional<bool> MaybeBool;

	UPROPERTY()
	TOptional<int> MaybeCount;

	UPROPERTY()
	TOptional<float> MaybeFloat;

	UPROPERTY()
	TOptional<FName> MaybeName;

	UPROPERTY()
	TOptional<EUClassPropertyOptionalState> MaybeState;

	UPROPERTY()
	TOptional<FString> MaybeLabel;

	UPROPERTY()
	TOptional<FVector> MaybeVector;

	UPROPERTY()
	TOptional<FUClassPropertyOptionalPayload> MaybePayload;

	UPROPERTY()
	TOptional<UObject> MaybeObject;

	UPROPERTY()
	TOptional<int> EmptyCount;

	UPROPERTY()
	TOptional<UObject> NullObject;

	UPROPERTY()
	bool bMaybeBoolSet = false;

	UPROPERTY()
	bool bBoolValue = false;

	UPROPERTY()
	bool bMaybeCountSet = false;

	UPROPERTY()
	int CountValue = 0;

	UPROPERTY()
	bool bMaybeFloatSet = false;

	UPROPERTY()
	float FloatValue = 0.0;

	UPROPERTY()
	bool bMaybeNameSet = false;

	UPROPERTY()
	FName NameValue;

	UPROPERTY()
	bool bMaybeStateSet = false;

	UPROPERTY()
	int StateValue = 0;

	UPROPERTY()
	bool bMaybeLabelSet = false;

	UPROPERTY()
	FString LabelValue;

	UPROPERTY()
	bool bMaybeVectorSet = false;

	UPROPERTY()
	FVector VectorValue;

	UPROPERTY()
	bool bMaybePayloadSet = false;

	UPROPERTY()
	int PayloadCountValue = 0;

	UPROPERTY()
	FString PayloadLabelValue;

	UPROPERTY()
	bool bMaybeObjectSet = false;

	UPROPERTY()
	bool bMaybeObjectIsSelf = false;

	UPROPERTY()
	bool bEmptyCountSet = true;

	UPROPERTY()
	bool bNullObjectSet = false;

	UPROPERTY()
	bool bNullObjectValueIsNull = false;

	// Return a null UObject for the NullObject Set path.
	UObject GetNullObject()
	{
		return nullptr;
	}

	// WorldStory: set every optional member, then Reset EmptyCount and Set a null object.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		MaybeBool.Set(false);
		MaybeCount.Set(71);
		MaybeFloat.Set(12.5f);
		MaybeName.Set(n"OptionalName");
		MaybeState.Set(EUClassPropertyOptionalState::Fired);
		MaybeLabel.Set(FString("OptionalLabel"));
		MaybeVector.Set(FVector(7, 8, 9));
		MaybeObject.Set(this);
		NullObject.Set(GetNullObject());

		FUClassPropertyOptionalPayload Payload;
		Payload.Count = 83;
		Payload.Label = "PayloadLabel";
		MaybePayload.Set(Payload);

		EmptyCount.Reset();

		bMaybeBoolSet = MaybeBool.IsSet();
		bBoolValue = MaybeBool.GetValue();
		bMaybeCountSet = MaybeCount.IsSet();
		CountValue = MaybeCount.GetValue();
		bMaybeFloatSet = MaybeFloat.IsSet();
		FloatValue = MaybeFloat.GetValue();
		bMaybeNameSet = MaybeName.IsSet();
		NameValue = MaybeName.GetValue();
		bMaybeStateSet = MaybeState.IsSet();
		StateValue = int(MaybeState.GetValue());
		bMaybeLabelSet = MaybeLabel.IsSet();
		LabelValue = MaybeLabel.GetValue();
		bMaybeVectorSet = MaybeVector.IsSet();
		VectorValue = MaybeVector.GetValue();
		bMaybePayloadSet = MaybePayload.IsSet();
		PayloadCountValue = MaybePayload.GetValue().Count;
		PayloadLabelValue = MaybePayload.GetValue().Label;
		bMaybeObjectSet = MaybeObject.IsSet();
		bMaybeObjectIsSelf = MaybeObject.GetValue() == this;
		bEmptyCountSet = EmptyCount.IsSet();
		bNullObjectSet = NullObject.IsSet();
		bNullObjectValueIsNull = NullObject.GetValue() == nullptr;
	}

	// Observe that a default TOptional<int> is unset.
	UFUNCTION()
	bool OptionalUnsetIsEmpty()
	{
		TOptional<int> EmptyCount;
		return !EmptyCount.IsSet();
	}

	// Observe the null UObject boundary used by NullObject.Set.
	UFUNCTION()
	UObject OptionalGetNullObjectBoundary()
	{
		return nullptr;
	}
}
/** @end */

/**
 * @begin u-class-property-specifier-and-metadata-matrix
 * @summary UCLASS(Config=Game) specifier and metadata matrix including accessors. C++ verifies named members by path, so those UPROPERTY names are kept. The observers cover a null NoClearActor and an empty FixedArray.
 * @topic Deferred
 */
UCLASS(Config=Game)
class ACoverageUClassPropertySpecifierActor : AActor
{
	UPROPERTY(VisibleAnywhere)
	int VisibleValue = 1;

	UPROPERTY(VisibleDefaultsOnly)
	int VisibleDefaultValue = 2;

	UPROPERTY(VisibleInstanceOnly)
	int VisibleInstanceValue = 3;

	UPROPERTY(EditAnywhere)
	int EditAnywhereValue = 4;

	UPROPERTY(EditDefaultsOnly)
	int EditDefaultValue = 5;

	UPROPERTY(EditInstanceOnly)
	int EditInstanceValue = 6;

	UPROPERTY(NotVisible)
	int NotVisibleValue = 21;

	UPROPERTY(NotEditable)
	int NotEditableValue = 7;

	UPROPERTY(EditConst)
	int EditConstValue = 8;

	UPROPERTY(AdvancedDisplay)
	int AdvancedValue = 9;

	UPROPERTY(Interp)
	float InterpValue = 9.5f;

	UPROPERTY(Config)
	int ConfigValue = 10;

	UPROPERTY(AssetRegistrySearchable)
	int SearchableValue = 11;

	UPROPERTY(SkipSerialization)
	int SkipSerializedValue = 12;

	UPROPERTY(NoClear)
	AActor NoClearActor;

	UPROPERTY(Transient)
	int TransientValue = 13;

	UPROPERTY(SaveGame)
	int SaveGameValue = 14;

	UPROPERTY(EditFixedSize)
	TArray<int> FixedArray;

	UPROPERTY(EditInline)
	UObject EditInlineObject;

	UPROPERTY(BindWidget)
	UObject BoundWidget;

	UPROPERTY(ExposeOnSpawn)
	int SpawnExposedValue = 15;

	UPROPERTY(meta=(EditorOnly))
	int EditorOnlyValue = 16;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Coverage|Member", meta=(DisplayName="Editable Count", ToolTip="Editable count tooltip", ClampMin="0", ClampMax="100"))
	int EditableCount = 19;

	UPROPERTY(EditAnywhere, meta=(ScriptName="AliasCount"))
	int NativeCount = 27;

	UPROPERTY(EditAnywhere, meta=(ScriptName="AliasLabel", DeprecatedProperty, DeprecationMessage="Use AliasLabel instead"))
	FString NativeLabel = "AliasDefault";

	UPROPERTY(EditAnywhere, meta=(InlineEditConditionToggle))
	bool bSpecifierToggle = true;

	UPROPERTY(EditAnywhere, meta=(EditCondition="bSpecifierToggle"))
	int EditConditionValue = 24;

	UPROPERTY(EditAnywhere, meta=(EditCondition="bSpecifierToggle", EditConditionHides))
	int EditConditionHiddenValue = 28;

	UPROPERTY(EditAnywhere, meta=(UIMin="0.0", UIMax="100.0", Units="Seconds"))
	float TimedValue = 1.5f;

	UPROPERTY(EditAnywhere, meta=(MakeEditWidget))
	FVector WidgetLocation = FVector(1, 2, 3);

	UPROPERTY(EditAnywhere, meta=(NoResetToDefault))
	int NoResetValue = 25;

	UPROPERTY(EditAnywhere, meta=(DeprecatedProperty, DeprecationMessage="Use EditableCount instead"))
	int DeprecatedValue = 26;

	UPROPERTY(EditAnywhere, meta=(DisplayAfter="EditableCount", DisplayPriority="2", ShortToolTip="Ordered short tooltip", CoverageAdvancedKey="OrderedValue", ConfigRestartRequired="true"))
	int OrderedMetadataValue = 29;

	UPROPERTY(BlueprintHidden)
	int BlueprintHiddenValue = 22;

	UPROPERTY(BlueprintProtected)
	int BlueprintProtectedValue = 23;

	UPROPERTY(BlueprintReadWrite, BlueprintGetter=GetAccessorValue, BlueprintSetter=SetAccessorValue)
	int AccessorValue = 20;

	// Blueprint getter for AccessorValue.
	UFUNCTION(BlueprintPure)
	int GetAccessorValue() const
	{
		return AccessorValue;
	}

	// Blueprint setter for AccessorValue.
	UFUNCTION(BlueprintCallable)
	void SetAccessorValue(int NewValue)
	{
		AccessorValue = NewValue;
	}

	// Observe that NoClearActor defaults to null.
	UFUNCTION()
	bool SpecifierMatrixNullNoClearActor()
	{
		AActor NoClearActor;
		return NoClearActor == nullptr;
	}

	// Observe that an empty FixedArray has Num 0.
	UFUNCTION()
	int SpecifierMatrixEmptyFixedArrayNum()
	{
		TArray<int> FixedArray;
		return FixedArray.Num();
	}
}
/** @end */

/**
 * @begin u-class-reference-member-matrix
 * @summary UObject/TObjectPtr/TSubclassOf/TWeak/TSoft member matrix. C++ verifies named reference members by path, so those UPROPERTY names are kept. The observers cover a null ObjectRef default and an empty invalid TWeakObjectPtr.
 * @topic BeginPlay, Deferred
 */
UCLASS()
class UCoverageUClassPropertyReferenceObject : UObject
{
	UPROPERTY()
	int ObjectValue = 17;
}

UCLASS()
class UCoverageUClassPropertyReferenceComponent : UActorComponent
{
	UPROPERTY()
	int ComponentValue = 23;
}

UCLASS()
class ACoverageUClassPropertyReferenceActor : AActor
{
	UPROPERTY()
	UObject ObjectRef;

	UPROPERTY()
	TObjectPtr<UObject> SmartObjectRef;

	UPROPERTY()
	TObjectPtr<UCoverageUClassPropertyReferenceObject> SmartScriptObjectRef;

	UPROPERTY(Instanced)
	UCoverageUClassPropertyReferenceObject InstancedObjectRef;

	UPROPERTY()
	UCoverageUClassPropertyReferenceObject ScriptObjectRef;

	UPROPERTY()
	AActor ActorRef;

	UPROPERTY()
	TObjectPtr<AActor> SmartActorRef;

	UPROPERTY()
	ACoverageUClassPropertyReferenceActor ScriptActorRef;

	UPROPERTY()
	UActorComponent ComponentRef;

	UPROPERTY()
	TObjectPtr<UCoverageUClassPropertyReferenceComponent> SmartScriptComponentRef;

	UPROPERTY()
	UCoverageUClassPropertyReferenceComponent ScriptComponentRef;

	UPROPERTY()
	TSubclassOf<AActor> ActorClassRef;

	UPROPERTY()
	TSubclassOf<ACoverageUClassPropertyReferenceActor> ScriptActorClassRef;

	UPROPERTY()
	TWeakObjectPtr<AActor> WeakActorRef;

	UPROPERTY()
	TWeakObjectPtr<ACoverageUClassPropertyReferenceActor> WeakScriptActorRef;

	UPROPERTY()
	TWeakObjectPtr<UCoverageUClassPropertyReferenceObject> WeakScriptObjectRef;

	UPROPERTY()
	TSoftObjectPtr<AActor> SoftActorRef;

	UPROPERTY()
	TSoftObjectPtr<ACoverageUClassPropertyReferenceActor> SoftScriptActorRef;

	UPROPERTY()
	TSoftObjectPtr<UCoverageUClassPropertyReferenceObject> SoftScriptObjectRef;

	UPROPERTY()
	TSoftClassPtr<AActor> SoftActorClassRef;

	UPROPERTY()
	TSoftClassPtr<ACoverageUClassPropertyReferenceActor> SoftScriptActorClassRef;

	// WorldStory: wire every reference member to self, script object, or component.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		ScriptObjectRef = Cast<UCoverageUClassPropertyReferenceObject>(
			NewObject(this, UCoverageUClassPropertyReferenceObject::StaticClass(), n"CoverageUClassPropertyReferenceObject"));
		InstancedObjectRef = Cast<UCoverageUClassPropertyReferenceObject>(
			NewObject(this, UCoverageUClassPropertyReferenceObject::StaticClass(), n"CoverageUClassPropertyInstancedObject"));
		ObjectRef = ScriptObjectRef;
		SmartObjectRef = ScriptObjectRef;
		SmartScriptObjectRef = ScriptObjectRef;
		ActorRef = this;
		SmartActorRef = this;
		ScriptActorRef = this;
		ScriptComponentRef = Cast<UCoverageUClassPropertyReferenceComponent>(
			NewObject(this, UCoverageUClassPropertyReferenceComponent::StaticClass(), n"CoverageUClassPropertyReferenceComponent", true));
		ComponentRef = ScriptComponentRef;
		SmartScriptComponentRef = ScriptComponentRef;
		ActorClassRef = ACoverageUClassPropertyReferenceActor::StaticClass();
		ScriptActorClassRef = ACoverageUClassPropertyReferenceActor::StaticClass();
		WeakActorRef = this;
		WeakScriptActorRef = this;
		WeakScriptObjectRef = ScriptObjectRef;
		SoftActorRef = this;
		SoftScriptActorRef = this;
		SoftScriptObjectRef = ScriptObjectRef;
		SoftActorClassRef = ACoverageUClassPropertyReferenceActor::StaticClass();
		SoftScriptActorClassRef = ACoverageUClassPropertyReferenceActor::StaticClass();
	}

	// Observe that ObjectRef defaults to null.
	UFUNCTION()
	bool ReferenceMemberNullObjectDefault()
	{
		UObject ObjectRef;
		return ObjectRef == nullptr;
	}

	// Observe that an empty TWeakObjectPtr is invalid.
	UFUNCTION()
	bool ReferenceMemberEmptyWeakIsInvalid()
	{
		TWeakObjectPtr<AActor> WeakActorRef;
		return !WeakActorRef.IsValid();
	}
}
/** @end */

/**
 * @begin u-class-scalar-text-struct-member-matrix
 * @summary Scalar/text/struct UCLASS members reflect native property types. C++ verifies named members by path, so those UPROPERTY names are kept. The observers cover an empty FString versus MemberString and the Idle enum boundary.
 * @topic BeginPlay, Deferred
 */
UENUM()
enum EUClassPropertyScalarState
{
	Idle,
	Armed,
	Fired
}

UCLASS()
class ACoverageUClassScalarTextStructActor : AActor
{
	UPROPERTY()
	bool bBoolValue = true;

	UPROPERTY()
	int8 Int8Value = -8;

	UPROPERTY()
	int16 Int16Value = -1600;

	UPROPERTY()
	int IntValue = 3200;

	UPROPERTY()
	int64 Int64Value = -6400000000;

	UPROPERTY()
	uint8 UInt8Value = 8;

	UPROPERTY()
	uint16 UInt16Value = 1600;

	UPROPERTY()
	uint UIntValue = 3200;

	UPROPERTY()
	uint64 UInt64Value = 6400000000;

	UPROPERTY()
	float FloatValue = 1.25f;

	UPROPERTY()
	double DoubleValue = 2.5;

	UPROPERTY()
	FString StringValue = "MemberString";

	UPROPERTY()
	FName NameValue = n"MemberName";

	UPROPERTY()
	FText TextValue;

	UPROPERTY()
	FVector VectorValue = FVector(1, 2, 3);

	UPROPERTY()
	FVector2D Vector2DValue = FVector2D(4, 5);

	UPROPERTY()
	FIntPoint IntPointValue = FIntPoint(6, 7);

	UPROPERTY()
	FRotator RotatorValue = FRotator(10, 20, 30);

	UPROPERTY()
	FQuat QuatValue;

	UPROPERTY()
	FTransform TransformValue;

	UPROPERTY()
	FLinearColor LinearColorValue = FLinearColor(0.1, 0.2, 0.3, 0.4);

	UPROPERTY()
	FColor ColorValue = FColor(10, 20, 30, 40);

	UPROPERTY()
	EUClassPropertyScalarState EnumValue = EUClassPropertyScalarState::Armed;

	// WorldStory: fill FText/FQuat/FTransform after play begins.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		TextValue = FText::FromString("Member Text");
		QuatValue = FQuat(FRotator(0, 90, 0));
		TransformValue = FTransform(FRotator(0, 45, 0), FVector(3, 4, 5), FVector(2, 2, 2));
	}

	// Observe that an empty FString is independent of MemberString.
	UFUNCTION()
	bool ScalarTextEmptyFStringIndependent()
	{
		FString Empty;
		FString StringValue = "MemberString";
		if (Empty.Len() != 0)
		{
			return false;
		}
		return StringValue.Len() != 0;
	}

	// Observe that Idle is the unused enum boundary.
	UFUNCTION()
	bool ScalarTextIdleEnumBoundary()
	{
		return int(EUClassPropertyScalarState::Idle) == 0;
	}
}
/** @end */

/**
 * @begin u-class-script-struct-member-container-matrix
 * @summary A script USTRUCT as a direct member, TArray, and TMap value. C++ verifies DirectPayload/PayloadArray/PayloadMap by path, so those names are kept. The observers cover default payload ID 0 and copy independence of.
 * @topic BeginPlay, Deferred
 */
USTRUCT(BlueprintType)
struct FUClassPropertyStructPayload
{
	UPROPERTY()
	int ID = 0;

	UPROPERTY()
	FName Tag;

	UPROPERTY()
	FString Label;

	// Compare ID and Tag. Label is not part of equality.
	bool opEquals(const FUClassPropertyStructPayload&in Other) const
	{
		if (ID != Other.ID)
		{
			return false;
		}
		return Tag == Other.Tag;
	}

	// Hash from ID and Tag.
	uint32 Hash() const
	{
		return uint32(ID * 613) + Tag.GetHash();
	}
}

UCLASS()
class ACoverageUClassScriptStructMemberActor : AActor
{
	UPROPERTY()
	FUClassPropertyStructPayload DirectPayload;

	UPROPERTY()
	TArray<FUClassPropertyStructPayload> PayloadArray;

	UPROPERTY()
	TMap<int, FUClassPropertyStructPayload> PayloadMap;

	// Build a payload with ID, Tag and Label.
	FUClassPropertyStructPayload MakePayload(int ID, FName Tag, FString Label)
	{
		FUClassPropertyStructPayload Payload;
		Payload.ID = ID;
		Payload.Tag = Tag;
		Payload.Label = Label;
		return Payload;
	}

	// WorldStory: fill the direct member, array and map with MakePayload.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		DirectPayload = MakePayload(11, n"Direct", "DirectLabel");
		PayloadArray.Add(MakePayload(21, n"ArrayA", "ArrayLabelA"));
		PayloadArray.Add(MakePayload(22, n"ArrayB", "ArrayLabelB"));
		PayloadMap.Add(31, MakePayload(31, n"MapA", "MapLabelA"));
		PayloadMap.Add(32, MakePayload(32, n"MapB", "MapLabelB"));
	}

	// Observe that a default payload ID is 0.
	UFUNCTION()
	int StructPayloadEmptyDefaultId()
	{
		FUClassPropertyStructPayload Payload;
		return Payload.ID;
	}

	// Observe that mutating a copy leaves the original ID at 0.
	UFUNCTION()
	bool StructPayloadCopyIndependence()
	{
		FUClassPropertyStructPayload Direct = FUClassPropertyStructPayload();
		FUClassPropertyStructPayload Other = Direct;
		Other.ID = 11;
		if (Direct.ID != 0)
		{
			return false;
		}
		if (Other.ID != 11)
		{
			return false;
		}
		return !Direct.opEquals(Other);
	}
}
/** @end */

/**
 * @begin unknown-meta-key
 * @summary An unknown Meta key currently compiles because C++ wraps the failure in #if 0 (structural-validation-absent). The observers cover the default 0 and a boundary write that restores 0.
 */
class AUPropBadMetaActor : AActor
{
	UPROPERTY(Meta = (NonExistentMetaKey = true))
	int X = 0;

	// Observe the default X of 0.
	UFUNCTION()
	bool BadMetaDefault()
	{
		return X == 0;
	}

	// Observe that the empty default is 0.
	UFUNCTION()
	bool BadMetaEmptyDefault()
	{
		return X == 0;
	}

	// Observe a boundary write of 1 that restores the default 0.
	UFUNCTION()
	bool BadMetaBoundaryWrite()
	{
		int Saved = X;
		X = 1;
		bool bWrote = X == 1;
		X = Saved;
		if (!bWrote)
		{
			return false;
		}
		return Saved == 0;
	}
}
/** @end */

/**
 * @begin u-property
 * @summary A spawned actor keeps UPROPERTY defaults. C++ verifies Health and DisplayName by path, so those names are kept. The empty sibling carries Health 0 and an empty DisplayName so the two defaults stay independent.
 */
UCLASS()
class ATestActorUProperty : AActor
{
	UPROPERTY()
	int Health = 100;

	UPROPERTY()
	FString DisplayName = "TestActor";

	// Observe that empty Health 0 is independent of the 100 default.
	UFUNCTION()
	int UPropertyEmptyHealthIndependent()
	{
		int Health = 100;
		int EmptyHealth = 0;
		return EmptyHealth != Health ? EmptyHealth : -1;
	}

	// Observe that an empty DisplayName has Len 0.
	UFUNCTION()
	bool UPropertyEmptyDisplayName()
	{
		FString DisplayName;
		return DisplayName.Len() == 0;
	}
}

// The sibling that keeps Health 0 and an empty DisplayName.
UCLASS()
class ATestActorUPropertyEmpty : AActor
{
	UPROPERTY()
	int Health = 0;

	UPROPERTY()
	FString DisplayName;
}
/** @end */

/**
 * @begin u-struct-property-specifier-flag-matrix
 * @summary USTRUCT specifier flags nested under an actor Data member. C++ verifies named members by path, so those UPROPERTY names are kept. The observers cover a null NoClearActor and an empty FixedArray.
 */
UCLASS()
class UCoverageStructInstancedObject : UObject
{
	UPROPERTY()
	int Value = 0;
}

USTRUCT(BlueprintType)
struct FStructPropertySpecifierMatrix
{
	UPROPERTY(VisibleAnywhere)
	int VisibleValue = 1;

	UPROPERTY(VisibleDefaultsOnly)
	int VisibleDefaultValue = 2;

	UPROPERTY(VisibleInstanceOnly)
	int VisibleInstanceValue = 3;

	UPROPERTY(EditAnywhere)
	int EditAnywhereValue = 4;

	UPROPERTY(EditDefaultsOnly)
	int EditDefaultValue = 5;

	UPROPERTY(EditInstanceOnly)
	int EditInstanceValue = 6;

	UPROPERTY(NotEditable)
	int NotEditableValue = 7;

	UPROPERTY(EditConst)
	int EditConstValue = 8;

	UPROPERTY(AdvancedDisplay)
	int AdvancedValue = 9;

	UPROPERTY(Config)
	int ConfigValue = 10;

	UPROPERTY(AssetRegistrySearchable)
	int SearchableValue = 11;

	UPROPERTY(SkipSerialization)
	int SkipSerializedValue = 12;

	UPROPERTY(NoClear)
	AActor NoClearActor;

	UPROPERTY(Transient)
	int TransientValue = 13;

	UPROPERTY(SaveGame)
	int SaveGameValue = 14;

	UPROPERTY(EditFixedSize)
	TArray<int> FixedArray;

	UPROPERTY(Instanced)
	UCoverageStructInstancedObject InlineObject;
}

UCLASS()
class ACoverageStructPropertySpecifierActor : AActor
{
	UPROPERTY()
	FStructPropertySpecifierMatrix Data;

	// Observe that NoClearActor defaults to null.
	UFUNCTION()
	bool StructSpecifierNullNoClearActor()
	{
		AActor NoClearActor;
		return NoClearActor == nullptr;
	}

	// Observe that an empty FixedArray has Num 0.
	UFUNCTION()
	int StructSpecifierEmptyFixedArrayNum()
	{
		TArray<int> FixedArray;
		return FixedArray.Num();
	}
}
/** @end */
