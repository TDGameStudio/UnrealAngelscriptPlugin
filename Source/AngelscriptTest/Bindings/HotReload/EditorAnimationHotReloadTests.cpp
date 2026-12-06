#include "CQTest.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
#include "Animation/AnimBlueprint.h"
#include "Animation/AnimBlueprintGeneratedClass.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "Animation/Skeleton.h"
#include "Components/SkeletalMeshComponent.h"
#include "Core/AngelscriptEngine.h"
#include "Factories/AnimBlueprintFactory.h"
#include "HAL/FileManager.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "UObject/GarbageCollection.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

namespace EditorAnimationHotReload_Private
{
	static bool WriteScriptFile(const FString& Path, const FString& Source)
	{
		return IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path), true)
			&& FFileHelper::SaveStringToFile(Source, *Path);
	}

	static int32 ReadIntProp(UObject* Obj, const TCHAR* PropName)
	{
		if (Obj == nullptr)
		{
			return MIN_int32;
		}

		const FIntProperty* Prop = FindFProperty<FIntProperty>(Obj->GetClass(), FName(PropName));
		return Prop != nullptr ? Prop->GetPropertyValue_InContainer(Obj) : (MIN_int32 + 1);
	}

	static bool WriteIntProp(UObject* Obj, const TCHAR* PropName, int32 Value)
	{
		if (Obj == nullptr)
		{
			return false;
		}

		const FIntProperty* Prop = FindFProperty<FIntProperty>(Obj->GetClass(), FName(PropName));
		if (Prop == nullptr)
		{
			return false;
		}

		Prop->SetPropertyValue_InContainer(Obj, Value);
		return true;
	}

	static float ReadFloatProp(UObject* Obj, const TCHAR* PropName)
	{
		if (Obj == nullptr)
		{
			return -999999.0f;
		}

		if (const FFloatProperty* Prop = FindFProperty<FFloatProperty>(Obj->GetClass(), FName(PropName)))
		{
			return Prop->GetPropertyValue_InContainer(Obj);
		}
		if (const FDoubleProperty* DProp = FindFProperty<FDoubleProperty>(Obj->GetClass(), FName(PropName)))
		{
			return static_cast<float>(DProp->GetPropertyValue_InContainer(Obj));
		}
		return -999998.0f;
	}

	static bool WriteFloatProp(UObject* Obj, const TCHAR* PropName, float Value)
	{
		if (Obj == nullptr)
		{
			return false;
		}

		if (const FFloatProperty* Prop = FindFProperty<FFloatProperty>(Obj->GetClass(), FName(PropName)))
		{
			Prop->SetPropertyValue_InContainer(Obj, Value);
			return true;
		}
		if (const FDoubleProperty* DProp = FindFProperty<FDoubleProperty>(Obj->GetClass(), FName(PropName)))
		{
			DProp->SetPropertyValue_InContainer(Obj, static_cast<double>(Value));
			return true;
		}
		return false;
	}

	static bool ReadBoolProp(UObject* Obj, const TCHAR* PropName)
	{
		if (Obj == nullptr)
		{
			return false;
		}

		const FBoolProperty* Prop = FindFProperty<FBoolProperty>(Obj->GetClass(), FName(PropName));
		return Prop != nullptr && Prop->GetPropertyValue_InContainer(Obj);
	}

	static float CallFloatMethod(UObject* Obj, const TCHAR* FuncName)
	{
		if (Obj == nullptr)
		{
			return -999999.0f;
		}

		UFunction* Fn = Obj->GetClass()->FindFunctionByName(FName(FuncName));
		if (Fn == nullptr)
		{
			return -999998.0f;
		}

		if (Fn->GetReturnProperty() && Fn->GetReturnProperty()->IsA<FDoubleProperty>())
		{
			struct FDoubleParams
			{
				double ReturnValue = -999997.0;
			} Params;
			Obj->ProcessEvent(Fn, &Params);
			return static_cast<float>(Params.ReturnValue);
		}

		struct FParams
		{
			float ReturnValue = -999997.0f;
		} Params;
		Obj->ProcessEvent(Fn, &Params);
		return Params.ReturnValue;
	}

	static int32 CallIntWithIntArg(UObject* Obj, const TCHAR* FuncName, int32 Arg)
	{
		if (Obj == nullptr)
		{
			return MIN_int32;
		}

		UFunction* Fn = Obj->GetClass()->FindFunctionByName(FName(FuncName));
		if (Fn == nullptr)
		{
			return MIN_int32 + 1;
		}

		struct FParams
		{
			int32 Input = 0;
			int32 ReturnValue = MIN_int32 + 2;
		} Params;
		Params.Input = Arg;
		Obj->ProcessEvent(Fn, &Params);
		return Params.ReturnValue;
	}

	static float CallFloatWithFloatArg(UObject* Obj, const TCHAR* FuncName, float Arg)
	{
		if (Obj == nullptr)
		{
			return -999999.0f;
		}

		UFunction* Fn = Obj->GetClass()->FindFunctionByName(FName(FuncName));
		if (Fn == nullptr)
		{
			return -999998.0f;
		}

		if (Fn->GetReturnProperty() && Fn->GetReturnProperty()->IsA<FDoubleProperty>())
		{
			struct FDoubleParams
			{
				double Input = 0.0;
				double ReturnValue = -999997.0;
			} Params;
			Params.Input = static_cast<double>(Arg);
			Obj->ProcessEvent(Fn, &Params);
			return static_cast<float>(Params.ReturnValue);
		}

		struct FParams
		{
			float Input = 0.0f;
			float ReturnValue = -999997.0f;
		} Params;
		Params.Input = Arg;
		Obj->ProcessEvent(Fn, &Params);
		return Params.ReturnValue;
	}

	struct FScopedTransientAnimBlueprint
	{
		UAnimBlueprint* AnimBp = nullptr;
		TStrongObjectPtr<UAnimBlueprint> RetainedAnimBp;
		TStrongObjectPtr<USkeleton> RetainedSkeleton;

		~FScopedTransientAnimBlueprint()
		{
			Cleanup();
		}

		bool CreateAndCompile(UClass* ParentClass, const TCHAR* Suffix)
		{
			if (ParentClass == nullptr)
			{
				return false;
			}

			const FString PackagePath = FString::Printf(
				TEXT("/Temp/ASEditorAnimHr_%s_%s"),
				Suffix,
				*FGuid::NewGuid().ToString(EGuidFormats::Digits));
			UPackage* Pkg = CreatePackage(*PackagePath);
			if (Pkg == nullptr)
			{
				return false;
			}

			Pkg->SetFlags(RF_Transient);
			const FName AssetName(*FPackageName::GetLongPackageAssetName(PackagePath));

			USkeleton* Skeleton = NewObject<USkeleton>(Pkg, TEXT("TestSkeleton"), RF_Transient);
			RetainedSkeleton.Reset(Skeleton);
			if (Skeleton == nullptr)
			{
				return false;
			}

			UAnimBlueprintFactory* Factory = NewObject<UAnimBlueprintFactory>(GetTransientPackage());
			Factory->ParentClass = ParentClass;
			Factory->TargetSkeleton = Skeleton;

			AnimBp = Cast<UAnimBlueprint>(Factory->FactoryCreateNew(
				UAnimBlueprint::StaticClass(),
				Pkg,
				AssetName,
				RF_Transient,
				nullptr,
				GWarn));
			RetainedAnimBp.Reset(AnimBp);
			if (AnimBp == nullptr)
			{
				return false;
			}

			FKismetEditorUtilities::CompileBlueprint(AnimBp);
			return AnimBp->Status != BS_Error && AnimBp->GeneratedClass != nullptr;
		}

		UClass* GetGeneratedClass() const
		{
			return AnimBp != nullptr ? AnimBp->GeneratedClass.Get() : nullptr;
		}

		void Cleanup()
		{
			if (AnimBp != nullptr)
			{
				if (UClass* BpClass = AnimBp->GeneratedClass)
				{
					BpClass->MarkAsGarbage();
				}
				if (UPackage* Pkg = AnimBp->GetOutermost())
				{
					Pkg->MarkAsGarbage();
				}

				RetainedAnimBp.Reset();
				AnimBp->MarkAsGarbage();
				AnimBp = nullptr;
			}

			if (RetainedSkeleton.IsValid())
			{
				RetainedSkeleton->MarkAsGarbage();
				RetainedSkeleton.Reset();
			}

			CollectGarbage(RF_NoFlags, true);
		}
	};
}

TEST_CLASS_WITH_FLAGS(
	EditorAnimationHotReload,
	"Angelscript.UnitTest.HotReload",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(AnimBlueprintDerivedFromAngelscriptAnimInstanceSurvivesReload)
	{
		using namespace EditorAnimationHotReload_Private;

		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(8);
		const FString SourceRoot = FPaths::ConvertRelativePathToFull(
			FPaths::ProjectSavedDir() / TEXT("AgentTemp/hotreload-tests/editor-animbp") / Id);
		const FString ScriptPath = SourceRoot / TEXT("CharacterAnimInst.as");
		const FString ClassName = TEXT("UCharacterAnimInst_") + Id;

		ASSERT_THAT(IsTrue(IFileManager::Get().MakeDirectory(*SourceRoot, true)));
		ON_SCOPE_EXIT
		{
			IFileManager::Get().DeleteDirectory(*SourceRoot, false, true);
			CollectGarbage(RF_NoFlags, true);
		};

		FString SourceV1 = TEXT(R"AS(
UCLASS(Blueprintable)
class __CLASS__ : UAnimInstance
{
	UPROPERTY(BlueprintReadOnly)
	float MoveSpeed = 120.0f;

	UFUNCTION(BlueprintCallable)
	float ComputeStride() const
	{
		return MoveSpeed * 0.5f;
	}
}
)AS");
		SourceV1.ReplaceInline(TEXT("__CLASS__"), *ClassName);
		ASSERT_THAT(IsTrue(WriteScriptFile(ScriptPath, SourceV1)));

		FAngelscriptEngine Runtime;
		FAngelscriptEngineStartupRequest Req;
		Req.bHostModulesReady = true;
		Req.bEngineInitialized = true;
		Req.SourceRoots.Add(SourceRoot);
		Req.ScriptPackageName = TEXT("/Script/ASEditorAnimBp_") + Id;
		Req.bEnableModuleCache = false;
		Runtime.Start(Req);
		ON_SCOPE_EXIT
		{
			Runtime.Stop();
			CollectGarbage(RF_NoFlags, true);
		};
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));

		UClass* AnimInstClass = Runtime.FindScriptClass(*ClassName);
		ASSERT_THAT(IsNotNull(AnimInstClass));
		ASSERT_THAT(IsTrue(AnimInstClass->IsChildOf(UAnimInstance::StaticClass())));

		FScopedTransientAnimBlueprint AnimBp;
		ASSERT_THAT(IsTrue(AnimBp.CreateAndCompile(AnimInstClass, TEXT("CharAnim"))));
		ASSERT_THAT(IsTrue(AnimBp.AnimBp->Status != BS_Error));
		ASSERT_THAT(IsNear(60.0f, CallFloatMethod(AnimBp.GetGeneratedClass()->GetDefaultObject(), TEXT("ComputeStride")), 0.01f));

		// Compatible reload: change ComputeStride body
		FString SourceV2 = SourceV1;
		SourceV2.ReplaceInline(TEXT("return MoveSpeed * 0.5f;"), TEXT("return MoveSpeed * 2.0f;"));
		ASSERT_THAT(IsTrue(WriteScriptFile(ScriptPath, SourceV2)));
		ASSERT_THAT(AreEqual(
			int32(EAngelscriptSourceReloadResult::Applied),
			int32(Runtime.ReloadSources(EAngelscriptSourceReloadMode::Compatible))));

		ASSERT_THAT(IsTrue(AnimBp.AnimBp->Status != BS_Error));
		UAnimBlueprintGeneratedClass* GeneratedV2 = Cast<UAnimBlueprintGeneratedClass>(AnimBp.GetGeneratedClass());
		ASSERT_THAT(IsNotNull(GeneratedV2));
		ASSERT_THAT(IsNear(240.0f, CallFloatMethod(GeneratedV2->GetDefaultObject(), TEXT("ComputeStride")), 0.01f));

		// Instantiating compiled AnimInstance on a transient USkeletalMeshComponent succeeds and reflects compatible reload
		TStrongObjectPtr<USkeletalMeshComponent> SkelComp(NewObject<USkeletalMeshComponent>(GetTransientPackage(), NAME_None, RF_Transient));
		TStrongObjectPtr<UAnimInstance> LiveAnim(NewObject<UAnimInstance>(SkelComp.Get(), GeneratedV2));
		ASSERT_THAT(IsNotNull(LiveAnim.Get()));
		ASSERT_THAT(IsNear(240.0f, CallFloatMethod(LiveAnim.Get(), TEXT("ComputeStride")), 0.01f));

		// Second compatible reload updates live AnimInstance logic in-place
		FString SourceV3 = SourceV1;
		SourceV3.ReplaceInline(TEXT("return MoveSpeed * 0.5f;"), TEXT("return MoveSpeed * 2.5f;"));
		ASSERT_THAT(IsTrue(WriteScriptFile(ScriptPath, SourceV3)));
		ASSERT_THAT(AreEqual(
			int32(EAngelscriptSourceReloadResult::Applied),
			int32(Runtime.ReloadSources(EAngelscriptSourceReloadMode::Compatible))));
		ASSERT_THAT(IsNear(300.0f, CallFloatMethod(LiveAnim.Get(), TEXT("ComputeStride")), 0.01f));

		// Structural reload: add BlueprintReadOnly properties and verify AnimBlueprint + live AnimInstance survive
		FString SourceV4 = TEXT(R"AS(
UCLASS(Blueprintable)
class __CLASS__ : UAnimInstance
{
	UPROPERTY(BlueprintReadOnly)
	float MoveSpeed = 120.0f;

	UPROPERTY(BlueprintReadOnly)
	bool bIsSprinting = true;

	UPROPERTY(BlueprintReadOnly)
	int32 GaitTier = 2;

	UFUNCTION(BlueprintCallable)
	float ComputeStride() const
	{
		return bIsSprinting ? MoveSpeed * 2.5f : MoveSpeed;
	}
}
)AS");
		SourceV4.ReplaceInline(TEXT("__CLASS__"), *ClassName);
		ASSERT_THAT(IsTrue(WriteScriptFile(ScriptPath, SourceV4)));
		ASSERT_THAT(AreEqual(
			int32(EAngelscriptSourceReloadResult::RequiresStructuralReload),
			int32(Runtime.ReloadSources(EAngelscriptSourceReloadMode::Compatible))));
		ASSERT_THAT(AreEqual(
			int32(EAngelscriptSourceReloadResult::Applied),
			int32(Runtime.ReloadSources(EAngelscriptSourceReloadMode::Structural))));

		ASSERT_THAT(IsTrue(AnimBp.AnimBp->Status != BS_Error));
		UAnimBlueprintGeneratedClass* GeneratedV4 = Cast<UAnimBlueprintGeneratedClass>(AnimBp.GetGeneratedClass());
		ASSERT_THAT(IsNotNull(GeneratedV4));
		UObject* CdoV4 = GeneratedV4->GetDefaultObject();
		ASSERT_THAT(IsNear(120.0f, ReadFloatProp(CdoV4, TEXT("MoveSpeed")), 0.01f));
		ASSERT_THAT(IsTrue(ReadBoolProp(CdoV4, TEXT("bIsSprinting"))));
		ASSERT_THAT(AreEqual(2, ReadIntProp(CdoV4, TEXT("GaitTier"))));
		ASSERT_THAT(IsNear(300.0f, CallFloatMethod(CdoV4, TEXT("ComputeStride")), 0.01f));

		LiveAnim.Reset();
		TStrongObjectPtr<UAnimInstance> LiveAnimV4(NewObject<UAnimInstance>(SkelComp.Get(), GeneratedV4));
		ASSERT_THAT(IsNotNull(LiveAnimV4.Get()));
		ASSERT_THAT(IsNear(300.0f, CallFloatMethod(LiveAnimV4.Get(), TEXT("ComputeStride")), 0.01f));
		LiveAnimV4.Reset();
		SkelComp.Reset();
		AnimBp.Cleanup();
	}

	TEST_METHOD(AnimNotifyAndAnimNotifyStatePreservePropertiesAndUpdateLogicOnReload)
	{
		using namespace EditorAnimationHotReload_Private;

		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(8);
		const FString SourceRoot = FPaths::ConvertRelativePathToFull(
			FPaths::ProjectSavedDir() / TEXT("AgentTemp/hotreload-tests/editor-animnotify") / Id);
		const FString ScriptPath = SourceRoot / TEXT("CustomAnimNotifies.as");
		const FString NotifyClassName = TEXT("UStepAnimNotify_") + Id;
		const FString NotifyStateClassName = TEXT("UTrailAnimNotifyState_") + Id;

		ASSERT_THAT(IsTrue(IFileManager::Get().MakeDirectory(*SourceRoot, true)));
		ON_SCOPE_EXIT
		{
			IFileManager::Get().DeleteDirectory(*SourceRoot, false, true);
			CollectGarbage(RF_NoFlags, true);
		};

		FString SourceV1 = TEXT(R"AS(
UCLASS(Blueprintable)
class __NOTIFY__ : UAnimNotify
{
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 SoundCueId = 7;

	UFUNCTION(BlueprintCallable)
	int32 ComputeCueKey(int32 Intensity) const
	{
		return SoundCueId + Intensity;
	}
}

UCLASS(Blueprintable)
class __NOTIFYSTATE__ : UAnimNotifyState
{
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float TrailWidth = 2.5f;

	UFUNCTION(BlueprintCallable)
	float ComputeEffectiveWidth(float Scale) const
	{
		return TrailWidth * Scale;
	}
}
)AS");
		SourceV1.ReplaceInline(TEXT("__NOTIFY__"), *NotifyClassName);
		SourceV1.ReplaceInline(TEXT("__NOTIFYSTATE__"), *NotifyStateClassName);
		ASSERT_THAT(IsTrue(WriteScriptFile(ScriptPath, SourceV1)));

		FAngelscriptEngine Runtime;
		FAngelscriptEngineStartupRequest Req;
		Req.bHostModulesReady = true;
		Req.bEngineInitialized = true;
		Req.SourceRoots.Add(SourceRoot);
		Req.ScriptPackageName = TEXT("/Script/ASEditorAnimNotify_") + Id;
		Req.bEnableModuleCache = false;
		Runtime.Start(Req);
		ON_SCOPE_EXIT
		{
			Runtime.Stop();
			CollectGarbage(RF_NoFlags, true);
		};
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));

		UClass* NotifyClassV1 = Runtime.FindScriptClass(*NotifyClassName);
		UClass* NotifyStateClassV1 = Runtime.FindScriptClass(*NotifyStateClassName);
		ASSERT_THAT(IsNotNull(NotifyClassV1));
		ASSERT_THAT(IsNotNull(NotifyStateClassV1));
		ASSERT_THAT(IsTrue(NotifyClassV1->IsChildOf(UAnimNotify::StaticClass())));
		ASSERT_THAT(IsTrue(NotifyStateClassV1->IsChildOf(UAnimNotifyState::StaticClass())));

		TStrongObjectPtr<UAnimNotify> NotifyObj(NewObject<UAnimNotify>(GetTransientPackage(), NotifyClassV1));
		TStrongObjectPtr<UAnimNotifyState> NotifyStateObj(NewObject<UAnimNotifyState>(GetTransientPackage(), NotifyStateClassV1));
		ASSERT_THAT(IsNotNull(NotifyObj.Get()));
		ASSERT_THAT(IsNotNull(NotifyStateObj.Get()));

		ASSERT_THAT(IsTrue(WriteIntProp(NotifyObj.Get(), TEXT("SoundCueId"), 42)));
		ASSERT_THAT(IsTrue(WriteFloatProp(NotifyStateObj.Get(), TEXT("TrailWidth"), 6.0f)));
		ASSERT_THAT(AreEqual(47, CallIntWithIntArg(NotifyObj.Get(), TEXT("ComputeCueKey"), 5)));
		ASSERT_THAT(IsNear(12.0f, CallFloatWithFloatArg(NotifyStateObj.Get(), TEXT("ComputeEffectiveWidth"), 2.0f), 0.01f));

		// Compatible reload: update callback logic while preserving custom instance properties
		FString SourceV2 = SourceV1;
		SourceV2.ReplaceInline(TEXT("return SoundCueId + Intensity;"), TEXT("return SoundCueId + Intensity * 10;"));
		SourceV2.ReplaceInline(TEXT("return TrailWidth * Scale;"), TEXT("return TrailWidth * Scale + 1.0f;"));
		ASSERT_THAT(IsTrue(WriteScriptFile(ScriptPath, SourceV2)));
		ASSERT_THAT(AreEqual(
			int32(EAngelscriptSourceReloadResult::Applied),
			int32(Runtime.ReloadSources(EAngelscriptSourceReloadMode::Compatible))));

		ASSERT_THAT(AreEqual(42, ReadIntProp(NotifyObj.Get(), TEXT("SoundCueId"))));
		ASSERT_THAT(IsNear(6.0f, ReadFloatProp(NotifyStateObj.Get(), TEXT("TrailWidth")), 0.01f));
		ASSERT_THAT(AreEqual(92, CallIntWithIntArg(NotifyObj.Get(), TEXT("ComputeCueKey"), 5)));
		ASSERT_THAT(IsNear(13.0f, CallFloatWithFloatArg(NotifyStateObj.Get(), TEXT("ComputeEffectiveWidth"), 2.0f), 0.01f));

		// Structural reload: add Priority and bFadeOut properties
		FString SourceV3 = TEXT(R"AS(
UCLASS(Blueprintable)
class __NOTIFY__ : UAnimNotify
{
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 SoundCueId = 7;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Priority = 9;

	UFUNCTION(BlueprintCallable)
	int32 ComputeCueKey(int32 Intensity) const
	{
		return SoundCueId + Intensity * 10 + Priority;
	}
}

UCLASS(Blueprintable)
class __NOTIFYSTATE__ : UAnimNotifyState
{
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float TrailWidth = 2.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bFadeOut = true;

	UFUNCTION(BlueprintCallable)
	float ComputeEffectiveWidth(float Scale) const
	{
		return bFadeOut ? (TrailWidth * Scale + 1.0f) : TrailWidth;
	}
}
)AS");
		SourceV3.ReplaceInline(TEXT("__NOTIFY__"), *NotifyClassName);
		SourceV3.ReplaceInline(TEXT("__NOTIFYSTATE__"), *NotifyStateClassName);
		ASSERT_THAT(IsTrue(WriteScriptFile(ScriptPath, SourceV3)));
		TestRunner->AddExpectedError(TEXT("Full Reload is required"), EAutomationExpectedErrorFlags::Contains, 1);
		ASSERT_THAT(AreEqual(
			int32(EAngelscriptSourceReloadResult::RequiresStructuralReload),
			int32(Runtime.ReloadSources(EAngelscriptSourceReloadMode::Compatible))));
		ASSERT_THAT(AreEqual(
			int32(EAngelscriptSourceReloadResult::Applied),
			int32(Runtime.ReloadSources(EAngelscriptSourceReloadMode::Structural))));

		UClass* NotifyClassV3 = Runtime.FindScriptClass(*NotifyClassName);
		UClass* NotifyStateClassV3 = Runtime.FindScriptClass(*NotifyStateClassName);
		ASSERT_THAT(IsNotNull(NotifyClassV3));
		ASSERT_THAT(IsNotNull(NotifyStateClassV3));
		ASSERT_THAT(AreEqual(9, ReadIntProp(NotifyClassV3->GetDefaultObject(), TEXT("Priority"))));
		ASSERT_THAT(IsTrue(ReadBoolProp(NotifyStateClassV3->GetDefaultObject(), TEXT("bFadeOut"))));
		ASSERT_THAT(AreEqual(66, CallIntWithIntArg(NotifyClassV3->GetDefaultObject(), TEXT("ComputeCueKey"), 5)));

		NotifyObj.Reset();
		NotifyStateObj.Reset();
	}
};
#endif // WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
