#include "renderpackmodel.h"

RenderPackModel::RenderPackModel(const TexSyn::FirstOrderTransferSynthesis &fots) :
	m_name(),
	m_path(),
	m_exemplar(),
	m_statsLUT(),
	m_contributionMipmap()
{
	m_exemplar = ImageConversions::convertToQImage(fots.exemplar());
	makeLUT(fots.localStats());
	makeContributionMipmap(fots.foregroundRegionMap());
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
	unsigned int nbIndexes = 8;

	TexSyn::ImageVector<double> lut;
	//Only works for albedo and other RGB textures right now.
	lut.init(localStats.size(), nbIndexes, localStats[0].mean.size(), true);
	for(size_t i=0; i<localStats.size(); ++i)
	{
		lut.setPixel(i, meansIndex, localStats[i].mean);

		//Coefficients are generally between -100 and 100.
		lut.setPixel(i, whiteningVarianceIndex, localStats[i].whiteningMatrix.diagonal()/200.0 + 0.5*Eigen::Vector3d::Ones());
		Eigen::Vector3d whiteningTriangle;
		whiteningTriangle << localStats[i].whiteningMatrix(0, 1), localStats[i].whiteningMatrix(0, 2), localStats[i].whiteningMatrix(1, 2);
		lut.setPixel(i, whiteningCovarianceIndex, (whiteningTriangle/200.0 + 0.5*Eigen::Vector3d::Ones()));

		//Coefficients are generally between -1/10 and 1/10.
		lut.setPixel(i, coloringVarianceIndex, localStats[i].coloringMatrix.diagonal()*5.0 + 0.5*Eigen::Vector3d::Ones());
		Eigen::Vector3d coloringTriangle;
		whiteningTriangle << localStats[i].coloringMatrix(0, 1), localStats[i].coloringMatrix(0, 2), localStats[i].coloringMatrix(1, 2);
		lut.setPixel(i, coloringCovarianceIndex, (coloringTriangle*5.0 + 0.5*Eigen::Vector3d::Ones()));

		lut.setPixel(i, minIndex, localStats[i].minValue);
		lut.setPixel(i, maxIndex, localStats[i].maxValue);

		//A little rendering trick for the origin.
		lut.setPixel(i, originIndex, Eigen::Vector2d(localStats[i].origin(0)>m_exemplar.width()/2 ? 0.5 : 0, localStats[i].origin(1)>m_exemplar.height()/2 ? 0.5 : 0));
	}
	m_statsLUT = ImageConversions::convertToQImage(lut);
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

	// QImage debugDELETEME = ImageConversions::convertToQImage(m_contributionMipmap.mipmap(1));
	// debugDELETEME.save("/home/nlutz/debug_contribution_mipmap.png", "PNG");
}
