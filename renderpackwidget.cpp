#include "renderpackwidget.h"
#include "ui_renderpackwidget.h"
#include <QFileDialog>
#include <QMessageBox>
#include "dds_exporter.h"

RenderPackWidget::RenderPackWidget(const TexSyn::FirstOrderTransferSynthesis &fots, QWidget *parent) :
	QFrame(parent),
	ui(new Ui::RenderPackWidget),
	m_renderPackModel(fots)
{
	ui->setupUi(this);
	ui->label_name->setText("renderpack");
	ui->label_path->setText("");
	ui->label_texture->setPixmap(QPixmap::fromImage(m_renderPackModel.exemplar()));
}

RenderPackWidget::~RenderPackWidget()
{
	delete ui;
}

void RenderPackWidget::save(const QString &directory)
{
	if (directory.isEmpty())
	{
		return;
	}
	//Create a directory called with the name
	QString name = ui->label_name->text();
	QString path = directory + "/" + name;
	if (!QDir().mkpath(path))
	{
		QMessageBox::warning(this, "Error", "Could not create directory: " + path);
		return;
	}
	//Save the exemplar image
	QString exemplarPath = path + "/exemplar.png";
	if (!m_renderPackModel.exemplar().save(exemplarPath))
	{
		QMessageBox::warning(this, "Error", "Could not save exemplar image: " + exemplarPath);
		return;
	}
	//Save the stats LUT
	QString statsLUTPath = path + "/statsLUT.png";
	if (!m_renderPackModel.statsLUT().save(statsLUTPath))
	{
		QMessageBox::warning(this, "Error", "Could not save stats LUT: " + statsLUTPath);
		return;
	}
	//Save the contribution mipmap
	QString contributionMipmapPath = path + "/contributionMipmap.dds";
	TexSyn::save_dds(contributionMipmapPath.toStdString(), m_renderPackModel.contributionMipmap());

	//Save the stats LUT in a float format
	QString statsLUTFloatPath = path + "/statsLUT_float.dds";
	TexSyn::save_dds_float(statsLUTFloatPath.toStdString(), m_renderPackModel.statsLUTIV());

	//Save the histogram respecification LUT
	QString histogramRespecificationLUTsPath = path + "/histogramRespecificationLUTs.png";
	if (!m_renderPackModel.histogramRespecificationLUTs().save(histogramRespecificationLUTsPath))
	{
		QMessageBox::warning(this, "Error", "Could not save histogram respecification LUTs: " + histogramRespecificationLUTsPath);
		return;
	}

	//Save the OTHER histogram respecification LUT
	QString pcaHistogramRespecificationLUTsPath = path + "/histogramRespecificationLUTsPCA.png";
	if (!m_renderPackModel.histogramRespecificationLUTsPCA().save(pcaHistogramRespecificationLUTsPath))
	{
		QMessageBox::warning(this, "Error", "Could not save PCA histogram respecification LUTs: " + pcaHistogramRespecificationLUTsPath);
		return;
	}

	//Write the min/max whitened values in a small text file
	QString minMaxValuesPath = path + "/minMaxWhitenedValues.txt";
	QFile minMaxFile(minMaxValuesPath);
	if (!minMaxFile.open(QIODevice::WriteOnly | QIODevice::Text))
	{
		QMessageBox::warning(this, "Error", "Could not open min/max values file: " + minMaxValuesPath);
		return;
	}
	QTextStream out(&minMaxFile);
	out << "Min Whitened Values: ";
	for (int i = 0; i < m_renderPackModel.minWhitenedValues().size(); ++i)
	{
		out << m_renderPackModel.minWhitenedValues()(i) << " ";
	}
	out << "\nMax Whitened Values: ";
	for (int i = 0; i < m_renderPackModel.maxWhitenedValues().size(); ++i)
	{
		out << m_renderPackModel.maxWhitenedValues()(i) << " ";
	}
	out << "\n";
}

void RenderPackWidget::on_pushButton_save_released()
{
	//Ask for a directory
	QString directory = QFileDialog::getExistingDirectory(this, "Save Render Pack", "", QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);
	save(directory);
}

