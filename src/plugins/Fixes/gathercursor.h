// Sophie: el cursor ya no sale al recoger algo. Ver gathercursor.cpp.
#pragma once

namespace gathercursor {

bool Find();
bool Install(void (*log)(const char*, ...));

}  // namespace gathercursor
