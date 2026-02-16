#include "renderpackmodel.h"

#define RENDERPACKMODEL_INSERT_GLOBAL_STATS

RenderPackModel::RenderPackModel(const TexSyn::FirstOrderTransferSynthesis &fots) :
	m_name(),
	m_path(),
	m_exemplar(),
	m_statsLUT(),
	m_contributionMipmap()
{
	m_exemplar = ImageConversions::convertToQImage(fots.exemplar());
#ifdef RENDERPACKMODEL_INSERT_GLOBAL_STATS
	std::vector<TexSyn::FirstOrderTransferSynthesis::FirstOrderStats> localStats = fots.localStats();
	localStats.push_back(fots.foregroundStats());
	makeLUT(localStats);
	//get fg LUTS
	TexSyn::HistogramEqualizer::LUTType zcaFgLut = fots.zcaForwardFgLUT();
	TexSyn::HistogramEqualizer::LUTType zcaInvFgLut = fots.zcaInverseFgLUT();
	//Make the histogram respecification LUTs
	TexSyn::FirstOrderTransferSynthesis::HistogramRespecificationLUTType zcaForwardLUTs = fots.zcaForwardHistogramEqualizerLUTs();
	TexSyn::FirstOrderTransferSynthesis::HistogramRespecificationLUTType zcaInverseLUTs = fots.zcaInverseHistogramEqualizerLUTs();
	zcaForwardLUTs.push_back(zcaFgLut);
	zcaInverseLUTs.push_back(zcaInvFgLut);
	TexSyn::FirstOrderTransferSynthesis::HistogramRespecificationLUTType pcaForwardLUTs = fots.pcaForwardHistogramEqualizerLUTs();
	TexSyn::FirstOrderTransferSynthesis::HistogramRespecificationLUTType pcaInverseLUTs = fots.pcaInverseHistogramEqualizerLUTs();
	TexSyn::HistogramEqualizer::LUTType pcaFgLut = fots.pcaForwardFgLUT();
	TexSyn::HistogramEqualizer::LUTType pcaInvFgLut = fots.pcaInverseFgLUT();
	pcaForwardLUTs.push_back(pcaFgLut);
	pcaInverseLUTs.push_back(pcaInvFgLut);
	makeHistogramRespecificationLUTs(zcaForwardLUTs, zcaInverseLUTs);
	makeHistogramRespecificationLUTs(pcaForwardLUTs, pcaInverseLUTs, true);
#else
	makeLUT(fots.localStats());
	makeHistogramRespecificationLUTs(fots.zcaForwardHistogramEqualizerLUTs(), fots.zcaInverseHistogramEqualizerLUTs(), false);
	makeHistogramRespecificationLUTs(fots.pcaForwardHistogramEqualizerLUTs(), fots.pcaInverseHistogramEqualizerLUTs(), true);
#endif
	makeContributionMipmap(fots.foregroundRegionMap());

	m_minWhitenedValues = fots.minWhitenedValues();
	m_maxWhitenedValues = fots.maxWhitenedValues();
}

void RenderPackModel::makeLUT(const std::vector<TexSyn::FirstOrderTransferSynthesis::FirstOrderStats> &localStats)
{
	unsigned int meansIndex = 0;
	unsigned int whiteningVarianceIndex = 1;
	unsigned int whiteningCovarianceIndex = 2;
	unsigned int coloringVarianceIndex = 3;
	unsigned int coloringCovarianceIndex = 4;
	unsigned int minIndex = 5;
	unsigned int maxIndex = 6;
	unsigned int originIndex = 7;
	unsigned int minWhiteningIndex = 8;
	unsigned int maxWhiteningIndex = 9;

	unsigned int pcaWhiteningRow1Index = 10;
	unsigned int pcaWhiteningRow2Index = 11;
	unsigned int pcaWhiteningRow3Index = 12;

	unsigned int pcaColoringRow1Index = 13;
	unsigned int pcaColoringRow2Index = 14;
	unsigned int pcaColoringRow3Index = 15;

	unsigned int pcaMinWhitenedIndex = 16;
	unsigned int pcaMaxWhitenedIndex = 17;

	unsigned int nbIndexes = 18;

	m_statsLUTIV.init(localStats.size(), nbIndexes, 3, true);
	//RGB
	if(localStats[0].mean.size() == 3)
	{
		for(size_t i=0; i<localStats.size(); ++i)
		{
			m_statsLUTIV.setPixel(i, meansIndex, localStats[i].mean);

			m_statsLUTIV.setPixel(i, whiteningVarianceIndex, localStats[i].zcaWhiteningMatrix.diagonal()/200.0 + 0.5*Eigen::Vector3d::Ones());
			Eigen::Vector3d whiteningTriangle;
			whiteningTriangle << localStats[i].zcaWhiteningMatrix(0, 1), localStats[i].zcaWhiteningMatrix(0, 2), localStats[i].zcaWhiteningMatrix(1, 2);
			m_statsLUTIV.setPixel(i, whiteningCovarianceIndex, (whiteningTriangle/200.0 + 0.5*Eigen::Vector3d::Ones()));

			m_statsLUTIV.setPixel(i, coloringVarianceIndex, localStats[i].zcaColoringMatrix.diagonal()*5.0 + 0.5*Eigen::Vector3d::Ones());
			Eigen::Vector3d coloringTriangle;
			whiteningTriangle << localStats[i].zcaColoringMatrix(0, 1), localStats[i].zcaColoringMatrix(0, 2), localStats[i].zcaColoringMatrix(1, 2);
			m_statsLUTIV.setPixel(i, coloringCovarianceIndex, (coloringTriangle*5.0 + 0.5*Eigen::Vector3d::Ones()));

			m_statsLUTIV.setPixel(i, minIndex, localStats[i].minValue);
			m_statsLUTIV.setPixel(i, maxIndex, localStats[i].maxValue);

			//A little precomputation trick for the origin.
			//Fine most of the time and in fact the best for filtering since it works up to the last Mip level - 1 or better,
			//but when regions take more than half the size it won't work (see coloredplanks for instance).
			//TODO : fill according to the size of the region.
			TexSyn::FirstOrderTransferSynthesis::IndexType origin = localStats[i].origin;
			//m_statsLUTIV.setPixel(i, originIndex, Eigen::Vector2d(origin(0)>m_exemplar.width()/2 ? 0.5 : 0, origin(1)>m_exemplar.height()/2 ? 0.5 : 0));
			m_statsLUTIV.setPixel(i, originIndex, Eigen::Vector2d(double(origin(0))/m_exemplar.width(), double(origin(1))/m_exemplar.height()));

			m_statsLUTIV.setPixel(i, minWhiteningIndex, localStats[i].zcaMinWhitened);
			m_statsLUTIV.setPixel(i, maxWhiteningIndex, localStats[i].zcaMaxWhitened);

			//PCA stuff
			Eigen::Vector3d pcaWhiteningRow1, pcaWhiteningRow2, pcaWhiteningRow3;
			pcaWhiteningRow1 << localStats[i].pcaWhiteningMatrix(0, 0), localStats[i].pcaWhiteningMatrix(0, 1), localStats[i].pcaWhiteningMatrix(0, 2);
			pcaWhiteningRow2 << localStats[i].pcaWhiteningMatrix(1, 0), localStats[i].pcaWhiteningMatrix(1, 1), localStats[i].pcaWhiteningMatrix(1, 2);
			pcaWhiteningRow3 << localStats[i].pcaWhiteningMatrix(2, 0), localStats[i].pcaWhiteningMatrix(2, 1), localStats[i].pcaWhiteningMatrix(2, 2);
			m_statsLUTIV.setPixel(i, pcaWhiteningRow1Index, pcaWhiteningRow1);
			m_statsLUTIV.setPixel(i, pcaWhiteningRow2Index, pcaWhiteningRow2);
			m_statsLUTIV.setPixel(i, pcaWhiteningRow3Index, pcaWhiteningRow3);

			Eigen::Vector3d pcaColoringRow1, pcaColoringRow2, pcaColoringRow3;
			pcaColoringRow1 << localStats[i].pcaColoringMatrix(0, 0), localStats[i].pcaColoringMatrix(0, 1), localStats[i].pcaColoringMatrix(0, 2);
			pcaColoringRow2 << localStats[i].pcaColoringMatrix(1, 0), localStats[i].pcaColoringMatrix(1, 1), localStats[i].pcaColoringMatrix(1, 2);
			pcaColoringRow3 << localStats[i].pcaColoringMatrix(2, 0), localStats[i].pcaColoringMatrix(2, 1), localStats[i].pcaColoringMatrix(2, 2);
			m_statsLUTIV.setPixel(i, pcaColoringRow1Index, pcaColoringRow1);
			m_statsLUTIV.setPixel(i, pcaColoringRow2Index, pcaColoringRow2);
			m_statsLUTIV.setPixel(i, pcaColoringRow3Index, pcaColoringRow3);

			m_statsLUTIV.setPixel(i, pcaMinWhitenedIndex, localStats[i].pcaMinWhitened);
			m_statsLUTIV.setPixel(i, pcaMaxWhitenedIndex, localStats[i].pcaMaxWhitened);
		}
		m_statsLUT = ImageConversions::convertToQImage(m_statsLUTIV);

		//Undo the coefficient normalization for saving a float image
		for(size_t i=0; i<localStats.size(); ++i)
		{
			m_statsLUTIV.setPixel(i, whiteningVarianceIndex, localStats[i].zcaWhiteningMatrix.diagonal());
			Eigen::Vector3d whiteningTriangle;
			whiteningTriangle << localStats[i].zcaWhiteningMatrix(0, 1), localStats[i].zcaWhiteningMatrix(0, 2), localStats[i].zcaWhiteningMatrix(1, 2);
			m_statsLUTIV.setPixel(i, whiteningCovarianceIndex, whiteningTriangle);

			m_statsLUTIV.setPixel(i, coloringVarianceIndex, localStats[i].zcaColoringMatrix.diagonal());
			Eigen::Vector3d coloringTriangle;
			coloringTriangle << localStats[i].zcaColoringMatrix(0, 1), localStats[i].zcaColoringMatrix(0, 2), localStats[i].zcaColoringMatrix(1, 2);
			m_statsLUTIV.setPixel(i, coloringCovarianceIndex, coloringTriangle);
		}
	}
	//Grayscale
	else if(localStats[0].mean.size() == 1)
	{
		for(size_t i=0; i<localStats.size(); ++i)
		{
			m_statsLUTIV.setPixel(i, meansIndex, localStats[i].mean);

			m_statsLUTIV.setPixel(i, whiteningVarianceIndex, Eigen::Vector3d(localStats[i].zcaWhiteningMatrix(0, 0), localStats[i].zcaWhiteningMatrix(0, 0), localStats[i].zcaWhiteningMatrix(0, 0)));
			m_statsLUTIV.setPixel(i, coloringVarianceIndex, Eigen::Vector3d(localStats[i].zcaColoringMatrix(0, 0), localStats[i].zcaColoringMatrix(0, 0), localStats[i].zcaColoringMatrix(0, 0)));

			m_statsLUTIV.setPixel(i, minIndex, localStats[i].minValue);
			m_statsLUTIV.setPixel(i, maxIndex, localStats[i].maxValue);

			TexSyn::FirstOrderTransferSynthesis::IndexType origin = localStats[i].origin;
			m_statsLUTIV.setPixel(i, originIndex, Eigen::Vector2d(double(origin(0))/m_exemplar.width(), double(origin(1))/m_exemplar.height()));

			m_statsLUTIV.setPixel(i, minWhiteningIndex, localStats[i].zcaMinWhitened);
			m_statsLUTIV.setPixel(i, maxWhiteningIndex, localStats[i].zcaMaxWhitened);
		}
		m_statsLUT = ImageConversions::convertToQImage(m_statsLUTIV);
	}
}

//Not sure if this should stay here
void RenderPackModel::makeContributionMipmap(const TexSyn::FirstOrderTransferSynthesis::ImageRegionMapType &regions)
{
	TexSyn::ImageVector<double> contribution;
	contribution.init(regions.width(), regions.height(), 4, false);
	unsigned int dominantRegionContributionIndex = 0;
	unsigned int backgroundRegionContributionIndex = 1;
	unsigned int restContributionIndex = 2;
	unsigned int dominantRegionIDIndex = 3;

	contribution.forAllPixels([&] (TexSyn::ImageVector<double>::VectorType &pix, int x, int y)
	{
		TexSyn::FirstOrderTransferSynthesis::ImageRegionMapType::ValueType region = regions.pixel(x, y);
		if(region != TexSyn::FirstOrderTransferSynthesis::BackgroundRegionID)
		{
			pix(dominantRegionContributionIndex) = 1.0; //Dominant region is marked red
			pix(backgroundRegionContributionIndex) = 0.0;
			pix(restContributionIndex) = 0.0;
		}
		else
		{
			pix(dominantRegionContributionIndex) = 0.0;
			pix(backgroundRegionContributionIndex) = 1.0; // Background region is marked green
			pix(restContributionIndex) = 0.0;
		}
		pix(dominantRegionIDIndex) = double(region)/255.0; //Alpha contains the ID of the region (max 256 regions)
	});

	m_contributionMipmap.setTexture(contribution);
	m_contributionMipmap.computeMipmap();

	for(int i=1; i<m_contributionMipmap.nbMaps(); ++i)
	{
		TexSyn::ImageVector<double> &mip = m_contributionMipmap.mipmap(i);
		const TexSyn::ImageVector<double> &parent = m_contributionMipmap.mipmap(i-1);
		mip.forAllPixels([&] (TexSyn::ImageVector<double>::VectorType &pix, int x, int y)
		{
			int parentX = x * 2;
			int parentY = y * 2;
			std::map<double, int> regionCount;
			pix.setZero();
			//Step 1 : find the dominant region that is not the background using a map
			for(int dx=0; dx<2; ++dx)
			{
				for(int dy=0; dy<2; ++dy)
				{
					TexSyn::ImageVector<double>::IndexType parentIndex(parentX + dx, parentY + dy);
					if(parent.isPixelValid(parentIndex))
					{
						TexSyn::ImageVector<double>::VectorType parentPix = parent.pixel(parentX + dx, parentY + dy);

						if(parentPix(dominantRegionContributionIndex) > 0.0)
						{
							double regionID = parentPix(dominantRegionIDIndex);
							if(regionCount.find(regionID) == regionCount.end())
							{
								regionCount[regionID] = 1;
							}
							else
							{
								++regionCount[regionID];
							}
						}
					}
				}
			}
			double maxRegion = 0;
			int maxHit = 0;
			for(const auto &it : regionCount)
			{
				if(it.second > maxHit)
				{
					maxRegion = it.first;
					maxHit = it.second;
				}
			}
			pix(dominantRegionIDIndex) = maxRegion;

			//Step 2: find out how much each contribution weights, based on the dominant region
			int nbValidIndices = 0;
			for(int dx=0; dx<2; ++dx)
			{
				for(int dy=0; dy<2; ++dy)
				{
					TexSyn::ImageVector<double>::IndexType parentIndex(parentX + dx, parentY + dy);
					if(parent.isPixelValid(parentIndex))
					{
						nbValidIndices += 1;

						TexSyn::ImageVector<double>::VectorType parentPix = parent.pixel(parentX + dx, parentY + dy);
						if(parentPix(dominantRegionIDIndex) == maxRegion)
						{
							pix(dominantRegionContributionIndex) += parentPix(dominantRegionContributionIndex);
						}
						pix(backgroundRegionContributionIndex) += parentPix(backgroundRegionContributionIndex);
					}
				}
			}
			pix(dominantRegionContributionIndex) /= double(nbValidIndices);
			pix(backgroundRegionContributionIndex) /= double(nbValidIndices);
			pix(restContributionIndex) = 1.0 - pix(dominantRegionContributionIndex) - pix(backgroundRegionContributionIndex);
		});
	}
}

void RenderPackModel::makeHistogramRespecificationLUTs(const TexSyn::FirstOrderTransferSynthesis::HistogramRespecificationLUTType &forwardLUT,
	const TexSyn::FirstOrderTransferSynthesis::HistogramRespecificationLUTType &backwardLUT, bool isPCA)
{
	assert(forwardLUT.size() == backwardLUT.size() && backwardLUT.size() > 0);

	//Make the histogram respecification LUTs
	TexSyn::ImageVector<double> histogramRespecificationLUTs;
	histogramRespecificationLUTs.init(forwardLUT.size() + backwardLUT.size(), forwardLUT[0][0].size(), forwardLUT[0].size(), false);
	for(unsigned int i=0; i<forwardLUT.size(); ++i)
	{
		for(unsigned int d=0; d<forwardLUT[i].size(); ++d)
		{
			const TexSyn::HistogramEqualizer::LUTScalarType & forwardScalarLUT = forwardLUT[i][d];
			const TexSyn::HistogramEqualizer::LUTScalarType & backwardScalarLUT = backwardLUT[i][d];
			for(unsigned int y=0; y<TexSyn::HistogramEqualizer::lutSize; ++y)
			{
				histogramRespecificationLUTs.setPixel(2*i, y, d, forwardScalarLUT[y]);
				histogramRespecificationLUTs.setPixel(2*i+1, y, d, backwardScalarLUT[y]);
			}
		}
	}
	if(isPCA)
		m_pcaHistogramRespecificationLUTs = ImageConversions::convertToQImage(histogramRespecificationLUTs);
	else
		m_histogramRespecificationLUTs = ImageConversions::convertToQImage(histogramRespecificationLUTs);
}
