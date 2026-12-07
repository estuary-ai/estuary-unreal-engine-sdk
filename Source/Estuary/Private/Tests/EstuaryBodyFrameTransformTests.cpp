// EstuaryBodyFrameTransformTests.cpp — FAutomationTestBase tests for the
// pure-math MHR→UE conversion helpers in EstuaryBodyFrameTransform.h.
//
// HOW TO RUN:
//   1. Open the UE project in the editor.
//   2. Window > Session Frontend > Automation tab.
//   3. Filter by "Estuary.Body.FrameTransform".
//   4. Select tests below and click "Run Tests".
//   Headless: UnrealEditor-Cmd.exe <uproject>
//     -ExecCmds="Automation RunTests Estuary.Body.FrameTransform; Quit"
//     -unattended -nullrhi -nosplash -nopause -log
//
// SOLVED PIN (2026-07-02, Phase 5 Task 20 re-pin): these tests pin the SOLVED
// MHR component maps — quat "-x,-z,-y,w" and hips "x,z,y" × 100 (cm) — from
// the 48-perm FK ground-truth solve against the imported SK_GestureSyncSource
// (scripts/ue_solve_mhr_axis.py; quat winner err 0.0 vs runner-up 3.016,
// hips err 0.0 vs runner-up 16.0 — ue-mcp-artifacts/mhr_axis_solve.json).
// The Phase 4 provisional Y-mirror did NOT survive the solve: the MHR→UE
// frame change is a pure Y↔Z swap (RH Y-up → LH Z-up). Test NAMES are kept
// from the provisional pin for harness stability; the pinned VALUES below
// are the solved map. Reimporting the FBX with different axis settings
// invalidates these — re-run the solver and re-pin.
//
// Pitfall 23: IWYU only.

#if WITH_DEV_AUTOMATION_TESTS

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Math/RandomStream.h"
#include "EstuaryBodyFrameTransform.h"
#include "EstuaryMHRRig.h"

// ---------------------------------------------------------------------------
// Test 1: identity quat in → identity quat out (the (0,0,0,1) invariant).
//   q_in  = (0,0,0,1)
//   q_out = (-0, 0, -0, 1) = (0,0,0,1)  (sign flip of zero is zero)
// NOTE: identity is a FORMULA invariant, not the rest pose — on the MHR rig
// identity != rest (A-pose bind locals).
// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEstuaryBodyFrameTransformIdentityQuat,
    "Estuary.Body.FrameTransform.IdentityQuat",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEstuaryBodyFrameTransformIdentityQuat::RunTest(const FString& /*Params*/)
{
    const FQuat Result = EstuaryBodyFrameTransform::ToUEQuatFromMHR(FQuat::Identity);
    TestTrue(TEXT("Identity quat in produces identity-equivalent quat out"),
             FQuat::ErrorAutoNormalize(Result, FQuat::Identity) < 1e-4f);
    return !HasAnyErrors();
}

// ---------------------------------------------------------------------------
// Test 2: up-axis mapping under the SOLVED Y↔Z swap — a 90° rotation about
// MHR +Y (up) maps to a 90° rotation about UE −Z (up axis, direction sign
// encoding the RH→LH handedness flip).
//   q_in  = FQuat(FVector(0,1,0), HALF_PI) = (0, 0.7071, 0, 0.7071)
//   q_out = (-qx, -qz, -qy, qw) = (0, 0, -0.7071, 0.7071)
//         = FQuat(FVector(0,0,-1), HALF_PI)
// (Name kept from the provisional pin for harness stability.)
// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEstuaryBodyFrameTransformYMirrorPreservesYAxis,
    "Estuary.Body.FrameTransform.YMirrorPreservesYAxis",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEstuaryBodyFrameTransformYMirrorPreservesYAxis::RunTest(const FString& /*Params*/)
{
    const FQuat Input(FVector(0.0f, 1.0f, 0.0f), HALF_PI);
    const FQuat Result = EstuaryBodyFrameTransform::ToUEQuatFromMHR(Input);
    const FQuat Expected(FVector(0.0f, 0.0f, -1.0f), HALF_PI);
    TestTrue(TEXT("90° MHR +Y (up) rotation maps to 90° UE -Z rotation under the solved Y↔Z swap"),
             FQuat::ErrorAutoNormalize(Result, Expected) < 1e-4f);
    return !HasAnyErrors();
}

// ---------------------------------------------------------------------------
// Test 3: exact-component pin of the SOLVED quat map "-x,-z,-y,w" on an
// asymmetric input (Phase 5 Task 20 re-pin; name kept for harness stability).
//   q_in  = (0.1, 0.2, 0.3, 0.927)
//   q_out = (-0.1, -0.3, -0.2, 0.927)
// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEstuaryBodyFrameTransformProvisionalComponentPin,
    "Estuary.Body.FrameTransform.ProvisionalComponentPin",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEstuaryBodyFrameTransformProvisionalComponentPin::RunTest(const FString& /*Params*/)
{
    const FQuat Input(0.1f, 0.2f, 0.3f, 0.927f);
    const FQuat Result = EstuaryBodyFrameTransform::ToUEQuatFromMHR(Input);
    TestTrue(TEXT("X component == -qx"), FMath::IsNearlyEqual((float)Result.X, -0.1f,   1e-6f));
    TestTrue(TEXT("Y component == -qz"), FMath::IsNearlyEqual((float)Result.Y, -0.3f,   1e-6f));
    TestTrue(TEXT("Z component == -qy"), FMath::IsNearlyEqual((float)Result.Z, -0.2f,   1e-6f));
    TestTrue(TEXT("W component ==  qw"), FMath::IsNearlyEqual((float)Result.W,  0.927f, 1e-6f));
    return !HasAnyErrors();
}

// ---------------------------------------------------------------------------
// Test 4: hips SOLVED map — "x,z,y" × 100: Y↔Z swap, meters → CENTIMETERS
// (this import bakes cm into bone-local translations; solver measured the
// ×100 directly — see header doc; name kept for harness stability).
//   v_in  = (0.25, 1.0, -0.5) meters
//   v_out = (25, -50, 100) centimeters
// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEstuaryBodyFrameTransformHipsMetersYMirror,
    "Estuary.Body.FrameTransform.HipsMetersYMirror",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEstuaryBodyFrameTransformHipsMetersYMirror::RunTest(const FString& /*Params*/)
{
    const FVector Input(0.25f, 1.0f, -0.5f);
    const FVector Result = EstuaryBodyFrameTransform::ToUEHipsFromMHR(Input);
    const FVector Expected(25.0f, -50.0f, 100.0f);
    TestTrue(TEXT("(0.25, 1, -0.5) MHR meters → (25, -50, 100) skeleton-local cm (Y↔Z swap, ×100)"),
             Result.Equals(Expected, 1e-4f));
    return !HasAnyErrors();
}

// ---------------------------------------------------------------------------
// Test 5: DiagnoseQuatResidual — AxisSwap mode.
// Construct an Observed that matches the AxisSwap variant of Expected (Y↔Z swap
// without any negation). The diagnostic should name AxisSwap.
// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEstuaryBodyFrameTransformDiagnoseAxisSwap,
    "Estuary.Body.FrameTransform.DiagnoseAxisSwap",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEstuaryBodyFrameTransformDiagnoseAxisSwap::RunTest(const FString& /*Params*/)
{
    // Pick an asymmetric Expected so the variants are distinguishable from each other.
    const FQuat Expected(0.1f, 0.2f, 0.3f, 0.927f);
    // AxisSwap variant = (X, Z, Y, W) — Y↔Z swap, no negation.
    const FQuat Observed(Expected.X, Expected.Z, Expected.Y, Expected.W);

    const auto Mode = EstuaryBodyFrameTransform::DiagnoseQuatResidual(Expected, Observed);
    TestEqual(TEXT("AxisSwap variant residual is diagnosed as AxisSwap"),
              static_cast<int32>(Mode),
              static_cast<int32>(EstuaryBodyFrameTransform::EConversionFailureMode::AxisSwap));
    return !HasAnyErrors();
}

// ---------------------------------------------------------------------------
// Test 6: DiagnoseQuatResidual — SignFlip mode.
// Observed matches the SignFlip variant of Expected (negate X only).
// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEstuaryBodyFrameTransformDiagnoseSignFlip,
    "Estuary.Body.FrameTransform.DiagnoseSignFlip",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEstuaryBodyFrameTransformDiagnoseSignFlip::RunTest(const FString& /*Params*/)
{
    const FQuat Expected(0.1f, 0.2f, 0.3f, 0.927f);
    const FQuat Observed(-Expected.X, Expected.Y, Expected.Z, Expected.W);

    const auto Mode = EstuaryBodyFrameTransform::DiagnoseQuatResidual(Expected, Observed);
    TestEqual(TEXT("SignFlip variant residual is diagnosed as SignFlip"),
              static_cast<int32>(Mode),
              static_cast<int32>(EstuaryBodyFrameTransform::EConversionFailureMode::SignFlip));
    return !HasAnyErrors();
}

// ---------------------------------------------------------------------------
// Test 7: DiagnoseQuatResidual — Handedness mode.
// Observed matches the Handedness variant of Expected (negate all of xyz).
// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEstuaryBodyFrameTransformDiagnoseHandedness,
    "Estuary.Body.FrameTransform.DiagnoseHandedness",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEstuaryBodyFrameTransformDiagnoseHandedness::RunTest(const FString& /*Params*/)
{
    const FQuat Expected(0.1f, 0.2f, 0.3f, 0.927f);
    const FQuat Observed(-Expected.X, -Expected.Y, -Expected.Z, Expected.W);

    const auto Mode = EstuaryBodyFrameTransform::DiagnoseQuatResidual(Expected, Observed);
    TestEqual(TEXT("Handedness variant residual is diagnosed as Handedness"),
              static_cast<int32>(Mode),
              static_cast<int32>(EstuaryBodyFrameTransform::EConversionFailureMode::Handedness));
    return !HasAnyErrors();
}

// ---------------------------------------------------------------------------
// Test 8: ComposeLocalToAncestor — mhr126 source-skeleton fold (2026-12).
// On the mhr126 wire *_wrist is LOCAL to *_wrist_twist (itself a child of
// *_lowarm). A source skeleton without *_wrist_twist (the 63-bone
// SK_GestureSyncSource) must publish L[wrist_twist] * L[wrist] under
// *_lowarm. Seeded random unit locals for all 126 wire joints; checks:
//   a) the generated header still has the lowarm -> wrist_twist -> wrist chain;
//   b) folding to the wire parent is a no-op;
//   c) wrist folded to lowarm == L[twist] * L[wrist], and the 63-bone FK
//      (G[lowarm] * folded) equals the full 126-joint FK wrist global;
//   d) folding to -1 equals the full-FK model-space global for EVERY joint;
//   e) the MHR->UE conversion commutes with the fold (homomorphism), so the
//      receiver may fold in the MHR frame before converting.
// ---------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
    FEstuaryBodyFrameTransformComposeLocalToAncestor,
    "Estuary.Body.FrameTransform.ComposeLocalToAncestor",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEstuaryBodyFrameTransformComposeLocalToAncestor::RunTest(const FString& /*Params*/)
{
    using namespace EstuaryBodyFrameTransform;
    constexpr int32 N = EstuaryMHR::kNumBones;
    constexpr float kEps = 1e-4f;
    const int32* Parents = EstuaryMHR::kBoneParents;

    // a) Topology pin (generated header): 39 r_lowarm -> 40 r_wrist_twist -> 41 r_wrist,
    //    75 l_lowarm -> 76 l_wrist_twist -> 77 l_wrist.
    struct FChain { int32 LowArm, Twist, Wrist; };
    const FChain Chains[] = { { 39, 40, 41 }, { 75, 76, 77 } };
    for (const FChain& C : Chains)
    {
        TestTrue(FString::Printf(TEXT("kBoneNames[%d] is a *_wrist_twist"), C.Twist),
                 FString(EstuaryMHR::kBoneNames[C.Twist]).EndsWith(TEXT("_wrist_twist")));
        TestTrue(FString::Printf(TEXT("kBoneNames[%d] is a *_wrist"), C.Wrist),
                 FString(EstuaryMHR::kBoneNames[C.Wrist]).EndsWith(TEXT("_wrist")));
        TestTrue(FString::Printf(TEXT("kBoneNames[%d] is a *_lowarm"), C.LowArm),
                 FString(EstuaryMHR::kBoneNames[C.LowArm]).EndsWith(TEXT("_lowarm")));
        TestEqual(TEXT("wrist parent is wrist_twist"), Parents[C.Wrist], C.Twist);
        TestEqual(TEXT("wrist_twist parent is lowarm"), Parents[C.Twist], C.LowArm);
    }

    // Seeded unit locals + full 126-joint FK globals (Parents[j] < j).
    FRandomStream Stream(20261207);
    TArray<FQuat> Locals;
    TArray<FQuat> Globals;
    Locals.Reserve(N);
    Globals.Reserve(N);
    for (int32 j = 0; j < N; ++j)
    {
        Locals.Add(FQuat(Stream.GetUnitVector(), Stream.FRandRange(-PI, PI)));
        TestTrue(FString::Printf(TEXT("parent < child at %d"), j), Parents[j] < j);
        Globals.Add(Parents[j] < 0 ? Locals[j] : Globals[Parents[j]] * Locals[j]);
    }

    // b) No-op fold.
    for (int32 j = 0; j < N; ++j)
    {
        const FQuat Same = ComposeLocalToAncestor(Locals.GetData(), Parents, j, Parents[j]);
        if (FQuat::ErrorAutoNormalize(Same, Locals[j]) > kEps)
        {
            AddError(FString::Printf(TEXT("fold to wire parent changed joint %d (%s)"),
                j, EstuaryMHR::kBoneNames[j]));
        }
    }

    // c) Wrist fold == twist * wrist; 63-bone FK reproduces the full-FK wrist global.
    for (const FChain& C : Chains)
    {
        const FQuat Folded = ComposeLocalToAncestor(Locals.GetData(), Parents, C.Wrist, C.LowArm);
        TestTrue(FString::Printf(TEXT("%s folded == L[twist] * L[wrist]"), EstuaryMHR::kBoneNames[C.Wrist]),
                 FQuat::ErrorAutoNormalize(Folded, Locals[C.Twist] * Locals[C.Wrist]) < kEps);
        TestTrue(FString::Printf(TEXT("%s: G[lowarm] * folded == full-FK global"), EstuaryMHR::kBoneNames[C.Wrist]),
                 FQuat::ErrorAutoNormalize(Globals[C.LowArm] * Folded, Globals[C.Wrist]) < kEps);
        // Without the fold the 63-bone FK is wrong by L[twist] (guards the test's power).
        TestTrue(FString::Printf(TEXT("%s: unfolded local differs from full-FK global"), EstuaryMHR::kBoneNames[C.Wrist]),
                 FQuat::ErrorAutoNormalize(Globals[C.LowArm] * Locals[C.Wrist], Globals[C.Wrist]) > kEps);
    }

    // d) Fold to model space == FK global, every joint.
    for (int32 j = 0; j < N; ++j)
    {
        const FQuat Model = ComposeLocalToAncestor(Locals.GetData(), Parents, j, -1);
        if (FQuat::ErrorAutoNormalize(Model, Globals[j]) > kEps)
        {
            AddError(FString::Printf(TEXT("fold to model space != FK global at joint %d (%s)"),
                j, EstuaryMHR::kBoneNames[j]));
        }
    }

    // e) ToUEQuatFromMHR commutes with the fold (proper-rotation conjugation).
    TArray<FQuat> UELocals;
    UELocals.Reserve(N);
    for (const FQuat& L : Locals) { UELocals.Add(ToUEQuatFromMHR(L)); }
    for (const FChain& C : Chains)
    {
        const FQuat FoldThenConvert = ToUEQuatFromMHR(
            ComposeLocalToAncestor(Locals.GetData(), Parents, C.Wrist, C.LowArm));
        const FQuat ConvertThenFold =
            ComposeLocalToAncestor(UELocals.GetData(), Parents, C.Wrist, C.LowArm);
        TestTrue(TEXT("fold commutes with ToUEQuatFromMHR (wrist)"),
                 FQuat::ErrorAutoNormalize(FoldThenConvert, ConvertThenFold) < kEps);
    }
    const int32 Deep = N - 1;  // c_head_null: a long chain through spine/neck/head
    TestTrue(TEXT("fold commutes with ToUEQuatFromMHR (model-space, deepest joint)"),
             FQuat::ErrorAutoNormalize(
                 ToUEQuatFromMHR(ComposeLocalToAncestor(Locals.GetData(), Parents, Deep, -1)),
                 ComposeLocalToAncestor(UELocals.GetData(), Parents, Deep, -1)) < kEps);

    return !HasAnyErrors();
}

#endif // WITH_DEV_AUTOMATION_TESTS
