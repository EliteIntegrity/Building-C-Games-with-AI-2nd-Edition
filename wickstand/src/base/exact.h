// Fails the build of any file that includes it, as every one of base's
// headers does, if the compiler was told to take shortcuts with fractions,
// so that no part can be given fast math alone, by a setting the build's
// own check of its settings can't see (decision 28 in docs/DECISIONS.md).
//
// A shortcut, such as fusing a multiply and an add, or taking a fraction
// for a nearby one that's quicker to reach, can round a sum differently on
// one build than on another, and a run would then replay differently.
// Each compiler says it was told to by a name it defines: Visual C++ for
// /fp:fast and /fp:contract, and Clang, which Emscripten uses, for
// -ffast-math, -Ofast, -ffp-model=aggressive, -ffinite-math-only, and
// -fno-honor-nans with -fno-honor-infinities. Clang defines no name for its
// other shortcuts, such as -ffp-model=fast, which no longer means all of
// fast math, or -ffp-contract=fast given alone, so those only the check of
// settings in CMakeLists.txt refuses, when they're given to every part.
#pragma once

#if defined(_M_FP_FAST) || defined(_M_FP_CONTRACT)
#error "Wickstand's fractions must be exact: no /fp:fast or /fp:contract"
#endif

#if defined(__FAST_MATH__) || \
    (defined(__FINITE_MATH_ONLY__) && __FINITE_MATH_ONLY__ != 0)
#error "Wickstand's fractions must be exact: no fast math, in any part"
#endif
