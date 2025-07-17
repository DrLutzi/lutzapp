#ifndef FIRST_ORDER_TRANSFER_SYNTHESIS_H
#define FIRST_ORDER_TRANSFER_SYNTHESIS_H

#include <random>
#include "image_vector.h"
#include <eigen3/Eigen/Core>
#include "eigen3/Eigen/Dense"
#include "gaussian_transfer.h"
#include "texture_synthesis.h"
#include <map>

namespace TexSyn
{

class FirstOrderTransferSynthesis : public ByExampleTextureSynthesis
{
public:

	using ImageScalarType = ImageScalar<double>;
	using ImageRegionMapType = ImageScalar<int>;
	using ImageType = ImageVector<double>;
	using IndexType = ImageRegionMapType::IndexType;
	using ArrayType = ImageType::VectorType;
	using ImageRegionValueType = ImageRegionMapType::ValueType;

	static const int BackgroundRegionID = 0;
	enum WhiteningMethod
	{
		WhiteningMethodPCA,
		WhiteningMethodZCA
	};

	class FirstOrderStats
	{
	public:
		Eigen::VectorXd mean;
		Eigen::MatrixXd covarianceMatrix;
		Eigen::MatrixXd whiteningMatrix;
		Eigen::MatrixXd coloringMatrix;
		Eigen::VectorXd minValue;
		Eigen::VectorXd maxValue;
		IndexType origin;

		void initFirstOrderStatistics(int nbDimensions);
	};

	class Parameters
	{
	public:
		WhiteningMethod whiteningMethod = WhiteningMethodPCA;
		uint64_t seedOffset = 0;
		bool clampLocalValues = true;
	};

	FirstOrderTransferSynthesis();

	void setForegroundRegionMap(const ImageRegionMapType &regionMap);
	void computeMeans();
	void computeCovariances();
	void computeWhiteningsAndColorings();

	void initNormalMultivariateDistribution();
	Eigen::VectorXd drawNormalMultivariateDistribution(uint64_t seed = 0);

	void computeOrigins();
	IndexType computeOrigin(int region);

	//Parameters
	void setParameters(const Parameters &params);
	void setWhiteningMethod(WhiteningMethod method);
	void setSeedOffset(uint64_t offset);
	void setClampLocalValues(bool clamp);

	ImageType synthesize();
	const ImageType &localMeans() const;
	const ImageType &localVariances() const;
	const ImageType &localCovariances() const;
	const ImageType &whitenedExemplar() const;
	const ImageType &testColoring() const;

	const FirstOrderStats &foregroundStats() const
	{
		return m_foregroundStats;
	}

	const std::vector<FirstOrderStats> &localStats() const
	{
		return m_localStats;
	}

	const ImageRegionMapType &foregroundRegionMap() const
	{
		return m_foregroundRegionMap;
	}

private:

	void seedFill(	ImageRegionMapType &regionMap, int x, int y, ImageRegionValueType value,
					const bool &func_validPixel(int, int));
	void increaseFillOnce(ImageRegionMapType &regionMap, int x, int y,
							bool func_validPixel(int, int));

	void whitenImageLocally(ImageType &image);

	Eigen::MatrixXd whiteningMatrixOfRegion(int id);
	Eigen::MatrixXd coloringMatrixOfRegion(int id);

	///Debug textures
	ImageType m_localMeansTexture;					///<texture storing the locally stationary means
	ImageType m_localVariancesTexture;				///<texture storing the locally stationary variances
	ImageType m_localCovariancesTexture;			///<texture storing the locally stationary covariances
	ImageType m_whitenedExemplar;					///<texture storing the whitened exemplar
	ImageType m_testColoring;						///<texture to test that coloring the whitened exemplar is the exemplar

	ImageRegionMapType m_foregroundRegionMap;		///<map storing an ID for each individual region of the foreground
	ImageRegionMapType m_backgroundRegionMap;		///<map storing an ID for each individual region of the background

	Eigen::MatrixXd m_multivariateTransform;
	GaussianTransfer m_gaussianTransfer;

	FirstOrderStats m_foregroundStats;
	std::vector<FirstOrderStats> m_localStats;

	Parameters m_parameters;

	std::mt19937 m_randomEngine;
};

}

#endif // FIRST_ORDER_TRANSFER_SYNTHESIS_H
