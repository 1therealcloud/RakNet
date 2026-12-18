/// \file
/// \brief SA-MP datagram encoding of outgoing packets.
///
/// The client encodes every datagram it sends: a checksum byte, then the
/// payload through a byte table, every second byte XORed with a port key.
/// The names are descriptive: the original ones are not known.

#ifndef __DATAGRAM_ENCRYPTION_H
#define __DATAGRAM_ENCRYPTION_H

/// Encodes \a length bytes of \a data into \a output and adds the checksum byte to \a length.
void EncodeDatagram(unsigned char *output, const char *data, int *length);

/// Sets the key of the encoding from the server port.
void SetDatagramPort(unsigned short port);

#endif
