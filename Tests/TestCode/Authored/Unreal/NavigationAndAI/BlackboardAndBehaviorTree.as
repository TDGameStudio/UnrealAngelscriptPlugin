/**
 * @summary Verify UBlackboardComponent, UBehaviorTreeComponent, UBrainComponent, UBTFunctionLibrary, and UValueOrBBKeyBlueprintUtility APIs.
 * @topic Unreal, NavigationAndAI, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin blackboard-all-ten-value-types
 * @summary Verify UBlackboardComponent set, get, and clear operations across all ten value types safely against an initialized blackboard.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	AAIController Controller = Cast<AAIController>(
		SpawnActor(AAIController::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator));
	if (Controller == nullptr)
	{
		return 2;
	}

	UBlackboardData BBData = Cast<UBlackboardData>(
		NewObject(GetTransientPackage(), UBlackboardData::StaticClass()));
	if (BBData == nullptr)
	{
		Controller.DestroyActor();
		return 3;
	}

	UBlackboardComponent BBComp = nullptr;
	Controller.UseBlackboard(BBData, BBComp);
	if (BBComp == nullptr)
	{
		Controller.DestroyActor();
		return 4;
	}

	BBComp.SetValueAsObject(FName("ObjKey"), Controller);
	if (BBComp.GetValueAsObject(FName("ObjKey")) != nullptr)
	{
		Controller.DestroyActor();
		return 5;
	}

	BBComp.SetValueAsClass(FName("ClassKey"), AActor::StaticClass());
	if (BBComp.GetValueAsClass(FName("ClassKey")) != nullptr)
	{
		Controller.DestroyActor();
		return 6;
	}

	BBComp.SetValueAsEnum(FName("EnumKey"), 2);
	if (BBComp.GetValueAsEnum(FName("EnumKey")) != 0)
	{
		Controller.DestroyActor();
		return 7;
	}

	BBComp.SetValueAsInt(FName("IntKey"), 42);
	if (BBComp.GetValueAsInt(FName("IntKey")) != 0)
	{
		Controller.DestroyActor();
		return 8;
	}

	BBComp.SetValueAsFloat(FName("FloatKey"), 3.5f);
	if (BBComp.GetValueAsFloat(FName("FloatKey")) != 0.0f)
	{
		Controller.DestroyActor();
		return 9;
	}

	BBComp.SetValueAsBool(FName("BoolKey"), true);
	if (BBComp.GetValueAsBool(FName("BoolKey")))
	{
		Controller.DestroyActor();
		return 10;
	}

	BBComp.SetValueAsString(FName("StrKey"), "Alpha");
	if (BBComp.GetValueAsString(FName("StrKey")).Len() != 0)
	{
		Controller.DestroyActor();
		return 11;
	}

	BBComp.SetValueAsName(FName("NameKey"), FName("Beta"));
	if (BBComp.GetValueAsName(FName("NameKey")) != NAME_None)
	{
		Controller.DestroyActor();
		return 12;
	}

	BBComp.SetValueAsVector(FName("VecKey"), FVector(1.0, 2.0, 3.0));
	if (BBComp.IsVectorValueSet(FName("VecKey")))
	{
		Controller.DestroyActor();
		return 13;
	}
	FVector VecOut = BBComp.GetValueAsVector(FName("VecKey"));
	if (VecOut.ContainsNaN())
	{
		Controller.DestroyActor();
		return 14;
	}

	BBComp.SetValueAsRotator(FName("RotKey"), FRotator(10.0, 20.0, 30.0));
	FRotator RotOut = BBComp.GetValueAsRotator(FName("RotKey"));
	if (RotOut.ContainsNaN())
	{
		Controller.DestroyActor();
		return 15;
	}

	BBComp.ClearValue(FName("IntKey"));
	BBComp.ClearValue(FName("VecKey"));

	Controller.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin behavior-tree-and-brain-component-lifecycle
 * @summary Verify UBehaviorTreeComponent cooldown tags, dynamic subtrees, and UBrainComponent logic lifecycle state queries.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	AAIController Controller = Cast<AAIController>(
		SpawnActor(AAIController::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator));
	if (Controller == nullptr)
	{
		return 2;
	}

	UBehaviorTreeComponent BTComp = Cast<UBehaviorTreeComponent>(
		NewObject(Controller, UBehaviorTreeComponent::StaticClass()));
	if (BTComp == nullptr)
	{
		Controller.DestroyActor();
		return 3;
	}

	FGameplayTag EmptyTag;
	BTComp.AddCooldownTagDuration(EmptyTag, 2.5f, false);
	double CooldownEnd = BTComp.GetTagCooldownEndTime(EmptyTag);
	if (CooldownEnd < 0.0)
	{
		Controller.DestroyActor();
		return 4;
	}

	BTComp.SetDynamicSubtree(EmptyTag, nullptr);

	UBrainComponent Brain = BTComp;
	if (Brain.IsRunning())
	{
		Controller.DestroyActor();
		return 5;
	}
	if (Brain.IsPaused())
	{
		Controller.DestroyActor();
		return 6;
	}

	Brain.StartLogic();
	Brain.RestartLogic();
	Brain.StopLogic("TestComplete");
	if (Brain.IsRunning())
	{
		Controller.DestroyActor();
		return 7;
	}

	Controller.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin bt-function-library-safe-node-queries
 * @summary Verify UBTFunctionLibrary owner lookups and typed blackboard getter, setter, and clear calls on a standalone BT node.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UBTTask_Wait WaitNode = Cast<UBTTask_Wait>(
		NewObject(GetTransientPackage(), UBTTask_Wait::StaticClass()));
	if (WaitNode == nullptr)
	{
		return 2;
	}

	if (UBTFunctionLibrary::GetOwnersBlackboard(WaitNode) != nullptr)
	{
		return 3;
	}
	if (UBTFunctionLibrary::GetOwnerComponent(WaitNode) != nullptr)
	{
		return 4;
	}

	FBlackboardKeySelector Key;
	Key.SelectedKeyName = FName("TargetKey");

	UBTFunctionLibrary::SetBlackboardValueAsObject(WaitNode, Key, nullptr);
	if (UBTFunctionLibrary::GetBlackboardValueAsObject(WaitNode, Key) != nullptr)
	{
		return 5;
	}
	if (UBTFunctionLibrary::GetBlackboardValueAsActor(WaitNode, Key) != nullptr)
	{
		return 6;
	}

	UBTFunctionLibrary::SetBlackboardValueAsClass(WaitNode, Key, AActor::StaticClass());
	if (UBTFunctionLibrary::GetBlackboardValueAsClass(WaitNode, Key) != nullptr)
	{
		return 7;
	}

	UBTFunctionLibrary::SetBlackboardValueAsEnum(WaitNode, Key, 1);
	if (UBTFunctionLibrary::GetBlackboardValueAsEnum(WaitNode, Key) != 0)
	{
		return 8;
	}

	UBTFunctionLibrary::SetBlackboardValueAsInt(WaitNode, Key, 7);
	if (UBTFunctionLibrary::GetBlackboardValueAsInt(WaitNode, Key) != 0)
	{
		return 9;
	}

	UBTFunctionLibrary::SetBlackboardValueAsFloat(WaitNode, Key, 1.5f);
	if (UBTFunctionLibrary::GetBlackboardValueAsFloat(WaitNode, Key) != 0.0f)
	{
		return 10;
	}

	UBTFunctionLibrary::SetBlackboardValueAsBool(WaitNode, Key, true);
	if (UBTFunctionLibrary::GetBlackboardValueAsBool(WaitNode, Key))
	{
		return 11;
	}

	UBTFunctionLibrary::SetBlackboardValueAsString(WaitNode, Key, "Hello");
	if (UBTFunctionLibrary::GetBlackboardValueAsString(WaitNode, Key).Len() != 0)
	{
		return 12;
	}

	UBTFunctionLibrary::SetBlackboardValueAsName(WaitNode, Key, FName("Tag"));
	if (UBTFunctionLibrary::GetBlackboardValueAsName(WaitNode, Key) != NAME_None)
	{
		return 13;
	}

	UBTFunctionLibrary::SetBlackboardValueAsVector(WaitNode, Key, FVector(1.0, 2.0, 3.0));
	FVector VecRes = UBTFunctionLibrary::GetBlackboardValueAsVector(WaitNode, Key);
	if (VecRes.ContainsNaN())
	{
		return 14;
	}

	UBTFunctionLibrary::SetBlackboardValueAsRotator(WaitNode, Key, FRotator(0.0, 45.0, 0.0));
	FRotator RotRes = UBTFunctionLibrary::GetBlackboardValueAsRotator(WaitNode, Key);
	if (RotRes.ContainsNaN())
	{
		return 15;
	}

	UBTFunctionLibrary::ClearBlackboardValue(WaitNode, Key);
	return 0;
}
/** @end */

/**
 * @begin value-or-bbkey-blueprint-utility
 * @summary Verify all eleven UValueOrBBKeyBlueprintUtility typed getters with default-constructed FValueOrBBKey structs.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	FValueOrBBKey_Bool BoolVal;
	if (UValueOrBBKeyBlueprintUtility::GetBool(BoolVal, nullptr))
	{
		return 2;
	}

	FValueOrBBKey_Class ClassVal;
	if (UValueOrBBKeyBlueprintUtility::GetClass(ClassVal, nullptr) != nullptr)
	{
		return 3;
	}

	FValueOrBBKey_Enum EnumVal;
	if (UValueOrBBKeyBlueprintUtility::GetEnum(EnumVal, nullptr) != 0)
	{
		return 4;
	}

	FValueOrBBKey_Float FloatVal;
	if (UValueOrBBKeyBlueprintUtility::GetFloat(FloatVal, nullptr) != 0.0f)
	{
		return 5;
	}

	FValueOrBBKey_Int32 IntVal;
	if (UValueOrBBKeyBlueprintUtility::GetInt32(IntVal, nullptr) != 0)
	{
		return 6;
	}

	FValueOrBBKey_Name NameVal;
	if (UValueOrBBKeyBlueprintUtility::GetName(NameVal, nullptr) != NAME_None)
	{
		return 7;
	}

	FValueOrBBKey_String StringVal;
	if (UValueOrBBKeyBlueprintUtility::GetString(StringVal, nullptr).Len() != 0)
	{
		return 8;
	}

	FValueOrBBKey_Object ObjectVal;
	if (UValueOrBBKeyBlueprintUtility::GetObject(ObjectVal, nullptr) != nullptr)
	{
		return 9;
	}

	FValueOrBBKey_Rotator RotVal;
	FRotator OutRot = UValueOrBBKeyBlueprintUtility::GetRotator(RotVal, nullptr);
	if (!OutRot.Equals(FRotator::ZeroRotator, 0.001))
	{
		return 10;
	}

	FValueOrBBKey_Vector VecVal;
	FVector OutVec = UValueOrBBKeyBlueprintUtility::GetVector(VecVal, nullptr);
	if (!OutVec.Equals(FVector::ZeroVector, 0.001))
	{
		return 11;
	}

	FValueOrBBKey_Struct StructVal;
	FInstancedStruct OutStruct = UValueOrBBKeyBlueprintUtility::GetStruct(StructVal, nullptr);
	if (UBlueprintInstancedStructLibrary::IsInstancedStructValid(OutStruct) == EStructUtilsResult::Valid)
	{
		return 12;
	}

	return 0;
}
/** @end */
