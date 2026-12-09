#include "settings.h"
#include "ui_settings.h"
#include "load_geometry.h"

#include "shared/defmac.h"
#include "shared/config/appl_conf.h"

#include <QDialogButtonBox>
#include <QPushButton>
#include <QColorDialog>
#include <QVBoxLayout>
#include <QtWidgets>
#include <QAbstractButton>
#include <QButtonGroup>
#include <QRegularExpression>
#include <QShowEvent>

Settings::Settings(QWidget* parent)
    : QDialog(parent),
      ui(new Ui::Settings)
{
    ui->setupUi(this);

    ui->comboLanguage->setItemData(0, QStringLiteral("ru"));
    ui->comboLanguage->setItemData(1, QStringLiteral("en"));

    // Автосохранение
    ui->comboAutoSaveInterval->addItem(tr("5 секунд"), 5);
    ui->comboAutoSaveInterval->addItem(tr("10 секунд"), 10);
    ui->comboAutoSaveInterval->addItem(tr("15 секунд"), 15);
    ui->comboAutoSaveInterval->addItem(tr("30 секунд"), 30);
    ui->comboAutoSaveInterval->addItem(tr("1 минута"), 60);
    ui->comboAutoSaveInterval->addItem(tr("5 минут"), 300);

    connect(ui->autoSaveEnabled, &QCheckBox::toggled,
            ui->comboAutoSaveInterval, &QWidget::setEnabled);

    connect(ui->autoSaveEnabled, &QCheckBox::toggled,
            ui->labelAutoSaveInterval, &QWidget::setEnabled);

    ui->buttonBox->button(QDialogButtonBox::Ok)->setText(tr("ОК"));
    ui->buttonBox->button(QDialogButtonBox::Apply)->setText(tr("Применить"));
    ui->buttonBox->button(QDialogButtonBox::Cancel)->setText(tr("Отмена"));

    ui->labelFontValue->setStyleSheet("font-weight: bold;");

    wireUi();
    applyModelToUi();
}

Settings::~Settings()
{
    delete ui;
}

void Settings::showEvent(QShowEvent* e)
{
    QDialog::showEvent(e);
    // Всегда открываемся на первой вкладке
    if (ui && ui->tabWidget)
        ui->tabWidget->setCurrentIndex(0);   // 0-«Общее»
    //_draft = _values;
    applyModelToUi();
}

void Settings::wireUi()
{
    _btnNode = ui->pushButton;
    _btnNodeSel = ui->pushButton_2;
    _btnNumber = ui->pushButton_3;
    _btnNumberBg = ui->pushButton_4;
    _btnRect = ui->pushButton_5;
    _btnCircle = ui->pushButton_6;
    _btnPolyline = ui->pushButton_7;
    _btnLine = ui->pushButton_8;
    _btnPoint = ui->pushButton_9;
    _btnRuler = ui->pushButton_10;

    // Привязываем диалог выбора цвета
    attachColorPicker(_btnNode, &_values.nodeColor);
    attachColorPicker(_btnNodeSel, &_values.nodeSelectedColor);
    attachColorPicker(_btnNumber, &_values.numberColor);
    attachColorPicker(_btnNumberBg, &_values.numberBgColor);
    attachColorPicker(_btnRect, &_values.rectLineColor);
    attachColorPicker(_btnCircle, &_values.circleLineColor);
    attachColorPicker(_btnPolyline, &_values.polylineLineColor);
    attachColorPicker(_btnLine,  &_values.lineLineColor);
    attachColorPicker(_btnPoint, &_values.pointColor);
    attachColorPicker(_btnRuler, &_values.rulerColor);

    // Кнопки диалога
    connect(ui->buttonBox, &QDialogButtonBox::clicked,
            this, &Settings::on_buttonBox_clicked);
    connect(ui->buttonBox, &QDialogButtonBox::accepted,
            this, &Settings::on_buttonBox_accepted);
    connect(ui->buttonBox, &QDialogButtonBox::rejected,
            this, &Settings::on_buttonBox_rejected);


    // Радиокнопки «Замыкание полилинии»
    setupCloseMethodGroup();
    // Радиокнопки "Завршение линии"
    setupFinishMethodGroup();

    // Выбор шрифта
    if (ui->toolButtonPickFont)
    {
        const QIcon ico = QIcon::fromTheme(QStringLiteral("preferences-desktop-font"));
        if (!ico.isNull())
        {
            ui->toolButtonPickFont->setIcon(ico);
            ui->toolButtonPickFont->setText(QString());
            ui->toolButtonPickFont->setToolButtonStyle(Qt::ToolButtonIconOnly);
        }

        connect(ui->toolButtonPickFont, &QToolButton::clicked,
                this, &Settings::onPickLabelFont);
    }
}

void Settings::setupCloseMethodGroup()
{
    QButtonGroup* g = new QButtonGroup(this);
    g->setExclusive(true);

    g->addButton(ui->doubleClickLMB, static_cast<int>(PolylineCloseMode::DoubleClick));
    g->addButton(ui->LMBZeroPoint, static_cast<int>(PolylineCloseMode::SingleClickOnFirstPoint));
    g->addButton(ui->holdingCtrl, static_cast<int>(PolylineCloseMode::CtrlModifier));
    g->addButton(ui->keyC, static_cast<int>(PolylineCloseMode::KeyCWithoutNewPoint));
    g->addButton(ui->keyEnterPolyline, static_cast<int>(PolylineCloseMode::KeyEnterWithoutNewPoint));

    connect(g, &QButtonGroup::idClicked,
            this, [this](int id){
                _values.closePolyline = static_cast<PolylineCloseMode>(id);
            });
}

void Settings::setupFinishMethodGroup()
{
    QButtonGroup* g = new QButtonGroup(this);
    g->setExclusive(true);

    g->addButton(ui->doubleClickLMB_2, static_cast<int>(LineFinishMode::DoubleClick));
    g->addButton(ui->holdingCtrl_2, static_cast<int>(LineFinishMode::CtrlModifier));
    g->addButton(ui->keyC_2, static_cast<int>(LineFinishMode::KeyCWithoutNewPoint));
    g->addButton(ui->keyEnterLine, static_cast<int>(LineFinishMode::KeyEnterWithoutNewPoint));

    connect(g, &QButtonGroup::idClicked,
            this, [this](int id){
                _values.finishLine = static_cast<LineFinishMode>(id);
            });
}

void Settings::setValues(const Values &v)
{
    _values = v;
    applyModelToUi();
}

void Settings::loadGeometry()
{
    dialogLoadGeometry(config::base(), "windows.settings.geometry", this);
}

void Settings::saveGeometry() const
{
    QRect g = geometry();
    QVector<int> wg {g.x(), g.y(), g.width(), g.height()};
    config::base().setValue("windows.settings.geometry", wg);
}

void Settings::applyModelToUi()
{
    const int languageIndex =
        ui->comboLanguage->findData(_values.interfaceLanguage);

    ui->comboLanguage->setCurrentIndex(
        languageIndex >= 0 ? languageIndex : 0);

    ui->spinLineWidth->setValue(_values.lineWidth);
    ui->spinHandleSize->setValue(_values.handleSize);
    ui->spinNumberSize->setValue(_values.numberFontPt);
    ui->spinPointSize->setValue(_values.pointSize);
    //ui->spinLabelFontSize->setValue(_values.labelFontPt);
    ui->keepImageScale->setChecked(_values.keepImageScale);
    ui->keepMenuBarVisibility->setChecked(_values.keepMenuBarVisibility);
    ui->returnToViewAfterCreation->setChecked(_values.returnToViewAfterCreation);
    ui->autoSaveEnabled->setChecked(_values.autoSaveEnabled);

    const int autoSaveIndex =
        ui->comboAutoSaveInterval->findData(_values.autoSaveIntervalSec);

    ui->comboAutoSaveInterval->setCurrentIndex(
        autoSaveIndex >= 0
            ? autoSaveIndex
            : ui->comboAutoSaveInterval->findData(30)
    );

    ui->comboAutoSaveInterval->setEnabled(_values.autoSaveEnabled);
    ui->labelAutoSaveInterval->setEnabled(_values.autoSaveEnabled);
    ui->showNumbers->setChecked(_values.showNumbers);
    ui->showSelectionFrame->setChecked(_values.showSelectionFrame);
    ui->fillShapeWhenSelected->setChecked(_values.fillShapeWhenSelected);


    if (ui->spinHandlePickRadius)
        ui->spinHandlePickRadius->setValue(_values.handlePickRadius);
    if (ui->spinEdgePickRadius)
        ui->spinEdgePickRadius->setValue(_values.edgePickRadius);

    // if (!_values.labelFont.isEmpty())
    //     ui->fontComboLabels->setCurrentFont(QFont(_values.labelFont));
    // else
    //     ui->fontComboLabels->setCurrentFont(QApplication::font());
    // Шрифт меток
    _labelFont = QApplication::font();
    if (!_values.labelFont.isEmpty())
        _labelFont.setFamily(_values.labelFont);
    if (_values.labelFontPt > 0)
        _labelFont.setPointSize(_values.labelFontPt);

    updateLabelFontPreview();

    if (ui->labelFontValue)
    {
        const int pt = (_labelFont.pointSize() > 0) ? _labelFont.pointSize()
                                                    : QApplication::font().pointSize();
        ui->labelFontValue->setText(QStringLiteral("%1, %2")
                                        .arg(_labelFont.family())
                                        .arg(pt));
        ui->labelFontValue->setToolTip(QString::fromUtf8("%1\nРазмер: %2")
                                           .arg(_labelFont.family())
                                           .arg(pt));
    }

    if (_btnNode)
        updateColorPreview(_btnNode, _values.nodeColor);
    if (_btnNodeSel)
        updateColorPreview(_btnNodeSel, _values.nodeSelectedColor);
    if (_btnNumber)
        updateColorPreview(_btnNumber, _values.numberColor);
    if (_btnNumberBg)
        updateColorPreview(_btnNumberBg, _values.numberBgColor);
    if (_btnRect)
        updateColorPreview(_btnRect, _values.rectLineColor);
    if (_btnCircle)
        updateColorPreview(_btnCircle, _values.circleLineColor);
    if (_btnPolyline)
        updateColorPreview(_btnPolyline, _values.polylineLineColor);
    if (_btnLine)
        updateColorPreview(_btnLine, _values.lineLineColor);
    if (_btnPoint)
        updateColorPreview(_btnPoint, _values.pointColor);
    if (_btnRuler)
        updateColorPreview(_btnRuler, _values.rulerColor);

    switch (_values.closePolyline)
    {
        case PolylineCloseMode::DoubleClick:
            ui->doubleClickLMB->setChecked(true);
            break;
        case PolylineCloseMode::SingleClickOnFirstPoint:
            ui->LMBZeroPoint->setChecked(true);
            break;
        case PolylineCloseMode::CtrlModifier:
            ui->holdingCtrl->setChecked(true);
            break;
        case PolylineCloseMode::KeyCWithoutNewPoint:
            ui->keyC->setChecked(true);
            break;
        case PolylineCloseMode::KeyEnterWithoutNewPoint:
            ui->keyEnterPolyline->setChecked(true);
            break;
    }
    switch (_values.finishLine)
    {
        case LineFinishMode::DoubleClick:
            ui->doubleClickLMB_2->setChecked(true);
            break;
        case LineFinishMode::CtrlModifier:
            ui->holdingCtrl_2->setChecked(true);
            break;
        case LineFinishMode::KeyCWithoutNewPoint:
            ui->keyC_2->setChecked(true);
            break;
        case LineFinishMode::KeyEnterWithoutNewPoint:
            ui->keyEnterLine->setChecked(true);
            break;
    }
}

void Settings::applyUiToModel()
{
    _values.interfaceLanguage =
        ui->comboLanguage->currentData().toString();

    _values.lineWidth = ui->spinLineWidth->value();
    _values.handleSize = ui->spinHandleSize->value();
    _values.numberFontPt = ui->spinNumberSize->value();
    _values.fillShapeWhenSelected = ui->fillShapeWhenSelected->isChecked();
    _values.pointSize = ui->spinPointSize->value();
    // _values.labelFontPt = ui->spinLabelFontSize->value();
    // _values.labelFont = ui->fontComboLabels->currentFont().family();
    _values.labelFontPt = (_labelFont.pointSize() > 0) ? _labelFont.pointSize() : _values.labelFontPt;
    _values.labelFont = _labelFont.family();

    _values.keepImageScale = ui->keepImageScale->isChecked();
    _values.keepMenuBarVisibility = ui->keepMenuBarVisibility->isChecked();
    _values.returnToViewAfterCreation = ui->returnToViewAfterCreation->isChecked();
    _values.autoSaveEnabled = ui->autoSaveEnabled->isChecked();
    _values.autoSaveIntervalSec =
        ui->comboAutoSaveInterval->currentData().toInt();
    _values.showNumbers = ui->showNumbers->isChecked();
    _values.showSelectionFrame = ui->showSelectionFrame->isChecked();

    if (ui->spinHandlePickRadius)
        _values.handlePickRadius = ui->spinHandlePickRadius->value();
    if (ui->spinEdgePickRadius)
        _values.edgePickRadius = ui->spinEdgePickRadius->value();

    if (ui->doubleClickLMB->isChecked())
        _values.closePolyline = PolylineCloseMode::DoubleClick;
    else if (ui->LMBZeroPoint->isChecked())
        _values.closePolyline = PolylineCloseMode::SingleClickOnFirstPoint;
    else if (ui->holdingCtrl->isChecked())
        _values.closePolyline = PolylineCloseMode::CtrlModifier;
    else if (ui->keyC->isChecked())
        _values.closePolyline = PolylineCloseMode::KeyCWithoutNewPoint;
    else if (ui->keyEnterPolyline->isChecked())
        _values.closePolyline = PolylineCloseMode::KeyEnterWithoutNewPoint;

    if (ui->doubleClickLMB_2->isChecked())
        _values.finishLine = LineFinishMode::DoubleClick;
    else if (ui->holdingCtrl_2->isChecked())
        _values.finishLine = LineFinishMode::CtrlModifier;
    else if (ui->keyC_2->isChecked())
        _values.finishLine = LineFinishMode::KeyCWithoutNewPoint;
    else if (ui->keyEnterLine->isChecked())
        _values.finishLine = LineFinishMode::KeyEnterWithoutNewPoint;
}

void Settings::on_buttonBox_accepted()
{
    applyUiToModel();
    emit settingsApplied(_values);
    accept();
}

void Settings::on_buttonBox_rejected()
{
    reject();
}

void Settings::on_buttonBox_clicked(QAbstractButton* btn)
{
    const QDialogButtonBox::ButtonRole role = ui->buttonBox->buttonRole(btn);
    if (role == QDialogButtonBox::ApplyRole)
    {
        applyUiToModel();
        emit settingsApplied(_values);
    }
}

void Settings::onPickLabelFont()
{
    bool ok = false;
    QFont initial = _labelFont;
    if (initial.family().isEmpty())
        initial = QApplication::font();

    const QFont chosen = QFontDialog::getFont(
        &ok,
        initial,
        this,
        tr("Выбор шрифта"),
        QFontDialog::DontUseNativeDialog
    );

    if (!ok)
        return;

    _labelFont = chosen;
    updateLabelFontPreview();

    if (ui->labelFontValue)
    {
        const int pt = (_labelFont.pointSize() > 0) ? _labelFont.pointSize()
                                                    : QApplication::font().pointSize();
        ui->labelFontValue->setText(QStringLiteral("%1, %2")
                                        .arg(_labelFont.family())
                                        .arg(pt));
        ui->labelFontValue->setToolTip(QString::fromUtf8("%1\nРазмер: %2")
                                        .arg(_labelFont.family())
                                        .arg(pt));
        QFont f = ui->labelFontValue->font();
        f.setBold(true);
        ui->labelFontValue->setFont(f);
    }
}

void Settings::updateColorPreview(QPushButton* btn, const QColor &c)
{
    if (!btn) return;
    btn->setStyleSheet(
        QStringLiteral("border:1px solid #777;"
                       "background:%1;"
                       "min-width:26px; max-width:26px;"
                       "min-height:22px; max-height:22px;")
        .arg(c.name(QColor::HexRgb))
    );
}

bool Settings::pickColor(QWidget* parent, const QString &title,
                               QColor &ioColor, QPushButton* previewBtn)
{
    const QColor chosen = QColorDialog::getColor(ioColor, parent, title,
                                                 QColorDialog::ShowAlphaChannel);
    if (!chosen.isValid())
        return false;

    ioColor = chosen;
    updateColorPreview(previewBtn, ioColor);
    return true;
}

void Settings::attachColorPicker(QPushButton* btn, QColor* target)
{
    if (!btn || !target)
        return;

    updateColorPreview(btn, *target);
    connect(btn, &QPushButton::clicked, this, [this, btn, target]
    {
        pickColor(this, tr("Выбор цвета"), *target, btn);
    });
}

void Settings::updateLabelFontPreview()
{
    if (!ui->labelFontValue)
        return;

    const int pt = (_labelFont.pointSize() > 0) ? _labelFont.pointSize()
                                                : QApplication::font().pointSize();
    ui->labelFontValue->setText(QStringLiteral("%1, %2").arg(_labelFont.family()).arg(pt));
    ui->labelFontValue->setToolTip(QString::fromUtf8("%1\nРазмер: %2").arg(_labelFont.family()).arg(pt));

    QFont f = ui->labelFontValue->font();
    f.setFamily(_labelFont.family());
    f.setPointSize(pt);
    f.setBold(true);
    ui->labelFontValue->setFont(f);
}

