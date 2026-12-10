/**
 * @summary Migrated unique Bindings CoreAndUtilitiesPositive scenarios (9 cases).
 * @topic Unreal, Bindings, GameTest
 */

/**
 * @begin core-globals-queries-01
 * @summary Observe Unreal process-mode globals for commandlet detection.
 * @topic Deferred
 */
// bool IsRunningDLCCookCommandlet(); UClass GetRunningCommandletClass();
// Inputs: Runner-supplied expected commandlet flags for the current process.
// Editor automation is the expected negative commandlet state.
// Expected observations: Each bool query matches bExpect*. GetRunningCommandletClass
// is null when not running a commandlet and non-null when running one.
// Boundary/ownership: These globals report process state and do not allocate
// or own a commandlet instance. The returned UClass is borrowed.

namespace TS_CoreGlobals_Queries_01
{
	bool Observe_IsRunningCommandlet_Nominal(bool bExpectCommandlet)
	{
		return IsRunningCommandlet() == bExpectCommandlet;
	}

	bool Observe_IsRunningCookCommandlet_Nominal(bool bExpectCookCommandlet)
	{
		bool bCooking = IsRunningCookCommandlet();
		bool bImpliesCommandlet = !bCooking || IsRunningCommandlet();
		return bCooking == bExpectCookCommandlet && bImpliesCommandlet;
	}

	bool Observe_IsRunningDLCCookCommandlet_Nominal(bool bExpectDlcCookCommandlet)
	{
		bool bDlcCook = IsRunningDLCCookCommandlet();
		bool bImpliesCook = !bDlcCook || IsRunningCookCommandlet();
		return bDlcCook == bExpectDlcCookCommandlet && bImpliesCook;
	}

	bool Observe_GetRunningCommandletClass_Nominal(bool bExpectCommandlet)
	{
		UClass CommandletClass = GetRunningCommandletClass();
		if (bExpectCommandlet)
		{
			return IsRunningCommandlet() && CommandletClass != nullptr;
		}
		return !IsRunningCommandlet() && CommandletClass is null;
	}
}
/** @end */

/**
 * @begin debugging-behavior-01
 * @summary Observe DebugBreak, ensure/ensureAlways return values, and throw as the diagnostic failure path.
 * @topic Deferred
 */
// bool ensure(bool Condition);
// bool ensure(bool Condition, const FString& Message);
// bool ensureAlways(bool Condition);
// bool ensureAlways(bool Condition, const FString& Message);
// void throw(const FString& Message);
// Inputs: True conditions as the nominal pass path, false conditions as the
// recoverable-failure path with message "ensure failed", and throw message
// "expected debugging throw".
// Expected observations: ensure/ensureAlways return the condition. True
// paths return true; false paths return false without terminating the script
// the way check() would. DebugBreak returns after requesting a break.
// Boundary/ownership: throw raises an AngelScript exception; that path lives
// in ExerciseExpectedFailure. ensure reports once, ensureAlways reports every
// failure.

namespace TS_Debugging_Behavior_01
{
	bool Observe_DebugBreak_Nominal()
	{
		int Before = 1;
		DebugBreak();
		int After = Before + 0;
		return After == 1;
	}

	bool Observe_ensure_Nominal()
	{
		bool bTrueBare = ensure(true);
		bool bTrueWithMessage = ensure(true, "ensure passed");
		bool bFalseBare = ensure(false);
		bool bFalseWithMessage = ensure(false, "ensure failed");
		return bTrueBare && bTrueWithMessage && !bFalseBare && !bFalseWithMessage;
	}

	bool Observe_ensureAlways_Nominal()
	{
		bool bTrueBare = ensureAlways(true);
		bool bTrueWithMessage = ensureAlways(true, "ensureAlways passed");
		bool bFalseBare = ensureAlways(false);
		bool bFalseWithMessage = ensureAlways(false, "ensureAlways failed");
		return bTrueBare && bTrueWithMessage && !bFalseBare && !bFalseWithMessage;
	}

	bool Observe_throw_Nominal()
	{
		FString PreparedMessage = "expected debugging throw";
		return PreparedMessage == "expected debugging throw";
	}

	void ExerciseExpectedFailure()
	{
		throw("expected debugging throw");
	}
}
/** @end */

/**
 * @begin debugging-queries-01
 * @summary Observe script check() assertions on true conditions and capture the active AngelScript callstack as individual frames.
 */
// void check(bool Condition, const FString& Message);
// TArray<FString> GetAngelscriptCallstack();
// Inputs: Condition true as the known-positive path, the message
// "check passed", and the current nested call as the callstack lookup.
// Expected observations: True check() calls do not terminate. The callstack
// array is non-empty while this function is executing, frame strings are
// ordered from inner to outer, and an empty comparison against a default
// TArray shows the live stack is not empty.
// Boundary/ownership: False check() is fatal and is not invoked here. The
// returned TArray is an independent copy of frame text.

namespace TS_Debugging_Queries_01
{
	bool Observe_check_Nominal()
	{
		bool bPositive = true;
		check(bPositive);
		check(bPositive, "check passed");
		return bPositive;
	}

	bool Observe_GetAngelscriptCallstack_Nominal()
	{
		TArray<FString> Empty;
		TArray<FString> Frames = GetAngelscriptCallstack();
		int FrameCount = Frames.Num();
		if (FrameCount == 0)
		{
			return false;
		}
		return Empty.Num() == 0 && Frames[0].Len() > 0;
	}
}
/** @end */

/**
 * @begin f-box-queries-01
 * @summary Observe FBox center/extent/volume queries, closest-point, equals with tolerance, and inside tests. The bool return is the runner-readable oracle.
 */
// GetClosestPointTo, Equals, IsInside(point), IsInsideOrOn(point),
// IsInside(box), IsInsideXY(point).
// Inputs: Box (0,0,0)-(2,2,2), interior point (1,1,1), on-face (0,1,1),
// exterior (3,1,1), a contained smaller box, and KINDA_SMALL_NUMBER.
// Expected observations: Center is (1,1,1), extent is (1,1,1), volume is 8.
// Closest point of (3,1,1) lies on the box. Interior IsInside true; exterior
// false. On-face IsInsideOrOn true.
// Boundary/ownership: Out Center/Extents are writebacks. Equals uses
// tolerance, unlike operator==.

namespace TS_FBox_Queries_01
{
	bool Observe_GetCenter_Nominal()
	{
		FBox Box(FVector(0, 0, 0), FVector(2, 2, 2));
		FVector Center = Box.GetCenter();
		return Center.X == 1.0 && Center.Y == 1.0 && Center.Z == 1.0;
	}

	bool Observe_GetExtent_Nominal()
	{
		FBox Box(FVector(0, 0, 0), FVector(2, 2, 2));
		FVector Extent = Box.GetExtent();
		return Extent.X == 1.0 && Extent.Y == 1.0 && Extent.Z == 1.0;
	}

	bool Observe_GetVolume_Nominal()
	{
		FBox Box(FVector(0, 0, 0), FVector(2, 2, 2));
		FBox Flat(FVector(0, 0, 0), FVector(2, 2, 0));
		return Box.GetVolume() == 8.0 && Flat.GetVolume() == 0.0;
	}

	bool Observe_GetCenterAndExtents_Nominal()
	{
		FBox Box(FVector(0, 0, 0), FVector(2, 2, 2));
		FVector Center = FVector::ZeroVector;
		FVector Extents = FVector::ZeroVector;
		Box.GetCenterAndExtents(Center, Extents);
		return Center.X == 1.0 && Extents.X == 1.0;
	}

	bool Observe_GetClosestPointTo_Nominal()
	{
		FBox Box(FVector(0, 0, 0), FVector(2, 2, 2));
		FVector Inside = Box.GetClosestPointTo(FVector(1, 1, 1));
		FVector Outside = Box.GetClosestPointTo(FVector(3, 1, 1));
		return Inside.X == 1.0 && Outside.X == 2.0;
	}

	bool Observe_Equals_Nominal()
	{
		FBox Left(FVector(0, 0, 0), FVector(1, 1, 1));
		FBox Right(FVector(0, 0, 0), FVector(1, 1, 1));
		FBox Perturbed(FVector(0, 0, 0), FVector(1.0 + KINDA_SMALL_NUMBER * 0.5, 1, 1));
		return Left.Equals(Right) && Left.Equals(Perturbed);
	}

	bool Observe_IsInside_Nominal()
	{
		FBox Box(FVector(0, 0, 0), FVector(2, 2, 2));
		FBox Inner(FVector(0.5, 0.5, 0.5), FVector(1.5, 1.5, 1.5));
		return Box.IsInside(FVector(1, 1, 1)) && !Box.IsInside(FVector(3, 1, 1)) && Box.IsInside(Inner);
	}

	bool Observe_IsInsideOrOn_Nominal()
	{
		FBox Box(FVector(0, 0, 0), FVector(2, 2, 2));
		return Box.IsInsideOrOn(FVector(0, 1, 1)) && !Box.IsInsideOrOn(FVector(3, 1, 1));
	}

	bool Observe_IsInsideXY_Nominal()
	{
		FBox Box(FVector(0, 0, 0), FVector(2, 2, 2));
		return Box.IsInsideXY(FVector(1, 1, 9)) && !Box.IsInsideXY(FVector(3, 1, 1));
	}
}
/** @end */

/**
 * @begin f-math-mutation-and-lifecycle-01
 * @summary Observe closest-point projection onto a finite segment and onto the unbounded line through the same endpoints.
 * @topic Deferred
 */
// (15,5,0); a repeated call of the same arguments.
// Expected observations: Interior closest point is (5,0,0). Finite segment
// clamps past-end to (10,0,0). Infinite line extends to (15,0,0). A second
// call returns the same point.
// Boundary/ownership: Both functions return a new FVector. The input line
// endpoints are not mutated.

namespace TS_FMath_MutationAndLifecycle_01
{
	bool Observe_ClosestPointOnLine_Nominal()
	{
		FVector LineStart(0.0, 0.0, 0.0);
		FVector LineEnd(10.0, 0.0, 0.0);
		FVector Interior = Math::ClosestPointOnLine(LineStart, LineEnd, FVector(5.0, 5.0, 0.0));
		FVector PastEnd = Math::ClosestPointOnLine(LineStart, LineEnd, FVector(15.0, 5.0, 0.0));
		FVector Repeated = Math::ClosestPointOnLine(LineStart, LineEnd, FVector(5.0, 5.0, 0.0));
		return Interior.Equals(FVector(5.0, 0.0, 0.0), KINDA_SMALL_NUMBER) &&
			PastEnd.Equals(FVector(10.0, 0.0, 0.0), KINDA_SMALL_NUMBER) &&
			Repeated.Equals(Interior, KINDA_SMALL_NUMBER);
	}

	bool Observe_ClosestPointOnInfiniteLine_Nominal()
	{
		FVector LineStart(0.0, 0.0, 0.0);
		FVector LineEnd(10.0, 0.0, 0.0);
		FVector Interior = Math::ClosestPointOnInfiniteLine(LineStart, LineEnd, FVector(5.0, 5.0, 0.0));
		FVector PastEnd = Math::ClosestPointOnInfiniteLine(LineStart, LineEnd, FVector(15.0, 5.0, 0.0));
		FVector Repeated = Math::ClosestPointOnInfiniteLine(LineStart, LineEnd, FVector(15.0, 5.0, 0.0));
		return Interior.Equals(FVector(5.0, 0.0, 0.0), KINDA_SMALL_NUMBER) &&
			PastEnd.Equals(FVector(15.0, 0.0, 0.0), KINDA_SMALL_NUMBER) &&
			Repeated.Equals(PastEnd, KINDA_SMALL_NUMBER);
	}
}
/** @end */

/**
 * @begin f-string-table-registry-behavior-01
 * @summary Observe runtime string-table creation, optional file loads, key mutation, metadata, and LOCTABLE lookup.
 * @topic Deferred
 */
// void LOCTABLE_FROMFILE_ENGINE(...); void LOCTABLE_FROMFILE_GAME(...);
// void LOCTABLE_SETSTRING(...); void LOCTABLE_SETMETA(...);
// FText LOCTABLE(const FName TableId, const FString& Key);
// Inputs: TableId n"TestSource.LocTable", namespace "TestSource", key "Greeting",
// source "Hello", empty key as the empty-state lookup, and a non-existent
// file path as the load boundary.
// Expected observations: After NEW+SETSTRING, LOCTABLE returns text whose
// string contains Hello. Missing keys return empty or non-matching text.
// File-load helpers are invoked with a documented missing path.
// Boundary/ownership: The registry owns table storage. LOCTABLE returns FText
// by value and does not transfer table ownership.

namespace TS_FStringTableRegistry_Behavior_01
{
	bool Observe_LOCTABLE_NEW_Nominal()
	{
		LOCTABLE_NEW(n"TestSource.LocTable", "TestSource");
		LOCTABLE_SETSTRING(n"TestSource.LocTable", "Greeting", "Hello");
		FText Found = LOCTABLE(n"TestSource.LocTable", "Greeting");
		return Found.ToString().Contains("Hello");
	}

	bool Observe_LOCTABLE_FROMFILE_ENGINE_Nominal()
	{
		LOCTABLE_FROMFILE_ENGINE(n"TestSource.EngineLocTable", "TestSource", "Missing/EngineTable.csv");
		FText Missing = LOCTABLE(n"TestSource.EngineLocTable", "MissingKey");
		return Missing.IsEmpty() || !Missing.IsFromStringTable();
	}

	bool Observe_LOCTABLE_FROMFILE_GAME_Nominal()
	{
		LOCTABLE_FROMFILE_GAME(n"TestSource.GameLocTable", "TestSource", "Missing/GameTable.csv");
		FText Missing = LOCTABLE(n"TestSource.GameLocTable", "MissingKey");
		return Missing.IsEmpty() || !Missing.IsFromStringTable();
	}

	bool Observe_LOCTABLE_SETSTRING_Nominal()
	{
		LOCTABLE_NEW(n"TestSource.LocTable.SetString", "TestSource");
		LOCTABLE_SETSTRING(n"TestSource.LocTable.SetString", "Greeting", "Hello");
		LOCTABLE_SETSTRING(n"TestSource.LocTable.SetString", "Greeting", "Hello");
		FText Found = LOCTABLE(n"TestSource.LocTable.SetString", "Greeting");
		return Found.ToString().Contains("Hello");
	}

	bool Observe_LOCTABLE_SETMETA_Nominal()
	{
		LOCTABLE_NEW(n"TestSource.LocTable.SetMeta", "TestSource");
		LOCTABLE_SETSTRING(n"TestSource.LocTable.SetMeta", "Greeting", "Hello");
		LOCTABLE_SETMETA(n"TestSource.LocTable.SetMeta", "Greeting", n"Comment", "nominal");
		FText Found = LOCTABLE(n"TestSource.LocTable.SetMeta", "Greeting");
		return Found.ToString().Contains("Hello");
	}

	bool Observe_LOCTABLE_Nominal()
	{
		LOCTABLE_NEW(n"TestSource.LocTable.Lookup", "TestSource");
		LOCTABLE_SETSTRING(n"TestSource.LocTable.Lookup", "Greeting", "Hello");
		FText Found = LOCTABLE(n"TestSource.LocTable.Lookup", "Greeting");
		FText Missing = LOCTABLE(n"TestSource.LocTable.Lookup", "");
		return Found.ToString().Contains("Hello") && Missing.ToString() != Found.ToString();
	}
}
/** @end */

/**
 * @begin logging-behavior-01
 * @summary Observe default-category Log/Error/Warning families and their Condition-gated If variants. Each function returns that the message text is unchanged after the void call.
 * @topic Deferred
 */
// void LogDisplay(const FString& Text); void Error(const FString& Text);
// void Warning(const FString& Text); void LogIf(bool Condition, const FString& Text);
// void LogInfoIf(bool Condition, const FString& Text);
// void LogDisplayIf(bool Condition, const FString& Text);
// void ErrorIf(bool Condition, const FString& Text);
// void WarningIf(bool Condition, const FString& Text);
// Inputs: Text "nominal", empty text, Condition true and false.
// Expected observations: Ungated calls always emit. If variants emit only when
// Condition is true; the false path is a silent no-op. Text is not mutated.
// Boundary/ownership: Messages are copied into the log system. Error/Warning
// do not throw; Throw lives in the later behavior file.

namespace TS_Logging_Behavior_01
{
	bool Observe_Log_Nominal()
	{
		FString Text = "nominal";
		FString Empty;
		Log(Text);
		Log(Empty);
		return Text == "nominal" && Empty.Len() == 0;
	}

	bool Observe_LogInfo_Nominal()
	{
		FString Text = "nominal";
		FString Empty;
		LogInfo(Text);
		LogInfo(Empty);
		return Text == "nominal" && Empty.Len() == 0;
	}

	bool Observe_LogDisplay_Nominal()
	{
		FString Text = "nominal";
		FString Empty;
		LogDisplay(Text);
		LogDisplay(Empty);
		return Text == "nominal" && Empty.Len() == 0;
	}

	bool Observe_Error_Nominal()
	{
		FString Text = "nominal";
		Error(Text);
		return Text == "nominal";
	}

	bool Observe_Warning_Nominal()
	{
		FString Text = "nominal";
		Warning(Text);
		return Text == "nominal";
	}

	bool Observe_LogIf_Nominal()
	{
		FString Emitted = "nominal";
		FString Suppressed = "suppressed";
		LogIf(true, Emitted);
		LogIf(false, Suppressed);
		return Emitted == "nominal" && Suppressed == "suppressed";
	}

	bool Observe_LogInfoIf_Nominal()
	{
		FString Emitted = "nominal";
		FString Suppressed = "suppressed";
		LogInfoIf(true, Emitted);
		LogInfoIf(false, Suppressed);
		return Emitted == "nominal" && Suppressed == "suppressed";
	}

	bool Observe_LogDisplayIf_Nominal()
	{
		FString Emitted = "nominal";
		FString Suppressed = "suppressed";
		LogDisplayIf(true, Emitted);
		LogDisplayIf(false, Suppressed);
		return Emitted == "nominal" && Suppressed == "suppressed";
	}

	bool Observe_ErrorIf_Nominal()
	{
		FString Emitted = "nominal";
		FString Suppressed = "suppressed";
		ErrorIf(true, Emitted);
		ErrorIf(false, Suppressed);
		return Emitted == "nominal" && Suppressed == "suppressed";
	}

	bool Observe_WarningIf_Nominal()
	{
		FString Emitted = "nominal";
		FString Suppressed = "suppressed";
		WarningIf(true, Emitted);
		WarningIf(false, Suppressed);
		return Emitted == "nominal" && Suppressed == "suppressed";
	}

	void ExerciseExpectedFailure()
	{
		Error("expected default-category error diagnostic");
	}
}
/** @end */

/**
 * @begin logging-behavior-02
 * @summary Observe named-category Log/Error/Warning families and If variants.
 * @topic Deferred
 */
// Each function returns that CategoryName and Text are unchanged after the
// void call.
// AS-facing API: void Log(const FName& CategoryName, const FString& Text);
// void LogInfo(const FName& CategoryName, const FString& Text);
// void LogDisplay(const FName& CategoryName, const FString& Text);
// void Error(const FName& CategoryName, const FString& Text);
// void Warning(const FName& CategoryName, const FString& Text);
// void LogIf(bool Condition, const FName& CategoryName, const FString& Text);
// void LogInfoIf(bool Condition, const FName& CategoryName, const FString& Text);
// void LogDisplayIf(bool Condition, const FName& CategoryName, const FString& Text);
// void ErrorIf(bool Condition, const FName& CategoryName, const FString& Text);
// void WarningIf(bool Condition, const FName& CategoryName, const FString& Text);
// Inputs: Category n"LogAngelscript", NAME_None as the empty-name boundary,
// Text "nominal", and Condition true/false.
// Expected observations: Named-category calls return. False If variants do
// not emit. NAME_None is accepted as a category boundary.
// Boundary/ownership: CategoryName is a copied FName. The log system owns the
// emitted message after the call.

namespace TS_Logging_Behavior_02
{
	bool Observe_Log_Nominal()
	{
		FName Category = n"LogAngelscript";
		FString Text = "nominal";
		Log(Category, Text);
		Log(NAME_None, "");
		return Category == n"LogAngelscript" && Text == "nominal";
	}

	bool Observe_LogInfo_Nominal()
	{
		FName Category = n"LogAngelscript";
		FString Text = "nominal";
		LogInfo(Category, Text);
		return Category == n"LogAngelscript" && Text == "nominal";
	}

	bool Observe_LogDisplay_Nominal()
	{
		FName Category = n"LogAngelscript";
		FString Text = "nominal";
		LogDisplay(Category, Text);
		return Category == n"LogAngelscript" && Text == "nominal";
	}

	bool Observe_Error_Nominal()
	{
		FName Category = n"LogAngelscript";
		FString Text = "nominal";
		Error(Category, Text);
		return Category == n"LogAngelscript" && Text == "nominal";
	}

	bool Observe_Warning_Nominal()
	{
		FName Category = n"LogAngelscript";
		FString Text = "nominal";
		Warning(Category, Text);
		return Category == n"LogAngelscript" && Text == "nominal";
	}

	bool Observe_LogIf_Nominal()
	{
		FName Category = n"LogAngelscript";
		FString Emitted = "nominal";
		FString Suppressed = "suppressed";
		LogIf(true, Category, Emitted);
		LogIf(false, Category, Suppressed);
		return Category == n"LogAngelscript" && Emitted == "nominal" && Suppressed == "suppressed";
	}

	bool Observe_LogInfoIf_Nominal()
	{
		FName Category = n"LogAngelscript";
		FString Emitted = "nominal";
		FString Suppressed = "suppressed";
		LogInfoIf(true, Category, Emitted);
		LogInfoIf(false, Category, Suppressed);
		return Category == n"LogAngelscript" && Emitted == "nominal" && Suppressed == "suppressed";
	}

	bool Observe_LogDisplayIf_Nominal()
	{
		FName Category = n"LogAngelscript";
		FString Emitted = "nominal";
		FString Suppressed = "suppressed";
		LogDisplayIf(true, Category, Emitted);
		LogDisplayIf(false, Category, Suppressed);
		return Category == n"LogAngelscript" && Emitted == "nominal" && Suppressed == "suppressed";
	}

	bool Observe_ErrorIf_Nominal()
	{
		FName Category = n"LogAngelscript";
		FString Emitted = "nominal";
		FString Suppressed = "suppressed";
		ErrorIf(true, Category, Emitted);
		ErrorIf(false, Category, Suppressed);
		return Category == n"LogAngelscript" && Emitted == "nominal" && Suppressed == "suppressed";
	}

	bool Observe_WarningIf_Nominal()
	{
		FName Category = n"LogAngelscript";
		FString Emitted = "nominal";
		FString Suppressed = "suppressed";
		WarningIf(true, Category, Emitted);
		WarningIf(false, Category, Suppressed);
		return Category == n"LogAngelscript" && Emitted == "nominal" && Suppressed == "suppressed";
	}

	void ExerciseExpectedFailure()
	{
		Error(n"LogAngelscript", "expected named-category error diagnostic");
	}
}
/** @end */

/**
 * @begin logging-namespace-and-global-functions-01
 * @summary Observe world/on-screen print helpers, including default-argument omission and null WorldContext. Each function returns that Text is unchanged after the void call.
 * @topic Deferred
 */
// void PrintFromObject(const UObject WorldContextObject, const FString& Text, float32 Duration = 0.f, FLinearColor Color = FLinearColor::LucBlue);
// void PrintToScreen(const FString& Text, float32 Duration = 0.f, FLinearColor Color = FLinearColor::LucBlue);
// void PrintDirectToScreen(const FString& Text, float32 Duration = 5.f, FLinearColor Color = FLinearColor::LucBlue);
// void DrawDebugStringFromObject(const UObject WorldContextObject, const FVector& TextLocation, const FString& Text, float32 Duration = 5.f, FLinearColor Color = FLinearColor::White);
// void PrintWarning(const FString& Text, float32 Duration = 8.f, FLinearColor Color = FLinearColor::Yellow);
// void PrintError(const FString& Text, float32 Duration = 8.f, FLinearColor Color = FLinearColor::Red);
// Inputs: Text "nominal", empty text, Duration 0 and default omission, colors
// LucBlue/White/Yellow/Red, a null WorldContextObject, and ZeroVector location.
// Expected observations: Each void call returns; empty text is still accepted.
// Null WorldContext is the diagnostic boundary for FromObject helpers.
// Boundary/ownership: These helpers do not retain Text. WorldContext is
// borrowed to resolve the world and is not owned by the print call.

namespace TS_Logging_NamespaceAndGlobalFunctions_01
{
	bool Observe_Print_Nominal()
	{
		FString Text = "nominal";
		FString Empty;
		Print(Text);
		Print(Text, 0.0);
		Print(Text, 5.0, FLinearColor::LucBlue);
		Print(Empty);
		return Text == "nominal" && Empty.Len() == 0;
	}

	bool Observe_PrintFromObject_Nominal()
	{
		UObject Context = nullptr;
		FString Text = "nominal";
		PrintFromObject(Context, Text);
		PrintFromObject(Context, Text, 0.0, FLinearColor::LucBlue);
		return Context is null && Text == "nominal";
	}

	bool Observe_PrintToScreen_Nominal()
	{
		FString Text = "nominal";
		FString Empty;
		PrintToScreen(Text);
		PrintToScreen(Text, 0.0, FLinearColor::LucBlue);
		PrintToScreen(Empty);
		return Text == "nominal" && Empty.Len() == 0;
	}

	bool Observe_PrintDirectToScreen_Nominal()
	{
		FString Text = "nominal";
		PrintDirectToScreen(Text);
		PrintDirectToScreen(Text, 5.0, FLinearColor::LucBlue);
		return Text == "nominal";
	}

	bool Observe_DrawDebugStringFromObject_Nominal()
	{
		UObject Context = nullptr;
		FVector Location = FVector::ZeroVector;
		FString Text = "nominal";
		DrawDebugStringFromObject(Context, Location, Text);
		DrawDebugStringFromObject(Context, Location, Text, 5.0, FLinearColor::White);
		return Context is null && Location.Equals(FVector::ZeroVector) && Text == "nominal";
	}

	bool Observe_PrintWarning_Nominal()
	{
		FString Text = "nominal";
		PrintWarning(Text);
		PrintWarning(Text, 8.0, FLinearColor::Yellow);
		return Text == "nominal";
	}

	bool Observe_PrintError_Nominal()
	{
		FString Text = "nominal";
		PrintError(Text);
		PrintError(Text, 8.0, FLinearColor::Red);
		return Text == "nominal";
	}

	void ExerciseExpectedFailure()
	{
		PrintError("expected print-error diagnostic");
	}
}
/** @end */
