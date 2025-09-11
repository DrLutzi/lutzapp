#ifndef HISTOGRAM_EQUALIZER_H
#define HISTOGRAM_EQUALIZER_H

#include <array>
#include <vector>
#include <algorithm>
#include <numeric>
#include "image_vector.h"

namespace TexSyn
{

class HistogramEqualizer
{
public:
	using ImageType = TexSyn::ImageVector<double>;
	using ValueType = typename ImageType::ValueType;
	using RegionImageType = TexSyn::ImageScalar<int>;
	static const int lutSize = 256;

	using LUTScalarType = std::array<ValueType, lutSize>;
	using LUTType = std::vector<LUTScalarType>;

	HistogramEqualizer(const ImageType& image, const TexSyn::ImageScalar<int> *regionMask = nullptr, int regionID = 0, bool renormalize = false);

	const LUTType &equalizationLUTs() const
	{
		return m_equalizationLUTs;
	}

	const LUTType &inverseEqualizationLUTs() const
	{
		return m_inverseEqualizationLUTs;
	}

private:
	std::vector<std::array<ValueType, lutSize>> m_equalizationLUTs;
	std::vector<std::array<ValueType, lutSize>> m_inverseEqualizationLUTs;

	void computeLUTsForChannel(const typename ImageType::ImageScalarType& channelImage, int channel,
			const TexSyn::ImageScalar<int> *regionMask = nullptr, int regionID = 0, bool renormalize = false);

	RegionImageType m_regionMask;
};

}

#endif // HISTOGRAM_EQUALIZER_H
