/**
 * @summary Migrated Definitions UEnumPositive scenarios (14 cases).
 * @topic Unreal, Definitions, GameTest
 */

/**
 * @begin u-enum-advanced-declaration
 * @summary UENUM(BlueprintType) plus DisplayName/Hidden metadata on enumerators. C++ reads TestResult, AdvancedValue, and DisplayValue by path after BeginPlay, so those names are kept.
 * @topic BeginPlay, Deferred
 */
UENUM(BlueprintType)
enum EAdvancedEnum
{
	Option_A UMETA(DisplayName="First Option", ToolTip="This is the first option"),
	Option_B UMETA(DisplayName="Second Option", ToolTip="This is the second option"),
	Option_C UMETA(DisplayName="Third Option", Hidden),
	Option_MAX UMETA(Hidden)
}

UENUM(BlueprintType)
enum EDisplayEnum
{
	Low UMETA(DisplayName="Low Priority"),
	Medium UMETA(DisplayName="Medium Priority"),
	High UMETA(DisplayName="High Priority")
}

UCLASS()
class ACoverageMacrosUEnumActor : AActor
{
	UPROPERTY(BlueprintReadWrite, Category="Enums")
	EAdvancedEnum AdvancedValue = EAdvancedEnum::Option_A;

	UPROPERTY(BlueprintReadWrite, Category="Enums")
	EDisplayEnum DisplayValue = EDisplayEnum::Medium;

	UPROPERTY()
	int TestResult = 0;

	/*
	 * WorldStory: switch on Option_B to write TestResult 2, then set DisplayValue
	 * to High.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		AdvancedValue = EAdvancedEnum::Option_B;
		check(AdvancedValue == EAdvancedEnum::Option_B);

		switch (AdvancedValue)
		{
			case EAdvancedEnum::Option_A:
				TestResult = 1;
				break;
			case EAdvancedEnum::Option_B:
				TestResult = 2;
				break;
			case EAdvancedEnum::Option_C:
				TestResult = 3;
				break;
			default:
				TestResult = 0;
		}

		DisplayValue = EDisplayEnum::High;
		check(int(DisplayValue) == 2);
	}

	// Observe that Option_A, Medium, and TestResult 0 are the defaults before play.
	UFUNCTION()
	bool DefaultsBeforePlay()
	{
		if (AdvancedValue != EAdvancedEnum::Option_A)
		{
			return false;
		}
		if (DisplayValue != EDisplayEnum::Medium)
		{
			return false;
		}
		return TestResult == 0;
	}

	// Observe the BeginPlay oracle for Option_B, TestResult 2, and High.
	UFUNCTION()
	bool BeginPlayOracle()
	{
		BeginPlay();
		if (AdvancedValue != EAdvancedEnum::Option_B)
		{
			return false;
		}
		if (TestResult != 2)
		{
			return false;
		}
		if (DisplayValue != EDisplayEnum::High)
		{
			return false;
		}
		return int(DisplayValue) == 2;
	}

	// Observe that a local null handle of this actor type is null.
	UFUNCTION()
	bool NullDefault()
	{
		ACoverageMacrosUEnumActor Actor = nullptr;
		return Actor == nullptr;
	}

	// Observe that Option_C alone selects switch case 3.
	UFUNCTION()
	int OptionCBoundary()
	{
		switch (EAdvancedEnum::Option_C)
		{
			case EAdvancedEnum::Option_A:
				return 1;
			case EAdvancedEnum::Option_B:
				return 2;
			case EAdvancedEnum::Option_C:
				return 3;
			default:
				return 0;
		}
	}
}
/** @end */

/**
 * @begin u-enum-basic-declaration
 * @summary Plain enum, default-increment UENUM, explicit values, and a namespace enum. C++ reads DefaultValue and ExplicitValue by path after BeginPlay, so those property names are kept. The observers cover first enumerators, the.
 * @topic BeginPlay
 */
enum EPlainEnum
{
	PlainA,
	PlainB,
	PlainC
}

UENUM()
enum EDefaultIncrement
{
	First,
	Second,
	Third
}

UENUM()
enum EExplicitValues
{
	Low = 1,
	Medium = 5,
	High = 10
}

namespace CoverageNS
{
	enum ENamespaceEnum
	{
		NSValueA,
		NSValueB
	}
}

UCLASS()
class ACoverageUEnumBasicActor : AActor
{
	UPROPERTY()
	EDefaultIncrement DefaultValue = EDefaultIncrement::Second;

	UPROPERTY()
	EExplicitValues ExplicitValue = EExplicitValues::Medium;

	/*
	 * WorldStory: convert enumerators to int and check default increment,
	 * explicit values, the namespace enum, and the plain enum.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		int FirstVal = int(EDefaultIncrement::First);
		int SecondVal = int(EDefaultIncrement::Second);
		int ThirdVal = int(EDefaultIncrement::Third);
		check(FirstVal == 0);
		check(SecondVal == 1);
		check(ThirdVal == 2);

		check(int(EExplicitValues::Low) == 1);
		check(int(EExplicitValues::Medium) == 5);
		check(int(EExplicitValues::High) == 10);

		CoverageNS::ENamespaceEnum NSVal = CoverageNS::ENamespaceEnum::NSValueB;
		check(int(NSVal) == 1);

		EPlainEnum PlainVal = EPlainEnum::PlainB;
		check(int(PlainVal) == 1);
	}

	// Observe that DefaultValue is Second and ExplicitValue is Medium.
	UFUNCTION()
	bool PropertyDefaults()
	{
		if (DefaultValue != EDefaultIncrement::Second)
		{
			return false;
		}
		if (int(DefaultValue) != 1)
		{
			return false;
		}
		if (ExplicitValue != EExplicitValues::Medium)
		{
			return false;
		}
		return int(ExplicitValue) == 5;
	}

	// Observe that the first enumerator of each enum is zero.
	UFUNCTION()
	bool EmptyFirstEnumerators()
	{
		if (int(EDefaultIncrement::First) != 0)
		{
			return false;
		}
		if (int(EPlainEnum::PlainA) != 0)
		{
			return false;
		}
		return int(CoverageNS::ENamespaceEnum::NSValueA) == 0;
	}

	// Observe the explicit High and Low enumerator values.
	UFUNCTION()
	bool ExplicitHighBoundary()
	{
		if (int(EExplicitValues::High) != 10)
		{
			return false;
		}
		return int(EExplicitValues::Low) == 1;
	}

	// Observe that a local null handle of this actor type is null.
	UFUNCTION()
	bool NullDefault()
	{
		ACoverageUEnumBasicActor Actor = nullptr;
		return Actor == nullptr;
	}
}
/** @end */

/**
 * @begin u-enum-bitflag-metadata-and-runtime-operators
 * @summary Bitflags metadata plus integer-backed bitwise operators on a UENUM. C++ reads OrResult, AndResult, XorResult, NotResult, and CompoundResult by path after BeginPlay, so those names are kept.
 * @topic BeginPlay, Deferred
 */
UENUM(meta=(Bitflags, BitmaskEnum="ECoverageMacroFlagState"))
enum ECoverageMacroFlagState
{
	None = 0,
	Read = 1,
	Write = 2,
	Execute = 4
}

UENUM()
enum ECoverageMacroFlagMetadataState
{
	NoFlags UMETA(DisplayName="No Flags", ToolTip="No flag selected"),
	ReadFlag UMETA(DisplayName="Read Flag"),
	WriteFlag UMETA(ToolTip="Write permission"),
	ExecuteFlag UMETA(Hidden)
}

UCLASS()
class ACoverageMacrosEnumBitflagActor : AActor
{
	UPROPERTY()
	ECoverageMacroFlagState ReflectedFlag = ECoverageMacroFlagState::Read;

	UPROPERTY()
	ECoverageMacroFlagMetadataState ReflectedEntry = ECoverageMacroFlagMetadataState::ReadFlag;

	UPROPERTY()
	int OrResult = 0;

	UPROPERTY()
	int AndResult = 0;

	UPROPERTY()
	int XorResult = 0;

	UPROPERTY()
	int NotResult = 0;

	UPROPERTY()
	int CompoundResult = 0;

	// WorldStory: OR Read with Execute, then AND, XOR, NOT, and compound-OR Write.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		int Flags = int(ECoverageMacroFlagState::Read) | int(ECoverageMacroFlagState::Execute);
		OrResult = Flags;
		AndResult = Flags & int(ECoverageMacroFlagState::Read);
		XorResult = Flags ^ int(ECoverageMacroFlagState::Execute);
		NotResult = ~int(ECoverageMacroFlagState::Read);

		Flags |= int(ECoverageMacroFlagState::Write);
		CompoundResult = Flags;
	}

	// Observe the BeginPlay oracle for the five bitwise results.
	UFUNCTION()
	bool BeginPlayOracle()
	{
		BeginPlay();
		if (OrResult != 5)
		{
			return false;
		}
		if (AndResult != 1)
		{
			return false;
		}
		if (XorResult != 1)
		{
			return false;
		}
		if (NotResult != -2)
		{
			return false;
		}
		return CompoundResult == 7;
	}

	// Observe that None is the empty zero flag.
	UFUNCTION()
	int NoneEmpty()
	{
		return int(ECoverageMacroFlagState::None);
	}

	// Observe that a local null handle of this actor type is null.
	UFUNCTION()
	bool NullDefault()
	{
		ACoverageMacrosEnumBitflagActor Actor = nullptr;
		return Actor == nullptr;
	}
}
/** @end */

/**
 * @begin u-enum-bitflags
 * @summary Integer-backed bitwise operators on a permission UENUM. C++ compiles these bitwise enum ops (the CSV NegativeDiagnostic is wrong) and reads OrResult, AndResult, XorResult, NotResult, and CompoundOrResult by path after.
 * @topic BeginPlay, Deferred
 */
UENUM()
enum EPermissionFlags
{
	None = 0,
	Read = 1,
	Write = 2,
	Execute = 4,
	Delete = 8
}

UCLASS()
class ACoverageUEnumBitflagsActor : AActor
{
	UPROPERTY()
	int OrResult = 0;

	UPROPERTY()
	int AndResult = 0;

	UPROPERTY()
	int XorResult = 0;

	UPROPERTY()
	int NotResult = 0;

	UPROPERTY()
	int CompoundOrResult = 0;

	// WorldStory: OR Read with Write, then AND, XOR, NOT, and compound-OR Execute.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		int Flags1 = int(EPermissionFlags::Read) | int(EPermissionFlags::Write);
		check(Flags1 == 3);
		OrResult = Flags1;

		int Flags2 = Flags1 & int(EPermissionFlags::Read);
		check(Flags2 == 1);
		AndResult = Flags2;

		int Flags3 = Flags1 ^ int(EPermissionFlags::Write);
		check(Flags3 == 1);
		XorResult = Flags3;

		int Flags4 = ~int(EPermissionFlags::Read);
		check(Flags4 == -2);
		NotResult = Flags4;

		int Flags5 = int(EPermissionFlags::Read);
		Flags5 |= int(EPermissionFlags::Execute);
		check(Flags5 == 5);
		CompoundOrResult = Flags5;
	}

	// Observe the BeginPlay oracle for the five bitwise results.
	UFUNCTION()
	bool BeginPlayOracle()
	{
		BeginPlay();
		if (OrResult != 3)
		{
			return false;
		}
		if (AndResult != 1)
		{
			return false;
		}
		if (XorResult != 1)
		{
			return false;
		}
		if (NotResult != -2)
		{
			return false;
		}
		return CompoundOrResult == 5;
	}

	// Observe that None is the empty zero flag.
	UFUNCTION()
	int NoneEmpty()
	{
		return int(EPermissionFlags::None);
	}

	// Observe that a local null handle of this actor type is null.
	UFUNCTION()
	bool NullDefault()
	{
		ACoverageUEnumBitflagsActor Actor = nullptr;
		return Actor == nullptr;
	}

	// Observe that Delete is bit 8 and ORs with Read to 9.
	UFUNCTION()
	bool DeleteBoundary()
	{
		int WithDelete = int(EPermissionFlags::Read) | int(EPermissionFlags::Delete);
		if (WithDelete != 9)
		{
			return false;
		}
		return int(EPermissionFlags::Delete) == 8;
	}
}
/** @end */

/**
 * @begin u-enum-class-usage
 * @summary An enum class : uint16 with explicit values and GetNextState. C++ reads CurrentState, ScopedValue, and ReturnedValue by path after BeginPlay, so those names are kept.
 * @topic BeginPlay, Deferred
 */
UENUM(BlueprintType)
enum class EClassScopedState : uint16
{
	Idle,
	Armed = 7,
	Fired = 12
}

UCLASS()
class ACoverageUEnumClassUsageActor : AActor
{
	UPROPERTY()
	EClassScopedState CurrentState = EClassScopedState::Armed;

	UPROPERTY()
	int ScopedValue = 0;

	UPROPERTY()
	int ReturnedValue = 0;

	// WorldStory: GetNextState from Idle to Armed, store 7, and keep Fired as 12.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		EClassScopedState LocalState = EClassScopedState::Fired;
		check(LocalState == EClassScopedState::Fired);

		CurrentState = GetNextState(EClassScopedState::Idle);
		check(CurrentState == EClassScopedState::Armed);
		ScopedValue = int(CurrentState);
		ReturnedValue = int(LocalState);
	}

	// Return Armed from Idle, otherwise Fired.
	EClassScopedState GetNextState(EClassScopedState State)
	{
		if (State == EClassScopedState::Idle)
			return EClassScopedState::Armed;

		return EClassScopedState::Fired;
	}

	// Observe the BeginPlay oracle: Armed at 7 and Fired stored as 12.
	UFUNCTION()
	bool BeginPlayOracle()
	{
		BeginPlay();
		if (CurrentState != EClassScopedState::Armed)
		{
			return false;
		}
		if (ScopedValue != 7)
		{
			return false;
		}
		return ReturnedValue == 12;
	}

	// Observe that Idle is the empty zero enumerator.
	UFUNCTION()
	int IdleEmpty()
	{
		return int(EClassScopedState::Idle);
	}

	// Observe that a local null handle of this actor type is null.
	UFUNCTION()
	bool NullDefault()
	{
		ACoverageUEnumClassUsageActor Actor = nullptr;
		return Actor == nullptr;
	}

	// Observe that GetNextState from Armed or Fired returns Fired.
	UFUNCTION()
	bool NonIdleBoundary()
	{
		if (GetNextState(EClassScopedState::Armed) != EClassScopedState::Fired)
		{
			return false;
		}
		return GetNextState(EClassScopedState::Fired) == EClassScopedState::Fired;
	}
}
/** @end */

/**
 * @begin u-enum-conversion
 * @summary Enum-to-int and int-to-enum conversion through ValueTwenty and ValueTen. C++ reads EnumToIntResult and IntToEnumResult by path after BeginPlay, so those names are kept.
 * @topic BeginPlay, Deferred
 */
UENUM()
enum EConversionEnum
{
	ValueZero = 0,
	ValueTen = 10,
	ValueTwenty = 20
}

UCLASS()
class ACoverageUEnumConversionActor : AActor
{
	UPROPERTY()
	int EnumToIntResult = 0;

	UPROPERTY()
	EConversionEnum IntToEnumResult = EConversionEnum::ValueZero;

	// WorldStory: convert ValueTwenty to int 20, then convert 10 back to ValueTen.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		EConversionEnum EnumVal = EConversionEnum::ValueTwenty;
		int IntVal = int(EnumVal);
		check(IntVal == 20);
		EnumToIntResult = IntVal;

		int SourceInt = 10;
		EConversionEnum ConvertedEnum = EConversionEnum(SourceInt);
		check(ConvertedEnum == EConversionEnum::ValueTen);
		IntToEnumResult = ConvertedEnum;
	}

	// Observe the BeginPlay oracle for enum-to-int and int-to-enum.
	UFUNCTION()
	bool BeginPlayOracle()
	{
		BeginPlay();
		if (EnumToIntResult != 20)
		{
			return false;
		}
		return IntToEnumResult == EConversionEnum::ValueTen;
	}

	// Observe that ValueZero converts both ways through 0.
	UFUNCTION()
	bool EmptyZero()
	{
		if (int(EConversionEnum::ValueZero) != 0)
		{
			return false;
		}
		return EConversionEnum(0) == EConversionEnum::ValueZero;
	}

	// Observe that a local null handle of this actor type is null.
	UFUNCTION()
	bool NullDefault()
	{
		ACoverageUEnumConversionActor Actor = nullptr;
		return Actor == nullptr;
	}

	// Observe that ValueTwenty converts both ways through 20.
	UFUNCTION()
	bool TwentyBoundary()
	{
		if (int(EConversionEnum::ValueTwenty) != 20)
		{
			return false;
		}
		return EConversionEnum(20) == EConversionEnum::ValueTwenty;
	}
}
/** @end */

/**
 * @begin u-enum-custom-metadata-round-trip
 * @summary Custom UENUM/UMETA keys round-trip; the runtime index for default Beta is 1. Metadata is C++ reflection-side. C++ reads State by path, so that name is kept.
 */
UENUM(BlueprintType, meta=(CoverageEnumKey="EnumValue", CoverageEnumMode="Strict"))
enum ECoverageMacroCustomMetadataState
{
	Alpha UMETA(DisplayName="Alpha Visible", CoverageEntryKey="AlphaValue"),
	Beta UMETA(ToolTip="Beta tooltip", CoverageEntryKey="BetaValue"),
	Gamma UMETA(Hidden, CoverageEntryKey="GammaValue")
}

UCLASS()
class ACoverageMacrosEnumCustomMetadataActor : AActor
{
	UPROPERTY()
	ECoverageMacroCustomMetadataState State = ECoverageMacroCustomMetadataState::Beta;

	// Return the integer index of the stored enumerator.
	UFUNCTION()
	int GetStateIndex() const
	{
		return int(State);
	}

	// Observe that default Beta has index 1.
	UFUNCTION()
	bool DefaultBeta()
	{
		if (GetStateIndex() != 1)
		{
			return false;
		}
		return State == ECoverageMacroCustomMetadataState::Beta;
	}

	// Observe that a local null handle of this actor type is null.
	UFUNCTION()
	bool NullDefault()
	{
		ACoverageMacrosEnumCustomMetadataActor Actor = nullptr;
		return Actor == nullptr;
	}

	// Observe that Alpha is the empty zero enumerator.
	UFUNCTION()
	int AlphaEmpty()
	{
		return int(ECoverageMacroCustomMetadataState::Alpha);
	}

	// Observe that Hidden Gamma is enumerator 2.
	UFUNCTION()
	int GammaBoundary()
	{
		return int(ECoverageMacroCustomMetadataState::Gamma);
	}
}
/** @end */

/**
 * @begin u-enum-in-containers
 * @summary TArray, TSet, and TMap of a UENUM. C++ reads ArraySize, MapSize, MapLookupResult, and bSetContainsItem2 by path after BeginPlay, so those names are kept.
 * @topic BeginPlay, Deferred
 */
UENUM()
enum EContainerEnum
{
	Item1,
	Item2,
	Item3
}

UCLASS()
class ACoverageUEnumContainersActor : AActor
{
	UPROPERTY()
	TArray<EContainerEnum> EnumArray;

	UPROPERTY()
	TSet<EContainerEnum> EnumSet;

	UPROPERTY()
	TMap<EContainerEnum, int> EnumToIntMap;

	UPROPERTY()
	TMap<int, EContainerEnum> IntToEnumMap;

	UPROPERTY()
	int ArraySize = 0;

	UPROPERTY()
	int MapSize = 0;

	UPROPERTY()
	int MapLookupResult = 0;

	UPROPERTY()
	bool bSetContainsItem2 = false;

	/*
	 * WorldStory: fill the array, set, and both maps, including a duplicate Item2
	 * that must not grow the set.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		EnumArray.Add(EContainerEnum::Item1);
		EnumArray.Add(EContainerEnum::Item3);
		EnumArray.Add(EContainerEnum::Item2);
		ArraySize = EnumArray.Num();
		check(ArraySize == 3);
		check(EnumArray[1] == EContainerEnum::Item3);

		EnumSet.Add(EContainerEnum::Item1);
		EnumSet.Add(EContainerEnum::Item2);
		EnumSet.Add(EContainerEnum::Item2);
		check(EnumSet.Num() == 2);
		bSetContainsItem2 = EnumSet.Contains(EContainerEnum::Item2);

		EnumToIntMap.Add(EContainerEnum::Item1, 100);
		EnumToIntMap.Add(EContainerEnum::Item2, 200);
		MapSize = EnumToIntMap.Num();
		check(MapSize == 2);
		MapLookupResult = EnumToIntMap[EContainerEnum::Item2];
		check(MapLookupResult == 200);

		IntToEnumMap.Add(1, EContainerEnum::Item1);
		IntToEnumMap.Add(2, EContainerEnum::Item2);
		check(IntToEnumMap[2] == EContainerEnum::Item2);
	}

	// Observe that containers and size fields start empty before play.
	UFUNCTION()
	bool EmptyDefaults()
	{
		if (EnumArray.Num() != 0)
		{
			return false;
		}
		if (EnumSet.Num() != 0)
		{
			return false;
		}
		if (EnumToIntMap.Num() != 0)
		{
			return false;
		}
		if (IntToEnumMap.Num() != 0)
		{
			return false;
		}
		if (ArraySize != 0)
		{
			return false;
		}
		if (MapSize != 0)
		{
			return false;
		}
		if (MapLookupResult != 0)
		{
			return false;
		}
		return !bSetContainsItem2;
	}

	// Observe the BeginPlay oracle for array, map, and set contents.
	UFUNCTION()
	bool BeginPlayOracle()
	{
		BeginPlay();
		if (ArraySize != 3)
		{
			return false;
		}
		if (MapSize != 2)
		{
			return false;
		}
		if (MapLookupResult != 200)
		{
			return false;
		}
		if (!bSetContainsItem2)
		{
			return false;
		}
		if (EnumArray.Num() != 3)
		{
			return false;
		}
		return EnumArray[1] == EContainerEnum::Item3;
	}

	// Observe that a local null handle of this actor type is null.
	UFUNCTION()
	bool NullDefault()
	{
		ACoverageUEnumContainersActor Actor = nullptr;
		return Actor == nullptr;
	}

	// Observe that adding Item2 twice leaves a set of size 1.
	UFUNCTION()
	bool SetDuplicateBoundary()
	{
		TSet<EContainerEnum> Isolated;
		Isolated.Add(EContainerEnum::Item2);
		Isolated.Add(EContainerEnum::Item2);
		if (Isolated.Num() != 1)
		{
			return false;
		}
		return Isolated.Contains(EContainerEnum::Item2);
	}
}
/** @end */

/**
 * @begin u-enum-meta
 * @summary UMETA DisplayName, ToolTip, and Hidden on enumerators. Metadata is C++ reflection-side. C++ reads Value by path, so that name is kept.
 * @topic Deferred
 */
UENUM(BlueprintType)
enum EMetaEnum
{
	OptionA UMETA(DisplayName="Option Alpha", ToolTip="This is option A"),
	OptionB UMETA(DisplayName="Option Beta"),
	OptionC UMETA(Hidden),
	OptionD
}

UCLASS()
class ACoverageUEnumMetaActor : AActor
{
	UPROPERTY()
	EMetaEnum Value = EMetaEnum::OptionA;

	// Observe that Value defaults to OptionA at 0.
	UFUNCTION()
	bool PropertyDefaults()
	{
		if (Value != EMetaEnum::OptionA)
		{
			return false;
		}
		return int(Value) == 0;
	}

	// Observe that a local null handle of this actor type is null.
	UFUNCTION()
	bool NullDefault()
	{
		ACoverageUEnumMetaActor Actor = nullptr;
		return Actor == nullptr;
	}

	// Observe that OptionD has no UMETA and is enumerator 3.
	UFUNCTION()
	int OptionDBoundary()
	{
		return int(EMetaEnum::OptionD);
	}

	// Observe that writing this actor leaves another actor's Value untouched.
	UFUNCTION()
	bool CopyIndependent(ACoverageUEnumMetaActor Second)
	{
		if (Second == nullptr)
		{
			throw("UEnumMeta setup: required Second is null");
		}
		Value = EMetaEnum::OptionC;
		if (Second.Value != EMetaEnum::OptionA)
		{
			return false;
		}
		return Value == EMetaEnum::OptionC;
	}
}
/** @end */

/**
 * @begin u-enum-meta-bitflags
 * @summary meta=(Bitflags, BitmaskEnum) plus a UPROPERTY Bitmask integer. Metadata is C++ reflection-side. C++ reads Value and ActiveFlags by path, so those names are kept.
 * @topic Deferred
 */
UENUM(meta = (Bitflags, BitmaskEnum = "EFlagMetaEnum"))
enum EFlagMetaEnum
{
	FlagA = 1,
	FlagB = 2,
	FlagC = 4
}

UCLASS()
class ACoverageUEnumMetaBitflagsActor : AActor
{
	UPROPERTY()
	EFlagMetaEnum Value = EFlagMetaEnum::FlagB;

	UPROPERTY(meta = (Bitmask, BitmaskEnum = "EFlagMetaEnum"))
	int ActiveFlags = 0;

	// Observe that Value defaults to FlagB at 2 and ActiveFlags is 0.
	UFUNCTION()
	bool PropertyDefaults()
	{
		if (Value != EFlagMetaEnum::FlagB)
		{
			return false;
		}
		if (int(Value) != 2)
		{
			return false;
		}
		return ActiveFlags == 0;
	}

	// Observe that a local null handle of this actor type is null.
	UFUNCTION()
	bool NullDefault()
	{
		ACoverageUEnumMetaBitflagsActor Actor = nullptr;
		return Actor == nullptr;
	}

	// Observe that FlagC is bit 4.
	UFUNCTION()
	int FlagCBoundary()
	{
		return int(EFlagMetaEnum::FlagC);
	}

	// Observe that writing this actor's ActiveFlags leaves another actor untouched.
	UFUNCTION()
	bool CopyIndependent(ACoverageUEnumMetaBitflagsActor Second)
	{
		if (Second == nullptr)
		{
			throw("UEnumMetaBitflags setup: required Second is null");
		}
		ActiveFlags = int(EFlagMetaEnum::FlagA) | int(EFlagMetaEnum::FlagC);
		if (Second.ActiveFlags != 0)
		{
			return false;
		}
		return ActiveFlags == 5;
	}
}
/** @end */

/**
 * @begin u-enum-reflection-query
 * @summary Explicit enumerator values plus a UMETA query surface. C++ reads Value and MetaValue by path, so those names are kept. Metadata is C++ reflection-side.
 * @topic Deferred
 */
UENUM(BlueprintType)
enum EReflectionValueEnum
{
	None = 0,
	Alpha = 3,
	Beta = 8
}

UENUM(BlueprintType)
enum EReflectionMetaEnum
{
	NoSelection UMETA(DisplayName="No Selection"),
	AlphaChoice UMETA(DisplayName="Alpha Choice", ToolTip="Alpha tooltip"),
	BetaHidden UMETA(Hidden)
}

UCLASS()
class ACoverageUEnumReflectionQueryActor : AActor
{
	UPROPERTY()
	EReflectionValueEnum Value = EReflectionValueEnum::Alpha;

	UPROPERTY()
	EReflectionMetaEnum MetaValue = EReflectionMetaEnum::AlphaChoice;

	// Observe that Value defaults to Alpha at 3 and MetaValue to AlphaChoice at 1.
	UFUNCTION()
	bool PropertyDefaults()
	{
		if (Value != EReflectionValueEnum::Alpha)
		{
			return false;
		}
		if (int(Value) != 3)
		{
			return false;
		}
		if (MetaValue != EReflectionMetaEnum::AlphaChoice)
		{
			return false;
		}
		return int(MetaValue) == 1;
	}

	// Observe the empty None/NoSelection enumerators and the Beta boundary.
	UFUNCTION()
	bool EmptyAndBoundary()
	{
		if (int(EReflectionValueEnum::None) != 0)
		{
			return false;
		}
		if (int(EReflectionValueEnum::Beta) != 8)
		{
			return false;
		}
		return int(EReflectionMetaEnum::NoSelection) == 0;
	}

	// Observe that a local null handle of this actor type is null.
	UFUNCTION()
	bool NullDefault()
	{
		ACoverageUEnumReflectionQueryActor Actor = nullptr;
		return Actor == nullptr;
	}

	// Observe that writing this actor's Value leaves another actor untouched.
	UFUNCTION()
	bool CopyIndependent(ACoverageUEnumReflectionQueryActor Second)
	{
		if (Second == nullptr)
		{
			throw("UEnumReflectionQuery setup: required Second is null");
		}
		Value = EReflectionValueEnum::None;
		if (Second.Value != EReflectionValueEnum::Alpha)
		{
			return false;
		}
		return Value == EReflectionValueEnum::None;
	}
}
/** @end */

/**
 * @begin u-enum-specifiers
 * @summary BlueprintType plus Category, DisplayName, and ToolTip specifiers on UENUM. C++ reads BPType and MultiSpec by path, so those names are kept.
 */
UENUM(BlueprintType)
enum EBlueprintTypeEnum
{
	BPOption1,
	BPOption2,
	BPOption3
}

UENUM(Category="MyCategory", DisplayName="My Enum Display", ToolTip="Enum with multiple specifiers")
enum EMultiSpecifierEnum
{
	Value1,
	Value2,
	Value3
}

UCLASS()
class ACoverageUEnumSpecifiersActor : AActor
{
	UPROPERTY()
	EBlueprintTypeEnum BPType = EBlueprintTypeEnum::BPOption1;

	UPROPERTY()
	EMultiSpecifierEnum MultiSpec = EMultiSpecifierEnum::Value2;

	// Observe that BPType defaults to BPOption1 and MultiSpec to Value2.
	UFUNCTION()
	bool PropertyDefaults()
	{
		if (BPType != EBlueprintTypeEnum::BPOption1)
		{
			return false;
		}
		if (MultiSpec != EMultiSpecifierEnum::Value2)
		{
			return false;
		}
		if (int(BPType) != 0)
		{
			return false;
		}
		return int(MultiSpec) == 1;
	}

	// Observe that a local null handle of this actor type is null.
	UFUNCTION()
	bool NullDefault()
	{
		ACoverageUEnumSpecifiersActor Actor = nullptr;
		return Actor == nullptr;
	}

	// Observe that the last enumerators of both enums are 2.
	UFUNCTION()
	int LastEnumeratorBoundary()
	{
		return int(EBlueprintTypeEnum::BPOption3) + int(EMultiSpecifierEnum::Value3);
	}
}
/** @end */

/**
 * @begin u-enum-switch
 * @summary A switch on a UENUM that counts Red, Green, and Blue, with Yellow falling through to default. C++ reads RedCount, GreenCount, BlueCount, and DefaultCount by path after BeginPlay, so those names are kept.
 * @topic BeginPlay, Deferred
 */
UENUM()
enum EColorEnum
{
	Red,
	Green,
	Blue,
	Yellow
}

UCLASS()
class ACoverageUEnumSwitchActor : AActor
{
	UPROPERTY()
	int RedCount = 0;

	UPROPERTY()
	int GreenCount = 0;

	UPROPERTY()
	int BlueCount = 0;

	UPROPERTY()
	int DefaultCount = 0;

	/*
	 * WorldStory: process Red, Green, Blue twice, and Yellow so the default case
	 * records Yellow.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		ProcessColor(EColorEnum::Red);
		ProcessColor(EColorEnum::Green);
		ProcessColor(EColorEnum::Blue);
		ProcessColor(EColorEnum::Blue);
		ProcessColor(EColorEnum::Yellow);
	}

	// Count one enumerator through a switch, sending unmatched colors to default.
	void ProcessColor(EColorEnum Color)
	{
		switch (Color)
		{
			case EColorEnum::Red:
				RedCount++;
				break;
			case EColorEnum::Green:
				GreenCount++;
				break;
			case EColorEnum::Blue:
				BlueCount++;
				break;
			default:
				DefaultCount++;
				break;
		}
	}

	// Observe that all four counters start at 0 before play.
	UFUNCTION()
	bool DefaultsBeforePlay()
	{
		if (RedCount != 0)
		{
			return false;
		}
		if (GreenCount != 0)
		{
			return false;
		}
		if (BlueCount != 0)
		{
			return false;
		}
		return DefaultCount == 0;
	}

	// Observe the BeginPlay oracle for the four color counters.
	UFUNCTION()
	bool BeginPlayOracle()
	{
		BeginPlay();
		if (RedCount != 1)
		{
			return false;
		}
		if (GreenCount != 1)
		{
			return false;
		}
		if (BlueCount != 2)
		{
			return false;
		}
		return DefaultCount == 1;
	}

	// Observe that a local null handle of this actor type is null.
	UFUNCTION()
	bool NullDefault()
	{
		ACoverageUEnumSwitchActor Actor = nullptr;
		return Actor == nullptr;
	}

	// Observe that Yellow alone selects the default case.
	UFUNCTION()
	int YellowBoundaryAlone()
	{
		int IsolatedDefault = 0;
		switch (EColorEnum::Yellow)
		{
			case EColorEnum::Red:
				IsolatedDefault = -1;
				break;
			case EColorEnum::Green:
				IsolatedDefault = -2;
				break;
			case EColorEnum::Blue:
				IsolatedDefault = -3;
				break;
			default:
				IsolatedDefault = 1;
				break;
		}
		return IsolatedDefault;
	}
}
/** @end */

/**
 * @begin u-enum-usage
 * @summary Enum parameter and return through SetState and GetNextState, plus an if-chain that walks Idle → Running → Paused → Stopped → Idle. C++ reads CurrentState and FunctionCallCount by path after BeginPlay, so those names are.
 * @topic BeginPlay, Deferred
 */
UENUM()
enum EUsageEnum
{
	StateIdle,
	StateRunning,
	StatePaused,
	StateStopped
}

UCLASS()
class ACoverageUEnumUsageActor : AActor
{
	UPROPERTY()
	EUsageEnum CurrentState = EUsageEnum::StateIdle;

	UPROPERTY()
	int FunctionCallCount = 0;

	/*
	 * WorldStory: assign a local Running state, SetState to Paused, then
	 * GetNextState to Stopped, and write FunctionCallCount 42.
	 */
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		EUsageEnum LocalState = EUsageEnum::StateRunning;
		check(LocalState == EUsageEnum::StateRunning);

		SetState(EUsageEnum::StatePaused);
		check(CurrentState == EUsageEnum::StatePaused);

		EUsageEnum ReturnedState = GetNextState(CurrentState);
		check(ReturnedState == EUsageEnum::StateStopped);

		FunctionCallCount = 42;
	}

	// Store a new enumerator on CurrentState.
	void SetState(EUsageEnum NewState)
	{
		CurrentState = NewState;
	}

	// Return the next usage state in Idle → Running → Paused → Stopped → Idle.
	EUsageEnum GetNextState(EUsageEnum Current)
	{
		if (Current == EUsageEnum::StateIdle)
			return EUsageEnum::StateRunning;
		else if (Current == EUsageEnum::StateRunning)
			return EUsageEnum::StatePaused;
		else if (Current == EUsageEnum::StatePaused)
			return EUsageEnum::StateStopped;
		else
			return EUsageEnum::StateIdle;
	}

	// Observe the BeginPlay oracle: Paused at 2 and FunctionCallCount 42.
	UFUNCTION()
	bool BeginPlayOracle()
	{
		BeginPlay();
		if (CurrentState != EUsageEnum::StatePaused)
		{
			return false;
		}
		if (int(CurrentState) != 2)
		{
			return false;
		}
		return FunctionCallCount == 42;
	}

	// Observe that StateIdle is the empty zero enumerator.
	UFUNCTION()
	int IdleEmpty()
	{
		return int(EUsageEnum::StateIdle);
	}

	// Observe that a local null handle of this actor type is null.
	UFUNCTION()
	bool NullDefault()
	{
		ACoverageUEnumUsageActor Actor = nullptr;
		return Actor == nullptr;
	}

	// Observe that GetNextState wraps Stopped to Idle and advances Idle to Running.
	UFUNCTION()
	bool WrapBoundary()
	{
		if (GetNextState(EUsageEnum::StateStopped) != EUsageEnum::StateIdle)
		{
			return false;
		}
		return GetNextState(EUsageEnum::StateIdle) == EUsageEnum::StateRunning;
	}
}
/** @end */
