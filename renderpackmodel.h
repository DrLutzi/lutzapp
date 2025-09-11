#ifndef RENDERPACKMODEL_H
#define RENDERPACKMODEL_H

#include "first_order_transfer_synthesis.h"
#include "mipmaps.h"
#include "imageconversions.h"
#include "histogram_equalizer.h"
#include <QImage>

class RenderPackModel
{
public:
	RenderPackModel(const TexSyn::FirstOrderTransferSynthesis &fots);

	const QString &name() const { return m_name; }
	const QString &path() const { return m_path; }
	const QImage &exemplar() const { return m_exemplar; }
	const QImage &statsLUT() const { return m_statsLUT; }
	const TexSyn::ImageVector<double> &statsLUTIV() const { return m_statsLUTIV; }
	const TexSyn::Mipmap &contributionMipmap() const { return m_contributionMipmap; }
	const QImage &histogramRespecificationLUTs() const { return m_histogramRespecificationLUTs; }
	const QImage &histogramRespecificationLUTsPCA() const { return m_pcaHistogramRespecificationLUTs; }
	const Eigen::VectorXd &minWhitenedValues() const { return m_minWhitenedValues; }
	const Eigen::VectorXd &maxWhitenedValues() const { return m_maxWhitenedValues; }

private:

	void makeLUT(const std::vector<TexSyn::FirstOrderTransferSynthesis::FirstOrderStats> &localStats);
	void makeContributionMipmap(const TexSyn::FirstOrderTransferSynthesis::ImageRegionMapType &regions);
	void makeHistogramRespecificationLUTs(	const TexSyn::FirstOrderTransferSynthesis::HistogramRespecificationLUTType &forwardLUT,
		const TexSyn::FirstOrderTransferSynthesis::HistogramRespecificationLUTType &backwardLUT, bool isPCA = false);

	//Id and location of the pack
	QString m_name;
	QString m_path;

	//Content of the pack
	QImage m_exemplar;
	QImage m_statsLUT;
	TexSyn::ImageVector<double> m_statsLUTIV;
	TexSyn::Mipmap m_contributionMipmap;
	QImage m_histogramRespecificationLUTs;
	QImage m_pcaHistogramRespecificationLUTs;
	Eigen::VectorXd m_minWhitenedValues;
	Eigen::VectorXd m_maxWhitenedValues;
};

#endif // RENDERPACKMODEL_H
