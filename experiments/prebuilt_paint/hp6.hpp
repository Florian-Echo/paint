#pragma once
#include "hp5.hpp"
namespace paint {
string readFile(const string& path);
bool saveFile(const string& path,const string& data);
#ifndef PAINT_CONSOLE_ONLY
bool bmp(const string& path,Image& im,bool save);
#endif
}
