#include "TestHarness.h"
#include "NativeEngineTestSupport.h"
#include "SourceExecution/NativeSourceExecutionTestSupport.h"
#include "frontend/Compile/as_definition_consumer.h"
#include "frontend/Compile/as_compilation_session.h"
#include "frontend/Lexer/as_tokenizer.h"
#include "frontend/Basic/as_identifier_table.h"
#include "as_objecttype.h"
#include "as_scriptfunction.h"
#include "as_scriptengine.h"
#include <thread>
#include <atomic>


namespace DefinitionConsumerTestHelpers
{
struct FInput
{
	TArray<TSharedRef<const FAngelscriptSource, ESPMode::ThreadSafe>> SharedSources;
	AS_NAMESPACE_QUALIFIER asCSourceManager SourceManager;
	AS_NAMESPACE_QUALIFIER asCDiagnosticsEngine Diagnostics;
	AS_NAMESPACE_QUALIFIER asCIdentifierTable Identifiers;
	TUniquePtr<AS_NAMESPACE_QUALIFIER asCCompilationSession> Session;
	bool Collected = false;
	explicit FInput(const FString& Text, TSharedRef<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe> Context =
		MakeShared<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe>())
		: SharedSources(AngelscriptNativeEngineTest::MakeSourceList(TEXT("Definitions.as"), Text))
		, SourceManager(SharedSources)
		, Diagnostics(SourceManager)
	{
		const auto Input = AngelscriptNativeEngineTest::FSourceInput::FromText(TEXT("Definitions.as"), Text);
		const auto File = AS_NAMESPACE_QUALIFIER asCSourceFileID(1);
		Session = MakeUnique<asCCompilationSession>(SourceManager, Diagnostics, TEXT("definition-tests"), Context);
		AS_NAMESPACE_QUALIFIER asCTokenizer Tokenizer(SourceManager, SourceManager.MakeRange(File, 0, Input.GetUtf8Bytes().Num()),
			asSLexOptions(asEUnicodeIdentifierPolicy::AsciiOnly, asETriviaMode::RetainTrivia), Identifiers, Diagnostics);
		TArray<asCToken> Tokens;
		for (;;) { asCToken Token; if (!Tokenizer.Lex(Token)) break; Tokens.Add(Token); if (Token.Kind == asETokenKind::EndOfFile) break; }
		Tokenizer.FlushDiagnostics();
		asCPreprocessorConfiguration Configuration;
		asCPreprocessor Preprocessor(SourceManager, Configuration, Diagnostics);
		const auto Preprocessed = Preprocessor.Process(Tokens);
		Collected = Session->CollectSource(Preprocessor, Preprocessed, TEXT("Definitions.as"));
	}
};
struct FEngineOwner
{
	asCScriptEngine* Ptr = static_cast<asCScriptEngine*>(asCreateScriptEngine());
	~FEngineOwner() { if (Ptr) Ptr->ShutDownAndRelease(); }
};
static asCTypeInfo* FindType(const asCDefinitions& Set, const char* Name)
{
	for (auto* Type : Set.GetTypes()) if (Type->name == Name) return Type;
	return nullptr;
}



TEST_CASE("AngelscriptCore.Definitions.DefinitionConsumer.SameNamedNestedTypesKeepDistinctOwnersThroughEngineRegistration", "[Definitions][DefinitionConsumer]")
{
	FInput Input(TEXT("namespace N { class Left { class Item {}; }; class Right { class Item {}; }; }"));
	CHECK(Input.Collected);
	CHECK(Input.Session->CloseDeclarationBarrier());
	CHECK(Input.Session->ResolveDeclarations(1));
	CHECK(Input.Session->AnalyzeBodies(1));
	CHECK(Input.Session->VerifyAST());
	auto Result = AS_NAMESPACE_QUALIFIER asCDefinitionConsumer().Consume(*Input.Session);
	CHECK(Result.Succeeded());
	CHECK(Result.Definitions->GetTypes().Num() == 4);
	asCTypeInfo* LeftItem = nullptr;
	asCTypeInfo* RightItem = nullptr;
	for (auto* Type : Result.Definitions->GetTypes())
	{
		if (!Type->GetDeclarationOwner()) continue;
		if (Type->GetDeclarationOwner()->name == "Left") LeftItem = Type;
		if (Type->GetDeclarationOwner()->name == "Right") RightItem = Type;
	}
	REQUIRE(LeftItem != nullptr);
	REQUIRE(RightItem != nullptr);
	CHECK_FALSE(LeftItem->GetStableKey() == RightItem->GetStableKey());
	CHECK(Result.Definitions->FinalizeLayouts() == asEDefinitionResult::Succeeded);
	CHECK(Result.Definitions->Freeze() == asEDefinitionResult::Succeeded);
	FEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Result.Definitions)) == asERegistrationResult::Succeeded);
	CHECK(Engine.Ptr->FindType("N::Left", "Item") == LeftItem);
	CHECK(Engine.Ptr->FindType("N::Right", "Item") == RightItem);
	CHECK(Engine.Ptr->FindType("N", "Item") == nullptr);
	CHECK(FString(UTF8_TO_TCHAR(LeftItem->GetNamespace())) == FString(TEXT("N")));
}

TEST_CASE("AngelscriptCore.Definitions.DefinitionConsumer.DuplicateNestedDeclarationInTheSameOwnerIsStillRejected", "[Definitions][DefinitionConsumer]")
{
	FInput Input(TEXT("class Owner { class Item {}; class Item {}; };"));
	CHECK(Input.Collected);
	CHECK(Input.Session->CloseDeclarationBarrier());
	CHECK_FALSE(Input.Session->ResolveDeclarations(1));
	const auto Result = AS_NAMESPACE_QUALIFIER asCDefinitionConsumer().Consume(*Input.Session);
	CHECK_FALSE(Result.Succeeded());
	CHECK_FALSE(Result.Definitions.IsValid());
}

TEST_CASE("AngelscriptCore.Definitions.DefinitionConsumer.RequiresTheExplicitVerifiedASTBarrier", "[Definitions][DefinitionConsumer]")
{
	FInput Input(TEXT("struct Value { int Number; };"));
	CHECK(Input.Collected);
	CHECK(Input.Session->CloseDeclarationBarrier());
	CHECK(Input.Session->ResolveDeclarations(1));
	const auto Result = AS_NAMESPACE_QUALIFIER asCDefinitionConsumer().Consume(*Input.Session);
	CHECK_FALSE(Result.Succeeded());
	CHECK(Result.Status == AS_NAMESPACE_QUALIFIER asEDefinitionConsumerStatus::InvalidPhase);
	CHECK(Result.Definitions.Get() == nullptr);
	CHECK(Result.Diagnostics.Num() == 1);
}

TEST_CASE("AngelscriptCore.Definitions.DefinitionConsumer.ActualForwardRecursiveTypesAndMethodsRemainEngineFree", "[Definitions][DefinitionConsumer]")
{
	FInput Input(TEXT("namespace Model { class First { Second@ Next; int Read(int Value) { return Value; } }; class Second { First@ Previous; }; }"));
	CHECK(Input.Collected);
	CHECK(Input.Session->CloseDeclarationBarrier());
	CHECK(Input.Session->ResolveDeclarations(2));
	CHECK(Input.Session->AnalyzeBodies(2));
	CHECK(Input.Session->VerifyAST());
	const auto Result = AS_NAMESPACE_QUALIFIER asCDefinitionConsumer().Consume(*Input.Session);
	CHECK(Result.Succeeded());
	auto* First = static_cast<asCObjectType*>(FindType(*Result.Definitions, "First"));
	auto* Second = static_cast<asCObjectType*>(FindType(*Result.Definitions, "Second"));
	REQUIRE(First != nullptr);
	REQUIRE(Second != nullptr);
	CHECK(First->localProperties[0]->type.GetTypeInfo() == Second);
	CHECK(Second->localProperties[0]->type.GetTypeInfo() == First);
	CHECK(First->localProperties[0]->type.IsObjectHandle());
	CHECK(static_cast<int>(First->GetMethodCount()) == 1);
	auto* Method = static_cast<asCScriptFunction*>(First->GetMethodByIndex(0));
	CHECK(Method->objectType == First);
	CHECK(Method->GetId() < 0);
	CHECK(First->GetEngine() == nullptr);
	CHECK(Result.Definitions->GetState() == asEDefinitionState::Building);
	CHECK(Result.Definitions->Freeze() == asEDefinitionResult::IncompleteDefinition);
	CHECK(Result.Definitions->FinalizeLayouts() == asEDefinitionResult::Succeeded);
	CHECK(Result.Definitions->Freeze() == asEDefinitionResult::Succeeded);
	CHECK(FString(UTF8_TO_TCHAR(First->GetNamespace())) == FString(TEXT("Model")));
}

TEST_CASE("AngelscriptCore.Definitions.DefinitionConsumer.RecordLayoutUsesRealBaseInterfaceAndEnumEdges", "[Definitions][DefinitionConsumer]")
{
	FInput Input(TEXT("interface Reader { int Read(); } class Base { int Head; }; class Derived : Base, Reader { bool Tail; int Read() { return 1; } }; enum Mode { Off = 2, On = 9 }"));
	CHECK(Input.Collected);
	CHECK(Input.Session->CloseDeclarationBarrier());
	CHECK(Input.Session->ResolveDeclarations(2));
	CHECK(Input.Session->AnalyzeBodies(2));
	CHECK(Input.Session->VerifyAST());
	const auto Result = AS_NAMESPACE_QUALIFIER asCDefinitionConsumer().Consume(*Input.Session);
	CHECK(Result.Succeeded());
	auto* Base = static_cast<asCObjectType*>(FindType(*Result.Definitions, "Base"));
	auto* Derived = static_cast<asCObjectType*>(FindType(*Result.Definitions, "Derived"));
	auto* Reader = static_cast<asCObjectType*>(FindType(*Result.Definitions, "Reader"));
	auto* Mode = static_cast<asCEnumType*>(FindType(*Result.Definitions, "Mode"));
	REQUIRE(Derived != nullptr);
	CHECK(Derived->derivedFrom == Base);
	CHECK(Derived->GetInterface(0) == Reader);
	CHECK(Reader->IsInterface());
	REQUIRE(Mode != nullptr);
	int EnumValue = 0;
	CHECK(FString(UTF8_TO_TCHAR(Mode->GetEnumValueByIndex(1, &EnumValue))) == FString(TEXT("On")));
	CHECK(EnumValue == 9);
	CHECK(Result.Definitions->FinalizeLayouts() == asEDefinitionResult::Succeeded);
	CHECK(static_cast<int>(Derived->GetPropertyCount()) == 2);
	CHECK(Derived->localProperties[0]->byteOffset == 4);
	CHECK(Derived->size == 8);
}

TEST_CASE("AngelscriptCore.Definitions.DefinitionConsumer.ValueCyclesFailLayoutWithoutFreezingOrPartialOffsets", "[Definitions][DefinitionConsumer]")
{
	FInput Input(TEXT("struct Left { Right Next; }; struct Right { Left Previous; };"));
	CHECK(Input.Collected);
	CHECK(Input.Session->CloseDeclarationBarrier());
	CHECK(Input.Session->ResolveDeclarations(1));
	CHECK(Input.Session->AnalyzeBodies(1));
	CHECK(Input.Session->VerifyAST());
	const auto Result = AS_NAMESPACE_QUALIFIER asCDefinitionConsumer().Consume(*Input.Session);
	CHECK(Result.Succeeded());
	auto* Left = static_cast<asCObjectType*>(FindType(*Result.Definitions, "Left"));
	CHECK(Result.Definitions->FinalizeLayouts() == asEDefinitionResult::RecursiveValueType);
	CHECK(Result.Definitions->Freeze() == asEDefinitionResult::IncompleteDefinition);
	CHECK(Left->size == -1);
	CHECK(Result.Definitions->GetState() == asEDefinitionState::Building);
}

TEST_CASE("AngelscriptCore.Definitions.DefinitionConsumer.DelegateAndEventShareActualStructuralSignatureNotFunctionIdentity", "[Definitions][DefinitionConsumer]")
{
	FInput Input(TEXT("DECLARE_DELEGATE_OneParam(Callback, int); DECLARE_MULTICAST_DELEGATE_OneParam(Changed, int);"));
	CHECK(Input.Collected);
	CHECK(Input.Session->CloseDeclarationBarrier());
	CHECK(Input.Session->ResolveDeclarations(1));
	CHECK(Input.Session->AnalyzeBodies(1));
	CHECK(Input.Session->VerifyAST());
	auto Result = AS_NAMESPACE_QUALIFIER asCDefinitionConsumer().Consume(*Input.Session);
	CHECK(Result.Succeeded());
	auto* Callback = static_cast<asCCallableType*>(FindType(*Result.Definitions, "Callback"));
	auto* Changed = static_cast<asCCallableType*>(FindType(*Result.Definitions, "Changed"));
	REQUIRE(Callback != nullptr);
	REQUIRE(Changed != nullptr);
	auto* Signature = static_cast<asCScriptFunction*>(Callback->GetCallableSignature());
	CHECK(Signature == Changed->GetCallableSignature());
	CHECK(Signature->funcType == asFUNC_CALLABLE_SIGNATURE);
	CHECK(Signature->IsMetadataCallableSignature());
	CHECK(Callback->GetStableKey() != Changed->GetStableKey());
	CHECK(Callback->GetDeclarationKind() == AS_NAMESPACE_QUALIFIER asETypeDeclKind::Delegate);
	CHECK(Changed->GetDeclarationKind() == AS_NAMESPACE_QUALIFIER asETypeDeclKind::Event);
	AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor Descriptor;
	CHECK(Result.Definitions->GetIdentityContext()->GetIdentityRegistry().ResolveTypeUse(Signature->GetStableKey(), Descriptor) == AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded);
	CHECK(Descriptor.Kind == AS_NAMESPACE_QUALIFIER asETypeUseKind::Callable);
	CHECK(FString(UTF8_TO_TCHAR(Signature->parameterNames[0].AddressOf())) == FString(TEXT("arg0")));
	CHECK(Result.Definitions->FinalizeLayouts() == asEDefinitionResult::Succeeded);
	CHECK(Result.Definitions->Freeze() == asEDefinitionResult::Succeeded);
	FEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Result.Definitions)) == asERegistrationResult::Succeeded);
	CHECK(Engine.Ptr->GetTypeInfoById(Callback->GetTypeId()) == Callback);
	CHECK(Engine.Ptr->GetFunctionById(Signature->GetId()) == Signature);
	CHECK(Engine.Ptr->FindFunction(Signature->GetStableKey()) == nullptr);
	CHECK(Signature->GetTypeId() < 0); // No arbitrary nominal type chosen from two declarations.
}

TEST_CASE("AngelscriptCore.Definitions.DefinitionConsumer.SeparateImagesCanRegisterEqualStructuralSignatures", "[Definitions][DefinitionConsumer]")
{
	FInput FirstInput(TEXT("DECLARE_DELEGATE_RetVal_OneParam(int, First, int);"));
	FInput SecondInput(TEXT("DECLARE_DELEGATE_RetVal_OneParam(int, Second, int);"));
	for (auto* Input : {&FirstInput, &SecondInput})
	{
		CHECK(Input->Collected);
		CHECK(Input->Session->CloseDeclarationBarrier());
		CHECK(Input->Session->ResolveDeclarations(1));
		CHECK(Input->Session->AnalyzeBodies(1));
		CHECK(Input->Session->VerifyAST());
	}
	auto First = AS_NAMESPACE_QUALIFIER asCDefinitionConsumer().Consume(*FirstInput.Session);
	auto Second = AS_NAMESPACE_QUALIFIER asCDefinitionConsumer().Consume(*SecondInput.Session);
	CHECK(First.Succeeded());
	CHECK(Second.Succeeded());
	CHECK(First.Definitions->FinalizeLayouts() == asEDefinitionResult::Succeeded);
	CHECK(First.Definitions->Freeze() == asEDefinitionResult::Succeeded);
	CHECK(Second.Definitions->FinalizeLayouts() == asEDefinitionResult::Succeeded);
	CHECK(Second.Definitions->Freeze() == asEDefinitionResult::Succeeded);
	auto* FirstSignature = First.Definitions->GetFunctions()[0];
	auto* SecondSignature = Second.Definitions->GetFunctions()[0];
	CHECK(FirstSignature != SecondSignature);
	CHECK(FirstSignature->GetStableKey() == SecondSignature->GetStableKey());
	FEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(First.Definitions)) == asERegistrationResult::Succeeded);
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Second.Definitions)) == asERegistrationResult::Succeeded);
	CHECK(FirstSignature->GetId() != SecondSignature->GetId());
	CHECK(Engine.Ptr->GetFunctionById(FirstSignature->GetId()) == FirstSignature);
	CHECK(Engine.Ptr->GetFunctionById(SecondSignature->GetId()) == SecondSignature);
}

TEST_CASE("AngelscriptCore.Definitions.DefinitionConsumer.CallableSignatureCorruptionFailsBeforeEnginePublication", "[Definitions][DefinitionConsumer]")
{
	FInput Input(TEXT("DECLARE_DELEGATE_RetVal_OneParam(int, Callback, int);"));
	CHECK(Input.Collected);
	CHECK(Input.Session->CloseDeclarationBarrier());
	CHECK(Input.Session->ResolveDeclarations(1));
	CHECK(Input.Session->AnalyzeBodies(1));
	CHECK(Input.Session->VerifyAST());
	auto Result = AS_NAMESPACE_QUALIFIER asCDefinitionConsumer().Consume(*Input.Session);
	CHECK(Result.Succeeded());
	CHECK(Result.Definitions->FinalizeLayouts() == asEDefinitionResult::Succeeded);
	CHECK(Result.Definitions->Freeze() == asEDefinitionResult::Succeeded);
	Result.Definitions->GetFunctions()[0]->returnType = Result.Definitions->Primitive(ttBool);
	FEngineOwner Engine;
	const auto Before = Engine.Ptr->GetRegistrationCounts();
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Result.Definitions)) == asERegistrationResult::InvalidIdentity);
	CHECK(Engine.Ptr->GetRegistrationCounts() == Before);
}

TEST_CASE("AngelscriptCore.Definitions.DefinitionConsumer.DefinitionsOutliveSessionAndSourceWithoutBorrowedAST", "[Definitions][DefinitionConsumer]")
{
	TUniquePtr<asCDefinitions> Kept;
	asCTypeInfo* Retained = nullptr;
	{
		FInput Input(TEXT("namespace Kept { class Node { Node@ Next; }; }"));
		CHECK(Input.Collected);
		CHECK(Input.Session->CloseDeclarationBarrier());
		CHECK(Input.Session->ResolveDeclarations(1));
		CHECK(Input.Session->AnalyzeBodies(1));
		CHECK(Input.Session->VerifyAST());
		auto Result = AS_NAMESPACE_QUALIFIER asCDefinitionConsumer().Consume(*Input.Session);
		CHECK(Result.Succeeded());
		CHECK(Result.Definitions->FinalizeLayouts() == asEDefinitionResult::Succeeded);
		CHECK(Result.Definitions->Freeze() == asEDefinitionResult::Succeeded);
		Retained = FindType(*Result.Definitions, "Node");
		Kept = MoveTemp(Result.Definitions);
	}
	REQUIRE(Kept.Get() != nullptr);
	CHECK(FString(UTF8_TO_TCHAR(Retained->GetNamespace())) == FString(TEXT("Kept")));
	CHECK(static_cast<asCObjectType*>(Retained)->localProperties[0]->type.GetTypeInfo() == Retained);
}

TEST_CASE("AngelscriptCore.Definitions.DefinitionConsumer.ImmutableFloatOptionsReachActualPropertyLayout", "[Definitions][DefinitionConsumer]")
{
	AS_NAMESPACE_QUALIFIER asSTypeContextOptions Options;
	Options.FloatIsFloat64 = false;
	auto Context = MakeShared<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe>(Options);
	FInput Input(TEXT("struct Samples { float Small; double Large; };"), Context);
	CHECK(Input.Collected);
	CHECK(Input.Session->CloseDeclarationBarrier());
	CHECK(Input.Session->ResolveDeclarations(1));
	CHECK(Input.Session->AnalyzeBodies(1));
	CHECK(Input.Session->VerifyAST());
	const auto Result = AS_NAMESPACE_QUALIFIER asCDefinitionConsumer().Consume(*Input.Session);
	CHECK(Result.Succeeded());
	CHECK(Result.Definitions->GetIdentityContext().Get() == &Context.Get());
	CHECK(Result.Definitions->FinalizeLayouts() == asEDefinitionResult::Succeeded);
	auto* Samples = static_cast<asCObjectType*>(FindType(*Result.Definitions, "Samples"));
	CHECK(Samples->localProperties[0]->type.GetSizeInMemoryBytes() == 4);
	CHECK(Samples->localProperties[1]->type.GetSizeInMemoryBytes() == 8);
	CHECK(Samples->localProperties[1]->byteOffset == 8);
	CHECK(Samples->size == 16);
}

TEST_CASE("AngelscriptCore.Definitions.DefinitionConsumer.UnfrozenDependenciesCannotEscapeThroughConsumer", "[Definitions][DefinitionConsumer]")
{
	FInput Input(TEXT("class Empty {};"));
	CHECK(Input.Collected);
	CHECK(Input.Session->CloseDeclarationBarrier());
	CHECK(Input.Session->ResolveDeclarations(1));
	CHECK(Input.Session->AnalyzeBodies(1));
	CHECK(Input.Session->VerifyAST());
	TUniquePtr<asCDefinitions> Dependency = MakeUnique<asCDefinitions>();
	TArray<asCDefinitions*> Dependencies{Dependency.Get()};
	const auto Result = AS_NAMESPACE_QUALIFIER asCDefinitionConsumer().Consume(*Input.Session, Dependencies);
	CHECK_FALSE(Result.Succeeded());
	CHECK(Result.Status == AS_NAMESPACE_QUALIFIER asEDefinitionConsumerStatus::InvalidDependency);
	CHECK(Result.Definitions.Get() == nullptr);
}

TEST_CASE("AngelscriptCore.Definitions.DefinitionConsumer.RecoveryInputCannotPublishAnEmptySuccessImage", "[Definitions][DefinitionConsumer]")
{
	FInput Input(TEXT("class Broken { Missing Value; };"));
	CHECK(Input.Session->CloseDeclarationBarrier());
	CHECK_FALSE(Input.Session->ResolveDeclarations(1));
	const auto Result = AS_NAMESPACE_QUALIFIER asCDefinitionConsumer().Consume(*Input.Session);
	CHECK_FALSE(Result.Succeeded());
	CHECK(Result.Definitions.Get() == nullptr);
}
}

