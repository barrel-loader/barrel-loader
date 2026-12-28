#pragma once

namespace barrel::proxy {

// Carga la dinput8.dll real de System32 (una sola vez, thread-safe).
bool EnsureLoaded();
const wchar_t* RealPath();

}  // namespace barrel::proxy
