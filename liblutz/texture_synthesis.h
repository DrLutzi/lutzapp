#ifndef TEXTURE_SYNTHESIS_H
#define TEXTURE_SYNTHESIS_H

#include "image_vector.h"

namespace TexSyn
{

class ByExampleTextureSynthesis
{
public:
	ByExampleTextureSynthesis();

	void setExemplar(const TexSyn::ImageVector<double> &exemplar);
	const TexSyn::ImageVector<double> &exemplar() const;

	virtual TexSyn::ImageVector<double> synthesize() = 0;

protected:
	TexSyn::ImageVector<double> m_exemplar;
};

};

#endif // TEXTURE_SYNTHESIS_H
