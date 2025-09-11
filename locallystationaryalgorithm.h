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
	const QImage &testColoring() const;
	const QImage &testColoringPCA() const;
	const QImage &testHistogramRespecification() const;

	const TexSyn::FirstOrderTransferSynthesis &firstOrderTransferSynthesis() const
	{
		return m_firstOrderTransferSynthesis;
	}

#ifdef TEXSYN_DEBUG_FOTS_MAKE_FIGURE
	const QImage &figureCentered() const { return m_figureCentered; }
	const QImage &figureWhitened() const { return m_figureWhitened; }
	const QImage &figureEqualized() const { return m_figureEqualized; }
	const QImage &figureSpecified() const { return m_figureSpecified; }
	const QImage &figureRecolored() const { return m_figureRecolored; }
	const QImage &figureFinal() const { return m_figureFinal; }
	const QImage &figureColoringOnlyRecolored() const { return m_figureColoringOnlyRecolored; }
	const QImage &figureColoringOnlyFinal() const { return m_figureColoringOnlyFinal; }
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

	//Outputs
	QImage m_meansTexture;
	QImage m_variancesTexture;
	QImage m_covariancesTexture;
	QImage m_whitenedExemplar;
	QImage m_testColoring;
	QImage m_testColoringPCA;
	QImage m_testHistogramRespecification;

#ifdef TEXSYN_DEBUG_FOTS_MAKE_FIGURE
	QImage m_figureCentered;
	QImage m_figureWhitened;
	QImage m_figureEqualized;
	QImage m_figureSpecified;
	QImage m_figureRecolored;
	QImage m_figureFinal;
	QImage m_figureColoringOnlyRecolored;
	QImage m_figureColoringOnlyFinal;
	QImage m_figureMeanOnlyFinal;
#endif
};

#endif // LOCALLYSTATIONARYALGORITHM_H
