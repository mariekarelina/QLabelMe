#include "select_class.h"
#include "ui_select_class.h"
#include "load_geometry.h"

#include "shared/config/appl_conf.h"

#include <QShortcut>
#include <QCloseEvent>

SelectClass::SelectClass(const QStringList& classes,
                         QWidget* parent,
                         const QString& initialClass)
    : QDialog(parent),
      ui(new Ui::SelectClass)
{
    ui->setupUi(this);

    // Убираем кнопки свернуть/развернуть/закрыть в заголовке
    setWindowFlags(windowFlags() & ~Qt::WindowContextHelpButtonHint);
    setWindowFlags(windowFlags() & ~Qt::WindowMinMaxButtonsHint);

    // Запрещаем изменение размера окна
    setFixedSize(400, 500);
    loadGeometry();

    // Заполняем список классами
    ui->listWidget->clear();
    ui->listWidget->addItems(classes);
    if (!classes.isEmpty())
    {
        const int row = classes.indexOf(initialClass);
        ui->listWidget->setCurrentRow(row >= 0 ? row : 0);
    }
    // Сразу передаем фокус списку для выбора стрелками
    ui->listWidget->setFocus(Qt::OtherFocusReason);

    // Щелчок мышью подтверждает текущий класс
    connect(ui->listWidget, &QListWidget::itemClicked,
            this, &SelectClass::accept);

    // Подтверждение основной клавишей Enter
    QShortcut* returnShortcut =
        new QShortcut(QKeySequence(Qt::Key_Return), this);

    connect(returnShortcut, &QShortcut::activated,
            this, &SelectClass::accept);
}

SelectClass::~SelectClass()
{
    delete ui;
}

QString SelectClass::selectedClass() const
{
    return _selectedClass;
}

void SelectClass::closeEvent(QCloseEvent* event)
{
    saveGeometry();
    QDialog::closeEvent(event);
}

void SelectClass::accept()
{
    QListWidgetItem* item = ui->listWidget->currentItem();
    if (!item)
        return;

    _selectedClass = item->text();

    saveGeometry();
    QDialog::accept();
}

void SelectClass::reject()
{
    saveGeometry();
    QDialog::reject();
}

void SelectClass::loadGeometry()
{
    dialogLoadGeometry(config::base(),
                       "windows.select_class.geometry",
                       this);
}

void SelectClass::saveGeometry() const
{
    const QRect geometry = this->geometry();

    const QVector<int> windowGeometry {
        geometry.x(),
        geometry.y(),
        geometry.width(),
        geometry.height()
    };

    config::base().setValue("windows.select_class.geometry",
                            windowGeometry);
}
