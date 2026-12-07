#include "frontend/Unreal/AngelscriptUnrealPreprocessor.h"
#include "frontend/Unreal/Helper_CommentFormat.h"

#include "ClassGenerator/AngelscriptClassGenerator.h"
#include "GameFramework/Actor.h"
#include "UObject/Interface.h"
#include "AngelscriptSettings.h"
#include "AngelscriptType.h"

#include "StartAngelscriptHeaders.h"
#include "as_scriptengine.h"
#include "as_generic.h"
#include "EndAngelscriptHeaders.h"

#include "Subsystems/Subsystem.h"
#include "Subsystems/EngineSubsystem.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "Subsystems/WorldSubsystem.h"
#include "Subsystems/GameInstanceSubsystem.h"
#if WITH_EDITOR
#include "EditorSubsystem.h"
#endif

namespace AngelscriptPreprocessor_Private
{
	FAngelscriptSourceProvenanceAnchor MakeAuthoredAnchor(
		const FAngelscriptPreprocessor::FFile& File,
		int32 SourceOffset,
		int32 SourceLength);

	inline void AddGeneratedCode(
		FAngelscriptPreprocessor::FFile& File,
		FString Code,
		const EAngelscriptGeneratedSourceKind Kind,
		FString GeneratorName,
		const FAngelscriptSourceProvenanceAnchor* const AuthoredAnchor = nullptr)
	{
		FAngelscriptPreprocessor::FGeneratedCode& Generated =
			File.GeneratedCode.Emplace_GetRef();
		Generated.Code = MoveTemp(Code);
		Generated.Kind = Kind;
		Generated.GeneratorName = MoveTemp(GeneratorName);
		if (AuthoredAnchor != nullptr && !AuthoredAnchor->Section.IsEmpty()
			&& AuthoredAnchor->SourceLength != 0)
		{
			Generated.bHasAuthoredAnchor = true;
			Generated.AuthoredAnchor = *AuthoredAnchor;
		}
	}
}

static FString GetReturnInit(const FString& ReturnType, bool bScriptFloatIsFloat64)
{
	// C++11 thread-safe magic static: initialized once and read-only thereafter.
	static const TMap<FString, FString> InitMap = {
		{ TEXT("bool"), TEXT(" = false") },
		{ TEXT("int"), TEXT(" = 0") },
		{ TEXT("int16"), TEXT(" = 0") },
		{ TEXT("int32"), TEXT(" = 0") },
		{ TEXT("int64"), TEXT(" = 0") },
		{ TEXT("int8"), TEXT(" = 0") },
		{ TEXT("uint"), TEXT(" = 0") },
		{ TEXT("uint16"), TEXT(" = 0") },
		{ TEXT("uint32"), TEXT(" = 0") },
		{ TEXT("uint64"), TEXT(" = 0") },
		{ TEXT("float32"), TEXT(" = 0.f") },
		{ TEXT("float64"), TEXT(" = 0.0") },
		{ TEXT("double"), TEXT(" = 0.0") },
	};

	if (ReturnType == TEXT("float"))
		return bScriptFloatIsFloat64 ? TEXT(" = 0.0") : TEXT(" = 0.f");

	const FString* ReturnInit = InitMap.Find(ReturnType);
	if (ReturnInit != nullptr)
		return *ReturnInit;
	return TEXT("");
}

struct FSpecifier
{
	FName Name;
	FString Value;
	TArray<FSpecifier> List;
};

static TArray<FSpecifier> ParseSpecifiers(const FString& Str, int32 Start = 0, int32 End = -1);
static FSpecifier ParseSpecifier(const FString& Str, int32 Start = 0, int32 End = -1)
{
	if (End == -1)
		End = Str.Len();

	FSpecifier Spec;

	int EqualsPos = -1;
	int BracketStart = -1;
	int BracketDepth = 0;
	bool bHasList = false;
	bool bInQuotes = false;

	for (int32 Pos = Start; Pos < End; ++Pos)
	{
		int16 Char = Str[Pos];
		switch (Char)
		{
			case '(':
				if(!bInQuotes)
				{
					if (BracketDepth == 0)
						BracketStart = Pos;
					BracketDepth += 1;
				}
			break;
			case ')':
				if (!bInQuotes && BracketDepth > 0)
				{
					BracketDepth -= 1;

					if (BracketDepth == 0)
					{
						bHasList = true;
						Spec.List = ParseSpecifiers(
							Str.Mid(BracketStart+1, Pos-BracketStart-1)
						);
						Pos = End;
						break;
					}
				}
			break;
			case '=':
				if (BracketDepth == 0 && !bInQuotes && EqualsPos == -1)
				{
					Spec.Name = *(Str.Mid(Start, Pos-Start).TrimStartAndEnd().TrimQuotes());

					EqualsPos = Pos;
				}
			break;
			case '"':
				bInQuotes = !bInQuotes;
			break;
			case ' ':
			case '\t':
			break;
			default:
				// We found non-whitespace after an equals that isn't a bracket, treat the whole thing
				// as one specifier and avoid parsing it as a list.
				if (EqualsPos != -1 && BracketDepth == 0)
				{
					Pos = End;
					break;
				}
			break;
		}
	}

	if (!bHasList)
	{
		if (EqualsPos != -1)
			Spec.Value = Str.Mid(EqualsPos+1, End-EqualsPos-1).TrimStartAndEnd().TrimQuotes();
		else
			Spec.Name = *(Str.Mid(Start, End-Start).TrimStartAndEnd().TrimQuotes());
	}

	return Spec;
}

TArray<FSpecifier> ParseSpecifiers(const FString& Str, int32 Start, int32 End)
{
	if (End == -1)
		End = Str.Len();

	int32 BracketDepth = 0;
	TArray<FSpecifier> Specs;

	bool bInQuotes = false;

	int32 TermPos = Start;
	for (int32 Pos = Start; Pos < End; ++Pos)
	{
		int16 Char = Str[Pos];
		switch (Char)
		{
			case '(':
				if(!bInQuotes)
					BracketDepth += 1;
			break;
			case ')':
				if (!bInQuotes)
					BracketDepth -= 1;
			break;
			case '"':
				bInQuotes = !bInQuotes;
			break;
			case ',':
				if (BracketDepth == 0 && !bInQuotes)
				{
					Specs.Add(ParseSpecifier(Str, TermPos, Pos));
					TermPos = Pos + 1;
				}
			break;
		}
	}

	if (TermPos < End)
		Specs.Add(ParseSpecifier(Str, TermPos, End));
	return Specs;
}

void FAngelscriptPreprocessor::DetectClasses(FFile& File)
{
	for (FChunk& Chunk : File.ChunkedCode)
	{
		if (Chunk.Type == EChunkType::Class)
			DetectClasses(File, Chunk);
		else if (Chunk.Type == EChunkType::Struct)
			DetectClasses(File, Chunk);
		else if (Chunk.Type == EChunkType::Enum)
			DetectEnum(File, Chunk);
	}
}

bool FAngelscriptPreprocessor::IsPreprocessingModule(const FString& ModuleName)
{
	for (auto& File : Files)
	{
		if (File.Module.IsValid() && File.Module->ModuleName == ModuleName)
			return true;
	}
	return false;
}

static FName PP_NAME_ToolTip("ToolTip");
void FAngelscriptPreprocessor::DetectClasses(FFile& File, FChunk& Chunk)
{
	static const FRegexPattern ClassPattern(TEXT("(class|struct)\\s+([A-Za-z0-9_]+)(\\s*:\\s*([A-Za-z0-9_]+\\s*::\\s*)*([A-Za-z0-9_]+))?"));

	FRegexMatcher MatchClass(ClassPattern, Chunk.Content);
	if (!ensureMsgf(MatchClass.FindNext(), TEXT("Class code chunk did not include a valid class declaration???")))
		return;

	FString ClassName = MatchClass.GetCaptureGroup(2);
	const int32 ClassNameStart = MatchClass.GetCaptureGroupBeginning(2);
	const int32 ClassNameEnd = MatchClass.GetCaptureGroupEnding(2);

	for (FMacro& Macro : Chunk.Macros)
	{
		if (Macro.Type == EMacroType::Class)
		{
			Macro.Name = ClassName;
			if (Macro.NameStartPos < 0)
			{
				Macro.NameStartPos = ClassNameStart;
				Macro.NameEndPos = ClassNameEnd;
			}
		}
	}

	// Add the class into the output module
	TSharedRef<FAngelscriptClassDesc> ClassDesc = MakeShared<FAngelscriptClassDesc>();
	ClassDesc->LineNumber = Chunk.FileLineNumber;
	ClassDesc->ClassName = ClassName;
	ClassDesc->Namespace = Chunk.Namespace;

#if WITH_EDITOR
	if (Chunk.Comment.Len() != 0)
		ClassDesc->Meta.Add(PP_NAME_ToolTip, FormatCommentForToolTip(Chunk.Comment));
#endif

	if (Chunk.Type == EChunkType::Struct)
		ClassDesc->bIsStruct = true;

	// Determine the direct superclass of this type
	ClassDesc->SuperClass = MatchClass.GetCaptureGroup(5);
	if (ClassDesc->SuperClass.Len() == 0)
	{
		if (!ClassDesc->bIsStruct)
		{
			// No superclass specified on a non-struct means this is a type of UObject
			ClassDesc->SuperClass = TEXT("UObject");
		}
	}

	// Parse implemented interfaces from the inheritance list (comma-separated after superclass)
	// Syntax: class MyClass : BaseClass, IMyInterface, IOtherInterface { ... }
	if (Chunk.Type == EChunkType::Class)
	{
		// Find the full inheritance clause: everything between ':' and '{'
		static const FRegexPattern InheritancePattern(TEXT("(class|struct)\\s+[A-Za-z0-9_]+\\s*:\\s*([^{]+)"));
		FRegexMatcher MatchInherit(InheritancePattern, Chunk.Content);
		if (MatchInherit.FindNext())
		{
			FString InheritanceClause = MatchInherit.GetCaptureGroup(2).TrimStartAndEnd();
			TArray<FString> InheritanceList;
			InheritanceClause.ParseIntoArray(InheritanceList, TEXT(","));

			// First entry is the superclass (already captured), remaining are interfaces
			for (int32 i = 1; i < InheritanceList.Num(); ++i)
			{
				FString InterfaceName = InheritanceList[i].TrimStartAndEnd();
				if (InterfaceName.Len() > 0)
				{
					ClassDesc->ImplementedInterfaces.Add(InterfaceName);
				}
			}
		}
	}

	Chunk.ClassDesc = ClassDesc;
}

void FAngelscriptPreprocessor::FinalizeDetectedClasses(FFile& File)
{
	for (FChunk& Chunk : File.ChunkedCode)
	{
		if ((Chunk.Type == EChunkType::Class || Chunk.Type == EChunkType::Struct) && Chunk.ClassDesc.IsValid())
		{
			FinalizeDetectedClass(File, Chunk);
		}
	}
}

void FAngelscriptPreprocessor::FinalizeDetectedClass(FFile& File, FChunk& Chunk)
{
	TSharedRef<FAngelscriptClassDesc> ClassDesc = Chunk.ClassDesc.ToSharedRef();
	const FString& ClassName = ClassDesc->ClassName;
	File.Module->Classes.Add(ClassDesc);

	// Make sure that a class with this name is valid to add
	TSharedPtr<FAngelscriptClassDesc> ExistingClass;
	TSharedPtr<FAngelscriptModuleDesc> ExistingModule;

	ExistingClass = LookupExistingClass(ClassName, &ExistingModule);

	if (ExistingClass.IsValid())
	{
		auto FailClosedDuplicateClass = [&](const FString& ExistingModuleName)
		{
			ChunkError(File, Chunk, FString::Printf(TEXT("Cannot declare class %s in module %s. A class with this name already exists in module %s."),
				*ClassName, *File.Module->ModuleName, *ExistingModuleName));
			RecordFileError(File);

			File.Module->Classes.RemoveAll(
				[&ClassDesc](const TSharedRef<FAngelscriptClassDesc>& OtherClassDesc)
				{
					return OtherClassDesc == ClassDesc;
				});
			Chunk.ClassDesc.Reset();
		};

		// If we're not preprocessing this module, and the class already exists, error.
		if (!IsPreprocessingModule(ExistingModule->ModuleName))
		{
			FailClosedDuplicateClass(ExistingModule->ModuleName);
			return;
		}
		else
		{
			// Check if another module we're preprocessing already contains this class
			for (auto& OtherFile : Files)
			{
				if (OtherFile.Module == File.Module)
					continue;

				if (OtherFile.Module->GetClass(ClassName).IsValid())
				{
					FailClosedDuplicateClass(OtherFile.Module->ModuleName);
					return;
				}
			}
		}
	}

	PreprocessingClasses.Add(ClassDesc->ClassName, ClassDesc);

	// Genarate the script chunk containing the static class global variable that will be set
	// to the correct class by AngelscriptClassGenerator later.
	if (Chunk.Type == EChunkType::Class)
	{
		FString ClassVar = FString::Printf(TEXT("__StaticType_%s"), *ClassDesc->ClassName);
		ClassDesc->StaticClassGlobalVariableName = ClassVar;
		const FAngelscriptSourceProvenanceAnchor ClassAnchor =
			AngelscriptPreprocessor_Private::MakeAuthoredAnchor(
				File,
				Chunk.ChunkStartPos,
				Chunk.ChunkEndPos - Chunk.ChunkStartPos);
		const FString StaticClassGenerator =
			TEXT("StaticClassHelper:") + ClassDesc->ClassName;

		if (StaticClassDeprecation == EAngelscriptStaticClassMode::Disallowed)
		{
			if (ClassDesc->Namespace.IsSet())
			{
				AngelscriptPreprocessor_Private::AddGeneratedCode(
					File,
					FString::Printf(TEXT("namespace %s { const TSubclassOf<UObject> %s; }"),
						*ClassDesc->Namespace.GetValue(), *ClassVar),
					EAngelscriptGeneratedSourceKind::StaticClassHelper,
					StaticClassGenerator,
					&ClassAnchor);
			}
			else
			{
				AngelscriptPreprocessor_Private::AddGeneratedCode(
					File,
					FString::Printf(TEXT("const TSubclassOf<UObject> %s;"), *ClassVar),
					EAngelscriptGeneratedSourceKind::StaticClassHelper,
					StaticClassGenerator,
					&ClassAnchor);
			}
		}
		else
		{
			FString FunctionSpecifiers;
			if (StaticClassDeprecation == EAngelscriptStaticClassMode::Deprecated)
				FunctionSpecifiers += TEXT(" deprecated");

			if (ClassDesc->Namespace.IsSet())
			{
				AngelscriptPreprocessor_Private::AddGeneratedCode(
					File,
					FString::Printf(TEXT("namespace %s { const TSubclassOf<UObject> %s; namespace %s { UClass StaticClass() __generated%s { return %s.Get(); } } }"),
						*ClassDesc->Namespace.GetValue(), *ClassVar, *ClassDesc->ClassName, *FunctionSpecifiers, *ClassVar),
					EAngelscriptGeneratedSourceKind::StaticClassHelper,
					StaticClassGenerator,
					&ClassAnchor);
			}
			else
			{
				AngelscriptPreprocessor_Private::AddGeneratedCode(
					File,
					FString::Printf(TEXT("const TSubclassOf<UObject> %s; namespace %s { UClass StaticClass() __generated%s { return %s.Get(); } }"),
						*ClassVar, *ClassDesc->ClassName, *FunctionSpecifiers, *ClassVar),
					EAngelscriptGeneratedSourceKind::StaticClassHelper,
					StaticClassGenerator,
					&ClassAnchor);
			}
		}
	}
}

TSharedPtr<FAngelscriptClassDesc> FAngelscriptPreprocessor::GetOrCreateStaticsClass(FFile& File)
{
	if (File.StaticsClass.IsValid())
		return File.StaticsClass;

	FString ClassName = TEXT("Module_");
	ClassName += MakeIdentifier(File.Module->ModuleName);
	ClassName += TEXT("Statics");

	TSharedRef<FAngelscriptClassDesc> ClassDesc = MakeShared<FAngelscriptClassDesc>();
	ClassDesc->ClassName = ClassName;
	ClassDesc->SuperClass = TEXT("UObject");
	ClassDesc->bIsStaticsClass = true;
	ClassDesc->bSuperIsCodeClass = true;
	ClassDesc->CodeSuperClass = UObject::StaticClass();
	ClassDesc->Meta.Add(TEXT("DisplayName"), FPaths::GetBaseFilename(File.RelativeFilename));

	File.Module->Classes.Add(ClassDesc);
	if (!bDeferDiagnosticsAndStaticNames)
	{
		PreprocessingClasses.Add(ClassDesc->ClassName, ClassDesc);
	}

	File.StaticsClass = ClassDesc;
	return ClassDesc;
}

void FAngelscriptPreprocessor::AnalyzeClasses(FFile& File)
{
	const bool bHadErrorBeforeFile = bHasError;
	for (FChunk& Chunk : File.ChunkedCode)
	{
		if (Chunk.Type == EChunkType::Class)
			AnalyzeClasses(File, Chunk);
		else if (Chunk.Type == EChunkType::Struct)
			AnalyzeStructs(File, Chunk);
	}

	// Fail closed for reflected class/interface declarations in files that emitted
	// analysis errors, so later stages cannot consume stale descriptors.
	if (!bHadErrorBeforeFile && bHasError)
	{
		for (FChunk& Chunk : File.ChunkedCode)
		{
			if (Chunk.ClassDesc.IsValid())
			{
				PreprocessingClasses.Remove(Chunk.ClassDesc->ClassName);
				Chunk.ClassDesc.Reset();
			}
		}

		File.Module->Classes.Empty();
	}
}

void FAngelscriptPreprocessor::AnalyzeClasses(FFile& File, FChunk& Chunk)
{
	auto ClassDesc = Chunk.ClassDesc;
	if (!ClassDesc.IsValid())
		return;

	// Determine our first code class parent
	ResolveSuperClass(ClassDesc);
	if (ClassDesc->CodeSuperClass == nullptr)
	{
		File.Module->Classes.RemoveAll(
			[&ClassDesc](const TSharedRef<FAngelscriptClassDesc>& OtherClassDesc)
			{
				return OtherClassDesc == ClassDesc;
			});
		PreprocessingClasses.Remove(ClassDesc->ClassName);
		Chunk.ClassDesc.Reset();
		return;
	}

	// The frontend needs the native base to preserve reference semantics and layout.
	// A class with no authored base uses the UObject parent already resolved above.
	if (ClassDesc->bSuperIsCodeClass)
	{
		static const FRegexPattern ClassPattern(TEXT("(class|struct)\\s+([A-Za-z0-9_]+)(\\s*:[^{]+)?"));
		FRegexMatcher MatchClass(ClassPattern, Chunk.Content);
		if (!ensureMsgf(MatchClass.FindNext(), TEXT("Class code chunk did not include a valid class declaration???")))
			return;
		if (MatchClass.GetCaptureGroupBeginning(3) == -1)
		{
			const int32 BodyBegin = Chunk.Content.Find(TEXT("{"), ESearchCase::CaseSensitive, ESearchDir::FromStart, MatchClass.GetCaptureGroupEnding(2));
			if (!ensureMsgf(BodyBegin != INDEX_NONE, TEXT("Class code chunk did not include a body???"))) return;
			ReplaceInChunk(Chunk, BodyBegin, BodyBegin, FString::Printf(TEXT(" : %s "), *ClassDesc->SuperClass));
		}
	}
	if (ClassDesc->ImplementedInterfaces.Num() > 0)
	{
		// For AS classes with a script superclass, strip only the interface parts (after the first comma)
		// Keep ": SuperClassName" but remove ", IInterface1, IInterface2"
		static const FRegexPattern InheritPattern(TEXT("(class|struct)\\s+[A-Za-z0-9_]+\\s*:\\s*[A-Za-z0-9_]+(\\s*,.+?)(?=\\s*\\{)"));

		FRegexMatcher MatchInherit(InheritPattern, Chunk.Content);
		if (MatchInherit.FindNext())
		{
			int32 InterfaceListBegin = MatchInherit.GetCaptureGroupBeginning(2);
			int32 InterfaceListEnd = MatchInherit.GetCaptureGroupEnding(2);

			if (InterfaceListBegin != -1)
			{
				for (int32 Pos = InterfaceListBegin; Pos < InterfaceListEnd; ++Pos)
					Chunk.Content[Pos] = ' ';
			}
		}
	}

	// Add some auto-generated static functions for the class type
	if (Chunk.Type == EChunkType::Class && ClassDesc->CodeSuperClass != nullptr)
	{
		FString ClassNamespace;
		if (ClassDesc->Namespace.IsSet())
			ClassNamespace = ClassDesc->Namespace.GetValue() + TEXT("::");

		FString GeneratedStatics;
		GeneratedStatics += FString::Printf(TEXT("namespace %s%s {"), *ClassNamespace, *ClassDesc->ClassName);

		bool bHasStatics = false;
		if (ClassDesc->CodeSuperClass->IsChildOf(AActor::StaticClass()))
		{
			GeneratedStatics += FString::Printf(
				TEXT("\n %s Spawn(const FVector& Location = FVector::ZeroVector,")
				TEXT(" const FRotator& Rotation = FRotator::ZeroRotator,")
				TEXT(" const FName& Name = NAME_None, bool bDeferredSpawn = false, ULevel Level = nullptr) __generated {")
				TEXT("return Cast<%s>(SpawnActor(%s.Get(), Location, Rotation, Name, bDeferredSpawn, Level));")
				TEXT("}"),
				*ClassDesc->ClassName,
				*ClassDesc->ClassName,
				*ClassDesc->StaticClassGlobalVariableName
			);
			GeneratedStatics += FString::Printf(
				TEXT("\n %s Spawn(const FTransform& SpawnTransform,")
				TEXT(" const FActorSpawnParameters& SpawnParameters) __generated {")
				TEXT("return Cast<%s>(SpawnActor(%s.Get(), SpawnTransform, SpawnParameters));")
				TEXT("}"),
				*ClassDesc->ClassName,
				*ClassDesc->ClassName,
				*ClassDesc->StaticClassGlobalVariableName
			);

			bHasStatics = true;
		}
		else if (ClassDesc->CodeSuperClass->IsChildOf(UActorComponent::StaticClass()))
		{
			GeneratedStatics += FString::Printf(
				TEXT("\n %s Get(const AActor Actor, FName WithName = NAME_None) __generated {")
				TEXT("%s Value; __Actor_GetComponentByClass(Actor, %s, Value, WithName); return Value;")
				TEXT("}"),
				*ClassDesc->ClassName,
				*ClassDesc->ClassName,
				*ClassDesc->StaticClassGlobalVariableName
			);

			GeneratedStatics += FString::Printf(
				TEXT("\n %s GetOrCreate(AActor Actor, FName WithName = NAME_None) __generated {")
				TEXT("%s Value; __Actor_GetOrCreateComponentByClass(Actor, %s, Value, WithName); return Value;")
				TEXT("}"),
				*ClassDesc->ClassName,
				*ClassDesc->ClassName,
				*ClassDesc->StaticClassGlobalVariableName
			);

			GeneratedStatics += FString::Printf(
				TEXT("\n %s Create(AActor Actor, FName WithName = NAME_None) __generated {")
				TEXT("%s Value; __Actor_CreateComponentByClass(Actor, %s, Value, WithName); return Value;")
				TEXT("}"),
				*ClassDesc->ClassName,
				*ClassDesc->ClassName,
				*ClassDesc->StaticClassGlobalVariableName
			);

			bHasStatics = true;
		}
		else if (ClassDesc->CodeSuperClass->IsChildOf(USubsystem::StaticClass()))
		{
			if (ClassDesc->CodeSuperClass->IsChildOf(UEngineSubsystem::StaticClass()))
			{
				bHasStatics = true;

				GeneratedStatics += FString::Printf(
					TEXT("\n %s Get() __generated {")
					TEXT("return Cast<%s>(USubsystemLibrary::GetEngineSubsystem(%s.Get()));")
					TEXT("}"),
					*ClassDesc->ClassName,
					*ClassDesc->ClassName,
					*ClassDesc->StaticClassGlobalVariableName
				);
			}
	#if WITH_EDITOR
			else if (ClassDesc->CodeSuperClass->IsChildOf(UEditorSubsystem::StaticClass()))
			{
				bHasStatics = true;

				GeneratedStatics += FString::Printf(
					TEXT("\n %s Get() __generated {")
					TEXT("return Cast<%s>(UEditorSubsystemLibrary::GetEditorSubsystem(%s.Get()));")
					TEXT("}"),
					*ClassDesc->ClassName,
					*ClassDesc->ClassName,
					*ClassDesc->StaticClassGlobalVariableName
				);
			}
	#endif
			else if (ClassDesc->CodeSuperClass->IsChildOf(UGameInstanceSubsystem::StaticClass()))
			{
				bHasStatics = true;

				GeneratedStatics += FString::Printf(
					TEXT("\n %s Get() __generated {")
					TEXT("return Cast<%s>(USubsystemLibrary::GetGameInstanceSubsystem(%s.Get()));")
					TEXT("}"),
					*ClassDesc->ClassName,
					*ClassDesc->ClassName,
					*ClassDesc->StaticClassGlobalVariableName
				);
			}
			else if (ClassDesc->CodeSuperClass->IsChildOf(UWorldSubsystem::StaticClass()))
			{
				bHasStatics = true;

				GeneratedStatics += FString::Printf(
					TEXT("\n %s Get() __generated {")
					TEXT("return Cast<%s>(USubsystemLibrary::GetWorldSubsystem(%s.Get()));")
					TEXT("}"),
					*ClassDesc->ClassName,
					*ClassDesc->ClassName,
					*ClassDesc->StaticClassGlobalVariableName
				);
			}
			else if (ClassDesc->CodeSuperClass->IsChildOf(ULocalPlayerSubsystem::StaticClass()))
			{
				bHasStatics = true;

				GeneratedStatics += FString::Printf(
					TEXT("\n %s Get(ULocalPlayer LocalPlayer) __generated {")
					TEXT("return Cast<%s>(USubsystemLibrary::GetLocalPlayerSubsystemFromLocalPlayer(LocalPlayer, %s.Get()));")
					TEXT("}"),
					*ClassDesc->ClassName,
					*ClassDesc->ClassName,
					*ClassDesc->StaticClassGlobalVariableName
				);

				GeneratedStatics += FString::Printf(
					TEXT("\n %s Get(APlayerController PlayerController) __generated {")
					TEXT("return Cast<%s>(USubsystemLibrary::GetLocalPlayerSubsystemFromPlayerController(PlayerController, %s.Get()));")
					TEXT("}"),
					*ClassDesc->ClassName,
					*ClassDesc->ClassName,
					*ClassDesc->StaticClassGlobalVariableName
				);
			}
		}

		if (FAngelscriptEngine* CurrentEngine = FAngelscriptEngine::TryGetCurrentEngine())
		{
			FAngelscriptClassAnalyzeDelegate& ClassAnalyzeDelegate = CurrentEngine->GetClassAnalyze();
			if (ClassAnalyzeDelegate.IsBound())
				ClassAnalyzeDelegate.Execute(GeneratedStatics, ClassDesc, bHasStatics);
		}

		GeneratedStatics += TEXT("}");

		if (bHasStatics)
		{
			const bool bSubsystemAccessor =
				ClassDesc->CodeSuperClass->IsChildOf(USubsystem::StaticClass());
			const FAngelscriptSourceProvenanceAnchor ClassAnchor =
				AngelscriptPreprocessor_Private::MakeAuthoredAnchor(
					File,
					Chunk.ChunkStartPos,
					Chunk.ChunkEndPos - Chunk.ChunkStartPos);
			AngelscriptPreprocessor_Private::AddGeneratedCode(
				File,
				MoveTemp(GeneratedStatics),
				bSubsystemAccessor
					? EAngelscriptGeneratedSourceKind::SubsystemAccessor
					: EAngelscriptGeneratedSourceKind::ClassHelper,
				(bSubsystemAccessor
					? TEXT("SubsystemAccessor:")
					: TEXT("ClassHelper:")) + ClassDesc->ClassName,
				&ClassAnchor);
		}
	}
}

void FAngelscriptPreprocessor::AnalyzeStructs(FFile& File, FChunk& Chunk)
{
	auto ClassDesc = Chunk.ClassDesc;
	if (!ClassDesc.IsValid())
		return;

	// Structs cannot inherit from anything
	if (ClassDesc->SuperClass.Len() != 0)
	{
		ChunkError(File, Chunk, FString::Printf(TEXT("Error parsing script struct %s. Structs may not inherit from anything."), *ClassDesc->ClassName));
		bHasError = true;
	}
}

namespace AngelscriptAccessorPolicy_Private
{
    FName FindRemovedRequest(TConstArrayView<FSpecifier> Specifiers)
    {
        static const FName Getter(TEXT("BlueprintGetter"));
        static const FName Setter(TEXT("BlueprintSetter"));
        for (const FSpecifier& Specifier : Specifiers)
        {
            if (Specifier.Name == Getter || Specifier.Name == Setter) return Specifier.Name;
            const FName Nested = FindRemovedRequest(Specifier.List);
            if (!Nested.IsNone()) return Nested;
        }
        return NAME_None;
    }
}

void FAngelscriptPreprocessor::ProcessMacros(FFile& File)
{
	for (FChunk& Chunk : File.ChunkedCode)
	{
		if (Chunk.Type != EChunkType::Global && !Chunk.ClassDesc.IsValid())
			continue;

		for (FMacro& Macro : Chunk.Macros)
		{
            const FName RemovedAccessor = AngelscriptAccessorPolicy_Private::FindRemovedRequest(ParseSpecifiers(Macro.Arguments));
            if (!RemovedAccessor.IsNone())
            {
                MacroError(File, Macro, FString::Printf(TEXT("AS-authored %s is unsupported (blueprint-accessor-metadata-removed). Use an ordinary UPROPERTY and explicit UFUNCTION methods."), *RemovedAccessor.ToString()));
                RecordFileError(File);
                continue;
            }
			if (Macro.Type == EMacroType::Function)
				ProcessFunctionMacro(File, Chunk, Macro);
			else if (Macro.Type == EMacroType::Property)
				ProcessPropertyMacro(File, Chunk, Macro);
			else if (Macro.Type == EMacroType::Class)
				ProcessClassMacro(File, Chunk, Macro);
		}
	}
}

void FAngelscriptPreprocessor::ProcessDefaults(FFile& File, FChunk& Chunk)
{
	if (Chunk.Defaults.Num() == 0)
		return;
	if (!Chunk.ClassDesc.IsValid())
		return;

	ProcessReplacements(File, Chunk);

	FString GeneratedDefaults;
	
	int32 PlacementStart = -1;
	int32 PlacementEnd = -1;

	for (FDefaultsCode& Code : Chunk.Defaults)
	{
		int32 EndPos = Code.StartPos;
		while (EndPos < Chunk.Content.Len() && Chunk.Content[EndPos] != '\n')
			++EndPos;

		FString DefaultsLine = Chunk.Content.Mid(Code.StartPos + 8, EndPos - Code.StartPos - 8).TrimStartAndEnd();
		StripCommentsFromLine(DefaultsLine);
		GeneratedDefaults += DefaultsLine;
		if (!DefaultsLine.IsEmpty() && !DefaultsLine.EndsWith(TEXT(";")))
		{
			GeneratedDefaults += TEXT(";");
		}
		ReplaceWithBlank(Chunk, Code.StartPos, EndPos);
	}

	Chunk.ClassDesc->DefaultsCode = GeneratedDefaults;

	// The new Builder path does not synthesize __InitDefaults from DefaultsCode.
	// Emit it in the class body so ClassGen ExecuteDefaultsFunctions can run.
	if (!GeneratedDefaults.IsEmpty())
	{
		const int32 CloseBrace = Chunk.Content.Find(
			TEXT("}"),
			ESearchCase::CaseSensitive,
			ESearchDir::FromEnd);
		if (CloseBrace != INDEX_NONE)
		{
			Chunk.Content.InsertAt(
				CloseBrace,
				FString::Printf(
					TEXT("\nvoid __InitDefaults() { %s }\n"),
					*GeneratedDefaults));
		}
	}
}


void FAngelscriptPreprocessor::ReplaceWithBlank(FChunk& Chunk, int32 StartPos, int32 EndPos)
{
	if (!Chunk.Content.IsValidIndex(StartPos) || !Chunk.Content.IsValidIndex(EndPos-1))
		return;
	for (int32 Pos = StartPos; Pos < EndPos; ++Pos)
	{
		if (!IsWhitespace(Chunk.Content[Pos]))
			Chunk.Content[Pos] = ' ';
	}
}

void FAngelscriptPreprocessor::ReplaceInChunk(FChunk& Chunk, int32 StartPos, int32 EndPos, const FString& Replacement)
{
	Chunk.Replacements.Add({StartPos, EndPos, Replacement});
}

static FName PP_NAME_BlueprintCallable("BlueprintCallable");
static FName PP_NAME_NotBlueprintCallable("NotBlueprintCallable");
static FName PP_NAME_BlueprintPure("BlueprintPure");
static FName PP_NAME_BlueprintEvent("BlueprintEvent");
static FName PP_NAME_NetMulticast("NetMulticast");
static FName PP_NAME_WithValidation("WithValidation");
static FName PP_NAME_NetClient("Client");
static FName PP_NAME_NetServer("Server");
static FName PP_NAME_Reliable("Reliable");
static FName PP_NAME_Unreliable("Unreliable");
static FName PP_NAME_BlueprintOverride("BlueprintOverride");
static FName PP_NAME_Meta("Meta");
static FName PP_NAME_DisplayName("DisplayName");
static FName PP_NAME_Keywords("Keywords");
static FName PP_NAME_Category("Category");
static FName PP_NAME_CallInEditor("CallInEditor");
static FName PP_NAME_ForcedAssets("ForcedAssets");
static FName PP_NAME_BlueprintAuthorityOnly("BlueprintAuthorityOnly");
static FName PP_NAME_Exec("Exec");
static FName PP_NAME_BlueprintProtected("BlueprintProtected");
static FName PP_NAME_EditorOnly("EditorOnly");
static FName PP_NAME_AngelscriptTest("AngelscriptTest");

void FAngelscriptPreprocessor::ProcessFunctionMacro(FFile& File, FChunk& Chunk, FMacro& Macro)
{
	// Create the function descriptor
	auto FunctionDesc = MakeShared<FAngelscriptFunctionDesc>();
	FunctionDesc->LineNumber = Macro.FileLineNumber;
	if (Macro.MacroEndPos >= 0)
	{
		int32 AbsoluteDeclarationPos = Chunk.ChunkStartPos + Macro.MacroEndPos;
		int32 DeclarationLineNumber = Macro.FileLineNumber;
		while (AbsoluteDeclarationPos < File.RawCode.Len())
		{
			const TCHAR Char = File.RawCode[AbsoluteDeclarationPos];
			if (Char == '\n')
			{
				++DeclarationLineNumber;
			}
			else if (Char != ' ' && Char != '\t' && Char != '\r')
			{
				break;
			}

			++AbsoluteDeclarationPos;
		}
		FunctionDesc->LineNumber = DeclarationLineNumber;
	}

	TSharedPtr<FAngelscriptClassDesc> ClassDesc;
	if (Chunk.Type == EChunkType::Global)
	{
		// Global functions should go in a specially generated static class
		FunctionDesc->bIsStatic = true;
		ClassDesc = GetOrCreateStaticsClass(File);
	}
	else
	{
		ClassDesc = Chunk.ClassDesc;
	}

	ClassDesc->Methods.Add(FunctionDesc);

	// Structs cannot have functions
	if (ClassDesc->bIsStruct)
	{
		MacroError(File, Macro, FString::Printf(TEXT("Error parsing script struct %s. Structs may not have any UFUNCTION()s."), *ClassDesc->ClassName));
		RecordFileError(File);
	}

	FunctionDesc->bBlueprintCallable = bDefaultFunctionBlueprintCallable;
	FunctionDesc->FunctionName = Macro.Name;
	FunctionDesc->ScriptFunctionName = Macro.Name;

	if (Macro.bEditorOnly)
		FunctionDesc->Meta.Add(PP_NAME_EditorOnly, TEXT(""));

#if WITH_EDITOR
	if(Macro.Comment.Len() != 0)
		FunctionDesc->Meta.Add(PP_NAME_ToolTip, FormatCommentForToolTip(Macro.Comment));
#endif

	bool bHadNotCallable = false;
	bool bHadCallable = false;

	TArray<FSpecifier> Specs = ParseSpecifiers(Macro.Arguments);
	for (auto& Spec : Specs)
	{
		if (Spec.Name == PP_NAME_BlueprintCallable)
		{
			FunctionDesc->bBlueprintCallable = true;
			bHadCallable = true;
		}
		else if (Spec.Name == PP_NAME_NotBlueprintCallable)
		{
			FunctionDesc->bBlueprintCallable = false;
			bHadNotCallable = true;
		}
		else if (Spec.Name == PP_NAME_BlueprintPure)
		{
			FunctionDesc->bBlueprintCallable = true;
			FunctionDesc->bBlueprintPure = true;
		}
		else if (Spec.Name == PP_NAME_BlueprintEvent)
		{
			if (FunctionDesc->bIsStatic)
			{
				MacroError(File, Macro, FString::Printf(TEXT("Global UFUNCTION() %s may not be marked BlueprintEvent."), *FunctionDesc->FunctionName));
				RecordFileError(File);
				continue;
			}

			if (FunctionDesc->bBlueprintOverride)
			{
				MacroError(File, Macro, FString::Printf(TEXT("UFUNCTION() %s cannot be both BlueprintEvent and BlueprintOverride."), *FunctionDesc->FunctionName));
				RecordFileError(File);
				continue;
			}

			bool bAlreadyHasWrapper = FunctionDesc->bBlueprintEvent;

			if (!bHadCallable)
				FunctionDesc->bBlueprintCallable = false;
			FunctionDesc->bBlueprintEvent = true;
			FunctionDesc->bCanOverrideEvent = true;

			if (!bAlreadyHasWrapper)
			{
				// Generate the blueprint event caller wrapper function
				GenerateBlueprintEventWrapper(File, Chunk, Macro, FunctionDesc);

				// Suffix the script function name so it doesn't collide
				FunctionDesc->ScriptFunctionName += TEXT("_Implementation");
			}
		}
		else if (Spec.Name == PP_NAME_NetMulticast || Spec.Name == PP_NAME_NetServer || Spec.Name == PP_NAME_NetClient)
		{

			if (FunctionDesc->bBlueprintOverride)
			{
				MacroError(File, Macro, FString::Printf(TEXT("UFUNCTION() %s cannot both be BlueprintOverride and have network specifiers"), *FunctionDesc->FunctionName));
				RecordFileError(File);
				continue;
			}

			if (FunctionDesc->bIsStatic)
			{
				MacroError(File, Macro, TEXT("Static UFUNCTION()s cannot use network specifiers"));
				RecordFileError(File);
				continue;
			}

			bool bAlreadyHasWrapper = FunctionDesc->bBlueprintEvent;

			if (!bHadNotCallable)
				FunctionDesc->bBlueprintCallable = true;

			FunctionDesc->bBlueprintEvent = true;
			FunctionDesc->bNetMulticast = Spec.Name == PP_NAME_NetMulticast;
			FunctionDesc->bNetClient = Spec.Name == PP_NAME_NetClient;
			FunctionDesc->bNetServer = Spec.Name == PP_NAME_NetServer;

#if AS_ENFORCE_SERVER_RPC_VALIDATION
			if (FunctionDesc->bNetServer)
			{
				// Ensure the function also has the WithValidation property
				if (!Specs.FindByPredicate([](FSpecifier& CurSpec) -> bool { return CurSpec.Name == PP_NAME_WithValidation; }))
				{
					MacroError(File, Macro, FString::Printf(TEXT("UFUNCTION() %s is marked as Server but does not have the WithValidation property specified!"), *FunctionDesc->FunctionName));
					RecordFileError(File);
					continue;
				}
			}
#endif

			if (!bAlreadyHasWrapper)
			{
				// Set it as not blueprint overridable unless we also have BlueprintEvent
				FunctionDesc->bCanOverrideEvent = false;

				// Generate the blueprint event caller wrapper function
				GenerateBlueprintEventWrapper(File, Chunk, Macro, FunctionDesc);

				// Suffix the script function name so it doesn't collide
				FunctionDesc->ScriptFunctionName += TEXT("_Implementation");
			}
		}
		else if (Spec.Name == PP_NAME_WithValidation)
		{
			// Make sure the function also has the Server or Client property
			if (Specs.FindByPredicate([](FSpecifier& CurSpec) -> bool { return CurSpec.Name == PP_NAME_NetServer || CurSpec.Name == PP_NAME_NetClient; }))
			{
				FunctionDesc->bNetValidate = true;
			}
			else
			{
				MacroError(File, Macro, FString::Printf(TEXT("UFUNCTION() %s has the WithValidation property without the Server or Client property!"), *FunctionDesc->FunctionName));
				RecordFileError(File);
				continue;
			}
		}
		else if (Spec.Name == PP_NAME_BlueprintAuthorityOnly)
		{
			FunctionDesc->bBlueprintAuthorityOnly = true;
		}
		else if (Spec.Name == PP_NAME_Exec)
		{
			FunctionDesc->bExec = true;
		}
		else if (Spec.Name == PP_NAME_Unreliable)
		{
			FunctionDesc->bUnreliable = true;
		}
		else if (Spec.Name == PP_NAME_Reliable)
		{
			FunctionDesc->bUnreliable = false;
		}
		else if (Spec.Name == PP_NAME_BlueprintOverride)
		{
			if (FunctionDesc->bIsStatic)
			{
				MacroError(File, Macro, FString::Printf(TEXT("Global UFUNCTION() %s may not be BlueprintOverride."), *FunctionDesc->FunctionName));
				RecordFileError(File);
				continue;
			}

			if (FunctionDesc->bBlueprintEvent)
			{
				MacroError(File, Macro, FString::Printf(TEXT("UFUNCTION() %s cannot be both BlueprintEvent and BlueprintOverride."), *FunctionDesc->FunctionName));
				RecordFileError(File);
				continue;
			}

			if (!bHadCallable)
				FunctionDesc->bBlueprintCallable = false;

			FunctionDesc->bBlueprintEvent = true;
			FunctionDesc->bBlueprintOverride = true;

			// Don't need a wrapper here, wrapper will already be
			// inherited from the parent class, whether it is AS or Code.

			// Suffix the script function name so it doesn't collide
			FunctionDesc->ScriptFunctionName += TEXT("_Implementation");
		}
		else if (Spec.Name == PP_NAME_CallInEditor)
		{
			FunctionDesc->Meta.Add(Spec.Name, TEXT("true"));
		}
		else if (
			   Spec.Name == PP_NAME_Category
			|| Spec.Name == PP_NAME_Keywords
			|| Spec.Name == PP_NAME_ToolTip
			|| Spec.Name == PP_NAME_DisplayName
			|| Spec.Name == PP_NAME_BlueprintProtected
		){
			FunctionDesc->Meta.Add(Spec.Name, Spec.Value);
		}
		else if (Spec.Name == PP_NAME_Meta)
		{
			for (auto& Elem : Spec.List)
			{
				if (!Elem.Name.IsNone())
					FunctionDesc->Meta.Add(Elem.Name, Elem.Value);
			}
		}
		else if (Spec.Name == PP_NAME_ForcedAssets)
		{
			FString AssetsMeta;
			for (auto& Elem : Spec.List)
			{
				if (AssetsMeta.Len() != 0)
					AssetsMeta += TEXT(";");
				AssetsMeta += FString::Printf(TEXT("%s=%s"), *Elem.Name.ToString(), *Elem.Value);
			}

			FunctionDesc->Meta.Add(PP_NAME_ForcedAssets, AssetsMeta);
		}
		else
		{
			MacroError(File, Macro, FString::Printf(TEXT("Unknown function specifier %s on method %s::%s."),
				*Spec.Name.ToString(), *ClassDesc->ClassName, *FunctionDesc->ScriptFunctionName));
			RecordFileError(File);
		}
	}

	// Reflected script-test methods remain UFunctions for source navigation
	// and ProcessEvent dispatch, but must never be exposed as ordinary
	// Blueprint-callable API even when that is the project-wide default.
	if (FunctionDesc->Meta.Contains(PP_NAME_AngelscriptTest))
	{
		FunctionDesc->bBlueprintCallable = false;
		FunctionDesc->bBlueprintPure = false;
	}

	// Replace the script function name if we need to
	if (FunctionDesc->ScriptFunctionName != Macro.Name)
		ReplaceInChunk(Chunk, Macro.NameStartPos, Macro.NameEndPos, FunctionDesc->ScriptFunctionName);

	// Blank out the actual macro from the code angelscript reads
	ReplaceWithBlank(Chunk, Macro.MacroStartPos, Macro.MacroEndPos);
}


FString FAngelscriptPreprocessor::ExtractArgumentList(FChunk& Chunk, FMacro& Macro, TArray<FString>& OutArgNames, TArray<FString>& OutArgTypes, bool& OutConst, bool& OutProperty)
{
	int32 Pos = Macro.NameEndPos;
	int32 Len = Chunk.Content.Len();
	int32 BracketDepth = 0;
	int32 AngleDepth = 0;

	int32 ArgStart = -1;
	int32 ArgEnd = -1;
	bool bRecordedArg = false;

	int32 EndOfPreviousArg = 0;

	OutConst = false;

	auto RecordArg = [&]()
	{
		// Read backwards from end to get name, we are currently on the ; or ( that ends the variable/function name
		int32 EndOfWord = Pos-1;
		while (EndOfWord > 0 && IsWhitespace(Chunk.Content[EndOfWord]))
			EndOfWord -= 1;
		int32 StartOfWord = EndOfWord;
		while (StartOfWord > 0 && !IsWhitespace(Chunk.Content[StartOfWord]))
			StartOfWord -= 1;

		bool bMadeArg = false;
		if (EndOfWord > StartOfWord)
		{
			FString Arg = Chunk.Content.Mid(StartOfWord + 1, EndOfWord - StartOfWord).TrimStartAndEnd();
			if (Arg.Len() > 0 && Arg[Arg.Len() - 1] != ',')
			{
				bMadeArg = true;
				OutArgNames.Add(Arg);
			}
		}

		// Read backwards further to get the argument type
		if (bMadeArg && StartOfWord > 0)
		{
			EndOfWord = StartOfWord - 1;

			int AngleBrackets = 0;
			while (StartOfWord > EndOfPreviousArg)
			{
				StartOfWord -= 1;

				TCHAR Char = Chunk.Content[StartOfWord];
				if ((Char == ',' && AngleBrackets <= 0) || Char == '(')
					break;
				else if (Char == '>')
					AngleBrackets += 1;
				else if (Char == '<')
					AngleBrackets -= 1;
			}

			if (EndOfWord > StartOfWord)
			{
				FString ArgType = Chunk.Content.Mid(StartOfWord + 1, EndOfWord - StartOfWord).TrimStartAndEnd();
				OutArgTypes.Add(ArgType.TrimStartAndEnd());
			}
			else
			{
				OutArgTypes.Add(TEXT(""));
			}
		}

		EndOfPreviousArg = EndOfWord;
	};

	for (; Pos < Len; ++Pos)
	{
		int16 Char = Chunk.Content[Pos];
		switch (Char)
		{
		case '(':
			if (BracketDepth == 0)
			{
				ArgStart = Pos;
				EndOfPreviousArg = Pos;
			}
			BracketDepth += 1;
			AngleDepth = 0;
		break;
		case ',':
			if (BracketDepth == 1 && AngleDepth <= 0)
			{
				if (!bRecordedArg)
					RecordArg();
				bRecordedArg = false;
			}
		break;
		case '=':
			if (BracketDepth == 1)
			{
				if (!bRecordedArg)
					RecordArg();
				bRecordedArg = true;
			}
		break;
		case '<':
			if (BracketDepth == 1)
			{
				AngleDepth += 1;
			}
		break;
		case '>':
			if (BracketDepth == 1)
			{
				AngleDepth -= 1;
			}
		break;
		case ')':
			BracketDepth -= 1;
			if (BracketDepth == 0)
			{
				if(Pos > ArgStart + 1 && !bRecordedArg)
					RecordArg();
				ArgEnd = Pos;

				// Check if there is a 'const' token behind the brackets
				for (++Pos; Pos < Len; ++Pos)
				{
					int16 SuffixChar = Chunk.Content[Pos];
					if (SuffixChar == '\t' || SuffixChar == ' ')
						continue;

					if (SuffixChar == 'c')
					{
						if ((Len - Pos) >= 5
							&& FCString::Strncmp(&Chunk.Content[Pos], TEXT("const"), 5) == 0)
						{
							OutConst = true;
							Pos += 5 - 1;
						}
					}
					else if (SuffixChar == 'p')
					{
						if ((Len - Pos) >= 8 && FCString::Strncmp(&Chunk.Content[Pos], TEXT("property"), 8) == 0)
						{
							OutProperty = true;
							Pos += 8 - 1;
						}
					}
					else
					{
						break;
					}

				}

				// Skip to the end
				Pos = Len;
			}
		break;
		}
	}

	check(ArgStart != -1);
	if (ArgEnd == -1)
		return TEXT("invalid");

	FString ArgList = Chunk.Content.Mid(ArgStart+1, ArgEnd - ArgStart - 1);
	for (TCHAR& Char : ArgList)
	{
		if (Char == '\n' || Char == '\r')
			Char = ' ';
	}
	return ArgList;
}

FString FAngelscriptPreprocessor::ExtractReturnType(FChunk& Chunk, FMacro& Macro, bool& OutIsConst, FString& OutAccessSpecifier)
{
	// Read backwards from name to get return type
	int32 EndOfWord = Macro.NameStartPos-1;
	while (EndOfWord >= 0 && IsWhitespace(Chunk.Content[EndOfWord]))
		EndOfWord -= 1;
	int32 StartOfWord = EndOfWord;
	int32 AngleBrackets = 0;
	while (StartOfWord >= 0)
	{
		TCHAR Char = Chunk.Content[StartOfWord];
		if (Char == '>')
		{
			AngleBrackets += 1;
		}
		else if (Char == '<')
		{
			AngleBrackets -= 1;
		}
		else if (IsWhitespace(Char) && AngleBrackets <= 0)
		{
			break;
		}

		StartOfWord -= 1;
	}

	// Check if there are any qualifiers in front
	int32 EndOfQualifier = StartOfWord - 1;
	while (true)
	{
		while (EndOfQualifier >= 0 && IsWhitespace(Chunk.Content[EndOfQualifier]))
			EndOfQualifier -= 1;

		int32 StartOfQualifier = EndOfQualifier;
		while (StartOfQualifier >= 0 && !IsWhitespace(Chunk.Content[StartOfQualifier]))
			StartOfQualifier -= 1;

		if (StartOfQualifier != EndOfQualifier)
		{
			FString Qualifier = Chunk.Content.Mid(StartOfQualifier+1, EndOfQualifier - StartOfQualifier);
			if (Qualifier == TEXTVIEW("const"))
			{
				OutIsConst = true;
				EndOfQualifier = StartOfQualifier;
				continue;
			}
			else if (Qualifier == TEXTVIEW("private") || Qualifier == TEXTVIEW("protected"))
			{
				OutAccessSpecifier = Qualifier;
				break;
			}
			else
			{
				break;
			}
		}
		else
		{
			break;
		}
	}

	FString ReturnType = Chunk.Content.Mid(StartOfWord+1, EndOfWord - StartOfWord + 1);
	for (TCHAR& Char : ReturnType)
	{
		if (Char == '\n' || Char == '\r')
			Char = ' ';
	}

	ReturnType.TrimStartAndEndInline();
	return ReturnType;
}

void FAngelscriptPreprocessor::GenerateBlueprintEventWrapper(FFile& File, FChunk& Chunk, FMacro& Macro, TSharedPtr<FAngelscriptFunctionDesc> FunctionDesc)
{
    TArray<FString> ArgumentNames;
    TArray<FString> ArgumentTypes;
    bool bConstMethod = false;
    bool bPropertyMethod = false;
    const FString Arguments = ExtractArgumentList(Chunk, Macro, ArgumentNames, ArgumentTypes, bConstMethod, bPropertyMethod);
    FString AccessSpecifier;
    bool bReturnIsConst = false;
    const FString ReturnType = ExtractReturnType(Chunk, Macro, bReturnIsConst, AccessSpecifier);
    FString ReturnTypeWithVisibility = bReturnIsConst ? TEXT("const ") + ReturnType : ReturnType;
    if (!AccessSpecifier.IsEmpty()) ReturnTypeWithVisibility = AccessSpecifier + TEXT(" ") + ReturnTypeWithVisibility;
    const bool bHaveReturn = ReturnType != TEXT("void");
    check(!FunctionDesc->bIsStatic);

    FString Code = FString::Printf(TEXT("%s %s(%s) %sfinal%s {"), *ReturnTypeWithVisibility,
        *FunctionDesc->FunctionName, *Arguments, bConstMethod ? TEXT("const ") : TEXT(""),
        bPropertyMethod ? TEXT(" property") : TEXT(""));
    if (bHaveReturn)
        Code += FString::Printf(TEXT(" %s __ReturnValue%s;"), *ReturnType, *GetReturnInit(ReturnType, bScriptFloatIsFloat64));
    TArray<FString> CallArguments = ArgumentNames;
    for (int32 Index = 0; Index < ArgumentTypes.Num(); ++Index)
    {
        FString Type = ArgumentTypes[Index].TrimStartAndEnd();
        const bool bExplicitConst = Type.RemoveFromStart(TEXT("const "));
        int32 Reference = INDEX_NONE;
        const bool bReference = Type.FindChar(TEXT('&'), Reference);
        // Writable references retain their original writeback target. Value and
        // const-reference inputs get private storage for the reflected call.
        if (bReference && !bExplicitConst) continue;
        if (bReference) Type.LeftInline(Reference);
        Type.TrimStartAndEndInline();
        CallArguments[Index] = FString::Printf(TEXT("__EventArgument%d"), Index);
        Code += FString::Printf(TEXT(" %s %s = %s;"), *Type, *CallArguments[Index], *ArgumentNames[Index]);
    }
    Code += FString::Printf(TEXT(" __AS_InvokeBlueprintEvent%s(this, %s"),
        bHaveReturn ? TEXT("Return") : TEXT(""), *GenerateStaticName(File, FunctionDesc->FunctionName));
    for (const FString& Argument : CallArguments) Code += TEXT(", ") + Argument;
    if (bHaveReturn) Code += TEXT(", __ReturnValue");
    Code += TEXT(");");
    if (bHaveReturn) Code += TEXT(" return __ReturnValue;");
    Code += TEXT("}");
    ReplaceInChunk(Chunk, Macro.MacroStartPos, Macro.MacroEndPos, Code);
}

FString FAngelscriptPreprocessor::MakeIdentifier(const FString& Str)
{
	FString Result;
	Result.Reserve(Str.Len());

	for (int16 Char : Str)
	{
		if (FAngelscriptEngine::IsValidIdentifierCharacter(Char))
		{
			Result += (TCHAR)Char;
		}
		else
		{
			Result += (TCHAR)'_';
		}
	}

	return Result;
}

FString FAngelscriptPreprocessor::GenerateStaticName(FFile& File, const FString& InName)
{
	FName Name = FName(*InName);
	if (bDeferDiagnosticsAndStaticNames)
	{
		const FString Placeholder = FString::Printf(TEXT("__AS_DEFERRED_STATIC_NAME_%d__"), File.DeferredStaticNames.Num());
		File.DeferredStaticNames.Add(FDeferredStaticName{ Placeholder, Name });
		return Placeholder;
	}
	const int32 Index = InternStaticName(Name);
	const FString EscapedCanonicalName =
		Name.ToString().ReplaceCharWithEscapedChar();
	return FString::Printf(
		TEXT("__STATIC_NAME(%d, \"%s\")"),
		Index,
		*EscapedCanonicalName);
}

FString FAngelscriptPreprocessor::GenerateFormatString(FFile& File, const FString& FormatStr)
{
	FString Result;
	Result.Reserve(FormatStr.Len() + 128);
	Result.Append(TEXT("(FString()"));

	int32 StartPosition = 0;
	int32 Parts = 0;
	int32 Length = FormatStr.Len();
	bool bInExpression = false;

	for (int32 CurPosition = 0; CurPosition < Length; ++CurPosition)
	{
		int16 Char = FormatStr[CurPosition];
		switch (Char)
		{
		case '{':
		{
			if (!bInExpression)
			{
				if (CurPosition > StartPosition)
				{
					Result.Append(TEXT(".Append(\""));
					Result.Append(FormatStr.Mid(StartPosition, CurPosition - StartPosition));
					Result.Append(TEXT("\")"));
					Parts += 1;
				}

				if (CurPosition + 1 < Length && FormatStr[CurPosition + 1] == '{')
				{
					// Escaped brace
					Result.Append(TEXT(".AppendChar('{')"));
					CurPosition += 1;
					StartPosition = CurPosition + 1;
				}
				else
				{

					StartPosition = CurPosition + 1;
					bInExpression = true;
				}
			}
		}
		break;
		case '}':
			if (bInExpression)
			{
				if (CurPosition > StartPosition)
				{
					Result.Append(TEXT(".Append("));
					FString Expression = FormatStr.Mid(StartPosition, CurPosition - StartPosition);
					Result.Append(ParseFormatExpression(File, Expression));
					Result.AppendChar(')');
					Parts += 1;
				}

				StartPosition = CurPosition + 1;
				bInExpression = false;
			}
			else
			{
				if (CurPosition + 1 < Length && FormatStr[CurPosition + 1] == '}')
				{
					if (CurPosition > StartPosition)
					{
						Result.Append(TEXT(".Append(\""));
						Result.Append(FormatStr.Mid(StartPosition, CurPosition - StartPosition));
						Result.Append(TEXT("\")"));
						Parts += 1;
					}

					// Escaped brace
					Result.Append(TEXT(".AppendChar('}')"));

					CurPosition += 1;
					StartPosition = CurPosition + 1;
				}
			}
		break;
		}
	}

	if (!bInExpression)
	{
		if (Length > StartPosition)
		{
			Result.Append(TEXT(".Append(\""));
			Result.Append(FormatStr.Mid(StartPosition, Length - StartPosition));
			Result.Append(TEXT("\")"));
			Parts += 1;
		}
	}

	Result.AppendChar(')');
	return Result;
}

FString FAngelscriptPreprocessor::ParseFormatExpression(FFile& File, const FString& FormatExpr)
{
	int32 EqualsPos = -1;
	bool bFoundFormat = false;

	int32 Pos = FormatExpr.Len() - 1;
	for (; Pos >= 0; --Pos)
	{
		int16 Char = FormatExpr[Pos];
		if (Char == ' ' || Char == '\t')
			continue;

		if (Char == '=' && !bFoundFormat)
		{
			EqualsPos = Pos;
			continue;
		}

		bFoundFormat = true;
		if (Char == ':')
		{
			FString Specifier = FormatExpr.Mid(Pos+1);
			if (Pos > 0 && FormatExpr[Pos - 1] == '=')
			{
				FString Expr = FormatExpr.Mid(0, Pos - 1);
				Expr.TrimStartAndEndInline();
				return FString::Printf(TEXT("\"%s = \"+FString::ApplyFormat((%s), \"%s\")"), *Expr, *Expr, *Specifier);
			}
			else
			{
				FString Expr = FormatExpr.Mid(0, Pos);
				return FString::Printf(TEXT("FString::ApplyFormat((%s), \"%s\")"), *Expr, *Specifier);
			}
		}

		bool bValidFormatSpec = false;
		switch (Char)
		{
		case '0':
		case '1':
		case '2':
		case '3':
		case '4':
		case '5':
		case '6':
		case '7':
		case '8':
		case '9':
		case 'd':
		case 'x':
		case 'X':
		case 'b':
		case 'c':
		case 'o':
		case 'n':
		case 'e':
		case 'E':
		case 'f':
		case 'F':
		case 'g':
		case 'G':
		case '%':
		case ',':
		case '.':
		case '-':
		case '+':
		case '(':
		case '#':
			bValidFormatSpec = true;
		break;
		case '<':
		case '>':
		case '^':
		case '=':
			if (Pos > 0 && FormatExpr[Pos-1] != ':')
				--Pos;
			bValidFormatSpec = true;
		break;
		}

		if (!bValidFormatSpec)
			break;
	}

	if (EqualsPos != -1)
	{
		FString Expr = FormatExpr.Mid(0, EqualsPos);
		Expr.TrimStartAndEndInline();
		return FString::Printf(TEXT("\"%s = \"+(%s)"), *Expr, *Expr);
	}
	else
	{
		return FormatExpr;
	}
}

static FName PP_NAME_HideCategories("HideCategories");
static FName PP_NAME_ComponentWrapperClass("ComponentWrapperClass");
static FName PP_NAME_NotPlaceable("NotPlaceable");
static FName PP_NAME_NotBlueprintable("NotBlueprintable");
static FName PP_NAME_Blueprintable("Blueprintable");
static FName PP_NAME_Abstract("Abstract");
static FName PP_NAME_Transient("Transient");
static FName PP_NAME_HideDropdown("HideDropdown");
static FName PP_NAME_Deprecated("Deprecated");
static FName PP_NAME_Config("Config");
static FName PP_NAME_DefaultConfig("DefaultConfig");
static FName PP_NAME_Interp("Interp");
static FName PP_NAME_AssetRegistrySearchable("AssetRegistrySearchable");
static FName PP_NAME_NoClear("NoClear");
static FName PP_NAME_ClassGroup("ClassGroup");
static FName PP_NAME_ClassGroupNames("ClassGroupNames");
static FName PP_NAME_DefaultToInstanced("DefaultToInstanced");
static FName PP_NAME_EditInlineNew("EditInlineNew");
//[UE++]: Accept BlueprintType as UCLASS specifier for test and user scripts
static FName PP_NAME_BlueprintType("BlueprintType");
//[UE--]

void FAngelscriptPreprocessor::ProcessClassMacro(FFile& File, FChunk& Chunk, FMacro& Macro)
{
	auto ClassDesc = Chunk.ClassDesc;
	if (!ensure(ClassDesc.IsValid()))
		return;

	TArray<FSpecifier> Specs = ParseSpecifiers(Macro.Arguments);

	for (auto& Spec : Specs)
	{
		if (Spec.Name == PP_NAME_NotPlaceable)
		{
			ClassDesc->bPlaceable = false;
		}
		else if (Spec.Name == PP_NAME_NotBlueprintable)
		{
			ClassDesc->Meta.Add(TEXT("NotBlueprintable"), TEXT("true"));
			ClassDesc->Meta.Add(TEXT("IsBlueprintBase"), TEXT("false"));
		}
		else if (Spec.Name == PP_NAME_Blueprintable)
		{
			ClassDesc->Meta.Add(TEXT("IsBlueprintBase"), TEXT("true"));
			ClassDesc->Meta.Add(TEXT("Blueprintable"), TEXT("true"));
		}
		else if (Spec.Name == PP_NAME_Abstract)
		{
			ClassDesc->bAbstract = true;
		}
		else if (Spec.Name == PP_NAME_Transient)
		{
			ClassDesc->bTransient = true;
		}
		else if (Spec.Name == PP_NAME_HideDropdown)
		{
			ClassDesc->bHideDropdown = true;
		}
		else if (Spec.Name == PP_NAME_DefaultToInstanced)
		{
			ClassDesc->bDefaultToInstanced = true;
		}
		else if (Spec.Name == PP_NAME_EditInlineNew)
		{
			ClassDesc->bEditInlineNew = true;
		}
		else if (Spec.Name == PP_NAME_Deprecated)
		{
			ClassDesc->bIsDeprecatedClass = true;
		}
		else if (Spec.Name == PP_NAME_Config)
		{
			ClassDesc->ConfigName = Spec.Value;
		}
		else if (Spec.Name == PP_NAME_ClassGroup)
		{
			ClassDesc->Meta.Add(PP_NAME_ClassGroupNames, Spec.Value);
		}
		else if (Spec.Name == PP_NAME_HideCategories
			|| Spec.Name == PP_NAME_DefaultConfig
			|| Spec.Name == PP_NAME_ComponentWrapperClass)
		{
			ClassDesc->Meta.Add(Spec.Name, Spec.Value);
		}
		else if (Spec.Name == PP_NAME_Meta)
		{
			for (auto& Elem : Spec.List)
			{
				if (!Elem.Name.IsNone())
					ClassDesc->Meta.Add(Elem.Name, Elem.Value);
			}
		}
		//[UE++]: BlueprintType marks the class usable as a variable type in Blueprints
		else if (Spec.Name == PP_NAME_BlueprintType)
		{
			ClassDesc->Meta.Add(TEXT("BlueprintType"), TEXT("true"));
		}
		//[UE--]
		else
		{
			MacroError(File, Macro, FString::Printf(TEXT("Unknown class specifier %s on class %s."),
				*Spec.Name.ToString(), *ClassDesc->ClassName));
			RecordFileError(File);
		}
	}

	ReplaceWithBlankFilePos(File, Macro.MacroStartPos + Chunk.ChunkStartPos, Macro.MacroEndPos + Chunk.ChunkStartPos);
}

static FName PP_NAME_AutoCollapseCategories("AutoCollapseCategories");
static FName PP_NAME_DefaultComponent("DefaultComponent");
static FName PP_NAME_OverrideComponent("OverrideComponent");
static FName PP_NAME_ShowOnActor("ShowOnActor");
static FName PP_NAME_RootComponent("RootComponent");
static FName PP_NAME_Attach("Attach");
static FName PP_NAME_AttachSocket("AttachSocket");

static FName PP_NAME_BlueprintReadWrite("BlueprintReadWrite");
static FName PP_NAME_BlueprintReadOnly("BlueprintReadOnly");
static FName PP_NAME_BlueprintHidden("BlueprintHidden");
static FName PP_NAME_BlueprintAssignable("BlueprintAssignable");

static FName PP_NAME_NotVisible("NotVisible");
static FName PP_NAME_NotEditable("NotEditable");
static FName PP_NAME_EditConst("EditConst");
static FName PP_NAME_EditInline("EditInline");
static FName PP_NAME_EditInlineDefaults("EditInlineDefaults");
static FName PP_NAME_EditInstanceOnly("EditInstanceOnly");
static FName PP_NAME_EditDefaultsOnly("EditDefaultsOnly");
static FName PP_NAME_VisibleInstanceOnly("VisibleInstanceOnly");
static FName PP_NAME_VisibleDefaultsOnly("VisibleDefaultsOnly");
static FName PP_NAME_VisibleAnywhere("VisibleAnywhere");
static FName PP_NAME_EditAnywhere("EditAnywhere");
static FName PP_NAME_Replicated("Replicated");
static FName PP_NAME_ReplicationCondition("ReplicationCondition");
static FName PP_NAME_ReplicatedUsing("ReplicatedUsing");
static FName PP_NAME_EditFixedSize("EditFixedSize");
static FName PP_NAME_NotReplicated("NotReplicated");
static FName PP_NAME_Instanced("Instanced");
static FName PP_NAME_SkipSerialization("SkipSerialization");
static FName PP_NAME_SaveGame("SaveGame");

static FName PP_NAME_AdvancedDisplay("AdvancedDisplay");
static FName PP_NAME_ExposeOnSpawn("ExposeOnSpawn");
static FName PP_NAME_BindWidget("BindWidget");

void FAngelscriptPreprocessor::ProcessPropertyMacro(FFile& File, FChunk& Chunk, FMacro& Macro)
{
	// Create the property descriptor
	auto PropDesc = MakeShared<FAngelscriptPropertyDesc>();
	PropDesc->LineNumber = Macro.FileLineNumber;

	auto ClassDesc = Chunk.ClassDesc;
	if (!ensure(ClassDesc.IsValid()))
		return;

	PropDesc->PropertyName = Macro.Name;
	PropDesc->LiteralType = Macro.SubjectType;
	PropDesc->bEditConst = false;

	// Default Editable level for properties
	auto EditSpecifier = ClassDesc->bIsStruct ? DefaultPropertyEditSpecifierForStructs : DefaultPropertyEditSpecifier;
	switch (EditSpecifier)
	{
	case EAngelscriptPropertyEditSpecifier::EditAnywhere:
		PropDesc->bEditableOnDefaults = true;
		PropDesc->bEditableOnInstance = true;
	break;
	case EAngelscriptPropertyEditSpecifier::EditInstanceOnly:
		PropDesc->bEditableOnDefaults = false;
		PropDesc->bEditableOnInstance = true;
	break;
	case EAngelscriptPropertyEditSpecifier::EditDefaultsOnly:
		PropDesc->bEditableOnDefaults = true;
		PropDesc->bEditableOnInstance = false;
	break;
	case EAngelscriptPropertyEditSpecifier::NotEditable:
		PropDesc->bEditableOnDefaults = false;
		PropDesc->bEditableOnInstance = false;
	break;
	}

	// Default blueprint access level for properties
	switch (DefaultPropertyBlueprintSpecifier)
	{
	case EAngelscriptPropertyBlueprintSpecifier::BlueprintReadWrite:
		PropDesc->bBlueprintReadable = true;
		PropDesc->bBlueprintWritable = true;
	break;
	case EAngelscriptPropertyBlueprintSpecifier::BlueprintReadOnly:
		PropDesc->bBlueprintReadable = true;
		PropDesc->bBlueprintWritable = false;
	break;
	case EAngelscriptPropertyBlueprintSpecifier::BlueprintHidden:
		PropDesc->bBlueprintReadable = false;
		PropDesc->bBlueprintWritable = false;
	break;
	}

	if (Macro.bEditorOnly)
		PropDesc->Meta.Add(PP_NAME_EditorOnly, TEXT(""));

	bool bHadShowOnActor = false;
	bool bHadRootComponent = false;
	bool bHadAttachment = false;
	bool bIsDefaultComponent = false;
	bool bIsOverrideComponent = false;

#if WITH_EDITOR
	if(Macro.Comment.Len() != 0)
		PropDesc->Meta.Add(PP_NAME_ToolTip, FormatCommentForToolTip(Macro.Comment));
#endif

	TArray<FSpecifier> Specs = ParseSpecifiers(Macro.Arguments);
	for (auto& Spec : Specs)
	{
		if (Spec.Name == PP_NAME_BlueprintReadWrite)
		{
			PropDesc->bBlueprintWritable = true;
			PropDesc->bBlueprintReadable = true;
		}
		else if (Spec.Name == PP_NAME_BlueprintReadOnly)
		{
			PropDesc->bBlueprintWritable = false;
			PropDesc->bBlueprintReadable = true;
		}
		else if (Spec.Name == PP_NAME_BlueprintHidden)
		{
			PropDesc->bBlueprintWritable = false;
			PropDesc->bBlueprintReadable = false;
		}
		else if (Spec.Name == PP_NAME_BlueprintAssignable)
		{
			PropDesc->Meta.Add(Spec.Name, TEXT(""));
		}
		else if (Spec.Name == PP_NAME_EditInstanceOnly)
		{
			PropDesc->bEditableOnDefaults = false;
			PropDesc->bEditableOnInstance = true;
		}
		else if (Spec.Name == PP_NAME_EditDefaultsOnly)
		{
			PropDesc->bEditableOnDefaults = true;
			PropDesc->bEditableOnInstance = false;
		}
		else if (Spec.Name == PP_NAME_EditAnywhere)
		{
			PropDesc->bEditableOnDefaults = true;
			PropDesc->bEditableOnInstance = true;
		}
		else if (Spec.Name == PP_NAME_NotVisible)
		{
			PropDesc->bEditableOnDefaults = false;
			PropDesc->bEditableOnInstance = false;
		}
		else if (Spec.Name == PP_NAME_NotEditable)
		{
			PropDesc->bEditableOnDefaults = false;
			PropDesc->bEditableOnInstance = false;
		}
		else if (Spec.Name == PP_NAME_EditConst)
		{
			PropDesc->bEditConst = true;
		}
		else if (Spec.Name == PP_NAME_VisibleAnywhere)
		{
			PropDesc->bEditConst = true;
			PropDesc->bEditableOnDefaults = true;
			PropDesc->bEditableOnInstance = true;
		}
		else if (Spec.Name == PP_NAME_VisibleInstanceOnly)
		{
			PropDesc->bEditConst = true;
			PropDesc->bEditableOnDefaults = false;
			PropDesc->bEditableOnInstance = true;
		}
		else if (Spec.Name == PP_NAME_VisibleDefaultsOnly)
		{
			PropDesc->bEditConst = true;
			PropDesc->bEditableOnDefaults = true;
			PropDesc->bEditableOnInstance = false;
		}
		else if (Spec.Name == PP_NAME_BindWidget)
		{
			PropDesc->Meta.Add(PP_NAME_BindWidget, TEXT(""));
			PropDesc->bEditableOnDefaults = false;
			PropDesc->bEditableOnInstance = false;
			PropDesc->bBlueprintWritable = false;
			PropDesc->bBlueprintReadable = true;
		}
		else if (Spec.Name == PP_NAME_Replicated)
		{
			PropDesc->bReplicated = true;
		}
		else if (Spec.Name == PP_NAME_ReplicationCondition)
		{
			if (Spec.Value == TEXT("None"))
				PropDesc->ReplicationCondition = COND_None;
			else if (Spec.Value == TEXT("InitialOnly"))
				PropDesc->ReplicationCondition = COND_InitialOnly;
			else if (Spec.Value == TEXT("OwnerOnly"))
				PropDesc->ReplicationCondition = COND_OwnerOnly;
			else if (Spec.Value == TEXT("SkipOwner"))
				PropDesc->ReplicationCondition = COND_SkipOwner;
			else if (Spec.Value == TEXT("SimulatedOnly"))
				PropDesc->ReplicationCondition = COND_SimulatedOnly;
			else if (Spec.Value == TEXT("AutonomousOnly"))
				PropDesc->ReplicationCondition = COND_AutonomousOnly;
			else if (Spec.Value == TEXT("SimulatedOrPhysics"))
				PropDesc->ReplicationCondition = COND_SimulatedOrPhysics;
			else if (Spec.Value == TEXT("InitialOrOwner"))
				PropDesc->ReplicationCondition = COND_InitialOrOwner;
			else if (Spec.Value == TEXT("Custom"))
				PropDesc->ReplicationCondition = COND_Custom;
			else if (Spec.Value == TEXT("ReplayOrOwner"))
				PropDesc->ReplicationCondition = COND_ReplayOrOwner;
			else if (Spec.Value == TEXT("ReplayOnly"))
				PropDesc->ReplicationCondition = COND_ReplayOnly;
			else if (Spec.Value == TEXT("SimulatedOnlyNoReplay"))
				PropDesc->ReplicationCondition = COND_SimulatedOnlyNoReplay;
			else if (Spec.Value == TEXT("SimulatedOrPhysicsNoReplay"))
				PropDesc->ReplicationCondition = COND_SimulatedOrPhysicsNoReplay;
			else if (Spec.Value == TEXT("SkipReplay"))
				PropDesc->ReplicationCondition = COND_SkipReplay;
			else
			{
				MacroError(File, Macro, FString::Printf(TEXT("Unknown ReplicationCondition %s on property %s::%s."),
					*Spec.Value, *ClassDesc->ClassName, *PropDesc->PropertyName));
				RecordFileError(File);
			}
		}
		else if (Spec.Name == PP_NAME_ReplicatedUsing)
		{
			if (!Spec.Value.IsEmpty())
			{
				PropDesc->bReplicated = true;
				PropDesc->bRepNotify = true;
				PropDesc->Meta.Add(PP_NAME_ReplicatedUsing, Spec.Value);
			}
			else
			{
				MacroError(File, Macro, FString::Printf(TEXT("No function specified for ReplicatedUsing on property %s::%s."),
					*ClassDesc->ClassName, *PropDesc->PropertyName));
				RecordFileError(File);
			}
		}
		else if (Spec.Name == PP_NAME_NotReplicated)
		{
			if (Chunk.Type != EChunkType::Struct)
			{
				MacroError(File, Macro, FString::Printf(TEXT("The %s specifier is only allowed structs."), *PP_NAME_NotReplicated.ToString()));
				RecordFileError(File);
			}
			else
			{
				PropDesc->bSkipReplication = true;
			}
		}
		else if (Spec.Name == PP_NAME_SkipSerialization)
		{
			PropDesc->bSkipSerialization = true;
		}
		else if (Spec.Name == PP_NAME_SaveGame)
		{
			PropDesc->bSaveGame = true;
		}
		else if (Spec.Name == PP_NAME_AdvancedDisplay)
		{
			PropDesc->bAdvancedDisplay = true;
		}
		else if (Spec.Name == PP_NAME_Transient)
		{
			PropDesc->bTransient = true;
		}
		else if (Spec.Name == PP_NAME_Config)
		{
			PropDesc->bConfig = true;
		}
		else if (Spec.Name == PP_NAME_Interp)
		{
			PropDesc->bInterp = true;
		}
		else if (Spec.Name == PP_NAME_AssetRegistrySearchable)
		{
			PropDesc->bAssetRegistrySearchable = true;
		}
		else if (Spec.Name == PP_NAME_NoClear)
		{
			PropDesc->bNoClear = true;
		}
		else if (Spec.Name == PP_NAME_OverrideComponent)
		{
			PropDesc->bEditConst = false;
			PropDesc->bEditableOnDefaults = false;
			PropDesc->bEditableOnInstance = false;
			PropDesc->bBlueprintWritable = false;
			PropDesc->bBlueprintReadable = false;
			PropDesc->bInstancedReference = true;
			PropDesc->Meta.Add(Spec.Name, Spec.Value);
			bIsOverrideComponent = true;
		}
		else if (Spec.Name == PP_NAME_DefaultComponent)
		{
			if (!bHadShowOnActor)
			{
				PropDesc->bEditConst = false;
				PropDesc->bEditableOnDefaults = true;
				PropDesc->bEditableOnInstance = false;
			}

			PropDesc->bBlueprintWritable = false;
			PropDesc->bBlueprintReadable = true;
			PropDesc->bInstancedReference = true;
			bIsDefaultComponent = true;

			//PropDesc->Meta.Add(PP_NAME_Category, TEXT("DefaultComponents"));
			PropDesc->Meta.Add(PP_NAME_EditInlineDefaults, TEXT("true"));
			PropDesc->Meta.Add(Spec.Name, TEXT("True"));
		}
		else if (Spec.Name == PP_NAME_ShowOnActor)
		{
			bHadShowOnActor = true;
			PropDesc->bEditConst = false;
			PropDesc->bEditableOnDefaults = true;
			PropDesc->bEditableOnInstance = true;
			PropDesc->Meta.Add(PP_NAME_EditInline, TEXT("true"));
		}
		else if (
			   Spec.Name == PP_NAME_Category
			|| Spec.Name == PP_NAME_Keywords
			|| Spec.Name == PP_NAME_ToolTip
			|| Spec.Name == PP_NAME_DisplayName
			|| Spec.Name == PP_NAME_EditInline
			|| Spec.Name == PP_NAME_ExposeOnSpawn
			|| Spec.Name == PP_NAME_EditFixedSize
			|| Spec.Name == PP_NAME_BlueprintProtected
		){
			PropDesc->Meta.Add(Spec.Name, Spec.Value);
		}
		else if (Spec.Name == PP_NAME_RootComponent)
		{
			bHadRootComponent = true;
			PropDesc->Meta.Add(Spec.Name, Spec.Value);
		}
		else if (
			  Spec.Name == PP_NAME_Attach
			|| Spec.Name == PP_NAME_AttachSocket
		){
			bHadAttachment = true;
			PropDesc->Meta.Add(Spec.Name, Spec.Value);
		}
		else if (Spec.Name == PP_NAME_Meta)
		{
			for (auto& Elem : Spec.List)
			{
				if (!Elem.Name.IsNone())
					PropDesc->Meta.Add(Elem.Name, Elem.Value);
			}
		}
		else if (Spec.Name == PP_NAME_Instanced)
		{
			PropDesc->bPersistentInstance = true;
		}
		else
		{
			MacroError(File, Macro, FString::Printf(TEXT("Unknown property specifier %s on property %s::%s."),
				*Spec.Name.ToString(), *ClassDesc->ClassName, *PropDesc->PropertyName));
			RecordFileError(File);
		}
	}

	// Blank out the actual macro from the code angelscript reads
	ReplaceWithBlank(Chunk, Macro.MacroStartPos, Macro.MacroEndPos);

	// Error handling based on property combinations
	if (bHadShowOnActor && !PropDesc->bInstancedReference && !PropDesc->bPersistentInstance)
	{
		MacroError(File, Macro, TEXT("ShowOnActor can only be used on default components in actors"));
		RecordFileError(File);
	}

	if (!bIsDefaultComponent)
	{
		if (bHadAttachment)
		{
			MacroError(File, Macro, TEXT("Attachments can only be specified on DefaultComponents"));
			RecordFileError(File);
		}
		if (bHadRootComponent)
		{
			MacroError(File, Macro, TEXT("RootComponent can only be specified on DefaultComponents"));
			RecordFileError(File);
		}
	}
	else
	{
		if (bIsOverrideComponent)
		{
			MacroError(File, Macro, TEXT("OverrideComponent and DefaultComponent should not be used simultaneously"));
			RecordFileError(File);
		}
	}

	if (!File.bHasError && !bHasError)
	{
		ClassDesc->Properties.Add(PropDesc);
	}
}

void FAngelscriptPreprocessor::DetectEnum(FFile& File, FChunk& Chunk)
{
	//[UE++]: Handle enum class X and enum class X : BaseType syntax
	static const FRegexPattern EnumPattern(TEXT("(enum)(?:\\s+class)?\\s+([A-Za-z0-9_]+)"));
	//[UE--]

	FRegexMatcher MatchEnum(EnumPattern, Chunk.Content);
	if (!ensureMsgf(MatchEnum.FindNext(), TEXT("Enum code chunk did not include a valid enum declaration???")))
		return;

	//[UE++]: Strip "class" keyword and ": BaseType" from enum declaration for AS 2.33 compatibility
	{
		static const FRegexPattern StripClassPattern(TEXT("enum\\s+class\\s+"));
		FRegexMatcher StripClassMatcher(StripClassPattern, Chunk.Content);
		if (StripClassMatcher.FindNext())
		{
			int32 Begin = StripClassMatcher.GetMatchBeginning();
			int32 End = StripClassMatcher.GetMatchEnding();
			FString Replacement = TEXT("enum ");
			Replacement += FString::ChrN(End - Begin - 5, TEXT(' '));
			Chunk.Content = Chunk.Content.Left(Begin) + Replacement + Chunk.Content.Mid(End);
		}

		static const FRegexPattern StripBaseTypePattern(TEXT("(enum\\s+[A-Za-z0-9_]+)\\s*:\\s*[A-Za-z0-9_]+"));
		FRegexMatcher StripBaseTypeMatcher(StripBaseTypePattern, Chunk.Content);
		if (StripBaseTypeMatcher.FindNext())
		{
			int32 EnumEnd = StripBaseTypeMatcher.GetCaptureGroupEnding(1);
			int32 FullEnd = StripBaseTypeMatcher.GetMatchEnding();
			Chunk.Content = Chunk.Content.Left(EnumEnd) + FString::ChrN(FullEnd - EnumEnd, TEXT(' ')) + Chunk.Content.Mid(FullEnd);
		}
	}
	//[UE--]


	TSharedRef<FAngelscriptEnumDesc> EnumDesc = MakeShared<FAngelscriptEnumDesc>();
	EnumDesc->LineNumber = Chunk.FileLineNumber;
	EnumDesc->EnumName = MatchEnum.GetCaptureGroup(2);
	EnumDesc->Namespace = Chunk.Namespace.IsSet() ? Chunk.Namespace.GetValue() : FString();
	EnumDesc->Documentation = FormatCommentForToolTip(Chunk.Comment);
	const int32 EnumNameStart = MatchEnum.GetCaptureGroupBeginning(2);
	const int32 EnumNameEnd = MatchEnum.GetCaptureGroupEnding(2);

	for (FMacro& Macro : Chunk.Macros)
	{
        if (Macro.Type == EMacroType::Enum || Macro.Type == EMacroType::EnumMeta)
        {
            const FName RemovedAccessor = AngelscriptAccessorPolicy_Private::FindRemovedRequest(ParseSpecifiers(Macro.Arguments));
            if (!RemovedAccessor.IsNone())
            {
                MacroError(File, Macro, FString::Printf(TEXT("AS-authored %s is unsupported (blueprint-accessor-metadata-removed). Use an ordinary UPROPERTY and explicit UFUNCTION methods."), *RemovedAccessor.ToString()));
                RecordFileError(File);
                continue;
            }
        }
		if (Macro.Type == EMacroType::EnumValue)
		{
			auto MetaKey = TPair<FName,int32>(PP_NAME_ToolTip, Macro.SubjectIndex);
			if (!EnumDesc->Meta.Contains(MetaKey))
				EnumDesc->Meta.Add(MetaKey, FormatCommentForToolTip(Macro.Comment));
		}
		else if (Macro.Type == EMacroType::Enum)
		{
			Macro.Name = EnumDesc->EnumName;
			if (Macro.NameStartPos < 0)
			{
				Macro.NameStartPos = EnumNameStart;
				Macro.NameEndPos = EnumNameEnd;
			}

			TArray<FSpecifier> Specs = ParseSpecifiers(Macro.Arguments);
			for (auto& Spec : Specs)
			{
				if (
					   Spec.Name == PP_NAME_Category
					|| Spec.Name == PP_NAME_Keywords
					|| Spec.Name == PP_NAME_ToolTip
					|| Spec.Name == PP_NAME_DisplayName
					//[UE++]: Accept BlueprintType as UENUM specifier
					|| Spec.Name == PP_NAME_BlueprintType
					//[UE--]
				){
					EnumDesc->Meta.Add(TPair<FName,int32>(Spec.Name, INDEX_NONE), Spec.Value);
				}
				else if (Spec.Name == PP_NAME_Meta)
				{
					for (auto& Elem : Spec.List)
					{
						if (!Elem.Name.IsNone())
							EnumDesc->Meta.Add(TPair<FName,int32>(Elem.Name, INDEX_NONE), Elem.Value);
					}
				}
				else
				{
					MacroError(File, Macro, FString::Printf(TEXT("Unknown enum specifier %s on enum %s."),
						*Spec.Name.ToString(), *EnumDesc->EnumName));
					RecordFileError(File);
				}
			}

			// Blank out the actual macro from the code angelscript reads
			ReplaceWithBlankFilePos(File, Macro.MacroStartPos + Chunk.ChunkStartPos, Macro.MacroEndPos + Chunk.ChunkStartPos);
		}
		else if (Macro.Type == EMacroType::EnumMeta)
		{
			TArray<FSpecifier> Specs = ParseSpecifiers(Macro.Arguments);
			for (auto& Spec : Specs)
				EnumDesc->Meta.Add(TPair<FName,int32>(Spec.Name, Macro.SubjectIndex), Spec.Value);

			// Blank out the actual macro from the code angelscript reads
			ReplaceWithBlank(Chunk, Macro.MacroStartPos, Macro.MacroEndPos);
		}
	}

	File.Module->Enums.Add(EnumDesc);
}


TSharedPtr<FAngelscriptClassDesc> FAngelscriptPreprocessor::GetClassDescFor(const FString& ClassName)
{
	auto* Found = PreprocessingClasses.Find(ClassName);
	if (Found != nullptr)
		return *Found;
	else
		return nullptr;
}

FAngelscriptPreprocessor::FFile* FAngelscriptPreprocessor::GetFileForClass(TSharedPtr<FAngelscriptClassDesc> ClassDesc)
{
	for (auto& OtherFile : Files)
	{
		for (auto& OtherChunk : OtherFile.ChunkedCode)
		{
			if (OtherChunk.ClassDesc == ClassDesc)
			{
				return &OtherFile;
			}
		}
	}

	return nullptr;
}


static FName CP_NAME_CannotDeriveAngelscript("CannotDeriveAngelscript");
void FAngelscriptPreprocessor::ResolveSuperClass(TSharedPtr<FAngelscriptClassDesc> ClassDesc, bool bShowError)
{
	if (ClassDesc->CodeSuperClass != nullptr)
		return; // Already resolved earlier

	ResolvingClasses.Add(ClassDesc);
	ClassDesc->bSuperIsCodeClass = false;

	auto SuperType = LookupAngelscriptType(ClassDesc->SuperClass);
	if (SuperType.IsValid())
	{
		UClass* Class = SuperType->GetClass(FAngelscriptTypeUsage::DefaultUsage);
		if (Class != nullptr)
		{
			ClassDesc->bSuperIsCodeClass = true;
			ClassDesc->CodeSuperClass = Class;

#if WITH_EDITOR
			// Check to make sure we're actually allowed to derive from this code class
			if (Class->HasMetaData(CP_NAME_CannotDeriveAngelscript))
			{
				auto* File = GetFileForClass(ClassDesc);
				if (File != nullptr)
				{
					LineError(*File, ClassDesc->LineNumber, FString::Printf(TEXT("Class %s cannot inherit from C++ class %s which specifies CannotDeriveAngelscript meta"),
						*ClassDesc->ClassName, *ClassDesc->SuperClass));
				}
				bHasError = true;
			}
#endif

		}
	}

	if (!ClassDesc->bSuperIsCodeClass && ClassDesc->SuperClass == TEXT("UObject"))
	{
		ClassDesc->bSuperIsCodeClass = true;
		ClassDesc->CodeSuperClass = UObject::StaticClass();
	}

	if (!ClassDesc->bSuperIsCodeClass)
	{
		TSharedPtr<FAngelscriptClassDesc> SuperClassDesc;

		SuperClassDesc = GetClassDescFor(ClassDesc->SuperClass);
		if (!SuperClassDesc.IsValid())
		{
			SuperClassDesc = LookupExistingClass(ClassDesc->SuperClass);
		}
		else
		{
			if (ResolvingClasses.Contains(SuperClassDesc))
				SuperClassDesc.Reset();
			else
				ResolveSuperClass(SuperClassDesc, false);
		}

		if (SuperClassDesc.IsValid())
		{
			// Find the supermost class to find the correct code class (guard against inheritance cycles)
			TSharedPtr<FAngelscriptClassDesc> Supermost = SuperClassDesc;
			TSet<const FAngelscriptClassDesc*> VisitedSupermost;
			VisitedSupermost.Add(ClassDesc.Get());
			VisitedSupermost.Add(Supermost.Get());
			while (!Supermost->bSuperIsCodeClass)
			{
				TSharedPtr<FAngelscriptClassDesc> CheckSuper = GetClassDescFor(Supermost->SuperClass);
				if (!CheckSuper.IsValid())
				{
					CheckSuper = LookupExistingClass(Supermost->SuperClass);
				}

				if (!CheckSuper.IsValid() || VisitedSupermost.Contains(CheckSuper.Get()))
					break;
				VisitedSupermost.Add(CheckSuper.Get());

				if (!ResolvingClasses.Contains(CheckSuper))
					ResolveSuperClass(CheckSuper, false);

				Supermost = CheckSuper;
			}

			ClassDesc->CodeSuperClass = Supermost->CodeSuperClass;
		}
		else
		{
			auto* File = GetFileForClass(ClassDesc);
			if (File != nullptr && bShowError)
			{
				LineError(*File, ClassDesc->LineNumber, FString::Printf(TEXT("Class %s has an unknown super type %s."),
					*ClassDesc->ClassName, *ClassDesc->SuperClass));
			}
			bHasError = true;
		}
	}

	ResolvingClasses.Remove(ClassDesc);
}

