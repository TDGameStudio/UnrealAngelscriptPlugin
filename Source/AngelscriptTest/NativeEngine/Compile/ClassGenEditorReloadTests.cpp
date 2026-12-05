#include "Framework/RuntimeCompilationTestOwner.h"
#include "CQTest.h"
#include "AngelscriptBinds.h"
#include "AngelscriptEngine.h"
#include "AngelscriptDescriptors.h"
#include "ClassGenerator/ASClass.h"
#include "ClassGenerator/ASStruct.h"

#include "StartAngelscriptHeaders.h"
#include "as_module.h"
#include "as_typeinfo.h"
#include "EndAngelscriptHeaders.h"

#include "UObject/Class.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS

// FullReloadUpdatesClassStructEnum exercises WITH_EDITOR structural reload.
// Non-Editor ClassGenReload cases live in Tests/AngelscriptBindTests/NativeEngine/Compile/ClassGenReloadTests.cpp.
TEST_CLASS_WITH_FLAGS(ClassGenReload, "Angelscript.UnitTest.NativeEngine.Compile",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
private:
	static FAngelscriptRuntimeTestOwner MakeHostEngine(FString& OutDiagnostic)
	{
		return FAngelscriptRuntimeTestOwner::Create(OutDiagnostic);
	}

	static TSharedRef<FAngelscriptModuleDesc> MakeReloadModule(
		const TCHAR* Token,
		const TCHAR* Code)
	{
		TSharedRef<FAngelscriptModuleDesc> Module = MakeShared<FAngelscriptModuleDesc>();
		Module->ModuleName = FString::Printf(TEXT("ClassGen.Reload.%s"), Token);
		FAngelscriptModuleDesc::FCodeSection Section;
		Section.AbsoluteFilename = Module->ModuleName + TEXT(".as");
		Section.RelativeFilename = Section.AbsoluteFilename;
		Section.Code = Code;
		Module->Code.Add(MoveTemp(Section));

		TSharedRef<FAngelscriptClassDesc> Actor = MakeShared<FAngelscriptClassDesc>();
		Actor->ClassName = FString::Printf(TEXT("ClassGenReload%sActor"), Token);
		Actor->SuperClass = TEXT("UObject");
		Actor->bSuperIsCodeClass = true;
		Actor->CodeSuperClass = UObject::StaticClass();
		Module->Classes.Add(Actor);

		TSharedRef<FAngelscriptClassDesc> Item = MakeShared<FAngelscriptClassDesc>();
		Item->ClassName = FString::Printf(TEXT("ClassGenReload%sItem"), Token);
		Item->bIsStruct = true;
		Module->Classes.Add(Item);

		TSharedRef<FAngelscriptEnumDesc> Color = MakeShared<FAngelscriptEnumDesc>();
		Color->EnumName = FString::Printf(TEXT("ClassGenReload%sColor"), Token);
		Module->Enums.Add(Color);
		return Module;
	}

	static asITypeInfo* FindType(asCModule* ScriptModule, const TCHAR* Name)
	{
		return ScriptModule ? ScriptModule->GetTypeInfoByName(TCHAR_TO_ANSI(Name)) : nullptr;
	}

	static bool CompileInitialSetup(FAngelscriptEngine& Engine, const TCHAR* Token)
	{
		TArray<TSharedRef<FAngelscriptModuleDesc>> InModules;
		InModules.Add(MakeReloadModule(
			Token,
			*FString::Printf(
				TEXT("class ClassGenReload%sActor { ClassGenReload%sActor() {} int GetValue() { return 1; } }\n")
				TEXT("struct ClassGenReload%sItem { int Value; }\n")
				TEXT("enum ClassGenReload%sColor { Red, Blue }\n"),
				Token, Token, Token, Token)));
		TArray<TSharedRef<FAngelscriptModuleDesc>> OutModules;
		const ECompileResult Result = Engine.CompileModules(ECompileType::Initial, InModules, OutModules);
		return (Result == ECompileResult::FullyHandled || Result == ECompileResult::PartiallyHandled)
			&& !InModules[0]->bCompileError
			&& InModules[0]->ScriptModule != nullptr;
	}

public:
	TEST_METHOD(FullReloadUpdatesClassStructEnum)
	{
		FString Diagnostic;
		FAngelscriptRuntimeTestOwner Engine = MakeHostEngine(Diagnostic);
		ASSERT_THAT(IsNotNull(Engine.Get(), *Diagnostic));
		ASSERT_THAT(IsNotNull(Engine->GetPackageInstance(), TEXT("ClassGen needs a script package")));
		FAngelscriptEngineScope Scope(*Engine);
		ASSERT_THAT(IsTrue(CompileInitialSetup(*Engine, TEXT("Full")), TEXT("Initial setup")));

		TArray<TSharedRef<FAngelscriptModuleDesc>> Replacement;
		TSharedRef<FAngelscriptModuleDesc> ReplacementModule = MakeReloadModule(
			TEXT("Full"),
			TEXT("class ClassGenReloadFullActor { ClassGenReloadFullActor() {} int Extra; int GetValue() { return 1; } }\n")
			TEXT("struct ClassGenReloadFullItem { int Value; int Extra; }\n")
			TEXT("enum ClassGenReloadFullColor { Red, Blue }\n"));
		auto AddIntProperty = [](const TSharedRef<FAngelscriptClassDesc>& ClassDesc, const TCHAR* Name)
		{
			TSharedRef<FAngelscriptPropertyDesc> Property = MakeShared<FAngelscriptPropertyDesc>();
			Property->PropertyName = Name;
			Property->LiteralType = TEXT("int");
			ClassDesc->Properties.Add(Property);
		};
		AddIntProperty(ReplacementModule->Classes[0], TEXT("Extra"));
		AddIntProperty(ReplacementModule->Classes[1], TEXT("Extra"));
		Replacement.Add(ReplacementModule);
		TArray<TSharedRef<FAngelscriptModuleDesc>> OutModules;
		const ECompileResult Result = Engine->CompileModules(ECompileType::FullReload, Replacement, OutModules);
		const TSharedRef<FAngelscriptModuleDesc>& Module = Replacement[0];
		ASSERT_THAT(IsTrue(Result == ECompileResult::FullyHandled || Result == ECompileResult::PartiallyHandled,
			*FString::Printf(TEXT("FullReload failed: %d compileError=%d"),
				int32(Result), Module->bCompileError ? 1 : 0)));
		ASSERT_THAT(IsFalse(Module->bCompileError, TEXT("FullReload compileError")));
		ASSERT_THAT(IsNotNull(Module->ScriptModule, TEXT("FullReload ScriptModule")));

		asITypeInfo* ActorType = FindType(Module->ScriptModule, TEXT("ClassGenReloadFullActor"));
		asITypeInfo* ItemType = FindType(Module->ScriptModule, TEXT("ClassGenReloadFullItem"));
		asITypeInfo* ColorType = FindType(Module->ScriptModule, TEXT("ClassGenReloadFullColor"));
		ASSERT_THAT(IsNotNull(ActorType));
		ASSERT_THAT(IsNotNull(ItemType));
		ASSERT_THAT(IsNotNull(ColorType));
		UASClass* ActorClass = Cast<UASClass>(static_cast<UObject*>(ActorType->GetUserData()));
		UASStruct* ItemStruct = Cast<UASStruct>(static_cast<UObject*>(ItemType->GetUserData()));
		UEnum* ColorEnum = Cast<UEnum>(static_cast<UObject*>(ColorType->GetUserData()));
		ASSERT_THAT(IsNotNull(ActorClass, TEXT("UCLASS UserData")));
		ASSERT_THAT(IsNotNull(ItemStruct, TEXT("USTRUCT UserData")));
		ASSERT_THAT(IsNotNull(ColorEnum, TEXT("UENUM UserData")));
		ASSERT_THAT(IsTrue(ActorClass->ScriptTypePtr == ActorType, TEXT("UASClass.ScriptTypePtr")));
		ASSERT_THAT(IsTrue(ItemStruct->ScriptType == ItemType, TEXT("UASStruct.ScriptType")));
		ASSERT_THAT(IsNotNull(Module->Enums[0]->Enum, TEXT("EnumDesc.Enum")));
	}
};

#endif
