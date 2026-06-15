#pragma once
#include "pch.h"

size_t ConvertGnfToDDS(const byte* gnfsrc, const size_t& gnfsize, byte*& ddsout);
size_t ConvertDDSToGnf(const byte* ddssrc, const size_t& ddssize, byte*& gnfout);
// Re-tiles a PS5 (God of War Ragnarok) GNF into an equivalent PS4 (God of War
// 2018) GNF so existing PS4-aware GNF viewers display it correctly.
size_t ConvertPs5GnfToPs4Gnf(const byte* gnfsrc, const size_t& gnfsize, byte*& gnfout);