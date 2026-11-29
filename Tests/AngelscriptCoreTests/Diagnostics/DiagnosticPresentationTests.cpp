#include "TestHarness.h"
#include "NativeEngineTestSupport.h"

#include "frontend/Basic/as_diagnostics.h"
#include "frontend/Basic/as_source_position_codec.h"

#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

TEST_CASE("AngelscriptCore.Diagnostics.DiagnosticsPresentation.IndependentPresentationOracle", "[Diagnostics][DiagnosticsPresentation]")
{
	AS_NAMESPACE_QUALIFIER asCSourceFileID FileID;
	const AS_NAMESPACE_QUALIFIER asCSourceManager Manager =
		AngelscriptNativeEngineTest::MakeSourceManager(
			TEXT("A.as"),
			TEXT("int Count=1; Cout;"),
			&FileID);
	AS_NAMESPACE_QUALIFIER asCDiagnosticsEngine Engine(Manager);
	AS_NAMESPACE_QUALIFIER asCDiagnosticFragment Fragment = Engine.CreateFragment(TEXT("sema"));
	AS_NAMESPACE_QUALIFIER asSDiagnosticGroup Group;
	Group.Primary.DiagnosticID = static_cast<asUINT>(
		AS_NAMESPACE_QUALIFIER asEDiagnosticCatalogID::UnresolvedReference);
	Group.Primary.PrimaryRange = Manager.MakeRange(FileID, 13, 17);
	Group.Primary.Arguments.Add(AS_NAMESPACE_QUALIFIER asSDiagnosticArgument::FromText(TEXT("Cout")));
	AS_NAMESPACE_QUALIFIER asSDiagnosticRecord Note;
	Note.DiagnosticID = static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asEDiagnosticCatalogID::DidYouMean);
	Note.PrimaryRange = Manager.MakeRange(FileID, 4, 9);
	Note.Arguments.Add(AS_NAMESPACE_QUALIFIER asSDiagnosticArgument::FromText(TEXT("Count")));
	Group.Notes.Add(Note);
	uint64 Revision = 0;
	CHECK(Manager.TryGetContentRevision(FileID, Revision));
	AS_NAMESPACE_QUALIFIER asSDiagnosticFixAlternative First;
	First.Title = TEXT("Count");
	AS_NAMESPACE_QUALIFIER asSSourceEdit Replace;
	Replace.LogicalSourceKey = TEXT("A.as");
	Replace.ExpectedRevision = 9007199254740993ull;
	Replace.Range = Manager.MakeRange(FileID, 13, 17);
	Replace.ReplacementUtf8 = { 'C', 'o', 'u', 'n', 't' };
	First.SourceEdits.Add(Replace);
	AS_NAMESPACE_QUALIFIER asSDiagnosticFixAlternative Second;
	Second.Title = TEXT("semicolon");
	AS_NAMESPACE_QUALIFIER asSSourceEdit Semi;
	Semi.LogicalSourceKey = TEXT("A.as");
	Semi.ExpectedRevision = 9007199254740993ull;
	Semi.Range = Manager.MakeRange(FileID, 18, 18);
	Second.SourceEdits.Add(Semi);
	Group.Fixes.Add(First);
	Group.Fixes.Add(Second);
	CHECK(Fragment.ReportGroup(MoveTemp(Group)));
	CHECK(Engine.Submit(MoveTemp(Fragment)));

	const TSharedRef<const AS_NAMESPACE_QUALIFIER asCDiagnosticResult, ESPMode::ThreadSafe> Result =
		Engine.CaptureResult();
	const AS_NAMESPACE_QUALIFIER asCDiagnosticRenderer Renderer;
	const FString Text = Renderer.Format(*Result, 0);
	const FString Expected = FString(TEXT(
		"A.as:1:14: error: unresolved reference 'Cout'\n"
		"int Count=1; Cout;\n"
		"             ^~~~\n"
		"A.as:1:5: note: did you mean 'Count'?\n"
		"int Count=1; Cout;\n"
		"    ^~~~~"));
	CHECK((Text) == (Expected));

	const FString Json = Renderer.SerializeJson(*Result);
	TSharedPtr<FJsonObject> Root;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Json);
	CHECK((FJsonSerializer::Deserialize(Reader, Root) && Root.IsValid()));
	CHECK((Root->GetStringField(TEXT("version"))) == (FString(TEXT("diagnostic-v1"))));
	const TArray<TSharedPtr<FJsonValue>>* Groups = nullptr;
	CHECK((Root->TryGetArrayField(TEXT("groups"), Groups) && Groups && Groups->Num() == 1));
	const TSharedPtr<FJsonObject> GroupObject = (*Groups)[0]->AsObject();
	CHECK(GroupObject.IsValid());
	CHECK(GroupObject->GetNumberField(TEXT("id")) == 4003.0);
	CHECK((GroupObject->GetArrayField(TEXT("arguments"))[0]->AsObject()->GetStringField(TEXT("text"))) == (FString(TEXT("Cout"))));
	REQUIRE((GroupObject->GetArrayField(TEXT("notes")).Num()) == (1));
	CHECK((GroupObject->GetArrayField(TEXT("notes"))[0]->AsObject()->GetArrayField(TEXT("arguments"))[0]->AsObject()->GetStringField(TEXT("text"))) == (FString(TEXT("Count"))));
	const TArray<TSharedPtr<FJsonValue>> Fixes = GroupObject->GetArrayField(TEXT("fixes"));
	REQUIRE((Fixes.Num()) == (2));
	CHECK((Fixes[0]->AsObject()->GetArrayField(TEXT("edits"))[0]->AsObject()->GetStringField(TEXT("revision"))) == (FString(TEXT("9007199254740993"))));
	CHECK((Fixes[0]->AsObject()->GetArrayField(TEXT("edits"))[0]->AsObject()->GetStringField(TEXT("replacement"))) == (FString(TEXT("436F756E74"))));
	(void)Revision;
}

TEST_CASE("AngelscriptCore.Diagnostics.DiagnosticsPresentation.AcceptedPresentationBoundaries", "[Diagnostics][DiagnosticsPresentation]")
{
	const uint8 Bytes[] = {
		0x41, 0xE4, 0xB8, 0xAD, 0xF0, 0x9F, 0x98, 0x80, 0x0D, 0x0A, 0x5A};
	AS_NAMESPACE_QUALIFIER asCSourceFileID FileID;
	const AS_NAMESPACE_QUALIFIER asCSourceManager Manager =
		AngelscriptNativeEngineTest::MakeSourceManagerFromBytes(
			TEXT("U.as"),
			MakeArrayView(Bytes),
			&FileID);
	const AS_NAMESPACE_QUALIFIER asCSourcePositionCodec Codec(Manager);
	int32 Line = 0;
	int32 Column = 0;
	CHECK(Codec.ByteToPosition(Manager.MakeLocation(FileID, 8), false, Line, Column));
	CHECK((Line) == (0));
	CHECK((Column) == (8));
	CHECK(Codec.ByteToPosition(Manager.MakeLocation(FileID, 8), true, Line, Column));
	CHECK((Line) == (0));
	CHECK((Column) == (4));
	CHECK(Codec.ByteToPosition(Manager.MakeLocation(FileID, 10), true, Line, Column));
	CHECK((Line) == (1));
	CHECK((Column) == (0));
	CHECK(Codec.ByteToPosition(Manager.MakeLocation(FileID, 11), true, Line, Column));
	CHECK((Line) == (1));
	CHECK((Column) == (1));
	CHECK_FALSE(Codec.ByteToPosition(Manager.MakeLocation(FileID, 9), true, Line, Column));
	AS_NAMESPACE_QUALIFIER asCSourceLocation Rejected;
	CHECK_FALSE(Codec.PositionToByte(FileID, 0, 3, true, Rejected));

	AS_NAMESPACE_QUALIFIER asCDiagnosticsEngine Engine(Manager);
	AS_NAMESPACE_QUALIFIER asCDiagnosticFragment Fragment = Engine.CreateFragment(TEXT("driver"));
	Fragment.DiagUnlocated(static_cast<asUINT>(
		AS_NAMESPACE_QUALIFIER asEDiagnosticCatalogID::InputAdmission))
		<< FStringView(TEXT("source-less"));
	Engine.Submit(MoveTemp(Fragment));
	const AS_NAMESPACE_QUALIFIER asCDiagnosticRenderer Renderer;
	const FString Text = Renderer.Format(*Engine.CaptureResult(), 0);
	CHECK(Text.StartsWith(TEXT("error:")));
	CHECK_FALSE(Text.Contains(TEXT(":1:")));
}
