/// \file
/// \brief SA-MP datagram encoding, the client encodes and the server decodes.
///
/// The client encodes every datagram it sends: a checksum byte, then the
/// payload through a byte table, every second byte XORed with a port key.

#ifndef __DATAGRAM_ENCRYPTION_H
#define __DATAGRAM_ENCRYPTION_H

#ifdef SAMPSRV
/// Decodes \a length bytes of \a data into \a output and takes the checksum byte off \a length.
/// \a port is the one the server listens on. False if the datagram is empty or the checksum is wrong.
bool DecodeDatagram(unsigned char *output, const char *data, int *length, unsigned short port);
#else
/// Encodes \a length bytes of \a data into \a output and adds the checksum byte to \a length.
/// \a port is the one the datagram goes to, the key comes from it.
void EncodeDatagram(unsigned char *output, const char *data, int *length, unsigned short port);
#endif

#endif
