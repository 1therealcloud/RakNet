/// \file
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

#include "RakNetStatistics.h"
#include <stdio.h> // sprintf
#include "BitStream.h" // BITS_TO_BYTES

// The rates of verbosity level 1
static RakNetTime lastSampleTime;
static RakNetTime lastConnectionStartTime;
static unsigned long long lastSentBits;
static unsigned long long lastReceivedBits;
static double bpsSent;
static double bpsReceived;

// This is called every frame, while the numbers may come from the server once a second
static void UpdateRates(const RakNetStatisticsStruct* s) {
    const RakNetTime time = RakNet::GetTime();
    const RakNetTime elapsed = time - lastSampleTime;
    if (s->connectionStartTime != lastConnectionStartTime || s->totalBitsSent < lastSentBits || s->bitsReceived < lastReceivedBits) {
        // Another connection
        bpsSent = bpsReceived = 0.0;
        lastConnectionStartTime = s->connectionStartTime;
    }
    else if (s->totalBitsSent == lastSentBits && s->bitsReceived == lastReceivedBits) {
        // The time stays, the next numbers are for all of it
        if (elapsed >= 3000)
            bpsSent = bpsReceived = 0.0;
        return;
    }
    else if (elapsed >= 1000) {
        bpsSent = (double) (s->totalBitsSent - lastSentBits) * 1000.0 / elapsed;
        bpsReceived = (double) (s->bitsReceived - lastReceivedBits) * 1000.0 / elapsed;
    }
    else
        return;

    lastSentBits = s->totalBitsSent;
    lastReceivedBits = s->bitsReceived;
    lastSampleTime = time;
}

static double GetPacketloss(const RakNetStatisticsStruct* s) {
    return s->totalBitsSent ? 100.0 * s->messagesTotalBitsResent / s->totalBitsSent : 0.0;
}

void StatisticsToString(RakNetStatisticsStruct* s,char* buffer,int verbosityLevel) {
    if (!s) {
        sprintf(buffer, "stats is a NULL pointer in statsToString\n");
        return;
    }
    if (verbosityLevel==1) {
        UpdateRates(s);
        sprintf(buffer,
            "Messages in Send buffer: %u\n"
            "Messages sent: %u\n"
            "Bytes sent: %u\n"
            "Acks sent: %u\n"
            "Acks in send buffer: %u\n"
            "Messages waiting for ack: %u\n"
            "Messages resent: %u\n"
            "Bytes resent: %u\n"
            "Packetloss: %.1f%%\n"
            "Messages received: %u\n"
            "Bytes received: %u\n"
            "Acks received: %u\n"
            "Duplicate acks received: %u\n"
            "Inst. KBits per second: %.1f\n"
            "KBits per second sent: %.1f\n"
            "KBits per second received: %.1f\n",
            s->messageSendBuffer[ SYSTEM_PRIORITY ] + s->messageSendBuffer[ HIGH_PRIORITY ] + s->messageSendBuffer[ MEDIUM_PRIORITY ] + s->messageSendBuffer[ LOW_PRIORITY ],
			s->messagesSent[ SYSTEM_PRIORITY ] + s->messagesSent[ HIGH_PRIORITY ] + s->messagesSent[ MEDIUM_PRIORITY ] + s->messagesSent[ LOW_PRIORITY ],
			(unsigned)(BITS_TO_BYTES( s->totalBitsSent )),
			s->acknowlegementsSent,
			s->acknowlegementsPending,
			s->messagesOnResendQueue,
			s->messageResends,
			(unsigned)(BITS_TO_BYTES( s->messagesTotalBitsResent )),
			GetPacketloss(s),
			s->duplicateMessagesReceived + s->invalidMessagesReceived + s->messagesReceived,
			(unsigned)(BITS_TO_BYTES( s->bitsReceived + s->bitsWithBadCRCReceived )),
			s->acknowlegementsReceived,
			s->duplicateAcknowlegementsReceived,
			s->bitsPerSecond / 1000.0,
			bpsSent / 1000.0,
			bpsReceived / 1000.0);
        return;
    }
    if (verbosityLevel==2) {
        RakNetTime time = RakNet::GetTime();
        double elapsedTime;
        double bpsSent;
        double bpsReceived;
        elapsedTime = (time-s->connectionStartTime) / 1000.0f;
        bpsSent = elapsedTime > 0 ? (double) s->totalBitsSent / elapsedTime : 0.0;
        bpsReceived = elapsedTime > 0 ? (double) s->bitsReceived / elapsedTime : 0.0;
        sprintf(buffer,
            "Bytes sent:\t\t\t\t%u\n"
            "Messages in send buffer:\t\tSP:%u HP:%u MP:%u LP:%u\n"
            "Messages sent:\t\t\t\tSP:%u HP:%u MP:%u LP:%u\n"
            "Message data bytes sent:\t\tSP:%u HP:%u MP:%u LP:%u\n"
            "Message header bytes sent:\t\tSP:%u HP:%u MP:%u LP:%u\n"
            "Message total bytes sent:\t\tSP:%u HP:%u MP:%u LP:%u\n"
            "Bytes received:\t\t\t\tTtl:%u Good:%u Bad:%u\n"
            "Packets received:\t\t\tTtl:%u Good:%u Bad:%u\n"
            "Acks received:\t\t\t\tTtl:%u Good:%u Dup:%u\n"
            "Messages received:\t\t\tTotal:%u Valid:%u Invalid:%u Dup:%u\n"
            "Packetloss:\t\t\t\t%.1f%%\n"
            "Packets sent:\t\t\t\t%u\n"
            "Acks sent:\t\t\t\t%u\n"
            "Acks in send buffer:\t\t\t%u\n"
            "Messages waiting for ack:\t\t%u\n"
            "Ack bytes sent:\t\t\t\t%u\n"
            "Sent packets containing only acks:\t%u\n"
            "Sent packets w/only acks and resends:\t%u\n"
            "Reliable messages resent:\t\t%u\n"
            "Reliable message data bytes resent:\t%u\n"
            "Reliable message header bytes resent:\t%u\n"
            "Reliable message total bytes resent:\t%u\n"
            "Number of messages split:\t\t%u\n"
            "Number of messages unsplit:\t\t%u\n"
            "Message splits performed:\t\t%u\n"
            "Additional encryption bytes:\t\t%u\n"
            "Sequenced messages out of order:\t%u\n"
            "Sequenced messages in order:\t\t%u\n"
            "Ordered messages out of order:\t\t%u\n"
            "Ordered messages in of order:\t\t%u\n"
            "Split messages waiting for reassembly:\t%u\n"
            "Messages in internal output queue:\t%u\n"
            "Inst KBits per second:\t\t\t%.1f\n"
            "Elapsed time (sec):\t\t\t%.1f\n"
            "KBits per second sent:\t\t\t%.1f\n"
            "KBits per second received:\t\t%.1f\n",
            (unsigned)(BITS_TO_BYTES( s->totalBitsSent )),
			s->messageSendBuffer[ SYSTEM_PRIORITY ], s->messageSendBuffer[ HIGH_PRIORITY ], s->messageSendBuffer[ MEDIUM_PRIORITY ], s->messageSendBuffer[ LOW_PRIORITY ],
			s->messagesSent[ SYSTEM_PRIORITY ], s->messagesSent[ HIGH_PRIORITY ], s->messagesSent[ MEDIUM_PRIORITY ], s->messagesSent[ LOW_PRIORITY ],
			(unsigned)(BITS_TO_BYTES( s->messageDataBitsSent[ SYSTEM_PRIORITY ] )), (unsigned)(BITS_TO_BYTES( s->messageDataBitsSent[ HIGH_PRIORITY ] )), (unsigned)(BITS_TO_BYTES( s->messageDataBitsSent[ MEDIUM_PRIORITY ] )), (unsigned)(BITS_TO_BYTES( s->messageDataBitsSent[ LOW_PRIORITY ] )),
			(unsigned)(BITS_TO_BYTES( s->messageTotalBitsSent[ SYSTEM_PRIORITY ] - s->messageDataBitsSent[ SYSTEM_PRIORITY ] )), (unsigned)(BITS_TO_BYTES( s->messageTotalBitsSent[ HIGH_PRIORITY ] - s->messageDataBitsSent[ HIGH_PRIORITY ] )), (unsigned)(BITS_TO_BYTES( s->messageTotalBitsSent[ MEDIUM_PRIORITY ] - s->messageDataBitsSent[ MEDIUM_PRIORITY ] )), (unsigned)(BITS_TO_BYTES( s->messageTotalBitsSent[ LOW_PRIORITY ] - s->messageDataBitsSent[ LOW_PRIORITY ] )),
			(unsigned)(BITS_TO_BYTES( s->messageTotalBitsSent[ SYSTEM_PRIORITY ] )), (unsigned)(BITS_TO_BYTES( s->messageTotalBitsSent[ HIGH_PRIORITY ] )), (unsigned)(BITS_TO_BYTES( s->messageTotalBitsSent[ MEDIUM_PRIORITY ] )), (unsigned)(BITS_TO_BYTES( s->messageTotalBitsSent[ LOW_PRIORITY ] )),
			(unsigned)(BITS_TO_BYTES( s->bitsReceived + s->bitsWithBadCRCReceived )), (unsigned)(BITS_TO_BYTES( s->bitsReceived )), (unsigned)(BITS_TO_BYTES( s->bitsWithBadCRCReceived )),
			s->packetsReceived + s->packetsWithBadCRCReceived, s->packetsReceived, s->packetsWithBadCRCReceived,
			s->acknowlegementsReceived + s->duplicateAcknowlegementsReceived, s->acknowlegementsReceived, s->duplicateAcknowlegementsReceived,
			s->messagesReceived + s->invalidMessagesReceived + s->duplicateMessagesReceived, s->messagesReceived, s->invalidMessagesReceived, s->duplicateMessagesReceived,
			GetPacketloss(s),
			s->packetsSent,
			s->acknowlegementsSent,
			s->acknowlegementsPending,
			s->messagesOnResendQueue,
			(unsigned)(BITS_TO_BYTES( s->acknowlegementBitsSent )),
			s->packetsContainingOnlyAcknowlegements,
			s->packetsContainingOnlyAcknowlegementsAndResends,
			s->messageResends,
			(unsigned)(BITS_TO_BYTES( s->messageDataBitsResent )),
			(unsigned)(BITS_TO_BYTES( s->messagesTotalBitsResent - s->messageDataBitsResent )),
			(unsigned)(BITS_TO_BYTES( s->messagesTotalBitsResent )),
			s->numberOfSplitMessages,
			s->numberOfUnsplitMessages,
			s->totalSplits,
			(unsigned)(BITS_TO_BYTES( s->encryptionBitsSent )),
			s->sequencedMessagesOutOfOrder,
			s->sequencedMessagesInOrder,
			s->orderedMessagesOutOfOrder,
			s->orderedMessagesInOrder,
			s->messagesWaitingForReassembly,
			s->internalOutputQueueSize,
			s->bitsPerSecond  / 1000.0,
			elapsedTime,
			bpsSent / 1000.0,
			bpsReceived / 1000.0);
        return;
    }
    if (verbosityLevel==4) {
        sprintf(buffer,
            "Messages in Send buffer: %u\n"
            "Messages sent: %u\n"
            "Bytes sent: %u\n"
            "Acks sent: %u\n"
            "Acks in send buffer: %u\n"
            "Messages waiting for ack: %u\n"
            "Messages resent: %u\n"
            "Bytes resent: %u\n"
            "Packetloss: %.1f%%\n"
            "Messages received: %u\n"
            "Bytes received: %u\n"
            "Acks received: %u\n"
            "Duplicate acks received: %u\n",
            s->messageSendBuffer[0]+s->messageSendBuffer[1]+s->messageSendBuffer[2]+s->messageSendBuffer[3],
            s->messagesSent[0]+s->messagesSent[1]+s->messagesSent[2]+s->messagesSent[3],
            (unsigned)((s->totalBitsSent+7)>>3),
            s->acknowlegementsSent,s->acknowlegementsPending,s->messagesOnResendQueue,
            s->messageResends,(unsigned)((s->messagesTotalBitsResent+7)>>3),GetPacketloss(s),
            s->messagesReceived+s->invalidMessagesReceived+s->duplicateMessagesReceived,
            (unsigned)((s->bitsReceived+s->bitsWithBadCRCReceived+7)>>3),
            s->acknowlegementsReceived,s->duplicateAcknowlegementsReceived);
    }
    // Other modes, including zero, leave the buffer untouched.
}
