#pragma once
#include "hp4.hpp"
// No platform header here: hp5.hpp declares no SDL or dlfcn type, so the
// class layout is identical for PAINT_CONSOLE_ONLY and SDL builds.
// The platform includes moved to the .cpp files that actually use them.
namespace paint {
// Load system zlib without requiring a separate linker flag in Cxxdroid.
struct Zlib {
    using Fn=int(*)(unsigned char*,unsigned long*,const unsigned char*,unsigned long);
    Fn pack=nullptr,unpack=nullptr;
    void* lib=nullptr;
    Zlib();
};
// First compression/decompression request initializes zlib (thread-safe
// local static); a clean launch, drawing, and BMP do not load it.
Zlib& zlibApi();
// 0 = untouched, 1 = available, 2 = unavailable, without triggering the load.
int compressionState();
using CodecCrcFn=uint32_t(*)(const unsigned char*,size_t);
extern thread_local CodecCrcFn codecCrc;
unsigned crc(const string& s,size_t start,size_t n);
void append32(string& s,unsigned x);
unsigned read32(const string& s,size_t i);
void chunk(string& s,const string& name,const string& data);
string png(const Image& im);
bool unpng(const string& in,Image& out);
inline const string alphabet="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
string encode(const Image& im,const Brush* brush=nullptr);
bool decode(const string& code,Image& out,Brush& brush);
}
