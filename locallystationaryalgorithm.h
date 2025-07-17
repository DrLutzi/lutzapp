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

	const TexSyn::FirstOrderTransferSynthesis &firstOrderTransferSynthesis() const
	{
		return m_firstOrderTransferSynthesis;
	}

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
};

#endif // LOCALLYSTATIONARYALGORITHM_H
