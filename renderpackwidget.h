#ifndef RENDERPACKWIDGET_H
#define RENDERPACKWIDGET_H

#include <QFrame>
#include "locallystationaryalgorithm.h"
#include "renderpackmodel.h"

namespace Ui {
class RenderPackWidget;
}

class RenderPackWidget : public QFrame
{
	Q_OBJECT

public:
	explicit RenderPackWidget(const TexSyn::FirstOrderTransferSynthesis &fots, QWidget *parent = nullptr);
	~RenderPackWidget();

	void save(const QString &directory);

private slots:
	void on_pushButton_save_released();

private:
	Ui::RenderPackWidget *ui;
	RenderPackModel m_renderPackModel;
};

#endif // RENDERPACKWIDGET_H
