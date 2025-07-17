#include <vector>
#include <cmath>
#include <algorithm>
#include "gaussian_transfer.h"

//Code adapted from Thomas Deliot's OpenGL code
//

namespace TexSyn {

double GaussianTransfer::Erf(double x)
{
	// Save the sign of x
	int sign = 1;
	if (x < 0)
		sign = -1;
	x = std::abs(x);

	// A&S formula 7.1.26
	double t = double(1) / (double(1) + double(0.3275911) * x);
	double y = double(1) - (((((double(1.061405429) * t + -double(1.453152027)) * t) + double(1.421413741))
		* t + -double(0.284496736)) * t + double(0.254829592)) * t * std::exp(-x * x);

	return sign * y;
}

double GaussianTransfer::ErfInv(double x)
{
	double w, p;
	w = -std::log((double(1) - x) * (double(1) + x));
	if (w < double(5))
	{
		w = w - double(2.5);
		p = double(2.81022636e-08);
		p = double(3.43273939e-07) + p * w;
		p = -double(3.5233877e-06) + p * w;
		p = -double(4.39150654e-06) + p * w;
		p = double(0.00021858087) + p * w;
		p = -double(0.00125372503) + p * w;
		p = -double(0.00417768164) + p * w;
		p = double(0.246640727) + p * w;
		p = double(1.50140941) + p * w;
	}
	else
	{
		w = std::sqrt(w) - double(3);
		p = -double(0.000200214257);
		p = double(0.000100950558) + p * w;
		p = double(0.00134934322) + p * w;
		p = -double(0.00367342844) + p * w;
		p = double(0.00573950773) + p * w;
		p = -double(0.0076224613) + p * w;
		p = double(0.00943887047) + p * w;
		p = double(1.00167406) + p * w;
		p = double(2.83297682) + p * w;
	}
	return p * x;
}

double GaussianTransfer::CDF(double x, double mu, double sigma)
{
	double U = double(0.5) * (double(1) + GaussianTransfer::Erf((x-mu)/(sigma* sqrt(double(2)))));
	return U;
}

double GaussianTransfer::invCDF(double U, double mu, double sigma)
{
	double x = sigma*sqrt(double(2)) * GaussianTransfer::ErfInv(double(2)*U-double(1)) + mu;
	return x;
}

void GaussianTransfer::toMultipleRegions(ImageMultipleRegionMapType &imageMultipleRegions, const ImageRegionMapType &imageRegion)
{
	imageMultipleRegions.init(imageRegion.width(), imageRegion.height(), true);
	imageMultipleRegions.forAllPixels([&] (ImageMultipleRegionMapType::ValueType &pix, int x, int y)
	{
		int region = imageRegion.pixel(x, y);
		pix |= region;
	});
}

GaussianTransfer::GaussianTransfer() :
	m_mean(0.5),
	m_variance(1.0/6.0)
{}

void GaussianTransfer::setMean(DataType mean)
{
	m_mean = mean;
}

void GaussianTransfer::setVariance(DataType variance)
{
	m_variance = variance;
}

void GaussianTransfer::computeTinput(const ImageType &input, ImageType &T_input, bool do_clamp)
{
	computeTinputRegions(input, ImageRegionMapType(), T_input, do_clamp);
}

void GaussianTransfer::computeTinputRegions(const ImageType &input, const ImageRegionMapType &regionMap, ImageType &T_input, bool do_clamp, bool includeZero)
{
	assert(input.isInitialized() && "input must be initialized.");
	assert(T_input.isInitialized() && "T_input must be initialized.");
	assert(input.width() == T_input.width() && input.height() == T_input.height() &&
	"input and T_input must have the same size (T_input is meant to be a Gaussianized version of input).");

	//Find the number of different ids
	int idCount = 0;
	if(regionMap.isInitialized())
	{
		regionMap.forAllPixels([&] (const ImageRegionMapType::ValueType &pix)
		{
			idCount = std::max(idCount, pix);
		});
		++idCount;
	}
	else
	{
		idCount += 1;
	}

	for(int id=0; id<idCount; ++id)
	{
		for(unsigned int d=0; d<input.nbDimensions(); ++d)
		{
			// Sort pixels of example image
			std::vector<PixelSortStruct> sortedInputValues;
			sortedInputValues.resize(input.width() * input.height());

			int i = 0;
			input.imageScalar(d).forAllPixels([&] (const DataType &p, int x, int y)
			{
				ImageRegionMapType::ValueType regionPix = regionMap.isInitialized() ? regionMap.pixel(x, y) : 0;
				if(regionPix == id || (includeZero && regionPix == 0))
				{
					sortedInputValues[i].x = x;
					sortedInputValues[i].y = y;
					sortedInputValues[i].value = p;
					++i;
				}
			});
			sortedInputValues.resize(i);

			std::sort(sortedInputValues.begin(), sortedInputValues.end());

			// Assign Gaussian value to each pixel
			for (unsigned int i = 0; i < sortedInputValues.size() ; i++)
			{
				// Pixel coordinates
				int x = sortedInputValues[i].x;
				int y = sortedInputValues[i].y;
				// Input quantile (given by its order in the sorting)
				double U = (i + 0.5) / (sortedInputValues.size());
				// Gaussian quantile
				double G = invCDF(U, m_mean, m_variance);
				if(do_clamp)
					G = std::min(std::max(G,double(0)), double(1));
				// Store
				T_input.setPixel(x, y, d, G);
			}
		}
	}
}

void GaussianTransfer::computeinvT(const ImageType& input, ImageType & Tinv)
{
	computeinvTRegions(input, ImageRegionMapType(), Tinv, false);
}

void GaussianTransfer::computeinvTRegions(const ImageType &input, const ImageRegionMapType &regionMap, ImageType &Tinv, bool includeZero)
{
	assert(input.isInitialized() && "input must be initialized.");
	assert(Tinv.isInitialized() && "Tinv must be initialized.");

	//Find the number of different ids and yes I like wasting time by re-computing it every function for the sake of readability
	int idCount = 0;
	if(regionMap.isInitialized())
	{
		regionMap.forAllPixels([&] (const ImageRegionMapType::ValueType &pix)
		{
			idCount = std::max(idCount, pix);
		});
		++idCount;
	}
	else
	{
		idCount += 1;
	}

	assert(idCount == Tinv.height() && "number of ids does not match the size of Tinv.");

	for(int id=0; id<idCount; ++id)
	{
		for(unsigned int d=0; d<input.nbDimensions(); ++d)
		{
			// Sort pixels of example image
			std::vector<DataType> sortedInputValues;
			sortedInputValues.resize(input.width() * input.height());
			int i=0;
			input.imageScalar(d).forAllPixels([&] (const DataType &p, int x, int y)
			{
				ImageRegionMapType::ValueType regionPix = regionMap.isInitialized() ? regionMap.pixel(x, y) : 0;
				if(regionPix == id || (includeZero && regionPix == 0))
				{
					sortedInputValues[i] = p;
					++i;
				}
			});
			sortedInputValues.resize(i);

			std::sort(sortedInputValues.begin(), sortedInputValues.end());

			// Generate Tinv look-up table
			for (int i = 0; i < Tinv.width(); i++)
			{
				// Gaussian value in [0, 1]
				double G = (i + 0.5) / (Tinv.width());
				// Quantile value
				double U = CDF(G, m_mean, m_variance);
				// Find quantile in sorted pixel values
				int index = int(std::floor(U * sortedInputValues.size()));
				// Get input value
				DataType value = sortedInputValues[index];
				// Store in LUT
				Tinv.setPixel(i, id, d, value);
			}
		}
	}
}

void GaussianTransfer::computeinvTMultipleRegions(const ImageType &input, const ImageMultipleRegionMapType &multipleRegionMap, ImageType &Tinv, bool includeZero)
{
	assert(input.isInitialized() && "input must be initialized.");
	assert(Tinv.isInitialized() && "Tinv must be initialized.");

	//Find the number of different ids and yes I like wasting time by re-computing it every function for the sake of readability
	int idCount = 0;
	if(multipleRegionMap.isInitialized())
	{
		multipleRegionMap.forAllPixels([&] (const ImageMultipleRegionMapType::ValueType &pix, int x, int y)
		{
			idCount = std::max(idCount, pix.log2());
		});
		++idCount;
	}
	else
	{
		idCount += 1;
	}

	assert(idCount == Tinv.height() && "number of ids does not match the size of Tinv.");

	for(int id=0; id<idCount; ++id)
	{
		for(unsigned int d=0; d<input.nbDimensions(); ++d)
		{
			// Sort pixels of example image
			std::vector<DataType> sortedInputValues;
			sortedInputValues.resize(input.width() * input.height());
			int i=0;
			input.imageScalar(d).forAllPixels([&] (const DataType &p, int x, int y)
			{
 				ImageMultipleRegionMapType::ValueType regionPix = multipleRegionMap.pixel(x, y);
				if((regionPix & id).toBool() || (includeZero && (regionPix.hi == 0 && regionPix.lo == 1)))
				{
					sortedInputValues[i] = p;
					++i;
				}
			});
			sortedInputValues.resize(i);
			std::sort(sortedInputValues.begin(), sortedInputValues.end());

			//Extra step: if there are less input values than there are texels, we smooth them out
			if(sortedInputValues.size() < Tinv.width() && sortedInputValues.size() > 0)
			{
				std::vector<DataType> biggerSortedInputValues;
				biggerSortedInputValues.resize(Tinv.width());
				for (int i = 0; i < biggerSortedInputValues.size(); i++)
				{
					double dindex = double(i)/(biggerSortedInputValues.size()-1) * (sortedInputValues.size()-1);
					int indexF = int(floor(dindex));
					int indexC = int(ceil(dindex));
					double indexDelta = dindex-indexF;
					if(indexC >= sortedInputValues.size())
					{
						--indexC;
					}
					biggerSortedInputValues[i] = sortedInputValues[indexF]*(1.0-indexDelta) + sortedInputValues[indexC]*indexDelta;
				}
				sortedInputValues = biggerSortedInputValues;
			}


			// Generate Tinv look-up table
			for (int i = 0; i < Tinv.width(); i++)
			{
				// Gaussian value in [0, 1]
				double G = (i + 0.5) / (Tinv.width());
				// Quantile value
				double U = CDF(G, m_mean, m_variance);
				// Find quantile in sorted pixel values
				int index = int(std::floor(U * sortedInputValues.size()));
				// Get input value
				DataType value = sortedInputValues[index];
				// Store in LUT
				Tinv.setPixel(i, id, d, value);
			}
		}
	}
}

// Filter LUT by sampling a Gaussian N(mu, std²)
float GaussianTransfer::filterLUTValueAtx(ImageType& LUT, float x, int region, float std, int channel)
{
	// Number of samples for filtering (heuristic: twice the LUT resolution)
	const int lutWidth = 128;
	const int numberOfSamples = 2 * lutWidth;

	// Filter
	DataType filtered_value = 0.0f;
	for (int sample = 0; sample < numberOfSamples; sample++)
	{
		// Quantile used to sample the Gaussian
		DataType U = (sample + 0.5f) / numberOfSamples;
		// Sample the Gaussian
		DataType sample_x = invCDF(U, x, std);
		// Find sample texel in LUT (the LUT covers the domain [0, 1])
		int sample_texel = fmax(0, fmin(lutWidth - 1, (int)floor(sample_x * lutWidth)));
		// Fetch LUT at level 0
		DataType sample_value = LUT.pixel(sample_texel, region, channel);
		// Accumulate
		filtered_value += sample_value;
	}
	// Normalize and return
	filtered_value /= (float) numberOfSamples;
	return filtered_value;
}

// Main function of section 1.5
void GaussianTransfer::prefilterLUT(ImageType& LUT_Tinv, DataType variance, uint64_t region, int channel)
{
	// Compute number of prefiltered levels and resize LUT
	// Prefilter
	// Compute subpixel variance at LOD
	float window_std = sqrtf(variance);

	// Prefilter LUT with Gaussian kernel of this variance
	for (int i = 0; i < LUT_Tinv.width(); i++)
	{
		// Texel position in [0, 1]
		float x_texel = (i+0.5f) / LUT_Tinv.width();
		// Filter look-up table around this position with Gaussian kernel
		float filteredValue = filterLUTValueAtx(LUT_Tinv, x_texel, region, window_std, channel);
		// Store filtered value
		LUT_Tinv.setPixel(i, region, channel, filteredValue);
	}
}

void GaussianTransfer::invT(VectorType &p, const ImageType &Tinv)
{
	invTRegions(p, Tinv, 0);
}

void GaussianTransfer::invTRegions(VectorType &p, const ImageType &Tinv, int regionID)
{
	assert(p.size() != 0 && "empty vector passed to invT.");
	assert(Tinv.isInitialized() && "Tinv must be initialized.");
	assert(regionID < Tinv.height() && "region ID out of bounds.");
	int size = Tinv.width() - 1;
	for(unsigned int d = 0; d < Tinv.nbDimensions(); ++d)
	{
		DataType value = p[d] * size;
		int index = std::max(std::min(Tinv.width()-1, int(std::round(value))), 0);
		DataType tmp = Tinv.pixel(index, regionID, d);
		p[d] = tmp;
	}
}

GaussianTransfer::ImageType GaussianTransfer::invT(const ImageType &input, const ImageType &Tinv)
{
	return invTRegions(input, Tinv, ImageRegionMapType());
}

GaussianTransfer::ImageType GaussianTransfer::invTRegions(const ImageType &input, const ImageType &Tinv, const ImageRegionMapType &regionMap)
{
	assert(input.isInitialized() && "input must be initialized.");
	assert(Tinv.isInitialized() && "Tinv must be initialized.");
	ImageType output;
	output.init(input.width(), input.height(), input.nbDimensions());
	input.imageScalar(0).forAllPixels([&] (const DataType &pix, int x, int y)
	{
		VectorType p = input.pixel(x, y);
		if(regionMap.isInitialized())
		{
			int regionID = regionMap.pixel(x, y);
			invTRegions(p, Tinv, regionID);
		}
		else
		{
			invT(p, Tinv);
		}
		output.setPixel(x, y, p);
	});
	return output;
}

}
