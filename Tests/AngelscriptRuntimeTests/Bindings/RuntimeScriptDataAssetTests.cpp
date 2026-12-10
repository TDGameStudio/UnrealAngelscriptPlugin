#include "RuntimePreprocessorTestUtils.h"
#include "Engine/DataAsset.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;

struct FBindFixture_RuntimeScriptDataAssetTests_ScriptDataAsset_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	void CompilesAndRegistersProperties()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		FCompileObservation Observation;
		const FString Source = TEXT(R"AS(
UCLASS()
class UFunctionalWeaponData : UDataAsset
{
	UPROPERTY(EditAnywhere)
	FString WeaponName;

	UPROPERTY(EditAnywhere, meta = (ClampMin = "0"))
	float BaseDamage = 10.0;

	UPROPERTY(EditAnywhere)
	float FireRate = 0.5;

	UPROPERTY(EditAnywhere)
	int32 MaxAmmo = 30;

	UPROPERTY(EditAnywhere)
	TArray<FName> AllowedAttachments;
}

UCLASS()
class AFunctionalWeaponActor : AActor
{
	UPROPERTY(EditAnywhere)
	UFunctionalWeaponData WeaponConfig;
}
)AS");

		ASSERT_THAT(IsTrue(Runtime.Compile(FName(TEXT("FunctionalScriptDataAsset")),
			TEXT("FunctionalScriptDataAsset.as"), Source, Observation), TEXT("Original UDataAsset script should compile")));
		UClass* DataAssetClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UFunctionalWeaponData"));
		ASSERT_THAT(IsNotNull(DataAssetClass, TEXT("Original UDataAsset subclass should be published")));

		ASSERT_THAT(IsTrue(
			DataAssetClass->IsChildOf(UDataAsset::StaticClass()),
			TEXT("UFunctionalWeaponData should derive from UDataAsset")));

		FStrProperty* WeaponNameProp = FindFProperty<FStrProperty>(DataAssetClass, TEXT("WeaponName"));
		ASSERT_THAT(IsNotNull(WeaponNameProp, TEXT("WeaponName FStrProperty should be registered")));
		// AngelscriptSettings::bScriptFloatIsFloat64 defaults to true, so AS 'float' lowers to FDoubleProperty.
		FDoubleProperty* BaseDamageProp = FindFProperty<FDoubleProperty>(DataAssetClass, TEXT("BaseDamage"));
		ASSERT_THAT(IsNotNull(BaseDamageProp, TEXT("BaseDamage FDoubleProperty should be registered")));
		FDoubleProperty* FireRateProp = FindFProperty<FDoubleProperty>(DataAssetClass, TEXT("FireRate"));
		ASSERT_THAT(IsNotNull(FireRateProp, TEXT("FireRate FDoubleProperty should be registered")));
		FIntProperty* MaxAmmoProp = FindFProperty<FIntProperty>(DataAssetClass, TEXT("MaxAmmo"));
		ASSERT_THAT(IsNotNull(MaxAmmoProp, TEXT("MaxAmmo FIntProperty should be registered")));
		FArrayProperty* AttachmentsProp = FindFProperty<FArrayProperty>(DataAssetClass, TEXT("AllowedAttachments"));
		ASSERT_THAT(IsNotNull(AttachmentsProp, TEXT("AllowedAttachments FArrayProperty should be registered")));

		UObject* CDO = DataAssetClass->GetDefaultObject();
		ASSERT_THAT(IsNotNull(CDO, TEXT("UFunctionalWeaponData should have a valid CDO")));
		ASSERT_THAT(IsNear(10.0, BaseDamageProp->GetPropertyValue_InContainer(CDO), static_cast<double>(UE_KINDA_SMALL_NUMBER), TEXT("BaseDamage CDO default should be 10.0")));
		ASSERT_THAT(IsNear(0.5, FireRateProp->GetPropertyValue_InContainer(CDO), static_cast<double>(UE_KINDA_SMALL_NUMBER), TEXT("FireRate CDO default should be 0.5")));
		ASSERT_THAT(AreEqual(30, MaxAmmoProp->GetPropertyValue_InContainer(CDO), TEXT("MaxAmmo CDO default should be 30")));

		UClass* ActorClass = Runtime.CompiledOwner->FindScriptClass(TEXT("AFunctionalWeaponActor"));
		ASSERT_THAT(IsNotNull(ActorClass, TEXT("AFunctionalWeaponActor class should be generated")));
		FObjectProperty* WeaponConfigProp = FindFProperty<FObjectProperty>(ActorClass, TEXT("WeaponConfig"));
		ASSERT_THAT(IsNotNull(WeaponConfigProp, TEXT("WeaponConfig FObjectProperty should be registered")));
		ASSERT_THAT(IsTrue(
			WeaponConfigProp->PropertyClass == DataAssetClass,
			TEXT("WeaponConfig FObjectProperty class should reference UFunctionalWeaponData")));
	}
};

TEST_CASE("AngelscriptBind.Bindings.ScriptDataAsset.CompilesAndRegistersProperties", "[Bindings][ScriptDataAsset]")
{
	FBindFixture_RuntimeScriptDataAssetTests_ScriptDataAsset_0 FixtureInstance;
	FixtureInstance.CompilesAndRegistersProperties();
}


#endif
