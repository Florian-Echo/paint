#pragma once
#include "hp6.hpp"
#include <sstream>
namespace paint {
constexpr size_t projectMax=76u*1024*1024;

string projectCode(const Canvas& c,const Brush& b);

// Both formats use the same lossless bitmap planes and checksum envelope.
bool loadPlanes(const string& s,Canvas& dest,Brush& brush,bool modern);
bool loadProject(const string& s,Canvas& dest,Brush& b);
string readProject(const string& path);
}
