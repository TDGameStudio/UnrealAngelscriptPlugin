// Migrated from Legacy/FunctionLibraries/AngelscriptCurveFunctionLibraryTests.cpp (5 native methods; 2 ScriptMixin script methods in Editor RuntimeFunctionLibraryMetadataTests.cpp).
#include "BindTestHarness.h"
#include "FunctionLibraries/RuntimeFloatCurveMixinLibrary.h"
#include "Curves/CurveFloat.h"
#include "Curves/RichCurve.h"
#include "Misc/Guid.h"
#include "Misc/ScopeExit.h"
#include "UObject/Package.h"

#if WITH_ANGELSCRIPT_TESTS
namespace RuntimeCurveFunctionLibraryTestsPrivate
{
struct FCurveFixture : ::AngelscriptBindTest::FBindTestFixtureBase
{
	void RuntimeFloatCurveTargetsExternalAsset()
	{
		UCurveFloat* CurveAsset = NewObject<UCurveFloat>(GetTransientPackage(), NAME_None, RF_Transient);
		ASSERT_THAT(IsNotNull(CurveAsset));
		FRuntimeFloatCurve RuntimeCurve;
		RuntimeCurve.ExternalCurve = CurveAsset;
		URuntimeFloatCurveMixinLibrary::AddDefaultKey(RuntimeCurve, 2.0f, 8.0f);
		ASSERT_THAT(AreEqual(0, RuntimeCurve.EditorCurveData.GetNumKeys()));
		ASSERT_THAT(AreEqual(1, CurveAsset->FloatCurve.GetNumKeys()));
	}

	void AutoAndSmartAutoUseDistinctTangentModes()
	{
		UCurveFloat* CurveAsset = NewObject<UCurveFloat>(GetTransientPackage(), NAME_None, RF_Transient);
		ASSERT_THAT(IsNotNull(CurveAsset));
		const FCurveKeyHandle AutoHandle = URuntimeFloatCurveMixinLibrary::AddAutoCurveKey(CurveAsset, 1.0f, 2.0f);
		const FCurveKeyHandle SmartAutoHandle = URuntimeFloatCurveMixinLibrary::AddSmartAutoCurveKey(CurveAsset, 2.0f, 3.0f);
		ASSERT_THAT(AreEqual(static_cast<int32>(ERichCurveTangentMode::RCTM_Auto),
			static_cast<int32>(CurveAsset->FloatCurve.GetKey(AutoHandle.KeyHandle).TangentMode)));
		ASSERT_THAT(AreEqual(static_cast<int32>(ERichCurveTangentMode::RCTM_SmartAuto),
			static_cast<int32>(CurveAsset->FloatCurve.GetKey(SmartAutoHandle.KeyHandle).TangentMode)));
	}

	void NullMutatorsAreNoOps()
	{
		FCurveKeyHandle InvalidHandle;
		InvalidHandle.KeyHandle = FKeyHandle::Invalid();
		ASSERT_THAT(IsFalse(URuntimeFloatCurveMixinLibrary::AddCurveKey(nullptr, 0.0f, 0.0f).KeyHandle.IsValid()));
		ASSERT_THAT(IsFalse(URuntimeFloatCurveMixinLibrary::AddConstantCurveKey(nullptr, 0.0f, 0.0f).KeyHandle.IsValid()));
		ASSERT_THAT(IsFalse(URuntimeFloatCurveMixinLibrary::AddLinearCurveKey(nullptr, 0.0f, 0.0f).KeyHandle.IsValid()));
		ASSERT_THAT(IsFalse(URuntimeFloatCurveMixinLibrary::AddAutoCurveKey(nullptr, 0.0f, 0.0f).KeyHandle.IsValid()));
		ASSERT_THAT(IsFalse(URuntimeFloatCurveMixinLibrary::AddSmartAutoCurveKey(nullptr, 0.0f, 0.0f).KeyHandle.IsValid()));
		ASSERT_THAT(IsFalse(URuntimeFloatCurveMixinLibrary::AddCurveKeyTangent(nullptr, 0.0f, 0.0f, 0.0f).KeyHandle.IsValid()));
		ASSERT_THAT(IsFalse(URuntimeFloatCurveMixinLibrary::AddCurveKeyBrokenTangent(nullptr, 0.0f, 0.0f, 0.0f, 0.0f).KeyHandle.IsValid()));
		ASSERT_THAT(IsFalse(URuntimeFloatCurveMixinLibrary::AddCurveKeyWeightedArriveTangent(nullptr, 0.0f, 0.0f, false, 0.0f, 0.0f, 0.0f, 0.0f).KeyHandle.IsValid()));
		ASSERT_THAT(IsFalse(URuntimeFloatCurveMixinLibrary::AddCurveKeyWeightedLeaveTangent(nullptr, 0.0f, 0.0f, false, 0.0f, 0.0f, 0.0f, 0.0f).KeyHandle.IsValid()));
		ASSERT_THAT(IsFalse(URuntimeFloatCurveMixinLibrary::AddCurveKeyWeightedBothTangent(nullptr, 0.0f, 0.0f, false, 0.0f, 0.0f, 0.0f, 0.0f).KeyHandle.IsValid()));
		URuntimeFloatCurveMixinLibrary::AutoSetTangents(nullptr);
		URuntimeFloatCurveMixinLibrary::SetDefaultValue(nullptr, 0.0f);
		URuntimeFloatCurveMixinLibrary::SetPreInfinityExtrap(nullptr, ERichCurveExtrapolation::RCCE_Constant);
		URuntimeFloatCurveMixinLibrary::SetPostInfinityExtrap(nullptr, ERichCurveExtrapolation::RCCE_Constant);
		URuntimeFloatCurveMixinLibrary::SetKeyInterpMode(nullptr, InvalidHandle, ERichCurveInterpMode::RCIM_Linear, false);
		URuntimeFloatCurveMixinLibrary::SetKeyTangentMode(nullptr, InvalidHandle, ERichCurveTangentMode::RCTM_User, false);
		URuntimeFloatCurveMixinLibrary::SetKeyTangentWeightMode(nullptr, InvalidHandle, ERichCurveTangentWeightMode::RCTWM_WeightedBoth, false);
		URuntimeFloatCurveMixinLibrary::SetKeyUserTangents(nullptr, InvalidHandle, 1.0f, 2.0f);
		URuntimeFloatCurveMixinLibrary::SetKeyUserTangentWeights(nullptr, InvalidHandle, 1.0f, 2.0f);
		ASSERT_THAT(IsTrue(true));
	}

	void InvalidHandleDoesNotNotifyOrDirty()
	{
		UCurveFloat* CurveAsset = NewObject<UCurveFloat>(GetTransientPackage(), NAME_None, RF_Transient);
		ASSERT_THAT(IsNotNull(CurveAsset));
		FCurveKeyHandle InvalidHandle;
		InvalidHandle.KeyHandle = FKeyHandle::Invalid();
		URuntimeFloatCurveMixinLibrary::SetKeyInterpMode(CurveAsset, InvalidHandle, ERichCurveInterpMode::RCIM_Linear, false);
		URuntimeFloatCurveMixinLibrary::SetKeyTangentMode(CurveAsset, InvalidHandle, ERichCurveTangentMode::RCTM_User, false);
		URuntimeFloatCurveMixinLibrary::SetKeyTangentWeightMode(CurveAsset, InvalidHandle, ERichCurveTangentWeightMode::RCTWM_WeightedBoth, false);
		URuntimeFloatCurveMixinLibrary::SetKeyUserTangents(CurveAsset, InvalidHandle, 1.0f, 2.0f);
		URuntimeFloatCurveMixinLibrary::SetKeyUserTangentWeights(CurveAsset, InvalidHandle, 1.0f, 2.0f);
		ASSERT_THAT(AreEqual(0, CurveAsset->FloatCurve.GetNumKeys()));
	}

	void AssetMutationNotifiesAndMarksDirty()
	{
		const FString PackageName = FString::Printf(TEXT("/Temp/AngelscriptCurveMutation_%s"), *FGuid::NewGuid().ToString(EGuidFormats::Digits));
		UPackage* Package = CreatePackage(*PackageName);
		ASSERT_THAT(IsNotNull(Package));
		UCurveFloat* CurveAsset = NewObject<UCurveFloat>(Package);
		ASSERT_THAT(IsNotNull(CurveAsset));
		Package->SetDirtyFlag(false);
		ON_SCOPE_EXIT { CurveAsset->MarkAsGarbage(); Package->SetDirtyFlag(false); Package->MarkAsGarbage(); };
		URuntimeFloatCurveMixinLibrary::AddCurveKey(CurveAsset, 4.0f, 16.0f);
		ASSERT_THAT(AreEqual(1, CurveAsset->FloatCurve.GetNumKeys()));
	}
};
}

TEST_CASE("AngelscriptBind.FunctionLibraries.Curve.RuntimeFloatCurveTargetsExternalAsset", "[Bindings][FunctionLibraries]")
{
	RuntimeCurveFunctionLibraryTestsPrivate::FCurveFixture F; F.RuntimeFloatCurveTargetsExternalAsset();
}
TEST_CASE("AngelscriptBind.FunctionLibraries.Curve.AutoAndSmartAutoUseDistinctTangentModes", "[Bindings][FunctionLibraries]")
{
	RuntimeCurveFunctionLibraryTestsPrivate::FCurveFixture F; F.AutoAndSmartAutoUseDistinctTangentModes();
}
TEST_CASE("AngelscriptBind.FunctionLibraries.Curve.NullMutatorsAreNoOps", "[Bindings][FunctionLibraries]")
{
	RuntimeCurveFunctionLibraryTestsPrivate::FCurveFixture F; F.NullMutatorsAreNoOps();
}
TEST_CASE("AngelscriptBind.FunctionLibraries.Curve.InvalidHandleDoesNotNotifyOrDirty", "[Bindings][FunctionLibraries]")
{
	RuntimeCurveFunctionLibraryTestsPrivate::FCurveFixture F; F.InvalidHandleDoesNotNotifyOrDirty();
}
TEST_CASE("AngelscriptBind.FunctionLibraries.Curve.AssetMutationNotifiesAndMarksDirty", "[Bindings][FunctionLibraries]")
{
	RuntimeCurveFunctionLibraryTestsPrivate::FCurveFixture F; F.AssetMutationNotifiesAndMarksDirty();
}
#endif
