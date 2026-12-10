/**
 * @summary Single-parameter dynamic delegates across int32, float32, bool, FName, and FVector.
 * @topic Unreal, Features, GameTest, UnrealApiBind, RuntimeTest
 */

/**
 * @begin single-param-type-matrix
 * @summary Verify int32, float32, bool, FName, and FVector single-parameter dynamic delegates.
 */
DECLARE_DYNAMIC_DELEGATE_OneParam(FDelInt, int32, V);
DECLARE_DYNAMIC_DELEGATE_OneParam(FDelFloat, float32, V);
DECLARE_DYNAMIC_DELEGATE_OneParam(FDelBool, bool, V);
DECLARE_DYNAMIC_DELEGATE_OneParam(FDelName, FName, V);
DECLARE_DYNAMIC_DELEGATE_OneParam(FDelVec, FVector, V);

UCLASS()
class USingleParamReceiver : UObject
{
	int32 LastInt = 0;
	float32 LastFloat = 0.0f;
	bool bLastBool = false;
	FName LastName;
	FVector LastVec;

	UFUNCTION() void OnInt(int32 V) { LastInt = V; }
	UFUNCTION() void OnFloat(float32 V) { LastFloat = V; }
	UFUNCTION() void OnBool(bool V) { bLastBool = V; }
	UFUNCTION() void OnName(FName V) { LastName = V; }
	UFUNCTION() void OnVec(FVector V) { LastVec = V; }
}

int VerifyGroup()
{
	USingleParamReceiver R = Cast<USingleParamReceiver>(NewObject(GetTransientPackage(), USingleParamReceiver::StaticClass()));

	FDelInt DI;
	DI.BindUFunction(R, FName("OnInt"));
	FDelFloat DF;
	DF.BindUFunction(R, FName("OnFloat"));
	FDelBool DB;
	DB.BindUFunction(R, FName("OnBool"));
	FDelName DN;
	DN.BindUFunction(R, FName("OnName"));
	FDelVec DV;
	DV.BindUFunction(R, FName("OnVec"));

	DI.Execute(-77);
	DF.Execute(2.5f);
	DB.Execute(true);
	DN.Execute(FName("Alpha"));
	DV.Execute(FVector(1.0, 2.0, 3.0));

	if (R.LastInt != -77) return 1;
	if (R.LastFloat != 2.5f) return 2;
	if (!R.bLastBool) return 3;
	if (R.LastName != FName("Alpha")) return 4;
	if (R.LastVec.X != 1.0 || R.LastVec.Y != 2.0 || R.LastVec.Z != 3.0) return 5;
	return 0;
}
/** @end */
