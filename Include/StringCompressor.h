/// \file
/// \brief \b Compresses/Decompresses ASCII strings and writes/reads them to BitStream class instances.  You can use this to easily serialize and deserialize your own strings.
///
/// This file is part of RakNet Copyright 2003 Kevin Jenkins.
///
/// Usage of RakNet is subject to the appropriate license agreement.
/// Creative Commons Licensees are subject to the
/// license found at
/// http://creativecommons.org/licenses/by-nc/2.5/
/// Single application licensees are subject to the license found at
/// http://www.rakkarsoft.com/SingleApplicationLicense.html
/// Custom license users are subject to the terms therein.
/// GPL license users are subject to the GNU General Public
/// License as published by the Free
/// Software Foundation; either version 2 of the License, or (at your
/// option) any later version.

#ifndef __STRING_COMPRESSOR_H
#define __STRING_COMPRESSOR_H

#include "Export.h"
#include "HuffmanEncodingTree.h"

/// \brief Writes and reads strings to and from bitstreams.
///
/// Works with any strings, but the compression is for English.
class RAK_DLL_EXPORT StringCompressor
{
public:
	/// Works without an instance of RakPeer too
	/// \return the unique instance of the StringCompressor 
	static StringCompressor* Instance(void);

 	/// Writes input to output, compressed.  Takes care of the null terminator for you.
	/// \param[in] input Pointer to an ASCII string
	/// \param[in] maxCharsToWrite The max number of characters of \a input, with the null terminator.  Use 0 to mean no limit.
	/// \param[out] output The bitstream to write the compressed string to
	void EncodeString( const char *input, int maxCharsToWrite, RakNet::BitStream *output );
	
	/// Writes input to output, uncompressed.  Takes care of the null terminator for you.
	/// \param[out] output A block of bytes to receive the output
	/// \param[in] maxCharsToWrite Size, in bytes, of \a output .  A NULL terminator will always be appended to the output string.  If the maxCharsToWrite is not large enough, the string will be truncated.
	/// \param[in] input The bitstream containing the compressed string
	bool DecodeString( char *output, int maxCharsToWrite, RakNet::BitStream *input );

private:
	
	/// Private Constructor	
	StringCompressor();
	
	HuffmanEncodingTree huffmanEncodingTree;
};

/// Define to more easily reference the string compressor instance.
#define stringCompressor StringCompressor::Instance()

#endif
