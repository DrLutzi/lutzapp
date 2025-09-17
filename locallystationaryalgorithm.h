#ifndef LOCALLYSTATIONARYALGORITHM_H
#define LOCALLYSTATIONARYALGORITHM_H

#include <QObject>
#include <QImage>
#include "imageconversions.h"
#include <first_order_transfer_synthesis.h>

class LocallyStationaryAlgorithm : public QObject
{
	Q_OBJECT

public:
	LocallyStationaryAlgorithm(const QImage &idMap, const QImage &exemplar);

	void computeCovariances();
	void computeHistogramTransfers();
	void computeMipmaps();

	const QImage &meansTexture() const;
	const QImage &variancesTexture() const;
	const QImage &covariancesTexture() const;
	const QImage &whitenedExemplar() const;
	const QImage &testReoffsetting() const;
	const QImage &testColoring() const;
	const QImage &testColoringPCA() const;
	const QImage &testSpecification() const { return m_testSpecification; }
	const QImage &testSpecificationPCA() const { return m_testSpecificationPCA; }

	const TexSyn::FirstOrderTransferSynthesis &firstOrderTransferSynthesis() const
	{
		return m_firstOrderTransferSynthesis;
	}

#ifdef TEXSYN_DEBUG_FOTS_MAKE_FIGURE
	const QImage &figureCentered() const { return m_figureCentered; }

	const QImage &figureWhitenedZCA() const { return m_figureWhitenedZCA; }
	const QImage &figureEqualizedZCA() const { return m_figureEqualizedZCA; }
	const QImage &figureSpecifiedZCA() const { return m_figureSpecifiedZCA; }
	const QImage &figureRecoloredZCA() const { return m_figureRecoloredZCA; }
	const QImage &figureFinalZCA() const { return m_figureFinalZCA; }

	const QImage &figureWhitenedPCA() const { return m_figureWhitenedPCA; }
	const QImage &figureEqualizedPCA() const { return m_figureEqualizedPCA; }
	const QImage &figureSpecifiedPCA() const { return m_figureSpecifiedPCA; }
	const QImage &figureRecoloredPCA() const { return m_figureRecoloredPCA; }
	const QImage &figureFinalPCA() const { return m_figureFinalPCA; }

	const QImage &figureColoringOnlyRecoloredZCA() const { return m_figureColoringOnlyRecoloredZCA; }
	const QImage &figureColoringOnlyFinalZCA() const { return m_figureColoringOnlyFinalZCA; }

	const QImage &figureColoringOnlyRecoloredPCA() const { return m_figureColoringOnlyRecoloredPCA; }
	const QImage &figureColoringOnlyFinalPCA() const { return m_figureColoringOnlyFinalPCA; }

	const QImage &figureMeanOnlyFinal() const { return m_figureMeanOnlyFinal; }
#endif


signals:
	void message(const QString &message);
	void progress(int value);

private:
	void computeCommon();

	//Inputs
	QImage m_idMapQt;
	QImage m_exemplarQt; //could become an array of exemplars.

	TexSyn::ImageScalar<int> m_idMap;
	TexSyn::ImageVector<double> m_exemplar;

	TexSyn::FirstOrderTransferSynthesis m_firstOrderTransferSynthesis;

	//Yes this would have been easier in a list but I didn't think I would need that many tbh
	//Outputs
	QImage m_meansTexture;
	QImage m_variancesTexture;
	QImage m_covariancesTexture;
	QImage m_whitenedExemplar;

	QImage m_testReoffsetting;
	QImage m_testColoring;
	QImage m_testColoringPCA;
	QImage m_testSpecification;
	QImage m_testSpecificationPCA;

#ifdef TEXSYN_DEBUG_FOTS_MAKE_FIGURE
	QImage m_figureCentered;

	QImage m_figureWhitenedZCA;
	QImage m_figureEqualizedZCA;
	QImage m_figureSpecifiedZCA;
	QImage m_figureRecoloredZCA;
	QImage m_figureFinalZCA;

	QImage m_figureWhitenedPCA;
	QImage m_figureEqualizedPCA;
	QImage m_figureSpecifiedPCA;
	QImage m_figureRecoloredPCA;
	QImage m_figureFinalPCA;

	QImage m_figureColoringOnlyRecoloredZCA;
	QImage m_figureColoringOnlyFinalZCA;

	QImage m_figureColoringOnlyRecoloredPCA;
	QImage m_figureColoringOnlyFinalPCA;

	QImage m_figureMeanOnlyFinal;
#endif
};

#endif // LOCALLYSTATIONARYALGORITHM_H
