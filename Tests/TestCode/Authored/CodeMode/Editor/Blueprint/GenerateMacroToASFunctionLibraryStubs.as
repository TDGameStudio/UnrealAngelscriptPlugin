/**
 * @version v1
 * @summary Extracts pin signatures from convertible Blueprint MacroLibrary graphs and generates AngelScript UFUNCTION stub declarations.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 * @topic Cap:ClangAutoBind
 *
 * generate-macro-to-as-function-library-stubs
 */
/**
 * @begin generate-macro-to-as-function-library-stubs
 * @summary Reads UK2Node_Tunnel input and output pin types from a Blueprint MacroLibrary and synthesizes AngelScript UFUNCTION migration stubs.
 * @topic CodeMode
 */
FString TargetMacroLibPath = "/Game/Core/Macros/ML_GameplayHelpers.ML_GameplayHelpers";
UBlueprint MacroBP = Cast<UBlueprint>(StaticLoadObject(UBlueprint::StaticClass(), nullptr, TargetMacroLibPath));

int32 GeneratedStubCount = 0;
FJsonArray StubManifest;

if (MacroBP != nullptr && MacroBP.BlueprintType == BPTYPE_MacroLibrary)
{
	for (int32 MIdx = 0; MIdx < MacroBP.MacroGraphs.Num(); ++MIdx)
	{
		UEdGraph MacroGraph = MacroBP.MacroGraphs[MIdx];
		if (MacroGraph == nullptr)
		{
			continue;
		}

		bool bHasWildcard = false;
		bool bPure = true;
		FString ParamList = "";
		FString ReturnType = "void";

		for (int32 NIdx = 0; NIdx < MacroGraph.Nodes.Num(); ++NIdx)
		{
			UK2Node_Tunnel Tunnel = Cast<UK2Node_Tunnel>(MacroGraph.Nodes[NIdx]);
			if (Tunnel == nullptr)
			{
				continue;
			}

			for (int32 PIdx = 0; PIdx < Tunnel.Pins.Num(); ++PIdx)
			{
				UEdGraphPin Pin = Tunnel.Pins[PIdx];
				if (Pin.PinType.PinCategory == FName("wildcard"))
				{
					bHasWildcard = true;
				}
				if (Pin.PinType.PinCategory == FName("exec"))
				{
					bPure = false;
					continue;
				}

				FString PinTypeName = Pin.PinType.PinCategory.ToString();
				if (Pin.PinType.PinSubCategoryObject != nullptr)
				{
					PinTypeName = Pin.PinType.PinSubCategoryObject.GetName();
				}

				if (Tunnel.bCanHaveOutputs)
				{
					if (!ParamList.IsEmpty())
					{
						ParamList += ", ";
					}
					ParamList += FString::Format("{} {}", PinTypeName, Pin.PinName);
				}
				else if (Tunnel.bCanHaveInputs)
				{
					if (ReturnType == "void")
					{
						ReturnType = PinTypeName;
					}
					else
					{
						if (!ParamList.IsEmpty())
						{
							ParamList += ", ";
						}
						ParamList += FString::Format("{}& {}", PinTypeName, Pin.PinName);
					}
				}
			}
		}

		if (bHasWildcard)
		{
			continue;
		}

		FString Specifier = bPure ? "UFUNCTION(BlueprintPure)" : "UFUNCTION(BlueprintCallable)";
		FString StubLine = FString::Format("{} {} {}({})", Specifier, ReturnType, MacroGraph.GetName(), ParamList);
		GeneratedStubCount += 1;

		FJsonObject Entry;
		Entry.SetStringField("macroName", MacroGraph.GetName());
		Entry.SetBoolField("isPure", bPure);
		Entry.SetStringField("asSignatureStub", StubLine);
		StubManifest.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("sourceMacroLibrary", TargetMacroLibPath);
Report.SetNumberField("generatedStubCount", GeneratedStubCount);
Report.SetArrayField("stubs", StubManifest);

UE_LOGFMT(LogAngelscript, Log, "Generated {} AngelScript UFUNCTION stubs from {}.", GeneratedStubCount, TargetMacroLibPath);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
