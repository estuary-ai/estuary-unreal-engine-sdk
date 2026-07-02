// EstuaryBodyFrameTransform.h — pure-math MHR→UE coordinate conversion.
// Pitfall 23: #pragma once, IWYU only, no CoreMinimal.h, no Engine.h.
//
// Mirror of EstuaryAmplitudeMath.h pattern: pure-math, header-only namespace,
// namespaced inline helpers; no UObject deps. One non-inline function
// (DiagnoseQuatResidual) annotated with ESTUARY_API so its implementation can
// live in a tiny .cpp file.
//
// MHR wire frame (SDK_CONTRACT §body_animation_stream, MHR63):
//   - LOCAL joint rotations, xyzw, RH, +Y up, +Z forward; positions in meters.
//   - Identity != rest: at rest the wire locals equal MHR's A-pose rest local
//     frames (non-identity binds), NOT identity quats.
// UE frame: left-handed, +Z up, +X forward, centimeters.
//
// ============================ PROVISIONAL =================================
// Both component maps below are PROVISIONAL until the Phase 5 FK solve
// against the imported SK_GestureSyncSource (MHR): Phase 5 imports the
// generated 63-bone MHR FBX, re-runs the brute-force FK ground-truth solver
// (48 signed permutations × test rotations — the 2026-06-09 procedure that
// produced the previous formula), re-pins EstuaryBodyFrameTransformTests,
// and regenerates the CoordRoundTrip fixture (ESTUARY_MHR_FIXTURE_READY).
// A uniform component map exists because a world-frame change acts on ALL
// bone locals by the same conjugation G·L·G⁻¹. The provisional values carry
// over the Y-mirror behavior the previous FBX exhibited under the SAME
// Blender export axes (axis_forward='-Z', axis_up='Y' — build_mhr_fbx.py
// mirrors the proven pipeline). Do NOT treat them as validated for the MHR
// import; a reimport with different axis settings invalidates them.
// ==========================================================================

#pragma once

#include "Math/UnrealMathUtility.h"
#include "Math/Quat.h"
#include "Math/Vector.h"

namespace EstuaryBodyFrameTransform
{
    /** MHR wire local quat (RH, +Y up, +Z forward, xyzw) → SK_GestureSyncSource
     *  bone-local quat.
     *
     *  PROVISIONAL until the Phase 5 FK solve against the imported
     *  SK_GestureSyncSource (MHR) — re-run the solver, then re-pin the tests.
     *  Formula (Y-mirror conjugation — a rotation axis is a pseudovector, so
     *  a Y-mirror keeps qy and negates qx/qz):
     *      q_skel = (-qx_mhr, qy_mhr, -qz_mhr, qw_mhr)                       */
    inline FQuat ToUEQuatFromMHR(const FQuat& InMHRQuat)
    {
        return FQuat(-InMHRQuat.X, InMHRQuat.Y, -InMHRQuat.Z, InMHRQuat.W);
    }

    /** MHR root-position delta (meters, agent frame, pelvis-centred) →
     *  SK_GestureSyncSource root-local translation delta.
     *
     *  PROVISIONAL until the Phase 5 FK solve against the imported
     *  SK_GestureSyncSource (MHR) — re-run the solver, then re-pin the tests.
     *  UNITS (single documented place, resolving the old contract-vs-code
     *  contradiction): the previous FBX import kept file units (METERS) in
     *  bone-local translations and carried the ×100 m→cm on the FBX axis
     *  node's scale, so the client publishes METERS — publishing cm
     *  double-scales (measured 2026-06-09: source mesh flew ±10 m). Phase 5
     *  re-derives the units decision with the new import and updates THIS
     *  comment + formula. Until then, meters-passthrough Y-mirror:
     *      (x, y, z)_skel = (x_mhr, -y_mhr, z_mhr)  — METERS, not cm.        */
    inline FVector ToUEHipsFromMHR(const FVector& InMHRHipsMeters)
    {
        return FVector(InMHRHipsMeters.X, -InMHRHipsMeters.Y, InMHRHipsMeters.Z);
    }

    /** Diagnostic categories. The 4 conversion failure modes plus None.
     *  When the CoordRoundTrip fixture gate reports a quat-error mismatch,
     *  DiagnoseQuatResidual returns the mode whose alternative conversion
     *  variant matches the observed quat within Epsilon. */
    enum class EConversionFailureMode : uint8
    {
        None,
        AxisSwap,
        SignFlip,
        Handedness,
        Roll,
    };

    /** Diagnostic helper (~30 LOC): given Expected and Observed quaternions, return
     *  the mode whose alternative conversion variant matches Observed within Epsilon.
     *  Exported because impl is non-inline. */
    ESTUARY_API EConversionFailureMode DiagnoseQuatResidual(
        const FQuat& Expected, const FQuat& Observed, float Epsilon = 1e-4f);

    /** Stringify the failure mode for human-readable test failure logs. */
    ESTUARY_API const TCHAR* EConversionFailureModeToString(EConversionFailureMode Mode);
}
