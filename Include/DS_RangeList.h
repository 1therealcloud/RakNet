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
		unsigned RangeSum(void);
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
	//	printf("%i ", in->GetNumberOfBitsUsed());
		in->Write(&tempBS, tempBS.GetNumberOfBitsUsed());
	//	printf("%i %i \n", tempBS.GetNumberOfBitsUsed(),in->GetNumberOfBitsUsed());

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
		else if (index == ranges[insertionIndex].maxIndex+1)
		{
			// Increase maxIndex and join right
			ranges[insertionIndex].maxIndex++;
			if (insertionIndex<ranges.size()-1 && ranges[insertionIndex+1].minIndex==ranges[insertionIndex].maxIndex+1)
			{
				ranges[insertionIndex+1].minIndex=ranges[insertionIndex].minIndex;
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

	template <class range_type>
	unsigned RangeList<range_type>::RangeSum(void)
	{
		unsigned sum=0,i;
		for (i=0; i < ranges.size(); i++)
			sum+=ranges[i].maxIndex-ranges[i].minIndex+1;
        return sum;
	}

}

#endif
