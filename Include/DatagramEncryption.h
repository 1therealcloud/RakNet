/// \file
/// \brief SA-MP datagram encoding of outgoing packets.
///
/// The client encodes every datagram it sends: a checksum byte, then the
/// payload through a byte table, every second byte XORed with a port key.

#ifndef __DATAGRAM_ENCRYPTION_H
#define __DATAGRAM_ENCRYPTION_H

/// Encodes \a length bytes of \a data into \a output and adds the checksum byte to \a length.
/// \a port is the one the datagram goes to, the key comes from it.
void EncodeDatagram(unsigned char *output, const char *data, int *length, unsigned short port);

#endif
