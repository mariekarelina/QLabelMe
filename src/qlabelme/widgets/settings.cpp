#include "settings.h"
#include "ui_settings.h"
#include "load_geometry.h"

#include "shared/defmac.h"
#include "shared/config/appl_conf.h"

#include <QMap>
#include <QtWidgets>
#include <QShowEvent>
#include <QVBoxLayout>
#include <QMessageBox>
#include <QPushButton>
#include <QHeaderView>
#include <QColorDialog>
#include <QButtonGroup>
#include <QSignalBlocker>
#include <QAbstractButton>
#include <QTreeWidgetItem>
#include <QDialogButtonBox>
#include <QKeySequenceEdit>
#include <QRegularExpression>

// Оформление команд без возможности изменения сочетания клавиш
static void markShortcutReadOnly(QTreeWidgetItem* item)
{
    const QBrush brush = item->treeWidget()->palette().brush(
        QPalette::Disabled, QPalette::Text);

    const QString toolTip = Settings::tr(
        "Изменение сочетания клавиш для этой команды недоступно.");

    for (int column = 0; column < item->columnCount(); ++column)
    {
        item->setForeground(column, brush);
        item->setToolTip(column, toolTip);
    }
}

Settings::Settings(QWidget* parent)
    : QDialog(parent),
      ui(new Ui::Settings)
{
    ui->setupUi(this);

    ui->shortcutsTreeWidget->header()->setStretchLastSection(false);

    ui->shortcutsTreeWidget->header()->setSectionResizeMode(
        0, QHeaderView::Stretch);

    ui->shortcutsTreeWidget->header()->setSectionResizeMode(
        1, QHeaderView::ResizeToContents);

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

    // Фильтрация горячих клавиш
    connect(ui->shortcutSearchEdit,
            &QLineEdit::textChanged,
            this,
            &Settings::filterShortcuts);

    ui->shortcutEdit->setEnabled(false);
    ui->clearShortcutButton->setEnabled(false);
    ui->resetShortcutButton->setEnabled(false);

    connect(ui->shortcutsTreeWidget,
            &QTreeWidget::currentItemChanged,
            this,
            [this](QTreeWidgetItem* current, QTreeWidgetItem*)
    {
        const QString id = current
            ? current->data(0, Qt::UserRole).toString()
            : QString();

        const bool editable = _shortcutItems.contains(id);

        ui->shortcutEdit->setEnabled(editable);
        ui->clearShortcutButton->setEnabled(editable);
        ui->resetShortcutButton->setEnabled(editable);

        const QSignalBlocker blocker(ui->shortcutEdit);

        if (editable)
        {
            ui->shortcutEdit->setKeySequence(
                current->data(1, Qt::UserRole).value<QKeySequence>());
        }
        else
        {
            ui->shortcutEdit->clear();
        }
    });
    connect(ui->shortcutEdit,
            &QKeySequenceEdit::keySequenceChanged,
            this,
            [this](const QKeySequence& sequence)
    {
        QTreeWidgetItem* item =
            ui->shortcutsTreeWidget->currentItem();

        if (!item)
            return;

        const QString id = item->data(0, Qt::UserRole).toString();

        if (!_shortcutItems.contains(id))
            return;

        item->setData(1, Qt::UserRole, sequence);

        item->setText(1,
            sequence.toString(QKeySequence::NativeText));
    });
    connect(ui->clearShortcutButton,
            &QPushButton::clicked,
            ui->shortcutEdit,
            &QKeySequenceEdit::clear);
    connect(ui->resetShortcutButton,
            &QPushButton::clicked,
            this,
            [this]()
    {
        QTreeWidgetItem* item =
            ui->shortcutsTreeWidget->currentItem();

        if (!item)
            return;

        const QKeySequence defaultShortcut =
            item->data(1, Qt::UserRole + 1).value<QKeySequence>();

        ui->shortcutEdit->setKeySequence(defaultShortcut);
    });
}

bool Settings::validateShortcuts()
{
    const auto showError = [this](QTreeWidgetItem* item,
                                 const QString& message)
    {
        ui->tabWidget->setCurrentWidget(ui->tabShortcuts);
        ui->shortcutSearchEdit->clear();

        if (item->parent())
            item->parent()->setExpanded(true);

        ui->shortcutsTreeWidget->setCurrentItem(item);
        ui->shortcutsTreeWidget->scrollToItem(item);

        QMessageBox box(
            QMessageBox::Warning,
            tr("Клавиатура"),
            message,
            QMessageBox::Ok,
            this);

        box.setTextFormat(Qt::PlainText);
        box.button(QMessageBox::Ok)->setText(tr("ОК"));
        box.exec();

        // Восстанавливаем последнее примененное сочетание клавиш
        const QString id = item->data(0, Qt::UserRole).toString();

        ui->shortcutEdit->setKeySequence(_values.shortcuts.value(id));

        ui->shortcutEdit->setFocus(Qt::OtherFocusReason);
    };

    const QList<QTreeWidgetItem*> items = _shortcutItems.values();

    for (int i = 0; i < items.size(); ++i)
    {
        QTreeWidgetItem* item = items[i];

        const QKeySequence sequence =
            item->data(1, Qt::UserRole).value<QKeySequence>();

        const QString name = item->text(0);

        // Пустое сочетание означает отключенную горячую клавишу
        if (sequence.isEmpty())
            continue;

        // Пока поддерживаем одно нажатие с модификаторами
        if (sequence.count() > 1)
        {
            showError(
                item,
                tr("Для команды «%1» укажите одно сочетание клавиш.")
                    .arg(name));

            return false;
        }

        // Проверяем совпадения между редактируемыми командами
        for (int j = 0; j < i; ++j)
        {
            const QKeySequence otherSequence =
                items[j]->data(1, Qt::UserRole).value<QKeySequence>();

            if (sequence != otherSequence)
                continue;

            // Переходим к команде, сочетание которой было изменено
            const QString id = item->data(0, Qt::UserRole).toString();

            QTreeWidgetItem* conflictItem =
                sequence != _values.shortcuts.value(id)
                    ? item
                    : items[j];

            showError(
                conflictItem,
                tr("Сочетание «%1» назначено двум командам:\n"
                   "«%2» и «%3».\n\n"
                   "Измените одно из назначений.")
                    .arg(sequence.toString(QKeySequence::NativeText))
                    .arg(items[j]->text(0))
                    .arg(name));

            return false;
        }

        // Проверяем конфликты с остальными командами приложения
        for (const OccupiedShortcut& occupied : _occupiedShortcuts)
        {
            // Клавиша C используется для создания круга
            // и завершения линии или полилинии в режиме рисования
            if (item->data(0, Qt::UserRole).toString() == QStringLiteral("actCircle")
                && sequence == QKeySequence(Qt::Key_C)
                && occupied.sequence == QKeySequence(Qt::Key_C))
            {
                continue;
            }

            const bool conflicts =
                sequence.matches(occupied.sequence)
                    != QKeySequence::NoMatch
                || occupied.sequence.matches(sequence)
                    != QKeySequence::NoMatch;

            if (!conflicts)
                continue;

            showError(
                item,
                tr("Нельзя назначить сочетание «%1» команде «%2».\n\n"
                   "Оно конфликтует с сочетанием «%3» "
                   "команды «%4».\n\n"
                   "Выберите другое сочетание.")
                    .arg(sequence.toString(QKeySequence::NativeText))
                    .arg(name)
                    .arg(occupied.sequence.toString(
                        QKeySequence::NativeText))
                    .arg(occupied.actionName));

            return false;
        }
    }

    return true;
}

void Settings::filterShortcuts(const QString& text)
{
    const QString filter = text.trimmed();

    QTreeWidget* tree = ui->shortcutsTreeWidget;

    for (int i = 0; i < tree->topLevelItemCount(); ++i)
    {
        QTreeWidgetItem* group = tree->topLevelItem(i);

        // Запоминаем состояние категории перед началом поиска
        if (!filter.isEmpty()
            && !group->data(0, Qt::UserRole).isValid())
        {
            group->setData(0, Qt::UserRole, group->isExpanded());
        }

        bool hasVisibleItems = false;

        for (int j = 0; j < group->childCount(); ++j)
        {
            QTreeWidgetItem* item = group->child(j);

            // Поиск по названию действия и сочетанию клавиш
            const bool matches =
                filter.isEmpty()
                || item->text(0).contains(filter, Qt::CaseInsensitive)
                || item->text(1).contains(filter, Qt::CaseInsensitive);

            item->setHidden(!matches);

            if (matches)
                hasVisibleItems = true;
        }

        // Скрываем категории без совпадений
        group->setHidden(!hasVisibleItems);

        if (!filter.isEmpty())
        {
            if (hasVisibleItems)
                group->setExpanded(true);
        }
        else
        {
            // Восстанавливаем исходное состояние категории
            const QVariant expanded = group->data(0, Qt::UserRole);

            if (expanded.isValid())
            {
                group->setExpanded(expanded.toBool());
                group->setData(0, Qt::UserRole, QVariant());
            }
        }
    }

    // Сбрасываем выбор, если выбранное действие скрыто
    QTreeWidgetItem* current = tree->currentItem();

    if (current && current->isHidden())
        tree->setCurrentItem(nullptr);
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

void Settings::setOccupiedShortcuts(
    const QList<OccupiedShortcut>& shortcuts)
{
    _occupiedShortcuts = shortcuts;
}

void Settings::addShortcutGroup(const QString& title,
                                const QList<QAction*>& actions)
{
    QTreeWidgetItem* group =
        new QTreeWidgetItem(ui->shortcutsTreeWidget);

    group->setText(0, title);
    group->setFlags(group->flags() & ~Qt::ItemIsSelectable);

    QFont font = group->font(0);
    font.setBold(true);
    group->setFont(0, font);

    for (QAction* action : actions)
    {
        if (!action || action->isSeparator() || action->menu())
            continue;

        QString name = action->text().trimmed();
        name.remove('&');

        if (name.isEmpty())
            continue;

        QTreeWidgetItem* item = new QTreeWidgetItem(group);

        item->setText(0, name);

        item->setText(1, QKeySequence::listToString(
            action->shortcuts(), QKeySequence::NativeText));

        const QString id = action->objectName();

        item->setData(0, Qt::UserRole, id);

        if (_values.shortcuts.contains(id))
        {
            item->setData(1, Qt::UserRole, _values.shortcuts.value(id));

            item->setData(1, Qt::UserRole + 1,
                          action->property("defaultShortcut"));

            _shortcutItems.insert(id, item);
        }
        else
        {
            markShortcutReadOnly(item);
        }
    }

    group->setExpanded(true);
}

void Settings::addShortcutGroup(
    const QString& title,
    const QList<OccupiedShortcut>& shortcuts)
{
    if (shortcuts.isEmpty())
        return;

    QTreeWidgetItem* group =
        new QTreeWidgetItem(ui->shortcutsTreeWidget);

    group->setText(0, title);
    group->setFlags(group->flags() & ~Qt::ItemIsSelectable);

    QFont font = group->font(0);
    font.setBold(true);
    group->setFont(0, font);

    QMap<QString, QList<QKeySequence>> sequences;
    QStringList actionNames;

    for (const OccupiedShortcut& shortcut : shortcuts)
    {
        if (!sequences.contains(shortcut.actionName))
            actionNames.append(shortcut.actionName);

        if (!sequences[shortcut.actionName].contains(shortcut.sequence))
            sequences[shortcut.actionName].append(shortcut.sequence);
    }

    for (const QString& name : actionNames)
    {
        QTreeWidgetItem* item = new QTreeWidgetItem(group);

        item->setText(0, name);

        item->setText(1, QKeySequence::listToString(
            sequences.value(name), QKeySequence::NativeText));
        markShortcutReadOnly(item);
    }

    group->setExpanded(true);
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

    for (auto it = _shortcutItems.cbegin();
         it != _shortcutItems.cend(); ++it)
    {
        _values.shortcuts[it.key()] =
            it.value()->data(1, Qt::UserRole).value<QKeySequence>();
    }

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
    if (!validateShortcuts())
        return;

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
    const QDialogButtonBox::ButtonRole role =
        ui->buttonBox->buttonRole(btn);

    if (role == QDialogButtonBox::ApplyRole)
    {
        if (!validateShortcuts())
            return;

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

