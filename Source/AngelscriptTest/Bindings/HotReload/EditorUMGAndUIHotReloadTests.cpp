#include "CQTest.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetBlueprintGeneratedClass.h"
#include "Blueprint/WidgetTree.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Core/AngelscriptEngine.h"
#include "HAL/FileManager.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "Modules/ModuleManager.h"
#include "UObject/GarbageCollection.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"
#include "WidgetBlueprint.h"

namespace EditorUMGAndUIHotReload_Private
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

	static bool ReadColorProp(UObject* Obj, const TCHAR* PropName, FLinearColor& OutColor)
	{
		if (Obj == nullptr)
		{
			return false;
		}

		const FStructProperty* Prop = FindFProperty<FStructProperty>(Obj->GetClass(), FName(PropName));
		if (Prop == nullptr)
		{
			return false;
		}

		OutColor = *Prop->ContainerPtrToValuePtr<FLinearColor>(Obj);
		return true;
	}

	static bool WriteColorProp(UObject* Obj, const TCHAR* PropName, const FLinearColor& Color)
	{
		if (Obj == nullptr)
		{
			return false;
		}

		const FStructProperty* Prop = FindFProperty<FStructProperty>(Obj->GetClass(), FName(PropName));
		if (Prop == nullptr)
		{
			return false;
		}

		*Prop->ContainerPtrToValuePtr<FLinearColor>(Obj) = Color;
		return true;
	}

	static int32 CallIntMethod(UObject* Obj, const TCHAR* FuncName)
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
			int32 ReturnValue = MIN_int32 + 2;
		} Params;
		Obj->ProcessEvent(Fn, &Params);
		return Params.ReturnValue;
	}

	static bool CallVoidMethod(UObject* Obj, const TCHAR* FuncName)
	{
		if (Obj == nullptr)
		{
			return false;
		}

		UFunction* Fn = Obj->GetClass()->FindFunctionByName(FName(FuncName));
		if (Fn == nullptr)
		{
			return false;
		}

		Obj->ProcessEvent(Fn, nullptr);
		return true;
	}

	static bool CallVoidIntMethod(UObject* Obj, const TCHAR* FuncName, int32 Arg)
	{
		if (Obj == nullptr)
		{
			return false;
		}

		UFunction* Fn = Obj->GetClass()->FindFunctionByName(FName(FuncName));
		if (Fn == nullptr)
		{
			return false;
		}

		Obj->ProcessEvent(Fn, &Arg);
		return true;
	}

	struct FScopedTransientWidgetBlueprint
	{
		UWidgetBlueprint* WidgetBp = nullptr;
		TStrongObjectPtr<UWidgetBlueprint> RetainedWidgetBp;

		~FScopedTransientWidgetBlueprint()
		{
			Cleanup();
		}

		bool Create(UClass* ParentClass, const TCHAR* Suffix)
		{
			if (ParentClass == nullptr)
			{
				return false;
			}

			FModuleManager::LoadModuleChecked<IModuleInterface>(TEXT("UMGEditor"));
			const FString PackagePath = FString::Printf(
				TEXT("/Temp/ASEditorWidgetHr_%s_%s"),
				Suffix,
				*FGuid::NewGuid().ToString(EGuidFormats::Digits));
			UPackage* Pkg = CreatePackage(*PackagePath);
			if (Pkg == nullptr)
			{
				return false;
			}

			Pkg->SetFlags(RF_Transient);
			const FName AssetName(*FPackageName::GetLongPackageAssetName(PackagePath));

			WidgetBp = Cast<UWidgetBlueprint>(FKismetEditorUtilities::CreateBlueprint(
				ParentClass,
				Pkg,
				AssetName,
				BPTYPE_Normal,
				UWidgetBlueprint::StaticClass(),
				UWidgetBlueprintGeneratedClass::StaticClass(),
				TEXT("EditorUMGHotReloadTest")));
			RetainedWidgetBp.Reset(WidgetBp);
			return WidgetBp != nullptr && WidgetBp->WidgetTree != nullptr;
		}

		bool Compile()
		{
			if (WidgetBp == nullptr)
			{
				return false;
			}

			FKismetEditorUtilities::CompileBlueprint(WidgetBp);
			return WidgetBp->Status != BS_Error && WidgetBp->GeneratedClass != nullptr;
		}

		bool CreateAndCompile(UClass* ParentClass, const TCHAR* Suffix)
		{
			return Create(ParentClass, Suffix) && Compile();
		}

		UClass* GetGeneratedClass() const
		{
			return WidgetBp != nullptr ? WidgetBp->GeneratedClass.Get() : nullptr;
		}

		void Cleanup()
		{
			if (WidgetBp == nullptr)
			{
				return;
			}

			if (UClass* BpClass = WidgetBp->GeneratedClass)
			{
				BpClass->MarkAsGarbage();
			}
			if (UPackage* Pkg = WidgetBp->GetOutermost())
			{
				Pkg->MarkAsGarbage();
			}

			RetainedWidgetBp.Reset();
			WidgetBp->MarkAsGarbage();
			WidgetBp = nullptr;
			CollectGarbage(RF_NoFlags, true);
		}
	};
}

TEST_CLASS_WITH_FLAGS(
	EditorUMGAndUIHotReload,
	"Angelscript.UnitTest.HotReload",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(WidgetBlueprintPropertiesAndWidgetTreeSurviveCompatibleAndStructuralReload)
	{
		using namespace EditorUMGAndUIHotReload_Private;

		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(8);
		const FString SourceRoot = FPaths::ConvertRelativePathToFull(
			FPaths::ProjectSavedDir() / TEXT("AgentTemp/hotreload-tests/editor-umg-basic") / Id);
		const FString ScriptPath = SourceRoot / TEXT("HudPanelWidget.as");
		const FString ClassName = TEXT("UHudPanelWidget_") + Id;

		ASSERT_THAT(IsTrue(IFileManager::Get().MakeDirectory(*SourceRoot, true)));
		ON_SCOPE_EXIT
		{
			IFileManager::Get().DeleteDirectory(*SourceRoot, false, true);
			CollectGarbage(RF_NoFlags, true);
		};

		FString SourceV1 = TEXT(R"AS(
UCLASS(Blueprintable)
class __CLASS__ : UUserWidget
{
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 BadgeCount = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FLinearColor AccentColor = FLinearColor(1.0f, 1.0f, 1.0f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText HeaderText;

	UFUNCTION(BlueprintCallable)
	int32 ComputeWidth() const
	{
		return BadgeCount * 10;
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
		Req.ScriptPackageName = TEXT("/Script/ASEditorUmgBasic_") + Id;
		Req.bEnableModuleCache = false;
		Runtime.Start(Req);
		ON_SCOPE_EXIT
		{
			Runtime.Stop();
			CollectGarbage(RF_NoFlags, true);
		};
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));

		UClass* WidgetClass = Runtime.FindScriptClass(*ClassName);
		ASSERT_THAT(IsNotNull(WidgetClass));

		FScopedTransientWidgetBlueprint HudBp;
		ASSERT_THAT(IsTrue(HudBp.Create(WidgetClass, TEXT("HudPanel"))));

		UVerticalBox* RootBox = HudBp.WidgetBp->WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("RootBox"));
		UTextBlock* TitleLabel = HudBp.WidgetBp->WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("TitleLabel"));
		ASSERT_THAT(IsNotNull(RootBox));
		ASSERT_THAT(IsNotNull(TitleLabel));
		HudBp.WidgetBp->WidgetTree->RootWidget = RootBox;
		RootBox->AddChild(TitleLabel);
		ASSERT_THAT(IsTrue(HudBp.Compile()));

		const FLinearColor CustomAccent(0.2f, 0.4f, 0.8f, 1.0f);
		UObject* CdoV1 = HudBp.GetGeneratedClass()->GetDefaultObject();
		ASSERT_THAT(IsTrue(WriteIntProp(CdoV1, TEXT("BadgeCount"), 12)));
		ASSERT_THAT(IsTrue(WriteColorProp(CdoV1, TEXT("AccentColor"), CustomAccent)));
		ASSERT_THAT(IsTrue(HudBp.Compile()));
		ASSERT_THAT(AreEqual(120, CallIntMethod(HudBp.GetGeneratedClass()->GetDefaultObject(), TEXT("ComputeWidth"))));

		// Compatible reload: update ComputeWidth formula
		FString SourceV2 = SourceV1;
		SourceV2.ReplaceInline(TEXT("return BadgeCount * 10;"), TEXT("return BadgeCount * 20;"));
		ASSERT_THAT(IsTrue(WriteScriptFile(ScriptPath, SourceV2)));
		ASSERT_THAT(AreEqual(
			int32(EAngelscriptSourceReloadResult::Applied),
			int32(Runtime.ReloadSources(EAngelscriptSourceReloadMode::Compatible))));

		ASSERT_THAT(IsTrue(HudBp.WidgetBp->Status != BS_Error));
		ASSERT_THAT(AreEqual(12, ReadIntProp(HudBp.GetGeneratedClass()->GetDefaultObject(), TEXT("BadgeCount"))));
		ASSERT_THAT(AreEqual(240, CallIntMethod(HudBp.GetGeneratedClass()->GetDefaultObject(), TEXT("ComputeWidth"))));

		// Structural reload: add PaddingPx property
		FString SourceV3 = TEXT(R"AS(
UCLASS(Blueprintable)
class __CLASS__ : UUserWidget
{
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 BadgeCount = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 PaddingPx = 16;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FLinearColor AccentColor = FLinearColor(1.0f, 1.0f, 1.0f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText HeaderText;

	UFUNCTION(BlueprintCallable)
	int32 ComputeWidth() const
	{
		return BadgeCount * 20 + PaddingPx;
	}
}
)AS");
		SourceV3.ReplaceInline(TEXT("__CLASS__"), *ClassName);
		ASSERT_THAT(IsTrue(WriteScriptFile(ScriptPath, SourceV3)));
		ASSERT_THAT(AreEqual(
			int32(EAngelscriptSourceReloadResult::RequiresStructuralReload),
			int32(Runtime.ReloadSources(EAngelscriptSourceReloadMode::Compatible))));
		ASSERT_THAT(AreEqual(
			int32(EAngelscriptSourceReloadResult::Applied),
			int32(Runtime.ReloadSources(EAngelscriptSourceReloadMode::Structural))));

		ASSERT_THAT(IsTrue(HudBp.WidgetBp->Status != BS_Error));
		ASSERT_THAT(IsNotNull(HudBp.WidgetBp->WidgetTree->RootWidget));
		ASSERT_THAT(IsNotNull(HudBp.WidgetBp->WidgetTree->FindWidget(TEXT("TitleLabel"))));

		UObject* CdoV3 = HudBp.GetGeneratedClass()->GetDefaultObject();
		ASSERT_THAT(AreEqual(12, ReadIntProp(CdoV3, TEXT("BadgeCount"))));
		ASSERT_THAT(AreEqual(16, ReadIntProp(CdoV3, TEXT("PaddingPx"))));
		FLinearColor ReadAccent = FLinearColor::Black;
		ASSERT_THAT(IsTrue(ReadColorProp(CdoV3, TEXT("AccentColor"), ReadAccent)));
		ASSERT_THAT(IsTrue(ReadAccent.Equals(CustomAccent, 0.001f)));
		ASSERT_THAT(AreEqual(256, CallIntMethod(CdoV3, TEXT("ComputeWidth"))));

		HudBp.Cleanup();
	}

	TEST_METHOD(NestedParentChildWidgetBlueprintCascadesRecompileOnChildReload)
	{
		using namespace EditorUMGAndUIHotReload_Private;

		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(8);
		const FString SourceRoot = FPaths::ConvertRelativePathToFull(
			FPaths::ProjectSavedDir() / TEXT("AgentTemp/hotreload-tests/editor-umg-nested") / Id);
		const FString ScriptPath = SourceRoot / TEXT("BadgeChildWidget.as");
		const FString ChildClassName = TEXT("UBadgeChildWidget_") + Id;

		ASSERT_THAT(IsTrue(IFileManager::Get().MakeDirectory(*SourceRoot, true)));
		ON_SCOPE_EXIT
		{
			IFileManager::Get().DeleteDirectory(*SourceRoot, false, true);
			CollectGarbage(RF_NoFlags, true);
		};

		FString SourceV1 = TEXT(R"AS(
UCLASS(Blueprintable)
class __CLASS__ : UUserWidget
{
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Value = 5;

	UFUNCTION(BlueprintCallable)
	int32 GetScaled() const
	{
		return Value;
	}
}
)AS");
		SourceV1.ReplaceInline(TEXT("__CLASS__"), *ChildClassName);
		ASSERT_THAT(IsTrue(WriteScriptFile(ScriptPath, SourceV1)));

		FAngelscriptEngine Runtime;
		FAngelscriptEngineStartupRequest Req;
		Req.bHostModulesReady = true;
		Req.bEngineInitialized = true;
		Req.SourceRoots.Add(SourceRoot);
		Req.ScriptPackageName = TEXT("/Script/ASEditorUmgNested_") + Id;
		Req.bEnableModuleCache = false;
		Runtime.Start(Req);
		ON_SCOPE_EXIT
		{
			Runtime.Stop();
			CollectGarbage(RF_NoFlags, true);
		};
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));

		UClass* ChildAsClass = Runtime.FindScriptClass(*ChildClassName);
		ASSERT_THAT(IsNotNull(ChildAsClass));

		FScopedTransientWidgetBlueprint ChildBp;
		ASSERT_THAT(IsTrue(ChildBp.CreateAndCompile(ChildAsClass, TEXT("NestedChild"))));
		ASSERT_THAT(IsTrue(WriteIntProp(ChildBp.GetGeneratedClass()->GetDefaultObject(), TEXT("Value"), 20)));
		ASSERT_THAT(IsTrue(ChildBp.Compile()));

		FScopedTransientWidgetBlueprint ParentBp;
		ASSERT_THAT(IsTrue(ParentBp.Create(UUserWidget::StaticClass(), TEXT("NestedParent"))));
		UVerticalBox* RootBox = ParentBp.WidgetBp->WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("ParentRoot"));
		UUserWidget* EmbeddedChild = ParentBp.WidgetBp->WidgetTree->ConstructWidget<UUserWidget>(ChildBp.GetGeneratedClass(), TEXT("EmbeddedBadge"));
		ASSERT_THAT(IsNotNull(RootBox));
		ASSERT_THAT(IsNotNull(EmbeddedChild));
		ParentBp.WidgetBp->WidgetTree->RootWidget = RootBox;
		RootBox->AddChild(EmbeddedChild);
		ASSERT_THAT(IsTrue(ParentBp.Compile()));

		// Structural reload on child AS widget class cascades recompile cleanly
		FString SourceV2 = TEXT(R"AS(
UCLASS(Blueprintable)
class __CLASS__ : UUserWidget
{
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Value = 5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Multiplier = 4;

	UFUNCTION(BlueprintCallable)
	int32 GetScaled() const
	{
		return Value * Multiplier;
	}
}
)AS");
		SourceV2.ReplaceInline(TEXT("__CLASS__"), *ChildClassName);
		ASSERT_THAT(IsTrue(WriteScriptFile(ScriptPath, SourceV2)));
		ASSERT_THAT(AreEqual(
			int32(EAngelscriptSourceReloadResult::RequiresStructuralReload),
			int32(Runtime.ReloadSources(EAngelscriptSourceReloadMode::Compatible))));
		ASSERT_THAT(AreEqual(
			int32(EAngelscriptSourceReloadResult::Applied),
			int32(Runtime.ReloadSources(EAngelscriptSourceReloadMode::Structural))));

		ASSERT_THAT(IsTrue(ChildBp.WidgetBp->Status != BS_Error));
		ASSERT_THAT(IsTrue(ParentBp.WidgetBp->Status != BS_Error));
		ASSERT_THAT(IsNotNull(ParentBp.WidgetBp->WidgetTree->FindWidget(TEXT("EmbeddedBadge"))));

		UObject* ChildCdoV2 = ChildBp.GetGeneratedClass()->GetDefaultObject();
		ASSERT_THAT(AreEqual(20, ReadIntProp(ChildCdoV2, TEXT("Value"))));
		ASSERT_THAT(AreEqual(4, ReadIntProp(ChildCdoV2, TEXT("Multiplier"))));
		ASSERT_THAT(AreEqual(80, CallIntMethod(ChildCdoV2, TEXT("GetScaled"))));

		ParentBp.Cleanup();
		ChildBp.Cleanup();
	}

	TEST_METHOD(WidgetDynamicDelegateCallbackExecutesUpdatedLogicAfterCompatibleReload)
	{
		using namespace EditorUMGAndUIHotReload_Private;

		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(8);
		const FString SourceRoot = FPaths::ConvertRelativePathToFull(
			FPaths::ProjectSavedDir() / TEXT("AgentTemp/hotreload-tests/editor-umg-delegate") / Id);
		const FString ScriptPath = SourceRoot / TEXT("InteractiveWidget.as");
		const FString ClassName = TEXT("UInteractiveWidget_") + Id;

		ASSERT_THAT(IsTrue(IFileManager::Get().MakeDirectory(*SourceRoot, true)));
		ON_SCOPE_EXIT
		{
			IFileManager::Get().DeleteDirectory(*SourceRoot, false, true);
			CollectGarbage(RF_NoFlags, true);
		};

		FString SourceV1 = TEXT(R"AS(
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnWidgetActionEvent, int32, Delta);

UCLASS(Blueprintable)
class __CLASS__ : UUserWidget
{
	UPROPERTY()
	FOnWidgetActionEvent OnAction;

	UPROPERTY()
	int32 Accumulator = 0;

	UFUNCTION()
	void BindSelf()
	{
		OnAction.AddDynamic(this, FName("HandleAction"));
	}

	UFUNCTION()
	void HandleAction(int32 Delta)
	{
		Accumulator += Delta;
	}

	UFUNCTION()
	void TriggerAction(int32 Delta)
	{
		OnAction.Broadcast(Delta);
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
		Req.ScriptPackageName = TEXT("/Script/ASEditorUmgDelegate_") + Id;
		Req.bEnableModuleCache = false;
		Runtime.Start(Req);
		ON_SCOPE_EXIT
		{
			Runtime.Stop();
			CollectGarbage(RF_NoFlags, true);
		};
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));

		UClass* WidgetClass = Runtime.FindScriptClass(*ClassName);
		ASSERT_THAT(IsNotNull(WidgetClass));

		TStrongObjectPtr<UUserWidget> Widget(NewObject<UUserWidget>(GetTransientPackage(), WidgetClass));
		ASSERT_THAT(IsNotNull(Widget.Get()));
		ASSERT_THAT(IsTrue(CallVoidMethod(Widget.Get(), TEXT("BindSelf"))));
		ASSERT_THAT(IsTrue(CallVoidIntMethod(Widget.Get(), TEXT("TriggerAction"), 3)));
		ASSERT_THAT(AreEqual(3, ReadIntProp(Widget.Get(), TEXT("Accumulator"))));

		// Compatible reload: change dynamic delegate callback body
		FString SourceV2 = SourceV1;
		SourceV2.ReplaceInline(TEXT("Accumulator += Delta;"), TEXT("Accumulator += Delta * 10;"));
		ASSERT_THAT(IsTrue(WriteScriptFile(ScriptPath, SourceV2)));
		ASSERT_THAT(AreEqual(
			int32(EAngelscriptSourceReloadResult::Applied),
			int32(Runtime.ReloadSources(EAngelscriptSourceReloadMode::Compatible))));

		ASSERT_THAT(AreEqual(3, ReadIntProp(Widget.Get(), TEXT("Accumulator"))));
		ASSERT_THAT(IsTrue(CallVoidIntMethod(Widget.Get(), TEXT("TriggerAction"), 4)));
		ASSERT_THAT(AreEqual(43, ReadIntProp(Widget.Get(), TEXT("Accumulator"))));

		Widget.Reset();
	}
};
#endif // WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
