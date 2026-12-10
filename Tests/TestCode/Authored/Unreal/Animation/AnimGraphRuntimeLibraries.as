/**
 * @summary World-free verification of AnimGraphRuntime and animation blueprint function libraries.
 * @topic Unreal, Animation, GameTest, UnrealApiBind, RuntimeTest
 */

/**
 * @begin kismet-animation-library-pure-math
 * @summary Verifies UKismetAnimationLibrary TwoBoneIK, LookAt, MakeFloatFromPerlinNoise, and CalculateVelocityFromPositionHistory.
 */
int VerifyGroup()
{
	FVector RootPos(0.0, 0.0, 0.0);
	FVector JointPos(0.0, 0.0, 50.0);
	FVector EndPos(0.0, 0.0, 100.0);
	FVector JointTarget(50.0, 0.0, 50.0);
	FVector Effector(0.0, 0.0, 80.0);
	FVector OutJointPos = FVector::ZeroVector;
	FVector OutEndPos = FVector::ZeroVector;

	UKismetAnimationLibrary::TwoBoneIK(
		RootPos,
		JointPos,
		EndPos,
		JointTarget,
		Effector,
		OutJointPos,
		OutEndPos,
		false,
		1.0f,
		1.2f);

	if ((OutEndPos - Effector).Size() > 1.0)
	{
		return 1;
	}

	FTransform IdentityTransform;
	FTransform LookAtResult = UKismetAnimationLibrary::LookAt(
		IdentityTransform,
		FVector(0.0, 100.0, 0.0),
		FVector(1.0, 0.0, 0.0),
		false,
		FVector(0.0, 0.0, 1.0),
		0.0f);

	FVector ForwardAfterLookAt = LookAtResult.GetRotation().GetForwardVector();
	if (ForwardAfterLookAt.Y < 0.95)
	{
		return 2;
	}

	float32 NoiseSample = UKismetAnimationLibrary::MakePerlinNoiseAndRemap(0.37f, -10.0f, 10.0f);
	if (NoiseSample < -10.001f || NoiseSample > 10.001f)
	{
		return 3;
	}

	FPositionHistory History;
	UKismetAnimationLibrary::CalculateVelocityFromPositionHistory(0.1f, FVector(0.0, 0.0, 0.0), History, 4, 0.0f, 0.0f);
	float32 Speed = UKismetAnimationLibrary::CalculateVelocityFromPositionHistory(0.1f, FVector(10.0, 0.0, 0.0), History, 4, 0.0f, 0.0f);
	if (Speed <= 0.0f)
	{
		return 4;
	}

	return 0;
}
/** @end */

/**
 * @begin cached-anim-data-and-notify-libraries
 * @summary Verifies UCachedAnimDataLibrary and UAnimNotifyLibrary null-safe fallback behavior on empty handles.
 */
int VerifyGroup()
{
	FCachedAnimStateData StateData;
	if (UCachedAnimDataLibrary::StateMachine_IsStateRelevant(nullptr, StateData))
	{
		return 1;
	}
	if (FMath::Abs(UCachedAnimDataLibrary::StateMachine_GetLocalWeight(nullptr, StateData)) > 0.001f)
	{
		return 2;
	}
	if (FMath::Abs(UCachedAnimDataLibrary::StateMachine_GetGlobalWeight(nullptr, StateData)) > 0.001f)
	{
		return 3;
	}

	FAnimNotifyEventReference EmptyNotifyRef;
	if (UAnimNotifyLibrary::NotifyStateReachedEnd(EmptyNotifyRef))
	{
		return 4;
	}
	if (FMath::Abs(UAnimNotifyLibrary::GetCurrentAnimationTime(EmptyNotifyRef)) > 0.001f)
	{
		return 5;
	}
	if (!UAnimNotifyLibrary::IsBlendingOut(EmptyNotifyRef))
	{
		return 6;
	}

	return 0;
}
/** @end */

/**
 * @begin anim-node-reference-libraries-fallback
 * @summary Verifies UBlendSpacePlayerLibrary, USequencePlayerLibrary, USequenceEvaluatorLibrary, UAnimationStateMachineLibrary, UModifyCurveAnimLibrary, and UMirrorAnimLibrary safe fallback on empty node references.
 */
int VerifyGroup()
{
	FAnimNodeReference EmptyNode;
	bool bConverted = true;

	FBlendSpacePlayerReference BlendSpaceRef;
	UBlendSpacePlayerLibrary::ConvertToBlendSpacePlayerPure(EmptyNode, BlendSpaceRef, bConverted);
	if (bConverted)
	{
		return 1;
	}
	FVector BlendPos = UBlendSpacePlayerLibrary::GetPosition(BlendSpaceRef);
	if (BlendPos.SizeSquared() > 0.001)
	{
		return 2;
	}

	FSequencePlayerReference SeqPlayerRef;
	USequencePlayerLibrary::ConvertToSequencePlayerPure(EmptyNode, SeqPlayerRef, bConverted);
	if (bConverted)
	{
		return 3;
	}
	USequencePlayerLibrary::SetPlayRate(SeqPlayerRef, 1.0f);

	FSequenceEvaluatorReference SeqEvalRef;
	USequenceEvaluatorLibrary::ConvertToSequenceEvaluatorPure(EmptyNode, SeqEvalRef, bConverted);
	if (bConverted)
	{
		return 4;
	}
	if (FMath::Abs(USequenceEvaluatorLibrary::GetAccumulatedTime(SeqEvalRef)) > 0.001f)
	{
		return 5;
	}

	FAnimationStateMachineReference StateMachineRef;
	UAnimationStateMachineLibrary::ConvertToAnimationStateMachinePure(EmptyNode, StateMachineRef, bConverted);
	if (bConverted)
	{
		return 6;
	}

	FModifyCurveAnimNodeReference ModifyCurveRef;
	UModifyCurveAnimLibrary::ConvertToModifyCurveNodePure(EmptyNode, ModifyCurveRef, bConverted);
	if (bConverted)
	{
		return 7;
	}
	if (FMath::Abs(UModifyCurveAnimLibrary::GetAlpha(ModifyCurveRef)) > 0.001f)
	{
		return 8;
	}

	FMirrorAnimNodeReference MirrorRef;
	UMirrorAnimLibrary::ConvertToMirrorNodePure(EmptyNode, MirrorRef, bConverted);
	if (bConverted)
	{
		return 9;
	}
	if (UMirrorAnimLibrary::GetMirror(MirrorRef))
	{
		return 10;
	}

	return 0;
}
/** @end */
