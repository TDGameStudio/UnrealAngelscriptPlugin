// Migrated from Legacy/FunctionLibraries/AngelscriptWidgetFunctionLibraryTests.cpp (1 method).
#include "CQTest.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Core/AngelscriptEngine.h"
#include "Components/Button.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "UObject/Package.h"
#include "angelscript.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace RuntimeWidgetFunctionLibraryTestsPrivate
{
TEST_CLASS_WITH_FLAGS(WidgetFunctionLibrary, "Angelscript.UnitTest.Bindings",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(RenderTransformNullGuard)
	{
		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/funclib-widget") / Id);
		const FString Source = TEXT(R"AS(
			int ReadWidgetTransform(UWidget Widget)
			{
				const FWidgetTransform Transform = Widget.GetRenderTransform();
				if (Transform.Translation.X != 13.5f || Transform.Translation.Y != -9.25f) return 10;
				if (Transform.Scale.X != 1.25f || Transform.Scale.Y != 0.75f) return 20;
				if (Transform.Angle != 42.0f) return 30;
				return 1;
			}

			void ReadWidgetTransformNull()
			{
				UWidget Widget;
				ReadWidgetTransform(Widget);
			}
		)AS");
		ASSERT_THAT(IsTrue(IFileManager::Get().MakeDirectory(*Root, true)));
		ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(Source, *(Root / TEXT("ASWidget_RenderTransform.as")))));

		FAngelscriptRuntime Runtime;
		FAngelscriptRuntimeStartupRequest Request{ true, true };
		Request.SourceRoots.Add(Root);
		Request.ScriptPackageName = TEXT("/Script/AngelscriptFuncLibWidget_") + Id;
		Runtime.Start(Request);
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		if (!Runtime.IsReady()) return;

		UButton* TestWidget = NewObject<UButton>(GetTransientPackage(), TEXT("FunctionLibraryWidget"));
		ASSERT_THAT(IsNotNull(TestWidget));
		FWidgetTransform ExpectedTransform;
		ExpectedTransform.Translation = FVector2D(13.5f, -9.25f);
		ExpectedTransform.Scale = FVector2D(1.25f, 0.75f);
		ExpectedTransform.Angle = 42.0f;
		TestWidget->SetRenderTransform(ExpectedTransform);

		asIScriptEngine* SE = Runtime.GetScriptEngine();
		FAngelscriptEngine* Engine = FAngelscriptEngine::TryGetByScriptEngine(SE);
		asIScriptModule* Mod = SE->GetModule("ASWidget_RenderTransform");
		ASSERT_THAT(IsNotNull(Engine));
		ASSERT_THAT(IsNotNull(Mod));
		if (!Engine || !Mod) return;

		FAngelscriptEngineScope Scope(*Engine);

		{
			asIScriptFunction* Fn = Mod->GetFunctionByName("ReadWidgetTransform");
			ASSERT_THAT(IsNotNull(Fn));
			asIScriptContext* Ctx = SE->CreateContext();
			ON_SCOPE_EXIT { if (Ctx) Ctx->Release(); };
			ASSERT_THAT(IsTrue(Ctx->Prepare(Fn) >= 0));
			ASSERT_THAT(IsTrue(Ctx->SetArgObject(0, TestWidget) >= 0));
			ASSERT_THAT(AreEqual(static_cast<int>(asEXECUTION_FINISHED), Ctx->Execute()));
			ASSERT_THAT(AreEqual(1, static_cast<int32>(Ctx->GetReturnDWord())));
		}

		{
			asIScriptFunction* Fn = Mod->GetFunctionByName("ReadWidgetTransformNull");
			ASSERT_THAT(IsNotNull(Fn));
			asIScriptContext* Ctx = SE->CreateContext();
			ON_SCOPE_EXIT { if (Ctx) Ctx->Release(); };
			ASSERT_THAT(IsTrue(Ctx->Prepare(Fn) >= 0));
			ASSERT_THAT(AreEqual(static_cast<int>(asEXECUTION_EXCEPTION), Ctx->Execute()));
			const FString Exc = ANSI_TO_TCHAR(Ctx->GetExceptionString() ? Ctx->GetExceptionString() : "");
			ASSERT_THAT(IsTrue(Exc.Contains(TEXT("Null pointer access"))));
		}
	}
};
}
#endif
