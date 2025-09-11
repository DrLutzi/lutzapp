#include "histogram_equalizer.h"

namespace TexSyn
{

HistogramEqualizer::HistogramEqualizer(const ImageType& image, const TexSyn::ImageScalar<int> *regionMask, int regionID, bool renormalize)
{
	assert(image.isInitialized());
	int nbChannels = image.nbDimensions();
	m_equalizationLUTs.resize(nbChannels);
	m_inverseEqualizationLUTs.resize(nbChannels);

	for (int d = 0; d < nbChannels; ++d)
	{
		computeLUTsForChannel(image.imageScalar(d), d, regionMask, regionID, renormalize);
	}
}

void HistogramEqualizer::computeLUTsForChannel(const typename ImageType::ImageScalarType& channelImage, int channel,
		const TexSyn::ImageScalar<int> *regionMask, int regionID, bool renormalize)
{
	LUTScalarType histogram{};
	unsigned int totalPixels = 0;

	//Histogram + min and max
	ValueType localMinValue = 10000.0;
	ValueType localMaxValue = -10000.0;

	auto isCorrectRegion = [&] (int x, int y) -> bool
	{
		return regionMask != nullptr && regionMask->isPixelValid(x, y) && (regionMask->pixel(x, y) == regionID || (regionID == -1 && regionMask->pixel(x, y)>0));
	};

	channelImage.forAllPixels([&] (const ValueType& pix, int x, int y)
	{
		if(isCorrectRegion(x, y))
		{
			localMinValue = std::min(localMinValue, pix);
			localMaxValue = std::max(localMaxValue, pix);
		}
	});

	channelImage.forAllPixels([&] (const ValueType& pix, int x, int y)
	{
		if(isCorrectRegion(x, y))
		{
			ValueType pixCopy = pix;
			if(renormalize)
			{
				if(localMaxValue - localMinValue > 0.0)
				{
					pixCopy = (pixCopy - localMinValue) / (localMaxValue - localMinValue);
				}
				else
				{
					pixCopy = 0.0;
				}
			}
			int bin = std::clamp(static_cast<int>(pixCopy * (lutSize - 1) ), 0, lutSize - 1);
			histogram[bin]++;
			totalPixels++;
		}
	});


	//Forward LUT
	LUTScalarType& eqLUT = m_equalizationLUTs[channel];
	unsigned int cumulative = 0;
	for (int i = 0; i < lutSize; ++i)
	{
		cumulative += histogram[i];
		eqLUT[i] = static_cast<ValueType>(cumulative) / totalPixels;
	}
	eqLUT[0] = 0; //I'm not sure about this one
	//Sanitize forward LUT for zero-valued bins using linear interpolation
	int i=1;
	while(i<lutSize)
	{
		if(histogram[i] == 0)
		{
			//Find next bin that is not 0
			int j = i + 1;
			while (j < lutSize && histogram[j] == 0)
			{
				++j;
			}
			if (j < lutSize)
			{
				//Linear interpolation
				ValueType y0 = eqLUT[i];
				ValueType y1 = eqLUT[j];
				for (int k = i; k < j; ++k)
				{
					ValueType t = static_cast<ValueType>(k - i) / (j - i);
					eqLUT[k] = y0 + t * (y1 - y0);
				}
			}
			i = j;
		}
		else
		{
			++i;
		}
	}

	//inverse LUT
	LUTScalarType& invLUT = m_inverseEqualizationLUTs[channel];
	for (int i = 0; i < lutSize; ++i)
	{
		ValueType target = static_cast<ValueType>(i) / (lutSize - 1);

		int j = 0;
		while (j < lutSize - 2 && eqLUT[j + 1] < target)
		{
			++j;
		}

		ValueType y0 = eqLUT[j];
		ValueType y1 = eqLUT[j + 1];
		ValueType x0 = static_cast<ValueType>(j) / (lutSize - 1);
		ValueType x1 = static_cast<ValueType>(j + 1) / (lutSize - 1);

		if (y1 > y0)
		{
			ValueType t = (target - y0) / (y1 - y0);
			invLUT[i] = x0 + t * (x1 - x0);
		}
		else
		{
			invLUT[i] = x0;
		}
	}
}

}

