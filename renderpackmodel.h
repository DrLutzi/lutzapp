#ifndef RENDERPACKMODEL_H
#define RENDERPACKMODEL_H

#include "first_order_transfer_synthesis.h"
#include "mipmaps.h"
#include "imageconversions.h"
#include <QImage>

class RenderPackModel
{
public:
	RenderPackModel(const TexSyn::FirstOrderTransferSynthesis &fots);

	const QString &name() const { return m_name; }
	const QString &path() const { return m_path; }
	const QImage &exemplar() const { return m_exemplar; }
	const QImage &statsLUT() const { return m_statsLUT; }
	const TexSyn::Mipmap &contributionMipmap() const { return m_contributionMipmap; }

private:

	void makeLUT(const std::vector<TexSyn::FirstOrderTransferSynthesis::FirstOrderStats> &localStats);
	void makeContributionMipmap(const TexSyn::FirstOrderTransferSynthesis::ImageRegionMapType &regions);

	//Id and location of the pack
	QString m_name;
	QString m_path;

	//Content of the pack
	QImage m_exemplar;
	QImage m_statsLUT;
	TexSyn::Mipmap m_contributionMipmap;
};

#endif // RENDERPACKMODEL_H
