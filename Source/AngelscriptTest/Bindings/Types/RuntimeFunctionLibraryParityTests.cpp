// Migrated from Legacy/FunctionLibraries/AngelscriptFunctionLibraryParityTests.cpp (all 5 methods).
#include "CQTest.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Core/AngelscriptEngine.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "angelscript.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace RuntimeFunctionLibraryParityTestsPrivate
{
struct FParityModule
{
	FAngelscriptRuntime Runtime;
	FString ModuleName;
	bool bReady = false;

	FParityModule(FAutomationTestBase& Test, const TCHAR* InModuleName, const FString& Source)
		: ModuleName(InModuleName)
	{
		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		const FString Root = FPaths::ConvertRelativePathToFull(
			FPaths::ProjectSavedDir() / TEXT("AgentTemp/funclib-parity-tests") / Id);
		if (!IFileManager::Get().MakeDirectory(*Root, true)
			|| !FFileHelper::SaveStringToFile(Source, *(Root / (ModuleName + TEXT(".as")))))
		{
			Test.AddError(TEXT("Failed to write temporary FunctionLibrary parity script."));
			return;
		}
		FAngelscriptRuntimeStartupRequest Request{ true, true };
		Request.SourceRoots.Add(Root);
		Request.ScriptPackageName = TEXT("/Script/AngelscriptFuncLibParity_") + Id;
		Runtime.Start(Request);
		bReady = Runtime.IsReady();
		if (!bReady)
		{
			Test.AddError(FString::Printf(TEXT("Parity module '%s' failed to compile: %s"), *ModuleName, *Runtime.GetDiagnostic()));
		}
	}

	bool IsValid() const { return bReady && Runtime.GetScriptEngine() != nullptr; }
	asIScriptEngine* GetEngine() const { return Runtime.GetScriptEngine(); }
	FAngelscriptEngine* GetRuntimeEngine() const
	{
		return Runtime.GetScriptEngine() ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.GetScriptEngine()) : nullptr;
	}
	asIScriptFunction* FindFunction(const TCHAR* Name) const
	{
		if (!IsValid()) return nullptr;
		asIScriptModule* Mod = Runtime.GetScriptEngine()->GetModule(TCHAR_TO_UTF8(*ModuleName));
		return Mod ? Mod->GetFunctionByName(TCHAR_TO_UTF8(Name)) : nullptr;
	}
};

TEST_CLASS_WITH_FLAGS(FunctionLibraryParity, "Angelscript.UnitTest.Bindings",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(WorldCollisionCompile)
	{
		FParityModule Mod(*TestRunner, TEXT("WorldCollisionParity"), TEXT(R"AS(
			void CheckWorldCollision(UPrimitiveComponent PrimitiveComponent)
			{
				FCollisionQueryParams QueryParams;
				FCollisionResponseParams ResponseParams;
				FCollisionObjectQueryParams ObjectQueryParams;
				FComponentQueryParams ComponentQueryParams;
				FCollisionShape Shape = FCollisionShape::MakeSphere(10.0f);
				FHitResult Hit;
				TArray<FHitResult> Hits;
				TArray<FOverlapResult> Overlaps;
				System::LineTraceTestByChannel(FVector::ZeroVector, FVector(100.0f, 0.0f, 0.0f), ECollisionChannel::ECC_Visibility, QueryParams, ResponseParams);
				System::SweepSingleByObjectType(Hit, FVector::ZeroVector, FVector(100.0f, 0.0f, 0.0f), FQuat::Identity, ObjectQueryParams, Shape, QueryParams);
				System::OverlapMultiByProfile(Overlaps, FVector::ZeroVector, FQuat::Identity, CollisionProfile::BlockAllDynamic, Shape, QueryParams);
				System::ComponentSweepMulti(Hits, PrimitiveComponent, FVector::ZeroVector, FVector(10.0f, 0.0f, 0.0f), FQuat::Identity, ComponentQueryParams);
				System::ComponentOverlapMulti(Overlaps, PrimitiveComponent, FVector::ZeroVector, FQuat::Identity, ComponentQueryParams, ObjectQueryParams);
				System::AsyncOverlapByProfile(FVector::ZeroVector, FQuat::Identity, CollisionProfile::BlockAllDynamic, Shape, QueryParams);
			}
		)AS"));
		ASSERT_THAT(IsTrue(Mod.IsValid()));
		ASSERT_THAT(IsNotNull(Mod.FindFunction(TEXT("CheckWorldCollision"))));
	}

	TEST_METHOD(SoftReferenceCompile)
	{
		FParityModule Mod(*TestRunner, TEXT("SoftReferenceParity"), TEXT(R"AS(
			UObject CheckSoftObjectGet(TSoftObjectPtr<UObject> Ptr)
			{
				return Ptr.Get();
			}
			UTexture2D CheckSoftObjectEditorLoad(TSoftObjectPtr<UTexture2D> Ptr)
			{
				return Ptr.EditorOnlyLoadSynchronous();
			}
			TSubclassOf<AActor> CheckSoftClassGet(TSoftClassPtr<AActor> Ptr)
			{
				return Ptr.Get();
			}
		)AS"));
		ASSERT_THAT(IsTrue(Mod.IsValid()));
		ASSERT_THAT(IsNotNull(Mod.FindFunction(TEXT("CheckSoftObjectGet"))));
		ASSERT_THAT(IsNotNull(Mod.FindFunction(TEXT("CheckSoftObjectEditorLoad"))));
		ASSERT_THAT(IsNotNull(Mod.FindFunction(TEXT("CheckSoftClassGet"))));
	}

	TEST_METHOD(LevelStreamingCompile)
	{
		FParityModule Mod(*TestRunner, TEXT("LevelStreamingParity"), TEXT("int LevelStreamingSeed() { return 1; }\n"));
		ASSERT_THAT(IsTrue(Mod.IsValid()));
		if (!Mod.IsValid()) return;

		asITypeInfo* TypeInfo = Mod.GetEngine()->GetTypeInfoByName("ULevelStreaming");
		ASSERT_THAT(IsNotNull(TypeInfo));
		ASSERT_THAT(IsNotNull(Mod.GetEngine()->GetTypeInfoByName("UAngelscriptLevelStreamingLibrary")));
		if (TypeInfo)
		{
			ASSERT_THAT(IsNotNull(TypeInfo->GetMethodByName("GetShouldBeVisibleInEditor")));
		}
	}

	TEST_METHOD(RuntimeCurveLinearColorCompile)
	{
		FParityModule Mod(*TestRunner, TEXT("RuntimeCurveLinearColorParity"), TEXT(R"AS(
			void CheckRuntimeCurve()
			{
				FRuntimeCurveLinearColor Curve;
				URuntimeCurveLinearColorMixinLibrary::AddDefaultKey(Curve, 0.0f, FLinearColor::Red);
				Curve.AddDefaultKey(0.0f, FLinearColor::Red);
			}
		)AS"));
		ASSERT_THAT(IsTrue(Mod.IsValid()));
		if (!Mod.IsValid()) return;
		asITypeInfo* TypeInfo = Mod.GetEngine()->GetTypeInfoByName("FRuntimeCurveLinearColor");
		ASSERT_THAT(IsNotNull(TypeInfo));
		if (TypeInfo)
		{
			ASSERT_THAT(IsNotNull(TypeInfo->GetMethodByName("AddDefaultKey")));
		}
	}

	TEST_METHOD(HitResultCompile)
	{
		FParityModule Mod(*TestRunner, TEXT("HitResultParity"), TEXT(R"AS(
			int CheckHitResult()
			{
				FHitResult Hit(FVector::ZeroVector, FVector::ForwardVector);
				Hit.FaceIndex = 1;
				Hit.ElementIndex = 2;
				Hit.Item = 3;
				Hit.MyItem = 4;
				Hit.BoneName = FName("Bone");
				Hit.MyBoneName = FName("MyBone");
				return Hit.FaceIndex + Hit.ElementIndex + Hit.Item + Hit.MyItem;
			}
		)AS"));
		ASSERT_THAT(IsTrue(Mod.IsValid()));
		if (!Mod.IsValid()) return;

		asIScriptFunction* Fn = Mod.FindFunction(TEXT("CheckHitResult"));
		ASSERT_THAT(IsNotNull(Fn));
		if (!Fn) return;
		FAngelscriptEngineScope Scope(*Mod.GetRuntimeEngine());
		asIScriptContext* Ctx = Mod.GetEngine()->CreateContext();
		ON_SCOPE_EXIT { if (Ctx) Ctx->Release(); };
		ASSERT_THAT(IsTrue(Ctx->Prepare(Fn) >= 0));
		ASSERT_THAT(AreEqual(static_cast<int>(asEXECUTION_FINISHED), Ctx->Execute()));
		ASSERT_THAT(AreEqual(10, static_cast<int32>(Ctx->GetReturnDWord())));
	}
};
}
#endif
