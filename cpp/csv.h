// csv.h — just enough CSV to keep real names safe.
//
// A name may contain a comma ("Hassan, Mohamed"), so fields are quoted when
// they have to be and quotes inside a field are doubled, which is the usual
// CSV rule. Reading and writing go through these two functions only, so the
// format is defined in one place.

#pragma once

#include <string>
#include <vector>

namespace csv {

// Split one line into fields, honouring "quoted, fields" and "" escapes.
std::vector<std::string> parseLine(const std::string& line);

// Quote a single field if it needs it.
std::string encodeField(const std::string& value);

// Join fields into one line, ready for the file.
std::string encodeLine(const std::vector<std::string>& fields);

}  // namespace csv
