/**
 * @summary Migrated Gameplay DebugCompileFail scenarios (22 cases).
 * @topic Unreal, Gameplay, GameTest, CompileFail
 */

/**
 * @begin conditional-breakpoint-unsupported
 * @summary SetConditionalBreakpoint is a debugger-client feature rather than a script callable, so this program is rejected. C++ compiles it as the module ASCoverageDebug_ConditionalBreakpointUnsupported and expects the diagnostic.
 */
/*
 * The isolated failing program: SetConditionalBreakpoint has no script-facing
 * signature.
 */
void TryConditionalBreakpoint()
{
	SetConditionalBreakpoint("Coverage_DebugAndLogging.as", 15, "Value > 10");
}
/** @end */

/**
 * @begin console-commands-unsupported
 * @summary ConsoleCommand is not exposed to script, so this program is rejected. C++ compiles it as the module ASCoverageDebug_ConsoleCommandsUnsupported and expects the diagnostic to name ConsoleCommand. The CSV Positive label is.
 */
// The isolated failing program: ConsoleCommand has no script-facing signature.
void TryConsoleDebugCommands()
{
	ConsoleCommand("stat fps");
	ConsoleCommand("stat unit");
	ConsoleCommand("stat game");
	ConsoleCommand("stat gpu");
	ConsoleCommand("stat memory");
	ConsoleCommand("stat slow");
	ConsoleCommand("show Collision");
	ConsoleCommand("show Bones");
	ConsoleCommand("show Navmesh");
	ConsoleCommand("show Paths");
}
/** @end */

/**
 * @begin draw-debug-arrow-unsupported
 * @summary The legacy DrawDebugArrow parameter list is not exposed to script, so this program is rejected. C++ compiles it as the module ASCoverageDebug_DrawDebugArrowUnsupported and expects the diagnostic to name DrawDebugArrow.
 */
// The isolated failing program: DrawDebugArrow has no script-facing signature.
void TryArrowParameters()
{
	DrawDebugArrow(FVector(0.0, 0.0, 0.0), FVector(100.0, 0.0, 0.0), 12.0f, FLinearColor::Red, true, 5.0f, 3, 2.0f);
}
/** @end */

/**
 * @begin draw-debug-box-unsupported
 * @summary The legacy DrawDebugBox parameter list is not exposed to script, so this program is rejected. C++ compiles it as the module ASCoverageDebug_DrawDebugBoxUnsupported and expects the diagnostic to name DrawDebugBox.
 */
// The isolated failing program: DrawDebugBox has no script-facing signature.
void TryBoxParameters()
{
	DrawDebugBox(FVector(0.0, 0.0, 0.0), FVector(50.0, 25.0, 10.0), FLinearColor::Yellow, true, 5.0f, 3, 2.0f);
}
/** @end */

/**
 * @begin draw-debug-capsule-unsupported
 * @summary The legacy DrawDebugCapsule parameter list is not exposed to script, so this program is rejected. C++ compiles it as the module ASCoverageDebug_DrawDebugCapsuleUnsupported and expects the diagnostic to name.
 */
// The isolated failing program: DrawDebugCapsule has no script-facing signature.
void TryCapsuleParameters()
{
	DrawDebugCapsule(FVector(0.0, 0.0, 0.0), 88.0f, 34.0f, FQuat::Identity, FLinearColor::Green, true, 5.0f, 3, 2.0f);
}
/** @end */

/**
 * @begin draw-debug-coordinate-system-unsupported
 * @summary The legacy DrawDebugCoordinateSystem parameter list is not exposed to script, so this program is rejected. C++ compiles it as the module ASCoverageDebug_DrawDebugCoordinateSystemUnsupported and expects the diagnostic to.
 */
/*
 * The isolated failing program: DrawDebugCoordinateSystem has no script-facing
 * signature.
 */
void TryCoordinateSystemParameters()
{
	DrawDebugCoordinateSystem(FVector(0.0, 0.0, 0.0), FRotator(0.0, 90.0, 0.0), 25.0f, true, 5.0f, 3, 2.0f);
}
/** @end */

/**
 * @begin draw-debug-line-unsupported
 * @summary The legacy DrawDebugLine parameter list is not exposed to script, so this program is rejected. C++ compiles it as the module ASCoverageDebug_DrawDebugLineUnsupported and expects the diagnostic to name DrawDebugLine.
 */
// The isolated failing program: DrawDebugLine has no script-facing signature.
void TryLineParameters()
{
	DrawDebugLine(FVector(0.0, 0.0, 0.0), FVector(100.0, 0.0, 0.0), FLinearColor::Red, true, 5.0f, 3, 2.0f);
}
/** @end */

/**
 * @begin draw-debug-point-unsupported
 * @summary The legacy DrawDebugPoint parameter list is not exposed to script, so this program is rejected. C++ compiles it as the module ASCoverageDebug_DrawDebugPointUnsupported and expects the diagnostic to name DrawDebugPoint.
 */
// The isolated failing program: DrawDebugPoint has no script-facing signature.
void TryPointParameters()
{
	DrawDebugPoint(FVector(0.0, 0.0, 0.0), 8.0f, FLinearColor::White, true, 5.0f, 3);
}
/** @end */

/**
 * @begin draw-debug-sphere-unsupported
 * @summary The legacy DrawDebugSphere parameter list is not exposed to script, so this program is rejected. C++ compiles it as the module ASCoverageDebug_DrawDebugSphereUnsupported and expects the diagnostic to name.
 */
// The isolated failing program: DrawDebugSphere has no script-facing signature.
void TrySphereParameters()
{
	DrawDebugSphere(FVector(0.0, 0.0, 0.0), 50.0f, 12, FLinearColor::Green, true, 5.0f, 3, 2.0f);
}
/** @end */

/**
 * @begin e-log-verbosity-unsupported
 * @summary The native ELogVerbosity enum is not script-facing, so this program is rejected. C++ compiles it as the module ASCoverageDebug_ELogVerbosityUnsupported and expects the diagnostic to name ELogVerbosity.
 */
// The isolated failing program: ELogVerbosity has no script-facing signature.
int TryNativeVerbosityEnum()
{
	ELogVerbosity Value = ELogVerbosity::VeryVerbose;
	return int(Value);
}
/** @end */

/**
 * @begin fatal-unsupported
 * @summary Fatal is native crash behaviour rather than a script callable, so this program is rejected. C++ compiles it as the module ASCoverageDebug_FatalUnsupported and expects the diagnostic to name Fatal.
 */
// The isolated failing program: Fatal has no script-facing signature.
void TryFatalVerbosity()
{
	Fatal("Coverage fatal");
}
/** @end */

/**
 * @begin ide-breakpoint-unsupported
 * @summary SetBreakpoint is a debugger-client feature rather than a script callable, so this program is rejected. C++ compiles it as the module ASCoverageDebug_IdeBreakpointUnsupported and expects the diagnostic to name.
 */
// The isolated failing program: SetBreakpoint has no script-facing signature.
void TryIdeDebuggerControls()
{
	SetBreakpoint("Coverage_DebugAndLogging.as", 12);
}
/** @end */

/**
 * @begin investigation-workflow-unsupported
 * @summary RecordReproSteps and GitBisect are workflow practices rather than script callables, so this program is rejected. C++ compiles it as the module ASCoverageDebug_InvestigationWorkflowUnsupported and expects the diagnostic.
 */
/*
 * The isolated failing program: RecordReproSteps and GitBisect have no script-facing
 * signatures.
 */
void TryInvestigationWorkflowTools()
{
	RecordReproSteps("Coverage repro");
	GitBisect("bad", "good");
}
/** @end */

/**
 * @begin log-breakpoint-unsupported
 * @summary SetLogBreakpoint is a debugger-client feature rather than a script callable, so this program is rejected. C++ compiles it as the module ASCoverageDebug_LogBreakpointUnsupported and expects the diagnostic to name.
 */
// The isolated failing program: SetLogBreakpoint has no script-facing signature.
void TryLogBreakpoint()
{
	SetLogBreakpoint("Coverage_DebugAndLogging.as", 16, "Value={Value}");
}
/** @end */

/**
 * @begin missing-symbol-boundary
 * @summary A call to a symbol that is never declared, which must stay a deterministic compile-failure boundary. C++ compiles this as the module ASCoverageErrorHandling_MissingSymbolBoundary and expects the diagnostic to name.
 */
// The isolated failing program: the missing symbol has no declaration to bind to.
int TriggerMissingSymbolCompileFailure()
{
	return MissingCoverageBoundarySymbol();
}
/** @end */

/**
 * @begin reference-tools-unsupported
 * @summary OpenReferenceViewer and ObjRefs are editor reference tools rather than script callables, so this program is rejected. C++ compiles it as the module ASCoverageDebug_ReferenceToolsUnsupported and expects the diagnostic to.
 */
/*
 * The isolated failing program: the editor reference tools have no script-facing
 * signatures.
 */
void TryReferenceTools(UObject Object)
{
	OpenReferenceViewer(Object);
	ObjRefs(Object);
}
/** @end */

/**
 * @begin scope-cycle-counter-unsupported
 * @summary The native SCOPE_CYCLE_COUNTER macro is not visible to script, so this program is rejected. C++ compiles it as the module ASCoverageDebug_ScopeCycleCounterUnsupported and expects the diagnostic to name the stat it.
 */
/*
 * The isolated failing program: the SCOPE_CYCLE_COUNTER macro has no script-facing
 * signature.
 */
void TryNativeProfilerMacro()
{
	SCOPE_CYCLE_COUNTER(STAT_CoverageDebugAndLogging);
}
/** @end */

/**
 * @begin step-controls-unsupported
 * @summary StepOver, StepInto and StepOut are driven by the debugger client rather than being script callables, so this program is rejected. C++ compiles it as the module ASCoverageDebug_StepControlsUnsupported and expects the.
 */
/*
 * The isolated failing program: the stepping controls have no script-facing
 * signatures.
 */
void TryStepControls()
{
	StepOver();
	StepInto();
	StepOut();
}
/** @end */

/**
 * @begin syntax-boundary
 * @summary A missing semicolon, which must stay a deterministic compile-failure boundary. C++ compiles this as the module ASCoverageErrorHandling_SyntaxBoundary and expects the diagnostic to report the expected token.
 */
// The isolated failing program: the declaration is missing its terminating semicolon.
int TriggerSyntaxCompileFailure()
{
	int Value = 12
	return Value;
}
/** @end */

/**
 * @begin unsupported-error-payload-boundary
 * @summary A nested container used as an error payload, which must stay a deterministic compile-failure boundary. C++ compiles this as the module ASCoverageErrorHandling_UnsupportedErrorPayloadBoundary and expects the diagnostic to.
 * @topic Deferred
 */
// The isolated failing program: a TArray of TMap cannot be declared.
class FCoverageErrorPayload
{
	TArray<TMap<int, FString>> Details;
}
/** @end */

/**
 * @begin verbose-unsupported
 * @summary Verbose and VeryVerbose are native log levels rather than script helpers, so this program is rejected. C++ compiles it as the module ASCoverageDebug_VerboseUnsupported and expects the diagnostic to name Verbose.
 */
/*
 * The isolated failing program: Verbose and VeryVerbose have no script-facing
 * signatures.
 */
void TryVerboseVerbosity()
{
	Verbose("Coverage verbose");
	VeryVerbose("Coverage very verbose");
}
/** @end */

/**
 * @begin watch-immediate-unsupported
 * @summary Watch and EvaluateImmediate are debugger-client features rather than script callables, so this program is rejected. C++ compiles it as the module ASCoverageDebug_WatchImmediateUnsupported and expects the diagnostic to.
 */
/*
 * The isolated failing program: Watch and EvaluateImmediate have no script-facing
 * signatures.
 */
void TryWatchAndImmediate()
{
	Watch("Value");
	EvaluateImmediate("Value + 1");
}
/** @end */
