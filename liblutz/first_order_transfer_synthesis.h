#ifndef FIRST_ORDER_TRANSFER_SYNTHESIS_H
#define FIRST_ORDER_TRANSFER_SYNTHESIS_H

#include <random>
#include "image_vector.h"
#include <eigen3/Eigen/Core>
#include "eigen3/Eigen/Dense"
#include "gaussian_transfer.h"
#include "texture_synthesis.h"
#include <map>
#include "histogram_equalizer.h"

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
	using HistogramRespecificationLUTType = std::vector<HistogramEqualizer::LUTType>;

	static const int BackgroundRegionID = 0;

	class FirstOrderStats
	{
	public:
		Eigen::VectorXd mean;
		Eigen::MatrixXd covarianceMatrix;
		Eigen::MatrixXd zcaWhiteningMatrix;
		Eigen::MatrixXd zcaColoringMatrix;
		Eigen::MatrixXd pcaWhiteningMatrix;
		Eigen::MatrixXd pcaColoringMatrix;
		Eigen::VectorXd minValue;
		Eigen::VectorXd maxValue;
		Eigen::VectorXd zcaMinWhitened;
		Eigen::VectorXd zcaMaxWhitened;
		Eigen::VectorXd pcaMinWhitened;
		Eigen::VectorXd pcaMaxWhitened;
		IndexType origin;

		void initFirstOrderStatistics(int nbDimensions);
	};

	class Parameters
	{
	public:
		uint64_t seedOffset = 0;
		bool clampLocalValues = false;
	};

	FirstOrderTransferSynthesis();

	void setForegroundRegionMap(const ImageRegionMapType &regionMap);

	//Mean respecification
	void computeMeans();

	//Covariance respecification
	void computeCovariances();
	void computeWhiteningsAndColorings();

	//Histogram respecification
	void computeHistogramSpecificationsPCAandZCA();
	void computeHistogramSpecifications(ImageType &whitenedExemplar,
		HistogramRespecificationLUTType &forwardLUTs, HistogramRespecificationLUTType &inverseLUTs,
		HistogramEqualizer::LUTType &forwardFgLUT, HistogramEqualizer::LUTType &inverseFgLUT, bool isPCA);
	Eigen::VectorXd minWhitenedValues() const
	{
		return m_minWhitenedValues;
	};
	Eigen::VectorXd maxWhitenedValues() const
	{
		return m_maxWhitenedValues;
	};

	void computeOrigins();
	IndexType computeOrigin(int region);

	//Parameters
	void setParameters(const Parameters &params);
	void setSeedOffset(uint64_t offset);
	void setClampLocalValues(bool clamp);

	ImageType synthesize();
	const ImageType &localMeans() const;
	const ImageType &localVariances() const;
	const ImageType &localCovariances() const;
	const ImageType &whitenedExemplar() const;
	const ImageType &testReoffsetting() const;
	const ImageType &testRecoloringZCA() const;
	const ImageType &testRecoloringPCA() const;
	const ImageType &testSpecificationZCA() const;
	const ImageType &testSpecificationPCA() const;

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

	const ImageRegionMapType &backgroundRegionMap() const
	{
		return m_backgroundRegionMap;
	}

	const Parameters &parameters() const
	{
		return m_parameters;
	}

	std::vector<HistogramEqualizer::LUTType> zcaForwardHistogramEqualizerLUTs() const
	{
		return m_zcaForwardHistogramEqualizerLUTs;
	}

	std::vector<HistogramEqualizer::LUTType> zcaInverseHistogramEqualizerLUTs() const
	{
		return m_zcaInverseHistogramEqualizerLUTs;
	}

	const HistogramEqualizer::LUTType &zcaForwardFgLUT() const
	{
		return m_zcaForwardFgLUT;
	}

	const HistogramEqualizer::LUTType &zcaInverseFgLUT() const
	{
		return m_zcaInverseFgLUT;
	}

	std::vector<HistogramEqualizer::LUTType> pcaForwardHistogramEqualizerLUTs() const
	{
		return m_pcaForwardHistogramEqualizerLUTs;
	}

	std::vector<HistogramEqualizer::LUTType> pcaInverseHistogramEqualizerLUTs() const
	{
		return m_pcaInverseHistogramEqualizerLUTs;
	}

	const HistogramEqualizer::LUTType &pcaForwardFgLUT() const
	{
		return m_pcaForwardFgLUT;
	}

	const HistogramEqualizer::LUTType &pcaInverseFgLUT() const
	{
		return m_pcaInverseFgLUT;
	}

#define TEXSYN_DEBUG_FOTS_MAKE_FIGURE
#ifdef TEXSYN_DEBUG_FOTS_MAKE_FIGURE
	const ImageType &figureCentered() const
	{
		return m_figureCentered;
	}
	const ImageType &figureWhitenedZCA() const
	{
		return m_figureWhitenedZCA;
	}
	const ImageType &figureEqualizedZCA() const
	{
		return m_figureEqualizedZCA;
	}
	const ImageType &figureSpecifiedZCA() const
	{
		return m_figureSpecifiedZCA;
	}
	const ImageType &figureRecoloredZCA() const
	{
		return m_figureRecoloredZCA;
	}
	const ImageType &figureFinalZCA() const
	{
		return m_figureFinalZCA;
	}
	const ImageType &figureWhitenedPCA() const
	{
		return m_figureWhitenedPCA;
	}
	const ImageType &figureEqualizedPCA() const
	{
		return m_figureEqualizedPCA;
	}
	const ImageType &figureSpecifiedPCA() const
	{
		return m_figureSpecifiedPCA;
	}
	const ImageType &figureRecoloredPCA() const
	{
		return m_figureRecoloredPCA;
	}
	const ImageType &figureFinalPCA() const
	{
		return m_figureFinalPCA;
	}
	const ImageType &figureColoringOnlyRecoloredZCA() const
	{
		return m_figureColoringOnlyRecoloredZCA;
	}
	const ImageType &figureColoringOnlyFinalZCA() const
	{
		return m_figureColoringOnlyFinalZCA;
	}
	const ImageType &figureColoringOnlyRecoloredPCA() const
	{
		return m_figureColoringOnlyRecoloredPCA;
	}
	const ImageType &figureColoringOnlyFinalPCA() const
	{
		return m_figureColoringOnlyFinalPCA;
	}
	const ImageType &figureMeanOnlyFinal() const
	{
		return m_figureMeanOnlyFinal;
	}
#endif

	void whiteningAndColorings(const Eigen::MatrixXd &covariance, Eigen::MatrixXd &zcaWhitening, Eigen::MatrixXd &zcaColoring,
		Eigen::MatrixXd &pcaWhitening, Eigen::MatrixXd &pcaColoring);

private:

	void seedFill(	ImageRegionMapType &regionMap, int x, int y, ImageRegionValueType value,
					const bool &func_validPixel(int, int));
	void increaseFillOnce(ImageRegionMapType &regionMap, int x, int y,
							bool func_validPixel(int, int));

	void whitenImageLocally(ImageType &image, bool usePCA);

	Eigen::MatrixXd coloringMatrices(const Eigen::MatrixXd &covariance);

	///Debug textures
	ImageType m_localMeansTexture;					///<texture storing the locally stationary means
	ImageType m_localVariancesTexture;				///<texture storing the locally stationary variances
	ImageType m_localCovariancesTexture;			///<texture storing the locally stationary covariances
	ImageType m_zcaWhitenedExemplar;					///<texture storing the whitened exemplar
	ImageType m_pcaWhitenedExemplar;					///<texture storing the whitened exemplar

	ImageType m_testReoffsetting;				///Tests the mean exchange
	ImageType m_testRecoloringZCA;				///Tests the ZCA recoloring
	ImageType m_testRecoloringPCA;				///Tests the PCA recoloring

	ImageType m_testSpecificationZCA;			///Tests the respecification through ZCA
	ImageType m_testSpecificationPCA;			///Tests the respecification through PCA

#ifdef TEXSYN_DEBUG_FOTS_MAKE_FIGURE
	ImageType m_figureCentered;						///<texture for the illustrative figure : all regions centered

	ImageType m_figureWhitenedZCA;						///<texture for the illustrative figure : all regions whitened
	ImageType m_figureEqualizedZCA;					///<texture for the illustrative figure : all regions histogram equalized
	ImageType m_figureSpecifiedZCA;					///<texture for the illustrative figure : all regions histogram specified
	ImageType m_figureRecoloredZCA;					///<texture for the illustrative figure : all regions specified and recolored
	ImageType m_figureFinalZCA;						///<texture for the illustrative figure : all regions fully respecified

	ImageType m_figureWhitenedPCA;
	ImageType m_figureEqualizedPCA;
	ImageType m_figureSpecifiedPCA;
	ImageType m_figureRecoloredPCA;
	ImageType m_figureFinalPCA;

	ImageType m_figureColoringOnlyRecoloredZCA;
	ImageType m_figureColoringOnlyFinalZCA;

	ImageType m_figureColoringOnlyRecoloredPCA;
	ImageType m_figureColoringOnlyFinalPCA;

	ImageType m_figureMeanOnlyFinal;
#endif

	ImageRegionMapType m_foregroundRegionMap;		///<map storing an ID for each individual region of the foreground
	ImageRegionMapType m_backgroundRegionMap;		///<map storing an ID for each individual region of the background

	FirstOrderStats m_foregroundStats;
	std::vector<FirstOrderStats> m_localStats;

	//Histogram respecification values and hints
	HistogramRespecificationLUTType m_zcaForwardHistogramEqualizerLUTs;
	HistogramRespecificationLUTType m_zcaInverseHistogramEqualizerLUTs;

	HistogramEqualizer::LUTType m_zcaForwardFgLUT;
	HistogramEqualizer::LUTType m_zcaInverseFgLUT;

	HistogramRespecificationLUTType m_pcaForwardHistogramEqualizerLUTs;
	HistogramRespecificationLUTType m_pcaInverseHistogramEqualizerLUTs;

	HistogramEqualizer::LUTType m_pcaForwardFgLUT;
	HistogramEqualizer::LUTType m_pcaInverseFgLUT;

	Eigen::VectorXd m_minWhitenedValues;
	Eigen::VectorXd m_maxWhitenedValues;

	Parameters m_parameters;

	std::mt19937 m_randomEngine;
};

}

#endif // FIRST_ORDER_TRANSFER_SYNTHESIS_H
