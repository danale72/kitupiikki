#pragma once
// Silence Clang diagnostics that only fire in Qt-generated moc (see root
// meson.build moc_clang_silence). Pair with clang_moc_diag_pop.h around #include "*.moc".
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunsafe-buffer-usage"
#pragma clang diagnostic ignored "-Wctad-maybe-unsupported"
#endif
