// Migrated WITH_METADATA-dependent FunctionLibrary ScriptMixin tests:
// - Curve: RuntimeCurveLinearColorAddDefaultKey, RuntimeFloatCurveInstanceSurface (2)
// - FrameTime: AsSecondsMixinCompiles (1)
// - Script: GlobalInitContext, GlobalInitContextHotReloadName (2)
#include "CQTest.h"
#include "Core/AngelscriptEngine.h"
#include "Curves/CurveFloat.h"
#include "Curves/CurveLinearColor.h"
#include "Curves/RichCurve.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "UObject/Package.h"
#include "angelscript.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace RuntimeFunctionLibraryMetadataTestsPrivate
{
struct FEditorRuntimeModule
{
	FAngelscriptEngine Runtime;
	FString ModuleName;
	bool bReady = false;

	FEditorRuntimeModule(FAutomationTestBase& Test, const TCHAR* InModuleName, const FString& Source)
		: ModuleName(InModuleName)
	{
		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		const FString Root = FPaths::ConvertRelativePathToFull(
			FPaths::ProjectSavedDir() / TEXT("AgentTemp/funclib-editor-tests") / Id);
		if (!IFileManager::Get().MakeDirectory(*Root, true)
			|| !FFileHelper::SaveStringToFile(Source, *(Root / (ModuleName + TEXT(".as")))))
		{
			Test.AddError(TEXT("Failed to write temporary FunctionLibrary editor test script."));
			return;
		}
		FAngelscriptEngineStartupRequest Request{ true, true };
		Request.SourceRoots.Add(Root);
		Request.ScriptPackageName = TEXT("/Script/AngelscriptFuncLibEd_") + Id;
		Runtime.Start(Request);
		bReady = Runtime.IsReady();
		if (!bReady)
		{
			Test.AddError(FString::Printf(TEXT("Module '%s' failed to compile: %s"), *ModuleName, *Runtime.GetDiagnostic()));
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

	bool CallInt(const TCHAR* Name, int32& OutValue) const
	{
		asIScriptFunction* Fn = FindFunction(Name);
		FAngelscriptEngine* RuntimeEngine = GetRuntimeEngine();
		if (!Fn || !RuntimeEngine) return false;
		FAngelscriptEngineScope Scope(*RuntimeEngine);
		asIScriptContext* Ctx = GetEngine()->CreateContext();
		ON_SCOPE_EXIT { if (Ctx) Ctx->Release(); };
		if (!Ctx || Ctx->Prepare(Fn) < 0 || Ctx->Execute() != asEXECUTION_FINISHED) return false;
		OutValue = static_cast<int32>(Ctx->GetReturnDWord());
		return true;
	}

	bool CallString(const TCHAR* Name, FString& OutValue) const
	{
		asIScriptFunction* Fn = FindFunction(Name);
		FAngelscriptEngine* RuntimeEngine = GetRuntimeEngine();
		if (!Fn || !RuntimeEngine) return false;
		FAngelscriptEngineScope Scope(*RuntimeEngine);
		asIScriptContext* Ctx = GetEngine()->CreateContext();
		ON_SCOPE_EXIT { if (Ctx) Ctx->Release(); };
		if (!Ctx || Ctx->Prepare(Fn) < 0 || Ctx->Execute() != asEXECUTION_FINISHED) return false;
		const void* Ret = Ctx->GetReturnObject();
		if (!Ret) return false;
		OutValue = *static_cast<const FString*>(Ret);
		return true;
	}
};

static FString BuildGlobalInitScript(int32 Version)
{
	FString Source = TEXT(R"AS(
		const FString PlainNameCapture = UAngelscriptScriptLibrary::GetNameOfGlobalVariableBeingInitialized();
		const FString PlainNamespaceCapture = UAngelscriptScriptLibrary::GetNamespaceOfGlobalVariableBeingInitialized();
		const FString PlainModuleCapture = UAngelscriptScriptLibrary::GetModuleNameOfGlobalVariableBeingInitialized();

		namespace ScopedContext
		{
			const FString ScopedNameCapture = UAngelscriptScriptLibrary::GetNameOfGlobalVariableBeingInitialized();
			const FString ScopedNamespaceCapture = UAngelscriptScriptLibrary::GetNamespaceOfGlobalVariableBeingInitialized();
			const FString ScopedModuleCapture = UAngelscriptScriptLibrary::GetModuleNameOfGlobalVariableBeingInitialized();
		}

		FString GetPlainNameCapture() { return PlainNameCapture; }
		FString GetPlainNamespaceCapture() { return PlainNamespaceCapture; }
		FString GetPlainModuleCapture() { return PlainModuleCapture; }
		FString GetScopedNameCapture() { return ScopedContext::ScopedNameCapture; }
		FString GetScopedNamespaceCapture() { return ScopedContext::ScopedNamespaceCapture; }
		FString GetScopedModuleCapture() { return ScopedContext::ScopedModuleCapture; }
		FString GetOutsideInitName() { return UAngelscriptScriptLibrary::GetNameOfGlobalVariableBeingInitialized(); }
		FString GetOutsideInitNamespace() { return UAngelscriptScriptLibrary::GetNamespaceOfGlobalVariableBeingInitialized(); }
		FString GetOutsideInitModule() { return UAngelscriptScriptLibrary::GetModuleNameOfGlobalVariableBeingInitialized(); }
		int GetVersion() { return __VERSION__; }
	)AS");
	Source.ReplaceInline(TEXT("__VERSION__"), *FString::FromInt(Version));
	return Source;
}

TEST_CLASS_WITH_FLAGS(FunctionLibraryMetadataMixins, "Angelscript.UnitTest.Bindings",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	void ExpectCurveKey(const FRichCurve& Curve, int32 KeyIndex, float ExpectedTime, float ExpectedValue)
	{
		ASSERT_THAT(IsTrue(Curve.Keys.IsValidIndex(KeyIndex)));
		if (!Curve.Keys.IsValidIndex(KeyIndex)) return;
		ASSERT_THAT(IsNear(ExpectedTime, Curve.Keys[KeyIndex].Time, UE_KINDA_SMALL_NUMBER));
		ASSERT_THAT(IsNear(ExpectedValue, Curve.Keys[KeyIndex].Value, UE_KINDA_SMALL_NUMBER));
	}

	TEST_METHOD(CurveLinearColorAddDefaultKey)
	{
		FEditorRuntimeModule Mod(*TestRunner, TEXT("ASCurve_LinearColorAddKey"), TEXT(R"AS(
			int PopulateCurve(FRuntimeCurveLinearColor& Curve)
			{
				Curve.AddDefaultKey(0.0f, FLinearColor(1.0f, 0.0f, 0.0f, 0.25f));
				Curve.AddDefaultKey(2.5f, FLinearColor(0.125f, 0.5f, 0.75f, 1.0f));
				return 1;
			}
		)AS"));
		if (!Mod.IsValid()) return;

		FRuntimeCurveLinearColor Curve;
		asIScriptFunction* Fn = Mod.FindFunction(TEXT("PopulateCurve"));
		ASSERT_THAT(IsNotNull(Fn));
		if (!Fn) return;
		FAngelscriptEngineScope Scope(*Mod.GetRuntimeEngine());
		asIScriptContext* Ctx = Mod.GetEngine()->CreateContext();
		ON_SCOPE_EXIT { if (Ctx) Ctx->Release(); };
		ASSERT_THAT(IsTrue(Ctx->Prepare(Fn) >= 0));
		ASSERT_THAT(IsTrue(Ctx->SetArgAddress(0, &Curve) >= 0));
		ASSERT_THAT(AreEqual(static_cast<int>(asEXECUTION_FINISHED), Ctx->Execute()));
		ASSERT_THAT(AreEqual(1, static_cast<int32>(Ctx->GetReturnDWord())));

		static const float ExpectedValues[4][2] = { { 1.0f, 0.125f }, { 0.0f, 0.5f }, { 0.0f, 0.75f }, { 0.25f, 1.0f } };
		static const float ExpectedTimes[2] = { 0.0f, 2.5f };
		for (int32 i = 0; i < UE_ARRAY_COUNT(Curve.ColorCurves); ++i)
		{
			ASSERT_THAT(AreEqual(2, Curve.ColorCurves[i].Keys.Num()));
			ExpectCurveKey(Curve.ColorCurves[i], 0, ExpectedTimes[0], ExpectedValues[i][0]);
			ExpectCurveKey(Curve.ColorCurves[i], 1, ExpectedTimes[1], ExpectedValues[i][1]);
		}
	}

	TEST_METHOD(CurveFloatInstanceSurface)
	{
		UCurveFloat* CurveAsset = NewObject<UCurveFloat>(
			GetTransientPackage(),
			MakeUniqueObjectName(GetTransientPackage(), UCurveFloat::StaticClass(), TEXT("RuntimeFloatCurveInstanceSurface")),
			RF_Transient);
		ASSERT_THAT(IsNotNull(CurveAsset));
		ON_SCOPE_EXIT { if (CurveAsset) CurveAsset->MarkAsGarbage(); };

		FString Source = TEXT(R"AS(
			int PopulateCurve(FRuntimeFloatCurve& RuntimeCurve)
			{
				RuntimeCurve.AddDefaultKey(0.5f, 1.25f);
				RuntimeCurve.AddDefaultKey(3.0f, 9.5f);
				if (RuntimeCurve.GetNumKeys() != 2) return 10;

				float32 MinTime = -1.0f;
				float32 MaxTime = -1.0f;
				RuntimeCurve.GetTimeRange(MinTime, MaxTime);
				if (MinTime != 0.5f || MaxTime != 3.0f) return 20;

				UObject CurveObject = FindObject("__CURVE_PATH__");
				UCurveFloat CurveAsset = Cast<UCurveFloat>(CurveObject);
				if (CurveAsset == nullptr) return 30;

				FCurveKeyHandle Handle = CurveAsset.AddAutoCurveKey(1.5f, 7.5f);
				if (CurveAsset.GetFloatValue(1.5f) != 7.5f) return 40;
				CurveAsset.SetKeyInterpMode(Handle, ERichCurveInterpMode::RCIM_Constant, false);
				return 1;
			}
		)AS");
		Source.ReplaceInline(TEXT("__CURVE_PATH__"), *CurveAsset->GetPathName().ReplaceCharWithEscapedChar());

		FEditorRuntimeModule Mod(*TestRunner, TEXT("ASCurve_FloatCurveInstance"), Source);
		if (!Mod.IsValid()) return;

		FRuntimeFloatCurve RuntimeCurve;
		asIScriptFunction* Fn = Mod.FindFunction(TEXT("PopulateCurve"));
		ASSERT_THAT(IsNotNull(Fn));
		if (!Fn) return;
		FAngelscriptEngineScope Scope(*Mod.GetRuntimeEngine());
		asIScriptContext* Ctx = Mod.GetEngine()->CreateContext();
		ON_SCOPE_EXIT { if (Ctx) Ctx->Release(); };
		ASSERT_THAT(IsTrue(Ctx->Prepare(Fn) >= 0));
		ASSERT_THAT(IsTrue(Ctx->SetArgAddress(0, &RuntimeCurve) >= 0));
		ASSERT_THAT(AreEqual(static_cast<int>(asEXECUTION_FINISHED), Ctx->Execute()));
		ASSERT_THAT(AreEqual(1, static_cast<int32>(Ctx->GetReturnDWord())));

		ASSERT_THAT(AreEqual(2, RuntimeCurve.EditorCurveData.Keys.Num()));
		ExpectCurveKey(RuntimeCurve.EditorCurveData, 0, 0.5f, 1.25f);
		ExpectCurveKey(RuntimeCurve.EditorCurveData, 1, 3.0f, 9.5f);
		ASSERT_THAT(AreEqual(1, CurveAsset->FloatCurve.Keys.Num()));
		if (CurveAsset->FloatCurve.Keys.Num() > 0)
		{
			ExpectCurveKey(CurveAsset->FloatCurve, 0, 1.5f, 7.5f);
			ASSERT_THAT(AreEqual(static_cast<int32>(ERichCurveInterpMode::RCIM_Constant),
				static_cast<int32>(CurveAsset->FloatCurve.Keys[0].InterpMode)));
		}
	}

	TEST_METHOD(FrameTimeAsSecondsMixinCompiles)
	{
		FEditorRuntimeModule Mod(*TestRunner, TEXT("ASFrameTime_AsSecondsMixin"), TEXT(R"AS(
			int AsSeconds_Compiles()
			{
				FQualifiedFrameTime DefaultTime;
				DefaultTime.AsSeconds();
				return 1;
			}
		)AS"));
		if (!Mod.IsValid()) return;
		int32 Val = 0;
		ASSERT_THAT(IsTrue(Mod.CallInt(TEXT("AsSeconds_Compiles"), Val)));
		ASSERT_THAT(AreEqual(1, Val));
	}

	TEST_METHOD(ScriptGlobalInitContext)
	{
		FEditorRuntimeModule Mod(*TestRunner, TEXT("ASGlobalInitContext_Stable"), BuildGlobalInitScript(1));
		if (!Mod.IsValid()) return;

		FString PlainName, PlainNs, PlainMod, ScopedName, ScopedNs, ScopedMod, OutName, OutNs, OutMod;
		ASSERT_THAT(IsTrue(Mod.CallString(TEXT("GetPlainNameCapture"), PlainName)));
		ASSERT_THAT(IsTrue(Mod.CallString(TEXT("GetPlainNamespaceCapture"), PlainNs)));
		ASSERT_THAT(IsTrue(Mod.CallString(TEXT("GetPlainModuleCapture"), PlainMod)));
		ASSERT_THAT(IsTrue(Mod.CallString(TEXT("GetScopedNameCapture"), ScopedName)));
		ASSERT_THAT(IsTrue(Mod.CallString(TEXT("GetScopedNamespaceCapture"), ScopedNs)));
		ASSERT_THAT(IsTrue(Mod.CallString(TEXT("GetScopedModuleCapture"), ScopedMod)));
		ASSERT_THAT(IsTrue(Mod.CallString(TEXT("GetOutsideInitName"), OutName)));
		ASSERT_THAT(IsTrue(Mod.CallString(TEXT("GetOutsideInitNamespace"), OutNs)));
		ASSERT_THAT(IsTrue(Mod.CallString(TEXT("GetOutsideInitModule"), OutMod)));

		ASSERT_THAT(AreEqual(FString(TEXT("PlainNameCapture")), PlainName));
		ASSERT_THAT(AreEqual(FString(TEXT("")), PlainNs));
		ASSERT_THAT(AreEqual(FString(TEXT("ASGlobalInitContext_Stable")), PlainMod));
		ASSERT_THAT(AreEqual(FString(TEXT("ScopedNameCapture")), ScopedName));
		ASSERT_THAT(AreEqual(FString(TEXT("ScopedContext")), ScopedNs));
		ASSERT_THAT(AreEqual(PlainMod, ScopedMod));
		ASSERT_THAT(AreEqual(FString(TEXT("")), OutName));
		ASSERT_THAT(AreEqual(FString(TEXT("")), OutNs));
		ASSERT_THAT(AreEqual(FString(TEXT("")), OutMod));
	}

	TEST_METHOD(ScriptGlobalInitContextHotReloadName)
	{
		FEditorRuntimeModule Mod1(*TestRunner, TEXT("ASGlobalInitContext_HotReload_42"), BuildGlobalInitScript(1));
		if (!Mod1.IsValid()) return;
		int32 Ver1 = 0;
		ASSERT_THAT(IsTrue(Mod1.CallInt(TEXT("GetVersion"), Ver1)));
		ASSERT_THAT(AreEqual(1, Ver1));

		FEditorRuntimeModule Mod2(*TestRunner, TEXT("ASGlobalInitContext_HotReload_42"), BuildGlobalInitScript(2));
		if (!Mod2.IsValid()) return;
		int32 Ver2 = 0;
		ASSERT_THAT(IsTrue(Mod2.CallInt(TEXT("GetVersion"), Ver2)));
		ASSERT_THAT(AreEqual(2, Ver2));

		FString PlainName, PlainNs, PlainMod, ScopedName, ScopedNs, ScopedMod, OutName, OutNs, OutMod;
		ASSERT_THAT(IsTrue(Mod2.CallString(TEXT("GetPlainNameCapture"), PlainName)));
		ASSERT_THAT(IsTrue(Mod2.CallString(TEXT("GetPlainNamespaceCapture"), PlainNs)));
		ASSERT_THAT(IsTrue(Mod2.CallString(TEXT("GetPlainModuleCapture"), PlainMod)));
		ASSERT_THAT(IsTrue(Mod2.CallString(TEXT("GetScopedNameCapture"), ScopedName)));
		ASSERT_THAT(IsTrue(Mod2.CallString(TEXT("GetScopedNamespaceCapture"), ScopedNs)));
		ASSERT_THAT(IsTrue(Mod2.CallString(TEXT("GetScopedModuleCapture"), ScopedMod)));
		ASSERT_THAT(IsTrue(Mod2.CallString(TEXT("GetOutsideInitName"), OutName)));
		ASSERT_THAT(IsTrue(Mod2.CallString(TEXT("GetOutsideInitNamespace"), OutNs)));
		ASSERT_THAT(IsTrue(Mod2.CallString(TEXT("GetOutsideInitModule"), OutMod)));

		ASSERT_THAT(AreEqual(FString(TEXT("PlainNameCapture")), PlainName));
		ASSERT_THAT(AreEqual(FString(TEXT("")), PlainNs));
		ASSERT_THAT(AreEqual(FString(TEXT("ScopedNameCapture")), ScopedName));
		ASSERT_THAT(AreEqual(FString(TEXT("ScopedContext")), ScopedNs));
		ASSERT_THAT(AreEqual(PlainMod, ScopedMod));
		ASSERT_THAT(IsTrue(PlainMod.Contains(TEXT("ASGlobalInitContext_HotReload_42"))));
		ASSERT_THAT(AreEqual(FString(TEXT("")), OutName));
		ASSERT_THAT(AreEqual(FString(TEXT("")), OutNs));
		ASSERT_THAT(AreEqual(FString(TEXT("")), OutMod));
	}
};
}
#endif
