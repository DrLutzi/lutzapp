#include "locallystationaryalgorithm.h"
#include "image_conversions.h"

LocallyStationaryAlgorithm::LocallyStationaryAlgorithm(const QImage &idMap, const QImage &exemplar) :
	m_idMapQt(idMap),
	m_exemplarQt(exemplar),
	m_idMap(),
	m_exemplar(),
	m_firstOrderTransferSynthesis(),
	m_meansTexture(),
	m_variancesTexture(),
	m_covariancesTexture(),
	m_whitenedExemplar(),
	m_testColoring()
{}

void LocallyStationaryAlgorithm::computeCovariances()
{
	emit message("Computing local means...");

	computeCommon();

	emit progress(10);
	emit message("Computing local variances/covariances...");

	m_firstOrderTransferSynthesis.computeCovariances();
	TexSyn::ImageVector<double> localVariances = m_firstOrderTransferSynthesis.localVariances();
	m_variancesTexture = ImageConversions::convertToQImage(localVariances);

	TexSyn::ImageVector<double> localCovariances = m_firstOrderTransferSynthesis.localCovariances();
	m_covariancesTexture = ImageConversions::convertToQImage(localCovariances);

	emit progress(20);
	emit message("Computing whitenings and colorings...");

	m_firstOrderTransferSynthesis.computeWhiteningsAndColorings();
	TexSyn::ImageVector<double> whitenedExemplar = m_firstOrderTransferSynthesis.whitenedExemplar();
	whitenedExemplar.forAllImages([&] (TexSyn::ImageScalar<double> &image)
	{
		image.forAllPixels([&] (TexSyn::ImageScalar<double>::ValueType &pix)
		{
			pix = pix / 8.0 + 0.5;
		});
	});
	emit message("Finishing conversions...");
	m_whitenedExemplar = ImageConversions::convertToQImage(whitenedExemplar);

	emit progress(90);

	m_testColoring = ImageConversions::convertToQImage(m_firstOrderTransferSynthesis.testColoring());

	emit progress(100);
	emit message("Done.");
}

void LocallyStationaryAlgorithm::computeHistogramTransfers()
{

}

void LocallyStationaryAlgorithm::computeMipmaps()
{
	//Réécrire en s'inspirant de textyre_synthesize.cpp dans godot/texsyn
}

const QImage &LocallyStationaryAlgorithm::meansTexture() const
{
	return m_meansTexture;
}

const QImage &LocallyStationaryAlgorithm::variancesTexture() const
{
	return m_variancesTexture;
}

const QImage &LocallyStationaryAlgorithm::covariancesTexture() const
{
	return m_covariancesTexture;
}

const QImage &LocallyStationaryAlgorithm::whitenedExemplar() const
{
	return m_whitenedExemplar;
}

const QImage &LocallyStationaryAlgorithm::testColoring() const
{
	return m_testColoring;
}

void LocallyStationaryAlgorithm::computeCommon()
{
	TexSyn::ImageVector<double> idMap;
	idMap = ImageConversions::convertFromQImage<double>(m_idMapQt);
	m_exemplar = ImageConversions::convertFromQImage<double>(m_exemplarQt);

	m_firstOrderTransferSynthesis.setExemplar(m_exemplar);

	//To be exposed

	m_firstOrderTransferSynthesis.setWhiteningMethod(TexSyn::FirstOrderTransferSynthesis::WhiteningMethodPCA);
	m_firstOrderTransferSynthesis.setClampLocalValues(true);

	TexSyn::fromImageVectorToIDMap(idMap, m_idMap);

	m_firstOrderTransferSynthesis.setForegroundRegionMap(m_idMap);
	m_firstOrderTransferSynthesis.computeMeans();
	TexSyn::ImageVector<double> localMeans = m_firstOrderTransferSynthesis.localMeans();
	m_meansTexture = ImageConversions::convertToQImage(localMeans);
}
