#include "preferencesdialog.h"
#include "ui_preferencesdialog.h"

PreferencesDialog::PreferencesDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::PreferencesDialog)
{
    ui->setupUi(this);
}

PreferencesDialog::~PreferencesDialog()
{
    delete ui;
}


void
PreferencesDialog::showPreferences(QString sourceDir,QString paletteDir,QString prefix,QColor backgroundColour)
{
    mSourceDir = sourceDir;
    ui->sourceDirPref->setText(mSourceDir);
    mPaletteDir = paletteDir;
    ui->paletteDirPref->setText(mPaletteDir);
    mPrefix = prefix;
    ui->prefixPref->setText(mPrefix);
    mBackgroundColour = backgroundColour;
    showBackgroundColour();
}


void PreferencesDialog::on_soureDirButton_clicked( )
{
    mSourceDir = QFileDialog::getExistingDirectory( this, "Select Source/Mosaic Directory", mSourceDir, QFileDialog::ShowDirsOnly );
    ui->sourceDirPref->setText(mSourceDir);
}


void PreferencesDialog::on_paletteDirButton_clicked()
{
    mPaletteDir = QFileDialog::getExistingDirectory( this, "Select Palette Directory", mPaletteDir, QFileDialog::ShowDirsOnly );
    ui->paletteDirPref->setText(mPaletteDir);
}


QString
PreferencesDialog::getSourceDir()
{
    return mSourceDir;
}

QString
PreferencesDialog::getPaletteDir()
{
    return mPaletteDir;
}

QString
PreferencesDialog::getPrefix()
{
    mPrefix = ui->prefixPref->text();
    // remove non-alphanumeric characters except '_'
    mPrefix = mPrefix.remove(QRegularExpression("[" + QRegularExpression::escape("-`~!@#$%^&*()—+=|:;<>«»,.?/{}\'\"") + "]"));
    // remove white space
    return mPrefix.simplified().remove(' ');
}


QColor
PreferencesDialog::getBackgroundColour()
{
    return mBackgroundColour;
}


void PreferencesDialog::on_backgroundColourButton_clicked()
{
    QColor colour = QColorDialog::getColor(mBackgroundColour, this, "Select Background Colour");
    // an invalid colour is returned if the user cancels the colour dialog
    if( colour.isValid() )
    {
        mBackgroundColour = colour;
        showBackgroundColour();
    }
}


void
PreferencesDialog::showBackgroundColour()
{
    // show the colour as a swatch with its RGB values as a tooltip
    ui->backgroundColourSwatch->setStyleSheet(
        QString("background-color: %1; border: 1px solid black;").arg(mBackgroundColour.name()));
    ui->backgroundColourSwatch->setToolTip(QString("R %1, G %2, B %3")
        .arg(mBackgroundColour.red()).arg(mBackgroundColour.green()).arg(mBackgroundColour.blue()));
}
