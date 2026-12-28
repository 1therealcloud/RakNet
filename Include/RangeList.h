#ifndef __RANGE_LIST_H
#define __RANGE_LIST_H

#include "BitStream.h"
#include <algorithm>
#include <assert.h>
#include <vector>

namespace DataStructures
{
    template <class range_type>
    struct RangeNode
    {
        RangeNode() : minIndex(), maxIndex() {}
        ~RangeNode() {}
        RangeNode(range_type min, range_type max) {minIndex=min; maxIndex=max;}
        range_type minIndex;
        range_type maxIndex;
    };


	template <class range_type>
	class RAK_DLL_EXPORT RangeList
	{
	public:
		void Insert(range_type index);
		void Clear(void);
		unsigned Size(void);
		unsigned Serialize(RakNet::BitStream *in, int maxBits, bool clearSerialized);
		bool Deserialize(RakNet::BitStream *out);

		// Sorted, the ranges don't touch each other
		std::vector<RangeNode<range_type> > ranges;
	};

	template <class range_type>
	unsigned RangeList<range_type>::Serialize(RakNet::BitStream *in, int maxBits, bool clearSerialized)
	{
		assert(ranges.size() < (unsigned short)-1);
		RakNet::BitStream tempBS;
		int bitsWritten;
		unsigned short countWritten;
		unsigned i;
		countWritten=0;
		bitsWritten=0;
		for (i=0; i < ranges.size(); i++)
		{
			if ((int)sizeof(unsigned short)*8+bitsWritten+(int)sizeof(range_type)*8*2+1>maxBits)
				break;
			tempBS.Write(ranges[i].minIndex==ranges[i].maxIndex);
			tempBS.Write(ranges[i].minIndex);
			bitsWritten+=sizeof(range_type)*8+1;
			if (ranges[i].minIndex!=ranges[i].maxIndex)
			{
				tempBS.Write(ranges[i].maxIndex);
				bitsWritten+=sizeof(range_type)*8;
			}
			countWritten++;
		}

		int before=in->GetWriteOffset();
		in->WriteCompressed(countWritten);
		bitsWritten+=in->GetWriteOffset()-before;
		in->Write(&tempBS, tempBS.GetNumberOfBitsUsed());

		if (clearSerialized)
			ranges.erase(ranges.begin(), ranges.begin()+countWritten);

		return bitsWritten;
	}
	template <class range_type>
	bool RangeList<range_type>::Deserialize(RakNet::BitStream *out)
	{
		ranges.clear();
		unsigned short count;
		if (out->ReadCompressed(count)==false)
			return false;
		unsigned short i;
		range_type min,max;
		bool maxEqualToMin;
		unsigned long long valuesLeft=(unsigned long long)(range_type)-1+1; // The sender's ranges don't overlap, so there can't be more than all the values

		for (i=0; i < count; i++)
		{
			out->Read(maxEqualToMin);
			if (out->Read(min)==false)
				return false;
			if (maxEqualToMin==false)
			{
				if (out->Read(max)==false)
					return false;
				if (max<min)
					return false;
			}
			else
				max=min;

			if ((unsigned long long)(max-min)+1>valuesLeft)
				return false;
			valuesLeft-=(unsigned long long)(max-min)+1;

			ranges.push_back(RangeNode<range_type>(min,max));
		}
		return true;
	}

	template <class range_type>
	void RangeList<range_type>::Insert(range_type index)
	{
		if (ranges.empty())
		{
			ranges.push_back(RangeNode<range_type>(index, index));
			return;
		}

		// The first range that doesn't end before index
		unsigned insertionIndex=(unsigned)(std::lower_bound(ranges.begin(), ranges.end(), index, [](const RangeNode<range_type> &range, range_type i) {return range.maxIndex<i;})-ranges.begin());
		if (insertionIndex<ranges.size() && ranges[insertionIndex].minIndex<=index)
			return;
		if (insertionIndex==ranges.size())
		{
			if (index == ranges[insertionIndex-1].maxIndex+1)
				ranges[insertionIndex-1].maxIndex++;
			else if (index > ranges[insertionIndex-1].maxIndex+1)
			{
				// Insert at end
				ranges.push_back(RangeNode<range_type>(index, index));
			}

			return;
		}

		if (index < ranges[insertionIndex].minIndex-1)
		{
			if (insertionIndex>0 && ranges[insertionIndex-1].maxIndex+1==index)
			{
				// Continues the one on the left
				ranges[insertionIndex-1].maxIndex++;
				return;
			}

			// Insert here
			ranges.insert(ranges.begin()+insertionIndex, RangeNode<range_type>(index, index));

			return;
		}
		else if (index == ranges[insertionIndex].minIndex-1)
		{
			// Decrease minIndex and join left
			ranges[insertionIndex].minIndex--;
			if (insertionIndex>0 && ranges[insertionIndex-1].maxIndex+1==ranges[insertionIndex].minIndex)
			{
				ranges[insertionIndex-1].maxIndex=ranges[insertionIndex].maxIndex;
				ranges.erase(ranges.begin()+insertionIndex);
			}

			return;
		}
	}

	template <class range_type>
	void RangeList<range_type>::Clear(void)
	{
		ranges.clear();
	}

	template <class range_type>
	unsigned RangeList<range_type>::Size(void)
	{
		return (unsigned)ranges.size();
	}
}

#endif
