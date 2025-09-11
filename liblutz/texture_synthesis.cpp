#include "texture_synthesis.h"

namespace TexSyn
{

ByExampleTextureSynthesis::ByExampleTextureSynthesis()
{

}

void ByExampleTextureSynthesis::setExemplar(const TexSyn::ImageVector<double> &exemplar)
{
	m_exemplar = exemplar;
}

const TexSyn::ImageVector<double>& ByExampleTextureSynthesis::exemplar() const
{
	return m_exemplar;
}

}
