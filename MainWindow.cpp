#include "MainWindow.h"
#include "CountDelegate.h"
#include <QGraphicsView>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QRandomGenerator>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QVBoxLayout>

static QSpinBox* spin(int min, int max, int value) {
    QSpinBox* box = new QSpinBox;
    box->setRange(min, max);
    box->setValue(value);
    return box;
}

MainWindow::MainWindow() {
    setWindowTitle("Фигуры и связи");
    resize(1200, 650);
    QWidget* central = new QWidget;
    setCentralWidget(central);
    QHBoxLayout* main = new QHBoxLayout(central);
    QVBoxLayout* left = new QVBoxLayout;
    QVBoxLayout* right = new QVBoxLayout;
    main->addLayout(left, 1);
    main->addLayout(right, 1);

    // панель создания фигур
    const QStringList types = {"Эллипс", "Прямоугольник", "Многоугольник"};
    typeBox = new QComboBox;
    typeBox->addItems(types);
    widthBox_ = spin(30, 200, 80);
    heightBox_ = spin(30, 200, 60);
    sidesBox_ = spin(3, 12, 5);
    QHBoxLayout* controls = new QHBoxLayout;
    controls->addWidget(typeBox);
    controls->addWidget(new QLabel("Ширина"));
    controls->addWidget(widthBox_);
    controls->addWidget(new QLabel("Высота"));
    controls->addWidget(heightBox_);
    controls->addWidget(new QLabel("Углов"));
    controls->addWidget(sidesBox_);
    left->addLayout(controls);

    QHBoxLayout* buttons = new QHBoxLayout;
    QPushButton* add = new QPushButton("Добавить");
    QPushButton* link = new QPushButton("Связать (Ctrl + щелчок)");
    QPushButton* remove = new QPushButton("Удалить");
    buttons->addWidget(add);
    buttons->addWidget(link);
    buttons->addWidget(remove);
    left->addLayout(buttons);

    scene = new QGraphicsScene(0, 0, 560, 500, this);
    QGraphicsView* view = new QGraphicsView(scene);
    view->setRenderHint(QPainter::Antialiasing);
    left->addWidget(view);

    // фильтры
    idFilter_ = new QLineEdit;
    idFilter_->setPlaceholderText("Номера, например: 1,3,5");
    typeFilter_ = new QComboBox;
    typeFilter_->addItem("Все типы");
    typeFilter_->addItems(types);
    minCount_ = spin(0, 1000, 0);
    maxCount_ = spin(0, 1000, 1000);
    QHBoxLayout* filters = new QHBoxLayout;
    filters->addWidget(idFilter_);
    filters->addWidget(typeFilter_);
    filters->addWidget(new QLabel("Количество от"));
    filters->addWidget(minCount_);
    filters->addWidget(new QLabel("до"));
    filters->addWidget(maxCount_);
    right->addLayout(filters);

    model_ = new QSqlTableModel(this);
    model_->setTable("shapes");
    model_->setHeaderData(0, Qt::Horizontal, "Номер");
    model_->setHeaderData(1, Qt::Horizontal, "Тип");
    model_->setHeaderData(2, Qt::Horizontal, "Связи с");
    model_->setHeaderData(3, Qt::Horizontal, "Всего такого типа");
    model_->setSort(0, Qt::AscendingOrder);

    table_ = new QTableView;
    table_->setModel(model_);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setItemDelegateForColumn(3, new CountDelegate(1, this));
    for (int column = 4; column < model_->columnCount(); column++) {
        table_->hideColumn(column);   // служебные: размеры и координаты
    }
    table_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    right->addWidget(table_);

    connect(add, &QPushButton::clicked, this, [this] { addShape(); });
    connect(link, &QPushButton::clicked, this, [this] { linkSelected(); });
    connect(remove, &QPushButton::clicked, this, [this] { deleteSelected(); });
    connect(idFilter_, &QLineEdit::textChanged, this, [this] { applyFilter(); });
    connect(typeFilter_, &QComboBox::currentTextChanged, this, [this] { applyFilter(); });
    auto changed = QOverload<int>::of(&QSpinBox::valueChanged);
    connect(minCount_, changed, this, [this] { applyFilter(); });
    connect(maxCount_, changed, this, [this] { applyFilter(); });

    loadScene();
    model_->select();
}

// Восстанавливает сцену из базы при запуске
void MainWindow::loadScene() {
    QSqlQuery q("SELECT id, type, width, height, sides, x, y, links FROM shapes");
    QMap<int, QString> links;
    while (q.next()) {
        int id = q.value(0).toInt();
        ShapeItem* item = new ShapeItem(id, q.value(1).toString(), q.value(2).toInt(),
                                        q.value(3).toInt(), q.value(4).toInt());
        scene->addItem(item);
        item->setPos(q.value(5).toDouble(), q.value(6).toDouble());
        shapes_[id] = item;
        links[id] = q.value(7).toString();
    }
    for (int id : links.keys()) {
        for (const QString& s : links[id].split(',', Qt::SkipEmptyParts)) {
            int other = s.toInt();
            // каждая связь записана у обеих фигур, создаём её один раз
            if (other > id && shapes_.contains(other)) connectShapes(shapes_[id], shapes_[other]);
        }
    }
}

void MainWindow::addShape() {
    QSqlQuery q;
    q.prepare("INSERT INTO shapes (type, links, type_count, width, height, sides, x, y) "
              "VALUES (?, '', 0, ?, ?, ?, 0, 0)");
    q.addBindValue(typeBox->currentText());
    q.addBindValue(widthBox_->value());
    q.addBindValue(heightBox_->value());
    q.addBindValue(sidesBox_->value());
    if (!q.exec()) {
        QMessageBox::critical(this, "Ошибка базы данных", q.lastError().text());
        return;
    }
    int id = q.lastInsertId().toInt();
    ShapeItem* item = new ShapeItem(id, typeBox->currentText(), widthBox_->value(),
                                    heightBox_->value(), sidesBox_->value());
    scene->addItem(item);
    item->setPos(QRandomGenerator::global()->bounded(100, 460),
                 QRandomGenerator::global()->bounded(100, 400));
    shapes_[id] = item;
    syncDatabase();
}

void MainWindow::connectShapes(ShapeItem* a, ShapeItem* b) {
    for (Link* l : a->links) {
        if (l->first == b || l->second == b) return;   // уже связаны
    }
    Link* link = new Link(a, b);
    scene->addItem(link);
    a->links << link;
    b->links << link;
}

void MainWindow::linkSelected() {
    QList<QGraphicsItem*> selected = scene->selectedItems();
    if (selected.size() != 2) {
        QMessageBox::information(this, "Связь", "Выделите две фигуры (Ctrl + щелчок)");
        return;
    }
    // на сцене выделяются только фигуры, поэтому приведение безопасно
    connectShapes((ShapeItem*)selected[0], (ShapeItem*)selected[1]);
    syncDatabase();
}

// Удаляет выделенные на сцене фигуры, а если их нет - выбранные в таблице
void MainWindow::deleteSelected() {
    QList<int> ids;
    for (QGraphicsItem* item : scene->selectedItems()) ids << ((ShapeItem*)item)->id;
    if (ids.isEmpty()) {
        for (const QModelIndex& row : table_->selectionModel()->selectedRows(0)) {
            ids << row.data().toInt();
        }
    }
    if (ids.isEmpty()) {
        QMessageBox::information(this, "Удаление", "Выберите фигуру на сцене или в таблице");
        return;
    }

    for (int id : ids) {
        QSqlQuery q;
        q.prepare("DELETE FROM shapes WHERE id = ?");
        q.addBindValue(id);
        if (!q.exec()) {
            QMessageBox::critical(this, "Ошибка базы данных", q.lastError().text());
            break;
        }
        ShapeItem* item = shapes_.take(id);
        // сначала удаляются все связи этой фигуры
        for (Link* link : item->links) {
            ShapeItem* other = link->first == item ? link->second : link->first;
            other->links.removeOne(link);
            delete link;
        }
        delete item;
    }
    syncDatabase();
}

void MainWindow::syncDatabase() {
    QMap<QString, int> count;
    for (ShapeItem* item : shapes_) count[item->type]++;

    QSqlDatabase db = QSqlDatabase::database();
    db.transaction();
    for (ShapeItem* item : shapes_) {
        QStringList ids;
        for (Link* l : item->links) {
            ids << QString::number(l->first == item ? l->second->id : l->first->id);
        }
        QSqlQuery q;
        q.prepare("UPDATE shapes SET links = ?, type_count = ?, x = ?, y = ? WHERE id = ?");
        q.addBindValue(ids.join(", "));
        q.addBindValue(count[item->type]);
        q.addBindValue(item->pos().x());
        q.addBindValue(item->pos().y());
        q.addBindValue(item->id);
        q.exec();
    }
    if (!db.commit()) {
        QMessageBox::critical(this, "Ошибка базы данных", db.lastError().text());
        db.rollback();
    }
    model_->select();   // обновить таблицу
}

// Фильтр меняет только отображение, из базы ничего не удаляется
void MainWindow::applyFilter() {
    QStringList where;
    QStringList ids;
    for (const QString& s : idFilter_->text().split(',', Qt::SkipEmptyParts)) {
        bool ok;
        int id = s.trimmed().toInt(&ok);
        if (ok) ids << QString::number(id);
    }
    if (!ids.isEmpty()) where << "id IN (" + ids.join(",") + ")";
    if (typeFilter_->currentIndex() > 0) where << "type = '" + typeFilter_->currentText() + "'";
    where << QString("type_count BETWEEN %1 AND %2").arg(minCount_->value()).arg(maxCount_->value());
    model_->setFilter(where.join(" AND "));
    model_->select();
}

void MainWindow::closeEvent(QCloseEvent* event) {
    syncDatabase();   // запоминаем, куда передвинули фигуры
    QMainWindow::closeEvent(event);
}
