#include "first_order_transfer_synthesis.h"

#ifdef TEXSYN_DEBUG_FOTS_MAKE_FIGURE
#define TEXSYN_DEBUG_FOTS_MAKE_FIGURE_SEED 5
#endif

namespace TexSyn
{

void FirstOrderTransferSynthesis::FirstOrderStats::initFirstOrderStatistics(int nbDimensions)
{
	mean.resize(nbDimensions);
	mean.setZero();

	covarianceMatrix.resize(nbDimensions, nbDimensions);
	covarianceMatrix.setZero();

	zcaColoringMatrix.resize(nbDimensions, nbDimensions);
	zcaColoringMatrix.setZero();
	zcaWhiteningMatrix.resize(nbDimensions, nbDimensions);
	zcaWhiteningMatrix.setZero();

	pcaWhiteningMatrix.resize(nbDimensions, nbDimensions);
	pcaWhiteningMatrix.setZero();
	pcaColoringMatrix.resize(nbDimensions, nbDimensions);
	pcaColoringMatrix.setZero();

	minValue.resize(nbDimensions);
	minValue.setConstant(9999999999.0);
	maxValue.resize(nbDimensions);
	maxValue.setConstant(-99999999999.0);

	zcaMinWhitened.resize(nbDimensions);
	zcaMinWhitened.setConstant(9999999999.0);
	zcaMaxWhitened.resize(nbDimensions);
	zcaMaxWhitened.setConstant(-99999999999.0);

	pcaMinWhitened.resize(nbDimensions);
	pcaMinWhitened.setConstant(9999999999.0);
	pcaMaxWhitened.resize(nbDimensions);
	pcaMaxWhitened.setConstant(-9999999999.0);
}

FirstOrderTransferSynthesis::FirstOrderTransferSynthesis():
	ByExampleTextureSynthesis(),
	m_localMeansTexture(),
	m_localVariancesTexture(),
	m_localCovariancesTexture(),
	m_zcaWhitenedExemplar(),
	m_testRecoloringZCA(),
	#ifdef TEXSYN_DEBUG_FOTS_MAKE_FIGURE
	m_figureCentered(),
	m_figureWhitenedZCA(),
	m_figureEqualizedZCA(),
	m_figureSpecifiedZCA(),
	m_figureRecoloredZCA(),
	m_figureFinalZCA(),
	m_figureColoringOnlyRecoloredZCA(),
	m_figureColoringOnlyFinalZCA(),
	m_figureMeanOnlyFinal(),
	#endif
	m_foregroundRegionMap(),
	m_backgroundRegionMap(),
	m_foregroundStats(),
	m_localStats(),
	m_zcaForwardHistogramEqualizerLUTs(),
	m_zcaInverseHistogramEqualizerLUTs(),
	m_zcaForwardFgLUT(),
	m_zcaInverseFgLUT(),
	m_minWhitenedValues(),
	m_maxWhitenedValues(),
	m_parameters(),
	m_randomEngine()
{}

void FirstOrderTransferSynthesis::setForegroundRegionMap(const ImageRegionMapType &regionMap)
{
	m_foregroundRegionMap = regionMap;
}

void FirstOrderTransferSynthesis::computeMeans()
{
	assert(m_exemplar.isInitialized() && "exemplar is not initialized.");

	//Find the number of different ids
	int idCount = 0;
	m_foregroundRegionMap.forAllPixels([&] (const ImageRegionMapType::ValueType &pix)
	{
		idCount = std::max(idCount, pix);
	});
	++idCount;

	m_localStats.resize(idCount);

	m_foregroundStats.initFirstOrderStatistics(m_exemplar.nbDimensions());
	for(FirstOrderStats &stats : m_localStats)
	{
		stats.initFirstOrderStatistics(m_exemplar.nbDimensions());
	}

	int nbForegroundPixels = 0;
	//For each id, compute a local mean as an array type
	for(int id=0; id<idCount; ++id)
	{
		int localNbPixels = 0;
		m_foregroundRegionMap.forAllPixels([&] (const ImageRegionMapType::ValueType &pix, int x, int y)
		{
			if(pix == id)
			{
				ImageType::VectorType exemplarPix = m_exemplar.pixel(x, y);
				m_localStats[id].mean += exemplarPix;
				if(id != BackgroundRegionID)
				{
					m_foregroundStats.mean += exemplarPix;
					++nbForegroundPixels;
				}
				++localNbPixels;
				m_localStats[id].minValue = m_localStats[id].minValue.cwiseMin(exemplarPix);
				m_localStats[id].maxValue = m_localStats[id].maxValue.cwiseMax(exemplarPix);
			}
		});
		m_localStats[id].mean /= localNbPixels;
	}
	m_foregroundStats.mean /= nbForegroundPixels;

	//Debug texture
	m_localMeansTexture.init(m_exemplar.width(), m_exemplar.height(), m_exemplar.nbDimensions());
	m_foregroundRegionMap.forAllPixels([&] (const ImageRegionMapType::ValueType &pix, int x, int y)
	{
		m_localMeansTexture.setPixel(x, y, m_localStats[pix].mean);
	});

	//Actually while we're at it let's compute the origin
	computeOrigins();

	m_testReoffsetting.init(2.0*m_exemplar.width(), m_exemplar.height(), m_exemplar.nbDimensions());
	m_testReoffsetting.forAllPixels([&] (ImageType::VectorType &pix, int x, int y)
	{
		int xMod = x % m_exemplar.width();
		int yMod = y % m_exemplar.height();
		pix = m_exemplar.pixel(xMod, yMod);
		ImageRegionMapType::ValueType region = m_foregroundRegionMap.pixel(xMod, yMod);

		if(region != BackgroundRegionID)
		{
			//Use the origin to modulate the seed
			IndexType origin = m_localStats[region].origin;
			IndexType originSeed = IndexType(x, y) - origin;
			originSeed[0] /= m_exemplar.width();
			originSeed[1] /= m_exemplar.height();
			uint64_t seed = region + 100*originSeed[0] + 5000*originSeed[1] + m_parameters.seedOffset;

			//Alternative random region using this region as seed
			m_randomEngine.seed(seed);
			std::uniform_int_distribution<int> distribution(1, m_localStats.size()-1);
			int randomRegion = distribution(m_randomEngine);

			pix = pix - m_localStats[region].mean + m_localStats[randomRegion].mean;
			if(m_parameters.clampLocalValues)
			{
				Eigen::VectorXd minValue = m_localStats[randomRegion].minValue;
				Eigen::VectorXd maxValue = m_localStats[randomRegion].maxValue;
				pix = pix.cwiseMin(maxValue).cwiseMax(minValue);
			}
		}
	});

#ifdef TEXSYN_DEBUG_FOTS_MAKE_FIGURE
	//Make the figure with all regions centered, and give it 0.5 as mean for visualization
	m_figureCentered = m_exemplar;
	ImageType::VectorType half;
	half.resize(m_localStats[0].mean.size());
	half.setConstant(0.5);
	m_foregroundRegionMap.forAllPixels([&] (const ImageRegionMapType::ValueType &pix, int x, int y)
	{
		if(pix != BackgroundRegionID)
		{
			ImageType::VectorType centeredPix = m_exemplar.pixel(x, y) - m_localStats[pix].mean + half;
			m_figureCentered.setPixel(x, y, centeredPix);
		}
	});

	m_figureMeanOnlyFinal = m_figureCentered;
	int maxRegion = 0;
	m_figureMeanOnlyFinal.forAllPixels([&] (ImageType::VectorType &pix, int x, int y)
	{
		int region = m_foregroundRegionMap.pixel(x, y);

		if(region != BackgroundRegionID)
		{
			uint64_t seed = region + TEXSYN_DEBUG_FOTS_MAKE_FIGURE_SEED;

			//Alternative random region using this region as seed
			m_randomEngine.seed(seed);
			std::uniform_int_distribution<int> distribution(1, m_localStats.size()-1);
			int randomRegion = distribution(m_randomEngine);

			if(maxRegion<region)
			{
				std::cout << "Region " << region << " spotted at " << x << "," << y << std::endl;
				std::cout << "Region " << region << " replaced by region " << randomRegion << std::endl;
				maxRegion = region;
			}
			pix += m_localStats[randomRegion].mean - half;
		}
	});
#endif
}

void FirstOrderTransferSynthesis::computeCovariances()
{
	assert(m_localStats.size() > 0 && "computeMeans() must be called first.");
	//I add fg pixels in an individual matrix, just in case I could get computation inacurracies... probably not though
	std::vector<int> nbPixels;
	int nbForegroundPixels = 0;
	nbPixels.resize(m_localStats.size(), 0);
	for(size_t id=0; id<nbPixels.size(); ++id)
	{
		m_localStats[id].covarianceMatrix.resize(m_exemplar.nbDimensions(), m_exemplar.nbDimensions());
		m_localStats[id].covarianceMatrix.setZero();
	}
	m_foregroundStats.covarianceMatrix.resize(m_exemplar.nbDimensions(), m_exemplar.nbDimensions());
	m_foregroundStats.covarianceMatrix.setZero();

	m_foregroundRegionMap.forAllPixels([&] (const ImageRegionMapType::ValueType &pix, int x, int y)
	{
		Eigen::VectorXd centeredPix = m_exemplar.pixel(x, y) - m_localStats[pix].mean;
		for(unsigned int u = 0; u<m_exemplar.nbDimensions(); ++u)
		{
			for(unsigned int v = 0; v<m_exemplar.nbDimensions(); ++v)
			{
				m_localStats[pix].covarianceMatrix(u, v) += centeredPix(u) * centeredPix(v);
			}
		}
		nbPixels[pix]++;
		if(pix != BackgroundRegionID)
		{
			++nbForegroundPixels;
			for(unsigned int u = 0; u<m_exemplar.nbDimensions(); ++u)
			{
				for(unsigned int v = 0; v<m_exemplar.nbDimensions(); ++v)
				{
					m_foregroundStats.covarianceMatrix(u, v) += centeredPix(u) * centeredPix(v);
				}
			}
		}
	});
	for(unsigned int i=0; i<m_localStats.size(); ++i)
	{
		if(nbPixels[i] == 0)
		{
			m_localStats[i].covarianceMatrix.setZero();
		}
		else
		{
			m_localStats[i].covarianceMatrix /= double(nbPixels[i]);
		}
	}
	m_foregroundStats.covarianceMatrix /= double(nbForegroundPixels);

	//Debug textures
	m_localVariancesTexture.init(m_exemplar.width(), m_exemplar.height(), m_exemplar.nbDimensions());
	m_localCovariancesTexture.init(m_exemplar.width(), m_exemplar.height(), 3);
	Eigen::VectorXd maxVariance;
	maxVariance.resize(m_exemplar.nbDimensions());
	maxVariance.setZero();
	m_foregroundRegionMap.forAllPixels([&] (const ImageRegionMapType::ValueType &pix, int x, int y)
	{
		for(unsigned int d=0; d<m_exemplar.nbDimensions(); ++d)
		{
			m_localVariancesTexture.setPixel(x, y, d, m_localStats[pix].covarianceMatrix(d, d));
			maxVariance(d) = std::max(maxVariance(d), m_localStats[pix].covarianceMatrix(d, d));
		}
		if(m_exemplar.nbDimensions() > 1)
		{
			m_localCovariancesTexture.setPixel(x, y, 0, m_localStats[pix].covarianceMatrix(1, 0)
										   / (sqrt(m_localStats[pix].covarianceMatrix(0, 0)) * sqrt(m_localStats[pix].covarianceMatrix(1, 1)))); //R-G
		}
		if(m_exemplar.nbDimensions() > 2)
		{
			m_localCovariancesTexture.setPixel(x, y, 1, m_localStats[pix].covarianceMatrix(2, 0)
											   / (sqrt(m_localStats[pix].covarianceMatrix(0, 0)) * sqrt(m_localStats[pix].covarianceMatrix(2, 2)))); //R-B
			m_localCovariancesTexture.setPixel(x, y, 2, m_localStats[pix].covarianceMatrix(2, 1)
											   / (sqrt(m_localStats[pix].covarianceMatrix(2, 2)) * sqrt(m_localStats[pix].covarianceMatrix(1, 1)))); //G-B
		}
	});

	m_localVariancesTexture.forAllImagesParallel([&] (ImageType::ImageScalarType &image, unsigned int d)
	{
		image.forAllPixels([&] (ImageType::ValueType &pix)
		{
			pix /= maxVariance(d);
		});
	});
}

void FirstOrderTransferSynthesis::computeWhiteningsAndColorings()
{
	assert(m_localStats.size() > 0 && "computeCovariances() must be called first.");
	for(size_t id=0; id<m_localStats.size(); ++id)
	{
		whiteningAndColorings(m_localStats[id].covarianceMatrix,
							  m_localStats[id].zcaWhiteningMatrix, m_localStats[id].zcaColoringMatrix,
							  m_localStats[id].pcaWhiteningMatrix, m_localStats[id].pcaColoringMatrix);
	}
	whiteningAndColorings(m_foregroundStats.covarianceMatrix,
						  m_foregroundStats.zcaWhiteningMatrix, m_foregroundStats.zcaColoringMatrix,
						  m_foregroundStats.pcaWhiteningMatrix, m_foregroundStats.pcaColoringMatrix);

	m_zcaWhitenedExemplar = m_exemplar;
	m_pcaWhitenedExemplar = m_exemplar;
	whitenImageLocally(m_zcaWhitenedExemplar, false);
	whitenImageLocally(m_pcaWhitenedExemplar, true);

	//Debug
	std::vector<int> distributionDebugNotes;
	distributionDebugNotes.resize(m_localStats.size(), 0);

	m_testRecoloringZCA.init(m_zcaWhitenedExemplar.width()*2, m_zcaWhitenedExemplar.height(), m_zcaWhitenedExemplar.nbDimensions(), false);
	m_testRecoloringZCA.forAllPixels([&] (ImageType::VectorType &pix, int x, int y)
	{
		int xMod = x % m_zcaWhitenedExemplar.width();
		int yMod = y % m_zcaWhitenedExemplar.height();
		pix = m_zcaWhitenedExemplar.pixel(xMod, yMod);
		ImageRegionMapType::ValueType region = m_foregroundRegionMap.pixel(xMod, yMod);

		if(region != BackgroundRegionID)
		{
			//Use the origin to modulate the seed
			IndexType origin = m_localStats[region].origin;
			IndexType originSeed = IndexType(x, y) - origin;
			originSeed[0] /= m_zcaWhitenedExemplar.width();
			originSeed[1] /= m_zcaWhitenedExemplar.height();
			uint64_t seed = region + 100*originSeed[0] + 5000*originSeed[1] + m_parameters.seedOffset;

			//Alternative random region using this region as seed
			m_randomEngine.seed(seed);
			std::uniform_int_distribution<int> distribution(1, m_localStats.size()-1);
			int randomRegion = distribution(m_randomEngine);

			distributionDebugNotes[region] = randomRegion;
			pix = m_localStats[randomRegion].zcaColoringMatrix * pix + m_localStats[randomRegion].mean;
			if(m_parameters.clampLocalValues)
			{
				Eigen::VectorXd minValue = m_localStats[randomRegion].minValue;
				Eigen::VectorXd maxValue = m_localStats[randomRegion].maxValue;
				pix = pix.cwiseMin(maxValue).cwiseMax(minValue);
			}
		}
	});

	m_testRecoloringPCA.init(m_pcaWhitenedExemplar.width()*2, m_pcaWhitenedExemplar.height(), m_pcaWhitenedExemplar.nbDimensions(), false);
	m_testRecoloringPCA.forAllPixels([&] (ImageType::VectorType &pix, int x, int y)
	{
		int xMod = x % m_pcaWhitenedExemplar.width();
		int yMod = y % m_pcaWhitenedExemplar.height();
		pix = m_pcaWhitenedExemplar.pixel(xMod, yMod);
		ImageRegionMapType::ValueType region = m_foregroundRegionMap.pixel(xMod, yMod);

		if(region != BackgroundRegionID)
		{
			//Use the origin to modulate the seed
			IndexType origin = m_localStats[region].origin;
			IndexType originSeed = IndexType(x, y) - origin;
			originSeed[0] /= m_pcaWhitenedExemplar.width();
			originSeed[1] /= m_pcaWhitenedExemplar.height();
			uint64_t seed = region + 100*originSeed[0] + 5000*originSeed[1] + m_parameters.seedOffset;

			//Alternative random region using this region as seed
			m_randomEngine.seed(seed);
			std::uniform_int_distribution<int> distribution(1, m_localStats.size()-1);
			int randomRegion = distribution(m_randomEngine);

			distributionDebugNotes[region] = randomRegion;
			pix = m_localStats[randomRegion].pcaColoringMatrix * pix + m_localStats[randomRegion].mean;
			if(m_parameters.clampLocalValues)
			{
				Eigen::VectorXd minValue = m_localStats[randomRegion].minValue;
				Eigen::VectorXd maxValue = m_localStats[randomRegion].maxValue;
				pix = pix.cwiseMin(maxValue).cwiseMax(minValue);
			}
		}
	});

#ifdef TEXSYN_DEBUG_FOTS_MAKE_FIGURE
	ImageType::VectorType half;
	half.resize(m_localStats[0].mean.size());
	half.setConstant(0.5);

	//Code for ZCA
	m_figureColoringOnlyRecoloredZCA = m_zcaWhitenedExemplar;
	m_figureColoringOnlyRecoloredZCA.forAllPixels([&] (ImageType::VectorType &pix, int x, int y)
	{
		ImageRegionMapType::ValueType region = m_foregroundRegionMap.pixel(x, y);
		if(region != BackgroundRegionID)
		{
			uint64_t seed = region + TEXSYN_DEBUG_FOTS_MAKE_FIGURE_SEED;

			//Alternative random region using this region as seed
			m_randomEngine.seed(seed);
			std::uniform_int_distribution<int> distribution(1, m_localStats.size()-1);
			int randomRegion = distribution(m_randomEngine);

			pix = m_localStats[randomRegion].zcaColoringMatrix * pix;
		}
	});

	m_figureColoringOnlyFinalZCA = m_figureColoringOnlyRecoloredZCA; //save for later
	m_figureColoringOnlyRecoloredZCA.forAllPixels([&] (ImageType::VectorType &pix, int x, int y)
	{
		ImageRegionMapType::ValueType region = m_foregroundRegionMap.pixel(x, y);
		if(region != BackgroundRegionID)
		{
			pix += half;
		}
	});

	m_figureColoringOnlyFinalZCA.forAllPixels([&] (ImageType::VectorType &pix, int x, int y)
	{
		ImageRegionMapType::ValueType region = m_foregroundRegionMap.pixel(x, y);
		if(region != BackgroundRegionID)
		{
			uint64_t seed = region + TEXSYN_DEBUG_FOTS_MAKE_FIGURE_SEED;

			//Alternative random region using this region as seed
			m_randomEngine.seed(seed);
			std::uniform_int_distribution<int> distribution(1, m_localStats.size()-1);
			int randomRegion = distribution(m_randomEngine);

			pix += m_localStats[randomRegion].mean;
			if(m_parameters.clampLocalValues)
			{
				Eigen::VectorXd minValue = m_localStats[randomRegion].minValue;
				Eigen::VectorXd maxValue = m_localStats[randomRegion].maxValue;
				pix = pix.cwiseMin(maxValue).cwiseMax(minValue);
			}
		}
	});

	//Code for PCA
	m_figureColoringOnlyRecoloredPCA = m_pcaWhitenedExemplar;
	m_figureColoringOnlyRecoloredPCA.forAllPixels([&] (ImageType::VectorType &pix, int x, int y)
	{
		ImageRegionMapType::ValueType region = m_foregroundRegionMap.pixel(x, y);
		if(region != BackgroundRegionID)
		{
			uint64_t seed = region + TEXSYN_DEBUG_FOTS_MAKE_FIGURE_SEED;

			//Alternative random region using this region as seed
			m_randomEngine.seed(seed);
			std::uniform_int_distribution<int> distribution(1, m_localStats.size()-1);
			int randomRegion = distribution(m_randomEngine);

			pix = m_localStats[randomRegion].pcaColoringMatrix * pix;
		}
	});

	m_figureColoringOnlyFinalPCA = m_figureColoringOnlyRecoloredPCA; //save for later
	m_figureColoringOnlyRecoloredPCA.forAllPixels([&] (ImageType::VectorType &pix, int x, int y)
	{
		ImageRegionMapType::ValueType region = m_foregroundRegionMap.pixel(x, y);
		if(region != BackgroundRegionID)
		{
			pix += half;
		}
	});

	m_figureColoringOnlyFinalPCA.forAllPixels([&] (ImageType::VectorType &pix, int x, int y)
	{
		ImageRegionMapType::ValueType region = m_foregroundRegionMap.pixel(x, y);
		if(region != BackgroundRegionID)
		{
			uint64_t seed = region + TEXSYN_DEBUG_FOTS_MAKE_FIGURE_SEED;

			//Alternative random region using this region as seed
			m_randomEngine.seed(seed);
			std::uniform_int_distribution<int> distribution(1, m_localStats.size()-1);
			int randomRegion = distribution(m_randomEngine);

			pix += m_localStats[randomRegion].mean;
			if(m_parameters.clampLocalValues)
			{
				Eigen::VectorXd minValue = m_localStats[randomRegion].minValue;
				Eigen::VectorXd maxValue = m_localStats[randomRegion].maxValue;
				pix = pix.cwiseMin(maxValue).cwiseMax(minValue);
			}
		}
	});
#endif
}

void FirstOrderTransferSynthesis::computeHistogramSpecificationsPCAandZCA()
{
	computeHistogramSpecifications(m_zcaWhitenedExemplar,
								   m_zcaForwardHistogramEqualizerLUTs, m_zcaInverseHistogramEqualizerLUTs,
								   m_zcaForwardFgLUT, m_zcaInverseFgLUT, false);
	computeHistogramSpecifications(m_pcaWhitenedExemplar,
								   m_pcaForwardHistogramEqualizerLUTs, m_pcaInverseHistogramEqualizerLUTs,
								   m_pcaForwardFgLUT, m_pcaInverseFgLUT, true);
}

void FirstOrderTransferSynthesis::computeHistogramSpecifications(ImageType &whitenedExemplar,
																 HistogramRespecificationLUTType &forwardLUTs, HistogramRespecificationLUTType &inverseLUTs,
																 HistogramEqualizer::LUTType &forwardFgLUT, HistogramEqualizer::LUTType &inverseFgLUT, bool isPCA)
{
	assert(m_localStats.size() > 0 && "computeWhiteningsAndColorings() must be called first.");
	forwardLUTs.resize(m_localStats.size());
	inverseLUTs.resize(m_localStats.size());

	//First, we make a normalized version of the whitened exemplar.
	//We first compute the range of the whitened exemplar.
	//We'll also have to note the min and max values as uniforms in the shader...
	m_minWhitenedValues.resize(m_exemplar.nbDimensions());
	m_maxWhitenedValues.resize(m_exemplar.nbDimensions());
	m_minWhitenedValues.setConstant(9999999999.0);
	m_maxWhitenedValues.setConstant(-99999999999.0);

	whitenedExemplar.forAllPixels([&] (ImageType::VectorType &pix, int x, int y)
	{
		ImageRegionMapType::ValueType region = m_foregroundRegionMap.pixel(x, y);
		if(region != BackgroundRegionID)
		{
			m_minWhitenedValues = m_minWhitenedValues.cwiseMin(pix);
			m_maxWhitenedValues = m_maxWhitenedValues.cwiseMax(pix);
		}
	});

	//We now make the actual image so that we can precompute histogram specifications on it.

	whitenedExemplar.forAllPixels([&] (ImageType::VectorType &pix, int x, int y)
	{
		ImageRegionMapType::ValueType region = m_foregroundRegionMap.pixel(x, y);
		if(region != BackgroundRegionID)
		{
#ifdef TEXSYN_WHITENING_GLOBAL_NORMALIZATION
			pix = (pix - m_minWhitenedValues).cwiseQuotient(m_maxWhitenedValues - m_minWhitenedValues);
#else
			if(isPCA)
				pix = (pix - m_localStats[region].pcaMinWhitened).cwiseQuotient(m_localStats[region].pcaMaxWhitened - m_localStats[region].pcaMinWhitened);
			else
				pix = (pix - m_localStats[region].zcaMinWhitened).cwiseQuotient(m_localStats[region].zcaMaxWhitened - m_localStats[region].zcaMinWhitened);
#endif
			pix = pix.cwiseMin(1.0).cwiseMax(0.0);
		}
	});

	for(size_t id=0; id<m_localStats.size(); ++id)
	{
		HistogramEqualizer histogramEqualizer(whitenedExemplar, &m_foregroundRegionMap, id, false);
		forwardLUTs[id] = histogramEqualizer.equalizationLUTs();
		inverseLUTs[id] = histogramEqualizer.inverseEqualizationLUTs();
	}
	HistogramEqualizer histogramEqualizer(whitenedExemplar, &m_foregroundRegionMap, -1, false);
	forwardFgLUT = histogramEqualizer.equalizationLUTs();
	inverseFgLUT = histogramEqualizer.inverseEqualizationLUTs();

	if(!isPCA)
	{
		m_testSpecificationZCA.init(whitenedExemplar.width()*2, whitenedExemplar.height(), whitenedExemplar.nbDimensions(), false);
		m_testSpecificationZCA.forAllPixels([&] (ImageType::VectorType &pix, int x, int y)
		{
			int xMod = x % whitenedExemplar.width();
			int yMod = y % whitenedExemplar.height();
			pix = whitenedExemplar.pixel(xMod, yMod);
			ImageRegionMapType::ValueType region = m_foregroundRegionMap.pixel(xMod, yMod);

			if(region != BackgroundRegionID)
			{
				//Roll random region
				//Use the origin to modulate the seed
				IndexType origin = m_localStats[region].origin;
				IndexType originSeed = IndexType(x, y) - origin;
				originSeed[0] /= whitenedExemplar.width();
				originSeed[1] /= whitenedExemplar.height();
				uint64_t seed = region + 100*originSeed[0] + 5000*originSeed[1] + m_parameters.seedOffset;

				//Alternative random region using this region as seed
				m_randomEngine.seed(seed);
				std::uniform_int_distribution<int> distribution(1, m_localStats.size()-1);
				int randomRegion = distribution(m_randomEngine);

				for(unsigned int d=0; d<m_exemplar.nbDimensions(); ++d)
				{
					//From normalized whitened space to equalized space
					constexpr int lutSize = HistogramEqualizer::lutSize;
					double lutIndexLowerD;
					double w = std::modf(pix(d) * (lutSize - 1), &lutIndexLowerD);
					int lutIndexLower = std::clamp(int(lutIndexLowerD), 0, lutSize - 1);
					int lutIndexHigher = std::clamp(lutIndexLower + 1, 0, lutSize - 1);

					ImageType::ValueType lutLowerValue = forwardLUTs[region][d][lutIndexLower];
					ImageType::ValueType lutHigherValue = forwardLUTs[region][d][lutIndexHigher];
					pix(d) = lutLowerValue + w * (lutHigherValue - lutLowerValue);

					//Specification
					double inverseLutIndexLowerD;
					w = std::modf(pix(d) * (lutSize - 1), &inverseLutIndexLowerD);
					int inverseLutIndexLower = std::clamp(int(inverseLutIndexLowerD), 0, lutSize - 1);
					int inverseLutIndexHigher = std::clamp(inverseLutIndexLower + 1, 0, lutSize - 1);
					ImageType::ValueType inverseLutLowerValue = inverseLUTs[randomRegion][d][inverseLutIndexLower];
					ImageType::ValueType inverseLutHigherValue = inverseLUTs[randomRegion][d][inverseLutIndexHigher];
					pix(d) = inverseLutLowerValue + w * (inverseLutHigherValue - inverseLutLowerValue);
				}

				//De-normalization
#ifdef TEXSYN_WHITENING_GLOBAL_NORMALIZATION
				pix = pix.cwiseProduct(m_maxWhitenedValues - m_minWhitenedValues) + m_minWhitenedValues; //To original
#else
				pix = pix.cwiseProduct(m_localStats[randomRegion].zcaMaxWhitened - m_localStats[randomRegion].zcaMinWhitened) + m_localStats[randomRegion].zcaMinWhitened; //To original
#endif

				//Coloring
				pix = m_localStats[randomRegion].zcaColoringMatrix * pix + m_localStats[randomRegion].mean;

				if(m_parameters.clampLocalValues)
				{
					Eigen::VectorXd minValue = m_localStats[randomRegion].minValue;
					Eigen::VectorXd maxValue = m_localStats[randomRegion].maxValue;
					pix = pix.cwiseMin(maxValue).cwiseMax(minValue);
				}
			}
		});
	}
	else
	{
		m_testSpecificationPCA.init(whitenedExemplar.width()*2, whitenedExemplar.height(), whitenedExemplar.nbDimensions(), false);
		m_testSpecificationPCA.forAllPixels([&] (ImageType::VectorType &pix, int x, int y)
		{
			int xMod = x % whitenedExemplar.width();
			int yMod = y % whitenedExemplar.height();
			pix = whitenedExemplar.pixel(xMod, yMod);
			ImageRegionMapType::ValueType region = m_foregroundRegionMap.pixel(xMod, yMod);

			if(region != BackgroundRegionID)
			{
				//Roll random region
				//Use the origin to modulate the seed
				IndexType origin = m_localStats[region].origin;
				IndexType originSeed = IndexType(x, y) - origin;
				originSeed[0] /= whitenedExemplar.width();
				originSeed[1] /= whitenedExemplar.height();
				uint64_t seed = region + 100*originSeed[0] + 5000*originSeed[1] + m_parameters.seedOffset;

				//Alternative random region using this region as seed
				m_randomEngine.seed(seed);
				std::uniform_int_distribution<int> distribution(1, m_localStats.size()-1);
				int randomRegion = distribution(m_randomEngine);

				for(unsigned int d=0; d<m_exemplar.nbDimensions(); ++d)
				{
					//From normalized whitened space to equalized space
					constexpr int lutSize = HistogramEqualizer::lutSize;
					double lutIndexLowerD;
					double w = std::modf(pix(d) * (lutSize - 1), &lutIndexLowerD);
					int lutIndexLower = std::clamp(int(lutIndexLowerD), 0, lutSize - 1);
					int lutIndexHigher = std::clamp(lutIndexLower + 1, 0, lutSize - 1);

					ImageType::ValueType lutLowerValue = forwardLUTs[region][d][lutIndexLower];
					ImageType::ValueType lutHigherValue = forwardLUTs[region][d][lutIndexHigher];
					pix(d) = lutLowerValue + w * (lutHigherValue - lutLowerValue);

					//Specification
					double inverseLutIndexLowerD;
					w = std::modf(pix(d) * (lutSize - 1), &inverseLutIndexLowerD);
					int inverseLutIndexLower = std::clamp(int(inverseLutIndexLowerD), 0, lutSize - 1);
					int inverseLutIndexHigher = std::clamp(inverseLutIndexLower + 1, 0, lutSize - 1);
					ImageType::ValueType inverseLutLowerValue = inverseLUTs[randomRegion][d][inverseLutIndexLower];
					ImageType::ValueType inverseLutHigherValue = inverseLUTs[randomRegion][d][inverseLutIndexHigher];
					pix(d) = inverseLutLowerValue + w * (inverseLutHigherValue - inverseLutLowerValue);
				}

				//De-normalization
#ifdef TEXSYN_WHITENING_GLOBAL_NORMALIZATION
				pix = pix.cwiseProduct(m_maxWhitenedValues - m_minWhitenedValues) + m_minWhitenedValues; //To original
#else
				pix = pix.cwiseProduct(m_localStats[randomRegion].pcaMaxWhitened - m_localStats[randomRegion].pcaMinWhitened) + m_localStats[randomRegion].pcaMinWhitened; //To original
#endif
				//Coloring
				pix = m_localStats[randomRegion].pcaColoringMatrix * pix + m_localStats[randomRegion].mean;

				if(m_parameters.clampLocalValues)
				{
					Eigen::VectorXd minValue = m_localStats[randomRegion].minValue;
					Eigen::VectorXd maxValue = m_localStats[randomRegion].maxValue;
					pix = pix.cwiseMin(maxValue).cwiseMax(minValue);
				}
			}
		});
	}

#ifdef TEXSYN_DEBUG_FOTS_MAKE_FIGURE

	ImageType::VectorType half;
	half.resize(m_localStats[0].mean.size());
	half.setConstant(0.5);

	if(!isPCA)
	{
		//Make the figure with all regions histogram equalized
		m_figureWhitenedZCA = m_zcaWhitenedExemplar;
		m_figureEqualizedZCA = m_zcaWhitenedExemplar;
		m_figureEqualizedZCA.forAllPixels([&] (ImageType::VectorType &pix, int x, int y)
		{
			ImageRegionMapType::ValueType region = m_foregroundRegionMap.pixel(x, y);
			if(region != BackgroundRegionID)
			{
				for(unsigned int d=0; d<m_exemplar.nbDimensions(); ++d)
				{
					//From normalized whitened space to equalized space
					constexpr int lutSize = HistogramEqualizer::lutSize;
					double lutIndexLowerD;
					double w = std::modf(pix(d) * (lutSize - 1), &lutIndexLowerD);
					int lutIndexLower = std::clamp(int(lutIndexLowerD), 0, lutSize - 1);
					int lutIndexHigher = std::clamp(lutIndexLower + 1, 0, lutSize - 1);

					ImageType::ValueType lutLowerValue = m_zcaForwardHistogramEqualizerLUTs[region][d][lutIndexLower];
					ImageType::ValueType lutHigherValue = m_zcaForwardHistogramEqualizerLUTs[region][d][lutIndexHigher];
					pix(d) = lutLowerValue + w * (lutHigherValue - lutLowerValue);
				}
			}
		});

		//Make the figure with all regions histogram specified
		m_figureSpecifiedZCA = m_figureEqualizedZCA;
		m_figureSpecifiedZCA.forAllPixels([&] (ImageType::VectorType &pix, int x, int y)
		{
			ImageRegionMapType::ValueType region = m_foregroundRegionMap.pixel(x, y);
			if(region != BackgroundRegionID)
			{
				//Alternative random region using this region as seed

				m_randomEngine.seed(region + TEXSYN_DEBUG_FOTS_MAKE_FIGURE_SEED);
				std::uniform_int_distribution<int> distribution(1, m_localStats.size()-1);
				int randomRegion = distribution(m_randomEngine);

				for(unsigned int d=0; d<m_exemplar.nbDimensions(); ++d)
				{
					//From equalized space to normalized whitened space (of another region)
					constexpr int lutSize = HistogramEqualizer::lutSize;
					double invLutIndexLowerD;
					double w = std::modf(pix(d) * (lutSize - 1), &invLutIndexLowerD);
					int invLutIndexLower = std::clamp(int(invLutIndexLowerD), 0, lutSize - 1);
					int invLutIndexHigher = std::clamp(invLutIndexLower + 1, 0, lutSize - 1);

					ImageType::ValueType invLutLowerValue = m_zcaInverseHistogramEqualizerLUTs[randomRegion][d][invLutIndexLower];
					ImageType::ValueType invLutHigherValue = m_zcaInverseHistogramEqualizerLUTs[randomRegion][d][invLutIndexHigher];
					pix(d) = invLutLowerValue + w * (invLutHigherValue - invLutLowerValue);
				}
			}
		});

		m_figureRecoloredZCA = m_figureSpecifiedZCA; //save it for later

		m_figureRecoloredZCA.forAllPixels([&] (ImageType::VectorType &pix, int x, int y)
		{
			ImageRegionMapType::ValueType region = m_foregroundRegionMap.pixel(x, y);
			if(region != BackgroundRegionID)
			{
				//Alternative random region using this region as seed
				m_randomEngine.seed(region + TEXSYN_DEBUG_FOTS_MAKE_FIGURE_SEED);
				std::uniform_int_distribution<int> distribution(1, m_localStats.size()-1);
				int randomRegion = distribution(m_randomEngine);

#ifdef TEXSYN_WHITENING_GLOBAL_NORMALIZATION
				pix = pix.cwiseProduct(m_maxWhitenedValues - m_minWhitenedValues) + m_minWhitenedValues; //To original whitened space
#else
				pix = pix.cwiseProduct(m_localStats[randomRegion].zcaMaxWhitened - m_localStats[randomRegion].zcaMinWhitened) + m_localStats[randomRegion].zcaMinWhitened; //To original whitened space
#endif
				pix = m_localStats[randomRegion].zcaColoringMatrix * pix;
			}
		});

		m_figureFinalZCA = m_figureRecoloredZCA; //save it for later

		m_figureRecoloredZCA.forAllPixels([&] (ImageType::VectorType &pix, int x, int y)
		{
			ImageRegionMapType::ValueType region = m_foregroundRegionMap.pixel(x, y);
			if(region != BackgroundRegionID)
			{
				pix += half;
			}
		});

		m_figureFinalZCA.forAllPixels([&] (ImageType::VectorType &pix, int x, int y)
		{
			ImageRegionMapType::ValueType region = m_foregroundRegionMap.pixel(x, y);
			if(region != BackgroundRegionID)
			{
				//Alternative random region using this region as seed
				m_randomEngine.seed(region + TEXSYN_DEBUG_FOTS_MAKE_FIGURE_SEED);
				std::uniform_int_distribution<int> distribution(1, m_localStats.size()-1);
				int randomRegion = distribution(m_randomEngine);
				pix += m_localStats[randomRegion].mean;
			}
		});
	}
	else
	{
		m_figureWhitenedPCA = m_pcaWhitenedExemplar;
		m_figureEqualizedPCA = m_pcaWhitenedExemplar;
		m_figureEqualizedPCA.forAllPixels([&] (ImageType::VectorType &pix, int x, int y)
		{
			ImageRegionMapType::ValueType region = m_foregroundRegionMap.pixel(x, y);
			if(region != BackgroundRegionID)
			{
				for(unsigned int d=0; d<m_exemplar.nbDimensions(); ++d)
				{
					//From normalized whitened space to equalized space
					constexpr int lutSize = HistogramEqualizer::lutSize;
					double lutIndexLowerD;
					double w = std::modf(pix(d) * (lutSize - 1), &lutIndexLowerD);
					int lutIndexLower = std::clamp(int(lutIndexLowerD), 0, lutSize - 1);
					int lutIndexHigher = std::clamp(lutIndexLower + 1, 0, lutSize - 1);

					ImageType::ValueType lutLowerValue = m_pcaForwardHistogramEqualizerLUTs[region][d][lutIndexLower];
					ImageType::ValueType lutHigherValue = m_pcaForwardHistogramEqualizerLUTs[region][d][lutIndexHigher];
					pix(d) = lutLowerValue + w * (lutHigherValue - lutLowerValue);
				}
			}
		});

		//Make the figure with all regions histogram specified
		m_figureSpecifiedPCA = m_figureEqualizedPCA;
		m_figureSpecifiedPCA.forAllPixels([&] (ImageType::VectorType &pix, int x, int y)
		{
			ImageRegionMapType::ValueType region = m_foregroundRegionMap.pixel(x, y);
			if(region != BackgroundRegionID)
			{
				//Alternative random region using this region as seed

				m_randomEngine.seed(region + TEXSYN_DEBUG_FOTS_MAKE_FIGURE_SEED);
				std::uniform_int_distribution<int> distribution(1, m_localStats.size()-1);
				int randomRegion = distribution(m_randomEngine);

				for(unsigned int d=0; d<m_exemplar.nbDimensions(); ++d)
				{
					//From equalized space to normalized whitened space (of another region)
					constexpr int lutSize = HistogramEqualizer::lutSize;
					double invLutIndexLowerD;
					double w = std::modf(pix(d) * (lutSize - 1), &invLutIndexLowerD);
					int invLutIndexLower = std::clamp(int(invLutIndexLowerD), 0, lutSize - 1);
					int invLutIndexHigher = std::clamp(invLutIndexLower + 1, 0, lutSize - 1);

					ImageType::ValueType invLutLowerValue = m_pcaInverseHistogramEqualizerLUTs[randomRegion][d][invLutIndexLower];
					ImageType::ValueType invLutHigherValue = m_pcaInverseHistogramEqualizerLUTs[randomRegion][d][invLutIndexHigher];
					pix(d) = invLutLowerValue + w * (invLutHigherValue - invLutLowerValue);
				}
			}
		});
		m_figureRecoloredPCA = m_figureSpecifiedPCA; //save it for later
		m_figureRecoloredPCA.forAllPixels([&] (ImageType::VectorType &pix, int x, int y)
		{
			ImageRegionMapType::ValueType region = m_foregroundRegionMap.pixel(x, y);
			if(region != BackgroundRegionID)
			{
				//Alternative random region using this region as seed
				m_randomEngine.seed(region + TEXSYN_DEBUG_FOTS_MAKE_FIGURE_SEED);
				std::uniform_int_distribution<int> distribution(1, m_localStats.size()-1);
				int randomRegion = distribution(m_randomEngine);
#ifdef TEXSYN_WHITENING_GLOBAL_NORMALIZATION
				pix = pix.cwiseProduct(m_maxWhitenedValues - m_minWhitenedValues) + m_minWhitenedValues; //To original whitened space
#else
				pix = pix.cwiseProduct(m_localStats[randomRegion].pcaMaxWhitened - m_localStats[randomRegion].pcaMinWhitened) + m_localStats[randomRegion].pcaMinWhitened; //To original whitened space
#endif
				pix = m_localStats[randomRegion].pcaColoringMatrix * pix;
			}
		});

		m_figureFinalPCA = m_figureRecoloredPCA; //save it for later

		m_figureRecoloredPCA.forAllPixels([&] (ImageType::VectorType &pix, int x, int y)
		{
			ImageRegionMapType::ValueType region = m_foregroundRegionMap.pixel(x, y);
			if(region != BackgroundRegionID)
			{
				pix += half;
			}
		});

		m_figureFinalPCA.forAllPixels([&] (ImageType::VectorType &pix, int x, int y)
		{
			ImageRegionMapType::ValueType region = m_foregroundRegionMap.pixel(x, y);
			if(region != BackgroundRegionID)
			{
				//Alternative random region using this region as seed
				m_randomEngine.seed(region + TEXSYN_DEBUG_FOTS_MAKE_FIGURE_SEED);
				std::uniform_int_distribution<int> distribution(1, m_localStats.size()-1);
				int randomRegion = distribution(m_randomEngine);
				pix += m_localStats[randomRegion].mean;
			}
		});
	}

#endif
}

FirstOrderTransferSynthesis::ImageType FirstOrderTransferSynthesis::synthesize()
{
	assert(m_exemplar.isInitialized() && "exemplar is not initialized.");
	assert(m_foregroundRegionMap.isInitialized() && "foreground region map is not initialized.");
	ImageType result;
	result.init(m_exemplar.width(), m_exemplar.height(), m_exemplar.nbDimensions());
	result.forAllImages([&] (ImageType::ImageScalarType &image, unsigned int d)
	{
		image.forAllPixels([&] (ImageType::ValueType &pix, int x, int y)
		{
			ImageType::ValueType exemplarPix = m_exemplar.pixel(x, y, d);
			ImageRegionMapType::ValueType region = m_foregroundRegionMap.pixel(x, y);
			pix = exemplarPix;
		});
	});
	return result;
}

const FirstOrderTransferSynthesis::ImageType &FirstOrderTransferSynthesis::localMeans() const
{
	return m_localMeansTexture;
}

const FirstOrderTransferSynthesis::ImageType &FirstOrderTransferSynthesis::localVariances() const
{
	return m_localVariancesTexture;
}

const FirstOrderTransferSynthesis::ImageType &FirstOrderTransferSynthesis::localCovariances() const
{
	return m_localCovariancesTexture;
}

const FirstOrderTransferSynthesis::ImageType &FirstOrderTransferSynthesis::whitenedExemplar() const
{
	return m_zcaWhitenedExemplar;
}

const FirstOrderTransferSynthesis::ImageType &FirstOrderTransferSynthesis::testReoffsetting() const
{
	return m_testReoffsetting;
}

const FirstOrderTransferSynthesis::ImageType &FirstOrderTransferSynthesis::testRecoloringZCA() const
{
	return m_testRecoloringZCA;
}

const FirstOrderTransferSynthesis::ImageType &FirstOrderTransferSynthesis::testRecoloringPCA() const
{
	return m_testRecoloringPCA;
}

const FirstOrderTransferSynthesis::ImageType &FirstOrderTransferSynthesis::testSpecificationZCA() const
{
	return m_testSpecificationZCA;
}

const FirstOrderTransferSynthesis::ImageType &FirstOrderTransferSynthesis::testSpecificationPCA() const
{
	return m_testSpecificationPCA;
}

void FirstOrderTransferSynthesis::seedFill(	ImageRegionMapType &regionMap, int x, int y, ImageRegionValueType value,
											const bool &func_validPixel(int, int))
{
	if(!regionMap.isPixelValid(x, y))
		return;
	ImageRegionValueType pix = regionMap.pixel(x, y);
	if(pix != 0)
		return;
	if(func_validPixel(x, y))
	{
		seedFill(regionMap, x+1, y, value, func_validPixel);
		seedFill(regionMap, x, y+1, value, func_validPixel);
		seedFill(regionMap, x-1, y, value, func_validPixel);
		seedFill(regionMap, x, y-1, value, func_validPixel);
	}
}

void FirstOrderTransferSynthesis::increaseFillOnce(	ImageRegionMapType &regionMap, int x, int y,
													bool func_validPixel(int, int))
{
	if(!regionMap.isPixelValid(x, y))
		return;
	ImageRegionMapType::ValueType pix = regionMap.pixel(x, y);
	if(pix != 0)
		return;
	if(func_validPixel(x+1, y))
		regionMap.setPixel(x+1, y, pix);
	if(func_validPixel(x, y+1))
		regionMap.setPixel(x, y+1, pix);
	if(func_validPixel(x-1, y))
		regionMap.setPixel(x-1, y, pix);
	if(func_validPixel(x, y-1))
		regionMap.setPixel(x, y-1, pix);
}

void FirstOrderTransferSynthesis::whitenImageLocally(ImageType &image, bool usePCA)
{
	image.forAllPixels([&] (ImageType::VectorType &pix, int x, int y)
	{
		ImageRegionMapType::ValueType region = m_foregroundRegionMap.pixel(x, y);
		if(region != BackgroundRegionID)
		{
			if(usePCA)
			{
				pix = m_localStats[region].pcaWhiteningMatrix * (pix - m_localStats[region].mean);
				m_localStats[region].pcaMinWhitened = m_localStats[region].pcaMinWhitened.cwiseMin(pix);
				m_localStats[region].pcaMaxWhitened = m_localStats[region].pcaMaxWhitened.cwiseMax(pix);
				m_foregroundStats.pcaMinWhitened = m_foregroundStats.pcaMinWhitened.cwiseMin(pix);
				m_foregroundStats.pcaMaxWhitened = m_foregroundStats.pcaMaxWhitened.cwiseMax(pix);
			}
			else
			{
				pix = m_localStats[region].zcaWhiteningMatrix * (pix - m_localStats[region].mean);
				m_localStats[region].zcaMinWhitened = m_localStats[region].zcaMinWhitened.cwiseMin(pix);
				m_localStats[region].zcaMaxWhitened = m_localStats[region].zcaMaxWhitened.cwiseMax(pix);
				m_foregroundStats.zcaMinWhitened = m_foregroundStats.zcaMinWhitened.cwiseMin(pix);
				m_foregroundStats.zcaMaxWhitened = m_foregroundStats.zcaMaxWhitened.cwiseMax(pix);
			}
		}
	});

	//Rig the min/max if they are equal to avoid division by 0 in the shader
	for(size_t id=0; id<m_localStats.size(); ++id)
	{
		for(unsigned int i=0; i<m_localStats[id].zcaMinWhitened.size(); ++i)
		{
			if(usePCA && m_localStats[id].pcaMinWhitened[i] == m_localStats[id].pcaMaxWhitened[i])
			{
				m_localStats[id].pcaMinWhitened[i] = 0.0;
				m_localStats[id].pcaMaxWhitened[i] = 1.0;
			}
			else if(!usePCA && m_localStats[id].zcaMinWhitened[i] == m_localStats[id].zcaMaxWhitened[i])
			{
				m_localStats[id].zcaMinWhitened[i] = 0.0;
				m_localStats[id].zcaMaxWhitened[i] = 1.0;
			}
		}
	}
	return;
}

void FirstOrderTransferSynthesis::whiteningAndColorings(const Eigen::MatrixXd &covariance,
														Eigen::MatrixXd &zcaWhitening, Eigen::MatrixXd &zcaColoring,
														Eigen::MatrixXd &pcaWhitening, Eigen::MatrixXd &pcaColoring)
{
	const double eps = 10e-5;

	//Check if all cells of the covariance matrix are exactly identical
	double firstValue = covariance(0, 0);
	bool cellsAreIdentical = true;
	for(int r=0; r<covariance.rows() && cellsAreIdentical; ++r)
	{
		for(int c=0; c<covariance.cols() && cellsAreIdentical; ++c)
		{
			if(covariance(r, c) != firstValue)
			{
				cellsAreIdentical = false;
			}
		}
	}
	if(cellsAreIdentical)
	{
		pcaWhitening = Eigen::MatrixXd::Identity(covariance.rows(), covariance.cols()) * (1.0 / std::sqrt(covariance(0, 0)));
		zcaWhitening = pcaWhitening;

		pcaColoring = Eigen::MatrixXd::Identity(covariance.rows(), covariance.cols()) * std::sqrt(covariance(0, 0));
		zcaColoring = pcaColoring;
	}
	else
	{
		Eigen::SelfAdjointEigenSolver<Eigen::MatrixXd> eigenSolver(covariance);
		Eigen::VectorXd eigenValues = eigenSolver.eigenvalues();
		for(int i=0; i<eigenValues.size(); ++i)
		{
			eigenValues(i) += eps;
		}
		Eigen::MatrixXd eigenVectors = eigenSolver.eigenvectors();
		//Find the closest orthonormal axis to each eigen vector. Rotate the eigen vector if it's going the opposite way compared to the axis.
		for(int i=0; i<eigenVectors.cols(); ++i)
		{
			Eigen::VectorXd pcaAxis = eigenVectors.col(i);
			int maxIndex;
			pcaAxis.cwiseAbs().maxCoeff(&maxIndex);
			if(eigenVectors.col(i)(maxIndex) < 0)
				eigenVectors.col(i) = -eigenVectors.col(i);
		}

		Eigen::MatrixXd invSqrtEigenValues = eigenValues.cwiseSqrt().cwiseInverse().asDiagonal();
		pcaWhitening = invSqrtEigenValues * eigenVectors.transpose();
		zcaWhitening = eigenVectors * pcaWhitening;

		Eigen::MatrixXd sqrtEigenValues = eigenSolver.eigenvalues().cwiseSqrt().asDiagonal();
		pcaColoring = eigenVectors * sqrtEigenValues;
		zcaColoring = pcaColoring * eigenVectors.transpose();
	}
}

void FirstOrderTransferSynthesis::setParameters(const Parameters &params)
{
	m_parameters = params;
}

void FirstOrderTransferSynthesis::setSeedOffset(uint64_t offset)
{
	m_parameters.seedOffset = offset;
}

void FirstOrderTransferSynthesis::setClampLocalValues(bool clamp)
{
	m_parameters.clampLocalValues = clamp;
}

void FirstOrderTransferSynthesis::computeOrigins()
{
	int nbRegions = m_localStats.size(); //-1 ? Should be a function.
	for(int region=0; region<nbRegions; ++region)
	{
		m_localStats[region].origin = computeOrigin(region);
	}
	m_foregroundStats.origin = IndexType();
}

FirstOrderTransferSynthesis::IndexType FirstOrderTransferSynthesis::computeOrigin(int region)
{
	int xMin=m_foregroundRegionMap.width()-1, xMax=0, yMin=m_foregroundRegionMap.height()-1, yMax=0;
	m_foregroundRegionMap.forAllPixels([&] (const ImageRegionMapType::ValueType &regionPix, int x, int y)
	{
		if(regionPix == region)
		{
			xMin = std::min(x, xMin);
			xMax = std::max(x, xMax);
			yMin = std::min(y, yMin);
			yMax = std::max(y, yMax);
		}
	});
	int xMinSave = xMin;

	//curate x positions to take periodicity in account
	if(xMin == 0 && xMax == m_foregroundRegionMap.width()-1)
	{
		//curation of xMin
		xMin=m_foregroundRegionMap.width()-1;
		bool b = true;
		while(b)
		{
			--xMin;
			b = false;
			if(xMin>0)
			{
				for(int y=yMin; y<=yMax && !b; ++y)
				{
					ImageRegionMapType::ValueType regionPix = m_foregroundRegionMap.pixel(xMin, y);
					if(region == regionPix)
					{
						b = true;
					}
				}
				if(!b)
				{
					++xMin;
				}
			}
		}
	}

	//curate y positions
	if(yMin == 0 && yMax == m_foregroundRegionMap.height()-1)
	{
		//curation of yMin
		yMin=m_foregroundRegionMap.height()-1;
		bool b = true;
		while(b)
		{
			--yMin;
			b = false;
			if(yMin>0)
			{
				for(int x=xMinSave; x<=xMax && !b; ++x)
				{
					ImageRegionMapType::ValueType regionPix = m_foregroundRegionMap.pixel(x, yMin);
					if(region == regionPix)
					{
						b = true;
					}
				}
				if(!b)
				{
					++yMin;
				}
			}
		}
	}

	return IndexType(xMin, yMin);
}

}
