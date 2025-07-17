#include "first_order_transfer_synthesis.h"

namespace TexSyn
{

void FirstOrderTransferSynthesis::FirstOrderStats::initFirstOrderStatistics(int nbDimensions)
{
	mean.resize(nbDimensions);
	mean.setZero();
	covarianceMatrix.resize(nbDimensions, nbDimensions);
	covarianceMatrix.setZero();
	coloringMatrix.resize(nbDimensions, nbDimensions);
	coloringMatrix.setZero();
	whiteningMatrix.resize(nbDimensions, nbDimensions);
	whiteningMatrix.setZero();
	minValue.resize(nbDimensions);
	minValue.setConstant(9999999999.0);
	maxValue.resize(nbDimensions);
	maxValue.setConstant(-99999999999.0);
}

FirstOrderTransferSynthesis::FirstOrderTransferSynthesis():
	ByExampleTextureSynthesis(),
	m_localMeansTexture(),
	m_localVariancesTexture(),
	m_localCovariancesTexture(),
	m_whitenedExemplar(),
	m_testColoring(),
	m_foregroundRegionMap(),
	m_backgroundRegionMap(),
	m_multivariateTransform(),
	m_gaussianTransfer(),
	m_foregroundStats(),
	m_localStats(),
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

	//Actually while we're at it let's compute the origin


	//Debug texture
	m_localMeansTexture.init(m_exemplar.width(), m_exemplar.height(), m_exemplar.nbDimensions());
	m_foregroundRegionMap.forAllPixels([&] (const ImageRegionMapType::ValueType &pix, int x, int y)
	{
		m_localMeansTexture.setPixel(x, y, m_localStats[pix].mean);
	});

	computeOrigins();
}

void FirstOrderTransferSynthesis::computeCovariances()
{
	assert(m_localStats.size() > 0 && "computeMeans() must be called first.");
	//I add fg pixels in an individual matrix, just in case I could get computation inacurracies... probably not though
	Eigen::MatrixXd fgMatrix;
	fgMatrix.resize(m_exemplar.width()*m_exemplar.height(), m_exemplar.nbDimensions());
	fgMatrix.setZero();
	int u = 0;
	std::vector<int> nbPixels;
	nbPixels.resize(m_localStats.size(), 0);
	for(size_t id=0; id<nbPixels.size(); ++id)
	{
		m_localStats[id].covarianceMatrix.resize(m_exemplar.nbDimensions(), m_exemplar.nbDimensions());
		m_localStats[id].covarianceMatrix.setZero();
	}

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
			for(unsigned int v = 0; v<m_exemplar.nbDimensions(); ++v)
			{
				fgMatrix(u, v) = m_exemplar.pixel(x, y, v);
			}
			++u;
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

	//Putting this into a matrix and computing it from the Eigen lib
	//m.conservativeResize(u+1, m_exemplar.nbDimensions()); //why u+1 again?
	fgMatrix.conservativeResize(u, m_exemplar.nbDimensions());
	if(fgMatrix.rows() <= 1)
	{
		m_foregroundStats.covarianceMatrix.setZero();
	}
	else
	{
		Eigen::VectorXd mean = fgMatrix.colwise().mean();
		Eigen::MatrixXd centered = fgMatrix.rowwise() - mean.transpose();
		m_foregroundStats.covarianceMatrix = (centered.adjoint() * centered) / double(fgMatrix.rows() - 1);
	}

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
		m_localCovariancesTexture.setPixel(x, y, 0, m_localStats[pix].covarianceMatrix(1, 0)
										   / (sqrt(m_localStats[pix].covarianceMatrix(0, 0)) * sqrt(m_localStats[pix].covarianceMatrix(1, 1)))); //R-G
		m_localCovariancesTexture.setPixel(x, y, 1, m_localStats[pix].covarianceMatrix(2, 0)
										   / (sqrt(m_localStats[pix].covarianceMatrix(0, 0)) * sqrt(m_localStats[pix].covarianceMatrix(2, 2)))); //R-B
		m_localCovariancesTexture.setPixel(x, y, 2, m_localStats[pix].covarianceMatrix(2, 1)
										   / (sqrt(m_localStats[pix].covarianceMatrix(2, 2)) * sqrt(m_localStats[pix].covarianceMatrix(1, 1)))); //G-B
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
		m_localStats[id].whiteningMatrix = whiteningMatrixOfRegion(id);
		m_localStats[id].coloringMatrix = coloringMatrixOfRegion(id);
	}

	m_whitenedExemplar = m_exemplar;
	whitenImageLocally(m_whitenedExemplar);

	//Debug
	std::vector<int> distributionDebugNotes;
	distributionDebugNotes.resize(m_localStats.size(), 0);

	m_testColoring = m_whitenedExemplar;
	m_testColoring.forAllPixels([&] (ImageType::VectorType &pix, int x, int y)
	{
		ImageRegionMapType::ValueType region = m_foregroundRegionMap.pixel(x, y);

		if(region != BackgroundRegionID)
		{
			//Alternative random region using this region as seed
			m_randomEngine.seed(region);
			std::uniform_int_distribution<int> distribution(1, m_localStats.size()-1);
			int randomRegion = distribution(m_randomEngine);

			distributionDebugNotes[region] = randomRegion;
			pix = m_localStats[randomRegion].coloringMatrix * pix + m_localStats[randomRegion].mean;
			if(m_parameters.clampLocalValues)
			{
				Eigen::VectorXd minValue = m_localStats[randomRegion].minValue;
				Eigen::VectorXd maxValue = m_localStats[randomRegion].maxValue;
				pix = pix.cwiseMin(maxValue).cwiseMax(minValue);
			}
			//pix = m_localStats[region].coloringMatrix * pix + m_localStats[region].mean; //original
		}
	});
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
			if(region != BackgroundRegionID)
			{
				ImageType::ValueType localMean = m_localMeansTexture.pixel(x, y, d);
				Eigen::VectorXd randomMean = drawNormalMultivariateDistribution(region);

				pix = std::min(1.0, std::max(0.0, (exemplarPix + (randomMean(d) - localMean))+ exemplarPix * (1.0)));
			}
			else
			{
				pix = exemplarPix;
			}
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
	return m_whitenedExemplar;
}

const FirstOrderTransferSynthesis::ImageType &FirstOrderTransferSynthesis::testColoring() const
{
	return m_testColoring;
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

void FirstOrderTransferSynthesis::whitenImageLocally(ImageType &image)
{
	image.forAllPixels([&] (ImageType::VectorType &pix, int x, int y)
	{
		ImageRegionMapType::ValueType region = m_foregroundRegionMap.pixel(x, y);
		if(region != BackgroundRegionID)
		{
			pix = m_localStats[region].whiteningMatrix * (pix - m_localStats[region].mean);
		}
	});
}

Eigen::MatrixXd FirstOrderTransferSynthesis::whiteningMatrixOfRegion(int id)
{
	const double eps = 10e-5;
	Eigen::SelfAdjointEigenSolver<Eigen::MatrixXd> eigenSolver(m_localStats[id].covarianceMatrix);
	Eigen::VectorXd eigenValues = eigenSolver.eigenvalues();
	for(int i=0; i<eigenValues.size(); ++i)
	{
		eigenValues(i) += eps;
	}
	Eigen::MatrixXd invSqrtEigenValues = eigenValues.cwiseSqrt().cwiseInverse().asDiagonal();
	Eigen::MatrixXd whitening = invSqrtEigenValues * eigenSolver.eigenvectors().transpose();
	if(m_parameters.whiteningMethod == WhiteningMethodZCA)
	{
		whitening = eigenSolver.eigenvectors() * whitening;
	}
	return whitening;
}

Eigen::MatrixXd FirstOrderTransferSynthesis::coloringMatrixOfRegion(int id)
{
	Eigen::SelfAdjointEigenSolver<Eigen::MatrixXd> eigenSolver(m_localStats[id].covarianceMatrix);
	Eigen::MatrixXd sqrtEigenValues = eigenSolver.eigenvalues().cwiseSqrt().asDiagonal();
	Eigen::MatrixXd coloring = eigenSolver.eigenvectors() * sqrtEigenValues;
	if(m_parameters.whiteningMethod == WhiteningMethodZCA)
	{
		coloring = coloring * eigenSolver.eigenvectors().transpose();
	}
	return coloring;
}

void FirstOrderTransferSynthesis::initNormalMultivariateDistribution()
{
	Eigen::SelfAdjointEigenSolver<Eigen::MatrixXd> eigenSolver(m_foregroundStats.covarianceMatrix);
	m_multivariateTransform = eigenSolver.eigenvectors() * eigenSolver.eigenvalues().cwiseSqrt().asDiagonal();
}

Eigen::VectorXd FirstOrderTransferSynthesis::drawNormalMultivariateDistribution(uint64_t seed)
{
	assert(m_multivariateTransform.size() != 0 && "init_normal_multivariate_distribution() must be called first.");
	if(seed != 0)
	{
		m_randomEngine.seed(seed);
	}
	std::normal_distribution normalDistribution{0.0, 1.0};

	Eigen::VectorXd result;
	result.resize(m_foregroundStats.mean.size());
	for(int i=0; i<result.size(); ++i)
	{
		result(i) = normalDistribution(m_randomEngine);
	}
	result = m_foregroundStats.mean + m_multivariateTransform * result;
	for(int i=0; i<result.size(); ++i)
	{
		result(i) = std::max(0.0, std::min(1.0, result(i)));
	}
	return result;
}

void FirstOrderTransferSynthesis::setParameters(const Parameters &params)
{
	m_parameters = params;
}

void FirstOrderTransferSynthesis::setWhiteningMethod(WhiteningMethod method)
{
	m_parameters.whiteningMethod = method;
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
			}
			if(!b)
			{
				++xMin;
			}
		}

		// //curation of xMax
		// xMax=0;
		// b = true;
		// while(b)
		// {
		// 	++xMax;
		// 	b = false;
		// 	if(xMax < m_foregroundRegionMap.width())
		// 	{
		// 		for(int y=yMin; y<=yMax && !b; ++y)
		// 		{
		// 			ImageRegionMapType::ValueType regionPix = m_foregroundRegionMap.pixel(xMax, y);
		// 			if(region == regionPix)
		// 			{
		// 				b = true;
		// 			}
		// 		}
		// 	}
		// 	if(!b)
		// 	{
		// 		--xMax;
		// 	}
		// }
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
				for(int x=xMin; x<=xMax && !b; ++x)
				{
					ImageRegionMapType::ValueType regionPix = m_foregroundRegionMap.pixel(x, yMin);
					if(region == regionPix)
					{
						b = true;
					}
				}
			}
			if(!b)
			{
				++yMin;
			}
		}

		// //curation of yMax
		// yMax=0;
		// b = true;
		// while(b)
		// {
		// 	++yMax;
		// 	b = false;
		// 	if(yMax < m_foregroundRegionMap.height())
		// 	{
		// 		for(int x=xMin; x<=xMax && !b; ++x)
		// 		{
		// 			ImageRegionMapType::ValueType regionPix = m_foregroundRegionMap.pixel(x, yMax);
		// 			if(region == regionPix)
		// 			{
		// 				b = true;
		// 			}
		// 		}
		// 	}
		// 	if(!b)
		// 	{
		// 		--yMax;
		// 	}
		// }
	}

	return IndexType(xMin, yMin);
}

}
