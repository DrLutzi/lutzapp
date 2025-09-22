#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QFileDialog>
#include <QMessageBox>
#include <QSettings>
#include <QThread>

MainWindow::MainWindow(QWidget *parent)
	: QMainWindow(parent)
	, ui(new Ui::MainWindow)
	, m_locallyStationaryAlgorithm(nullptr)
	, m_locallyStationaryAlgorithmWatcher(this)
{
	ui->setupUi(this);
	TexSyn::ImageVector<float> imageTest;
	imageTest.init(64, 64, 3);
	TexSyn::ImageVector<float> imageTest2(imageTest);
	
	ui->scrollAreaContents->setLayout(new QBoxLayout(QBoxLayout::TopToBottom, ui->scrollAreaContents));
	//add vertical spacer to the layout
	ui->scrollAreaContents->layout()->addItem(new QSpacerItem(20, 40, QSizePolicy::Minimum, QSizePolicy::Expanding));
	connect(&m_locallyStationaryAlgorithmWatcher, &QFutureWatcher<void>::finished, this, &MainWindow::watcherLocallyStationaryAlgorithm);
}

MainWindow::~MainWindow()
{
	delete ui;
}

void MainWindow::saveSession(const QString &filename)
{
	QSettings settings("LutzApp", QSettings::IniFormat);
	QVariantList textures;
	for(int i = 0; i < ui->scrollAreaContents->layout()->count(); i++)
	{
		TextureWidget *textureWidget = qobject_cast<TextureWidget*>(ui->scrollAreaContents->layout()->itemAt(i)->widget());
		if(textureWidget != nullptr)
		{
			QVariantMap texture;
			texture["name"] = textureWidget->textureModel().name();
			texture["path"] = textureWidget->textureModel().path();
			texture["enabled"] = textureWidget->textureModel().isEnabled();
			texture["type"] = textureWidget->textureModel().textureType();
			textures.append(texture);
		}
	}
	settings.setValue("textures", textures);
	updateStatus("Session saved.");
}

void MainWindow::loadSession(const QString &filename)
{
	QSettings settings("LutzApp", QSettings::IniFormat);
	QVariantList textures = settings.value("textures").toList();
	//Clear layout
	QBoxLayout *layout = qobject_cast<QBoxLayout*>(ui->scrollAreaContents->layout());
	QLayoutItem *child;
	while ((child = layout->takeAt(0)) != nullptr)
	{
		delete child->widget();
		delete child;
	}
	for(const QVariant &texture : textures)
	{
		QVariantMap textureMap = texture.toMap();
		QString name = textureMap["name"].toString();
		QString path = textureMap["path"].toString();
		bool enabled = textureMap["enabled"].toBool();
		TextureModel::TextureType type = static_cast<TextureModel::TextureType>(textureMap["type"].toInt());
		QImage image;
		if (!path.isEmpty() && image.load(path))
		{
			TextureWidget *textureWidget = new TextureWidget(image, name, path, type, enabled, ui->scrollAreaContents);
			insertTextureWidget(textureWidget);
		}
	}
	updateStatus("Session loaded.");
}

void MainWindow::updateStatus(const QString &status)
{
	ui->statusbar->showMessage(status);
}

void MainWindow::insertTextureWidgetList(const QList<TextureWidget *> &textureWidgetList)
{
	for(TextureWidget *textureWidget : textureWidgetList)
	{
		insertTextureWidget(textureWidget);
	}
}

void MainWindow::insertTextureWidget(TextureWidget *textureWidget)
{
	if(textureWidget != nullptr)
	{
		if(textureWidget->parent() != ui->scrollAreaContents)
		{
			textureWidget->setParent(ui->scrollAreaContents);
		}
		QBoxLayout *layout = qobject_cast<QBoxLayout*>(ui->scrollAreaContents->layout());
		layout->insertWidget(ui->scrollAreaContents->layout()->count()-1, textureWidget);
		connect(textureWidget, &TextureWidget::killMe, this, &MainWindow::removeTextureWidget);
	}
}

void MainWindow::removeTextureWidget(TextureWidget *textureWidget)
{
	if(textureWidget != nullptr)
	{
		QBoxLayout *layout = qobject_cast<QBoxLayout*>(ui->scrollAreaContents->layout());
		layout->removeWidget(textureWidget);
		delete(textureWidget);
	}
}

void MainWindow::saveAllVisibleTextures(const QString &folder)
{
	if(folder.isEmpty())
	{
		return;
	}
	QBoxLayout *layout = qobject_cast<QBoxLayout*>(ui->scrollAreaContents->layout());
	for(int i = 0; i < layout->count(); i++)
	{
		TextureWidget *textureWidget = qobject_cast<TextureWidget*>(layout->itemAt(i)->widget());
		if(textureWidget && textureWidget->textureModel().isEnabled() && textureWidget->textureModel().textureType() == TextureModel::Image)
		{
			QString filename = folder + "/" + textureWidget->textureModel().name() + ".png";
			textureWidget->textureModel().image().save(filename);
		}
	}
	updateStatus("All visible textures saved.");
}

void MainWindow::reset()
{
	if(m_locallyStationaryAlgorithm != nullptr)
	{
		delete m_locallyStationaryAlgorithm;
		m_locallyStationaryAlgorithm = nullptr;
	}
	QBoxLayout *layout = qobject_cast<QBoxLayout*>(ui->scrollAreaContents->layout());
	QLayoutItem *child;
	while ((child = layout->takeAt(0)) != nullptr)
	{
		delete child->widget();
		delete child;
	}
	//add vertical spacer to the layout
	updateStatus("Reset done.");
}

void MainWindow::on_actionOuvrir_triggered()
{
	QStringList filenames = QFileDialog::getOpenFileNames(this, "Open Image", "", "Image Files (*.png *.jpg *.bmp)");
	if (filenames.isEmpty())
	{
		return;
	}
	
	for (const QString &filename : filenames)
	{
		QImage image;
		if (!image.load(filename))
		{
			QMessageBox::information(this, "Error", "Error loading image");
		}
		else
		{
			TextureWidget *textureWidget = new TextureWidget(image, QString(), filename, TextureModel::Image, true, ui->scrollAreaContents);
			insertTextureWidget(textureWidget);
		}
	}
	updateStatus("Loaded textures.");
}

void MainWindow::watcherLocallyStationaryAlgorithm()
{
	QList<TextureWidget *> textureWidgetList;

	TextureWidget *meansWidget = new TextureWidget(m_locallyStationaryAlgorithm->meansTexture(), "Means", "", TextureModel::Image, true, ui->scrollAreaContents);
	textureWidgetList.append(meansWidget);

	// TextureWidget *variancesWidget = new TextureWidget(m_locallyStationaryAlgorithm->variancesTexture(), "Variances", "", TextureModel::Image, true, ui->scrollAreaContents);
	// textureWidgetList.append(variancesWidget);

	// TextureWidget *covariancesWidget = new TextureWidget(m_locallyStationaryAlgorithm->covariancesTexture(), "Covariances", "", TextureModel::Image, true, ui->scrollAreaContents);
	// textureWidgetList.append(covariancesWidget);

	TextureWidget *whitenedExemplarWidget = new TextureWidget(m_locallyStationaryAlgorithm->whitenedExemplar(), "Whitened exemplar", "", TextureModel::Image, true, ui->scrollAreaContents);
	textureWidgetList.append(whitenedExemplarWidget);

	TextureWidget *testColoringWidget = new TextureWidget(m_locallyStationaryAlgorithm->testColoring(), "Coloring ZCA test", "", TextureModel::Image, true, ui->scrollAreaContents);
	textureWidgetList.append(testColoringWidget);

	TextureWidget *testColoringPCAWidget = new TextureWidget(m_locallyStationaryAlgorithm->testColoringPCA(), "Coloring PCA test", "", TextureModel::Image, true, ui->scrollAreaContents);
	textureWidgetList.append(testColoringPCAWidget);

	TextureWidget *testReoffsettingWidget = new TextureWidget(m_locallyStationaryAlgorithm->testReoffsetting(), "Reoffsetting test", "", TextureModel::Image, true, ui->scrollAreaContents);
	textureWidgetList.append(testReoffsettingWidget);

	TextureWidget *testSpecificationWidget = new TextureWidget(m_locallyStationaryAlgorithm->testSpecification(), "Histogram respecification ZCA test", "", TextureModel::Image, true, ui->scrollAreaContents);
	textureWidgetList.append(testSpecificationWidget);

	TextureWidget *testSpecificationPCAWidget = new TextureWidget(m_locallyStationaryAlgorithm->testSpecificationPCA(), "Histogram respecification PCA test", "", TextureModel::Image, true, ui->scrollAreaContents);
	textureWidgetList.append(testSpecificationPCAWidget);

#ifdef TEXSYN_DEBUG_FOTS_MAKE_FIGURE
	TextureWidget *figureCenteredWidget = new TextureWidget(m_locallyStationaryAlgorithm->figureCentered(), "Figure centered", "", TextureModel::Image, true, ui->scrollAreaContents);
	textureWidgetList.append(figureCenteredWidget);

	TextureWidget *figureWhitenedZCAWidget = new TextureWidget(m_locallyStationaryAlgorithm->figureWhitenedZCA(), "Figure whitened ZCA", "", TextureModel::Image, true, ui->scrollAreaContents);
	textureWidgetList.append(figureWhitenedZCAWidget);
	TextureWidget *figureEqualizedZCAWidget = new TextureWidget(m_locallyStationaryAlgorithm->figureEqualizedZCA(), "Figure equalized ZCA", "", TextureModel::Image, true, ui->scrollAreaContents);
	textureWidgetList.append(figureEqualizedZCAWidget);
	TextureWidget *figureSpecifiedZCAWidget = new TextureWidget(m_locallyStationaryAlgorithm->figureSpecifiedZCA(), "Figure specified ZCA", "", TextureModel::Image, true, ui->scrollAreaContents);
	textureWidgetList.append(figureSpecifiedZCAWidget);
	TextureWidget *figureRecoloredZCAWidget = new TextureWidget(m_locallyStationaryAlgorithm->figureRecoloredZCA(), "Figure recolored ZCA", "", TextureModel::Image, true, ui->scrollAreaContents);
	textureWidgetList.append(figureRecoloredZCAWidget);
	TextureWidget *figureFinalZCAWidget = new TextureWidget(m_locallyStationaryAlgorithm->figureFinalZCA(), "Figure final ZCA", "", TextureModel::Image, true, ui->scrollAreaContents);
	textureWidgetList.append(figureFinalZCAWidget);

	TextureWidget *figureWhitenedPCAWidget = new TextureWidget(m_locallyStationaryAlgorithm->figureWhitenedPCA(), "Figure whitened PCA", "", TextureModel::Image, true, ui->scrollAreaContents);
	textureWidgetList.append(figureWhitenedPCAWidget);
	TextureWidget *figureEqualizedPCAWidget = new TextureWidget(m_locallyStationaryAlgorithm->figureEqualizedPCA(), "Figure equalized PCA", "", TextureModel::Image, true, ui->scrollAreaContents);
	textureWidgetList.append(figureEqualizedPCAWidget);
	TextureWidget *figureSpecifiedPCAWidget = new TextureWidget(m_locallyStationaryAlgorithm->figureSpecifiedPCA(), "Figure specified PCA", "", TextureModel::Image, true, ui->scrollAreaContents);
	textureWidgetList.append(figureSpecifiedPCAWidget);
	TextureWidget *figureRecoloredPCAWidget = new TextureWidget(m_locallyStationaryAlgorithm->figureRecoloredPCA(), "Figure recolored PCA", "", TextureModel::Image, true, ui->scrollAreaContents);
	textureWidgetList.append(figureRecoloredPCAWidget);
	TextureWidget *figureFinalPCAWidget = new TextureWidget(m_locallyStationaryAlgorithm->figureFinalPCA(), "Figure final PCA", "", TextureModel::Image, true, ui->scrollAreaContents);
	textureWidgetList.append(figureFinalPCAWidget);

	TextureWidget *figureColoringOnlyRecoloredZCAWidget = new TextureWidget(m_locallyStationaryAlgorithm->figureColoringOnlyRecoloredZCA(), "Figure coloring only recolored ZCA", "", TextureModel::Image, true, ui->scrollAreaContents);
	textureWidgetList.append(figureColoringOnlyRecoloredZCAWidget);
	TextureWidget *figureColoringOnlyFinalZCAWidget = new TextureWidget(m_locallyStationaryAlgorithm->figureColoringOnlyFinalZCA(), "Figure coloring only final ZCA", "", TextureModel::Image, true, ui->scrollAreaContents);
	textureWidgetList.append(figureColoringOnlyFinalZCAWidget);

	TextureWidget *figureColoringOnlyRecoloredPCAWidget = new TextureWidget(m_locallyStationaryAlgorithm->figureColoringOnlyRecoloredPCA(), "Figure coloring only recolored PCA", "", TextureModel::Image, true, ui->scrollAreaContents);
	textureWidgetList.append(figureColoringOnlyRecoloredPCAWidget);
	TextureWidget *figureColoringOnlyFinalPCAWidget = new TextureWidget(m_locallyStationaryAlgorithm->figureColoringOnlyFinalPCA(), "Figure coloring only final PCA", "", TextureModel::Image, true, ui->scrollAreaContents);
	textureWidgetList.append(figureColoringOnlyFinalPCAWidget);

	TextureWidget *figureMeanOnlyFinalWidget = new TextureWidget(m_locallyStationaryAlgorithm->figureMeanOnlyFinal(), "Figure mean only final", "", TextureModel::Image, true, ui->scrollAreaContents);
	textureWidgetList.append(figureMeanOnlyFinalWidget);
#endif

	insertTextureWidgetList(textureWidgetList);

	RenderPackWidget *renderPackWidget = new RenderPackWidget(m_locallyStationaryAlgorithm->firstOrderTransferSynthesis(), ui->scrollAreaContents);
	QBoxLayout *layout = qobject_cast<QBoxLayout*>(ui->scrollAreaContents->layout());
	layout->insertWidget(ui->scrollAreaContents->layout()->count()-1, renderPackWidget);

	delete(m_locallyStationaryAlgorithm);
	m_locallyStationaryAlgorithm = nullptr;
}

void MainWindow::on_actionSynth_se_localement_stationnaire_triggered()
{
	this->setEnabled(false);
	QImage exemplar, idMap;
	bool imageFound = false, idMapFound = false;
	for(int i = 0; i < ui->scrollAreaContents->layout()->count() && !(imageFound && idMapFound); i++)
	{
		TextureWidget *textureWidget = qobject_cast<TextureWidget*>(ui->scrollAreaContents->layout()->itemAt(i)->widget());
		if(textureWidget && textureWidget->textureModel().isEnabled() && textureWidget->textureModel().textureType() == TextureModel::Image && !imageFound)
		{
			exemplar = textureWidget->textureModel().image();
			imageFound = true;
		}
		else if(textureWidget && textureWidget->textureModel().isEnabled() && textureWidget->textureModel().textureType() == TextureModel::IDMap && !idMapFound)
		{
			idMap = textureWidget->textureModel().image();
			idMapFound = true;
		}
	}
	if(imageFound && idMapFound)
	{
		QFuture<void> future = QtConcurrent::run([&] ()
		{
			if(m_locallyStationaryAlgorithm)
			{
				return;
			}
			m_locallyStationaryAlgorithm = new LocallyStationaryAlgorithm (idMap, exemplar);
			connect(m_locallyStationaryAlgorithm, &LocallyStationaryAlgorithm::progress, this, [this](int progress)
			{
				void();
			});
			connect(m_locallyStationaryAlgorithm, &LocallyStationaryAlgorithm::message, this, [this](QString message)
			{
				updateStatus(message);
			});
			m_locallyStationaryAlgorithm->computeCovariances();
		});
		m_locallyStationaryAlgorithmWatcher.setFuture(future);
	}
	else
	{
		QMessageBox::information(this, "Error", "Please select an image and an ID map.");
	}
	updateStatus("Locally stationary synthesis applied.");
	this->setEnabled(true);
}

void MainWindow::on_actionSauvegarde_rapide_triggered()
{
	const QString filename = "./quickSave.session";
	saveSession(filename);
}

void MainWindow::on_actionSauvegarder_la_session_triggered()
{
	QString filename = QFileDialog::getSaveFileName(this, "Save Session", "", "Session Files (*.session)");
	if (filename.isEmpty())
	{
		return;
	}
	else
	{
		saveSession(filename);
	}
}

void MainWindow::on_actionChargement_rapide_triggered()
{
	const QString filename = "./quickSave.session";
	loadSession(filename);
}

void MainWindow::on_actionCharger_la_session_sous_triggered()
{
	QString filename = QFileDialog::getOpenFileName(this, "Load Session", "", "Session Files (*.session)");
	if (filename.isEmpty())
	{
		return;
	}
	else
	{
		loadSession(filename);
	}
}


void MainWindow::on_actionOuvrir_un_dossier_triggered()
{
	//Open all textures in a folder
	QString folder = QFileDialog::getExistingDirectory(this, "Open Folder", "");
	if(folder.isEmpty())
	{
		return;
	}
	QDir dir(folder);
	QStringList filters;
	filters << "*.png" << "*.jpg" << "*.bmp";
	QStringList files = dir.entryList(filters, QDir::Files);
	for(const QString &file : files)
	{
		QImage image;
		QString filename = folder + "/" + file;
		if (!image.load(filename))
		{
			QMessageBox::information(this, "Error", "Error loading image");
		}
		else
		{
			TextureWidget *textureWidget = new TextureWidget(image, QString(), filename, TextureModel::Image, true, ui->scrollAreaContents);
			insertTextureWidget(textureWidget);
		}
	}
}

void MainWindow::on_actionSave_all_visible_triggered()
{
	//Save all visible textures
	QString folder = QFileDialog::getExistingDirectory(this, "Folder for saving visible textures", "");
	saveAllVisibleTextures(folder);
}


void MainWindow::on_actionArbitrary_script_triggered()
{
	std::vector<std::pair<QString, QString>> imagePairs;

	auto pair = std::make_pair(QString("/home/nlutz/i/antiqueterracotta/albedo_clear.png"), QString("/home/nlutz/i/antiqueterracotta/id.png"));
	imagePairs.push_back(pair);

	pair = std::make_pair(QString("/home/nlutz/i/antiqueterracotta/albedo.png"), QString("/home/nlutz/i/antiqueterracotta/id.png"));
	imagePairs.push_back(pair);

	pair = std::make_pair(QString("/home/nlutz/i/brickcladding/albedo_clear.png"), QString("/home/nlutz/i/brickcladding/id.png"));
	imagePairs.push_back(pair);

	pair = std::make_pair(QString("/home/nlutz/i/brickcladding/albedo.png"), QString("/home/nlutz/i/brickcladding/id.png"));
	imagePairs.push_back(pair);

	pair = std::make_pair(QString("/home/nlutz/i/bricks030/albedo_clear.png"), QString("/home/nlutz/i/bricks030/id.png"));
	imagePairs.push_back(pair);

	pair = std::make_pair(QString("/home/nlutz/i/bricks030/albedo.png"), QString("/home/nlutz/i/bricks030/id.png"));
	imagePairs.push_back(pair);

	pair = std::make_pair(QString("/home/nlutz/i/coloredplanks/albedo.png"), QString("/home/nlutz/i/coloredplanks/idMap.png"));
	imagePairs.push_back(pair);

	pair = std::make_pair(QString("/home/nlutz/i/coloredroundtiles/albedo.png"), QString("/home/nlutz/i/coloredroundtiles/id.png"));
	imagePairs.push_back(pair);

	pair = std::make_pair(QString("/home/nlutz/i/marbletile/albedo.png"), QString("/home/nlutz/i/marbletile/id.png"));
	imagePairs.push_back(pair);

	pair = std::make_pair(QString("/home/nlutz/i/parquet/albedo_clear.png"), QString("/home/nlutz/i/parquet/id.png"));
	imagePairs.push_back(pair);

	pair = std::make_pair(QString("/home/nlutz/i/parquet/albedo.png"), QString("/home/nlutz/i/parquet/id.png"));
	imagePairs.push_back(pair);

	pair = std::make_pair(QString("/home/nlutz/i/pavementlarge/albedo.png"), QString("/home/nlutz/i/pavementlarge/regions.png"));
	imagePairs.push_back(pair);

	pair = std::make_pair(QString("/home/nlutz/i/stonecladding/albedo_clear.png"), QString("/home/nlutz/i/stonecladding/id.png"));
	imagePairs.push_back(pair);

	pair = std::make_pair(QString("/home/nlutz/i/stonecladding/albedo.png"), QString("/home/nlutz/i/stonecladding/id.png"));
	imagePairs.push_back(pair);

	pair = std::make_pair(QString("/home/nlutz/i/tiles086/albedo_clear.png"), QString("/home/nlutz/i/tiles086/id.png"));
	imagePairs.push_back(pair);

	pair = std::make_pair(QString("/home/nlutz/i/tiles086/albedo.png"), QString("/home/nlutz/i/tiles086/id.png"));
	imagePairs.push_back(pair);

	pair = std::make_pair(QString("/home/nlutz/i/toytexture1/toyTexture1.png"), QString("/home/nlutz/i/toytexture1/toyTexture1IDMap.png"));
	imagePairs.push_back(pair);

	pair = std::make_pair(QString("/home/nlutz/i/toytexture2/toyTexture2.png"), QString("/home/nlutz/i/toytexture2/toyTexture2IDMap.png"));
	imagePairs.push_back(pair);

	for(const std::pair<QString, QString> &pairRef : imagePairs)
	{
		std::cout << "Synthesis of " << pairRef.first.toStdString() << " with ID map " << pairRef.second.toStdString() << std::endl;
		QImage exemplar, idMap;
		if(!exemplar.load(pairRef.first))
		{
			QMessageBox::information(this, "Error", "Error loading image: " + pairRef.first);
		}
		if(!idMap.load(pairRef.second))
		{
			QMessageBox::information(this, "Error", "Error loading ID map: " + pairRef.second);
		}
		m_locallyStationaryAlgorithm = new LocallyStationaryAlgorithm (idMap, exemplar);
		m_locallyStationaryAlgorithm->computeCovariances();
		watcherLocallyStationaryAlgorithm();
		//Path of first without the file
		QFileInfo fileInfo(pairRef.first);
		QString resultsFolder = fileInfo.absolutePath() + "/results_" + fileInfo.baseName();
		QDir().mkpath(resultsFolder);
		saveAllVisibleTextures(resultsFolder);

		//Find that render pack
		RenderPackWidget *renderPackWidget = nullptr;
		QBoxLayout *layout = qobject_cast<QBoxLayout*>(ui->scrollAreaContents->layout());
		for(int i = 0; i < layout->count(); i++)
		{
			renderPackWidget = qobject_cast<RenderPackWidget*>(layout->itemAt(i)->widget());
			if(renderPackWidget)
			{
				break;
			}
		}
		if(renderPackWidget)
		{
			renderPackWidget->save(resultsFolder);
		}

		reset();
	}
}

